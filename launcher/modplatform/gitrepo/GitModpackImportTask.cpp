// SPDX-License-Identifier: GPL-3.0-only
/*
 *  PrismPlus - Modern Minecraft Launcher
 *  Copyright (C) 2026 PrismPlus Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "GitModpackImportTask.h"

#include <QCryptographicHash>
#include <QDir>
#include <QDirListing>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>

#include "Application.h"
#include "FileSystem.h"
#include "InstanceImportTask.h"
#include "InstanceList.h"
#include "Json.h"
#include "NullInstance.h"
#include "QObjectPtr.h"
#include "archive/ExtractZipTask.h"
#include "icons/IconList.h"
#include "icons/IconUtils.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/ModLoaderType.h"
#include "minecraft/PackProfile.h"
#include "modplatform/flame/FlameInstanceCreationTask.h"
#include "modplatform/modrinth/ModrinthInstanceCreationTask.h"
#include "net/ApiRequest.h"
#include "net/ChecksumValidator.h"
#include "net/NetJob.h"
#include "settings/INISettingsObject.h"

namespace {

QString stripGitSuffix(QString s)
{
    if (s.endsWith(QStringLiteral(".git"), Qt::CaseInsensitive)) {
        s.chop(4);
    }
    while (s.endsWith('/')) {
        s.chop(1);
    }
    return s;
}

bool isSafeRelativePath(const QString& relPath)
{
    if (relPath.isEmpty() || QDir::isAbsolutePath(relPath)) {
        return false;
    }
    const QString cleaned = QDir::cleanPath(relPath);
    return !cleaned.startsWith(QStringLiteral("..")) && cleaned != QStringLiteral("..");
}

}  // namespace

ParsedGitRepoUrl GitModpackImportTask::parseGitUrl(const QString& rawInput)
{
    ParsedGitRepoUrl out;
    const QString input = rawInput.trimmed();
    if (input.isEmpty()) {
        return out;
    }

    // Handle SCP-style SSH URL: git@github.com:owner/repo(.git)
    static const QRegularExpression sshRe(QStringLiteral(R"(^([^@\s]+)@([^:\s]+):([^/\s]+/[^\s]+)$)"));
    if (auto m = sshRe.match(input); m.hasMatch()) {
        out.valid = true;
        out.cloneUrl = input;
        out.host = m.captured(2);
        out.ownerRepo = stripGitSuffix(m.captured(3));
        out.suggestedName = out.ownerRepo.section('/', -1);
        return out;
    }

    // Handle local git repository path
    if (QDir(input).exists() && (QDir(FS::PathCombine(input, ".git")).exists() || QFile::exists(FS::PathCombine(input, "HEAD")))) {
        out.valid = true;
        out.cloneUrl = QDir(input).absolutePath();
        out.suggestedName = QFileInfo(out.cloneUrl).fileName();
        return out;
    }

    // Handle HTTP/HTTPS/SSH/Git URLs
    QUrl url = QUrl::fromUserInput(input);
    const QString scheme = url.scheme().toLower();
    if (!url.isValid() || url.host().isEmpty() ||
        (scheme != QStringLiteral("https") && scheme != QStringLiteral("http") && scheme != QStringLiteral("ssh") &&
         scheme != QStringLiteral("git"))) {
        return out;
    }

    QString path = url.path();
    while (path.startsWith('/')) {
        path.remove(0, 1);
    }
    while (path.endsWith('/')) {
        path.chop(1);
    }

    const QStringList parts = path.split('/', Qt::SkipEmptyParts);
    if (parts.size() < 2) {
        return out;
    }

    out.valid = true;
    out.host = url.host().toLower();

    // Parse GitHub/Gitea/Codeberg /tree/<branch>[/<subpath>] or GitLab /-/tree/<branch>[/<subpath>]
    int treeIdx = parts.indexOf(QStringLiteral("tree"));
    if (treeIdx >= 2 && treeIdx + 1 < parts.size()) {
        int repoEnd = (treeIdx >= 3 && parts[treeIdx - 1] == QStringLiteral("-")) ? treeIdx - 1 : treeIdx;
        QStringList repoParts = parts.mid(0, repoEnd);
        out.ownerRepo = stripGitSuffix(repoParts.join('/'));
        out.branch = parts[treeIdx + 1];
        if (treeIdx + 2 < parts.size()) {
            out.subPath = parts.mid(treeIdx + 2).join('/');
        }
        QUrl cleanUrl = url;
        cleanUrl.setPath('/' + out.ownerRepo + QStringLiteral(".git"));
        cleanUrl.setQuery(QString());
        cleanUrl.setFragment(QString());
        out.cloneUrl = cleanUrl.toString();
    } else {
        out.ownerRepo = stripGitSuffix(parts.join('/'));
        QUrl cleanUrl = url;
        cleanUrl.setQuery(QString());
        cleanUrl.setFragment(QString());
        out.cloneUrl = cleanUrl.toString();
    }

    out.suggestedName = out.ownerRepo.section('/', -1);
    return out;
}

GitModpackImportTask::GitModpackImportTask(QString repoUrl,
                                           QString branchOrRef,
                                           QString subPath,
                                           QWidget* parent,
                                           QString originalInstanceId)
    : m_repoUrl(std::move(repoUrl))
    , m_branchOrRef(std::move(branchOrRef))
    , m_subPath(std::move(subPath))
    , m_originalInstanceId(std::move(originalInstanceId))
    , m_parent(parent)
{}

GitModpackImportTask::~GitModpackImportTask()
{
    if (m_gitProcess && m_gitProcess->state() != QProcess::NotRunning) {
        m_gitProcess->kill();
        m_gitProcess->waitForFinished(2000);
    }
}

bool GitModpackImportTask::abort()
{
    if (!canAbort()) {
        return false;
    }
    if (m_gitProcess && m_gitProcess->state() != QProcess::NotRunning) {
        m_gitProcess->kill();
    }
    if (m_subTask) {
        return m_subTask->abort();
    }
    emitAborted();
    return true;
}

void GitModpackImportTask::executeTask()
{
    setAbortable(true);

    const auto parsed = parseGitUrl(m_repoUrl);
    if (!parsed.valid) {
        emitFailed(tr("Invalid Git repository URL: %1").arg(m_repoUrl));
        return;
    }

    m_repoUrl = parsed.cloneUrl;
    if (m_branchOrRef.isEmpty() && !parsed.branch.isEmpty()) {
        m_branchOrRef = parsed.branch;
    }
    if (m_subPath.isEmpty() && !parsed.subPath.isEmpty()) {
        m_subPath = parsed.subPath;
    }

    m_tempDir = std::make_unique<QTemporaryDir>();
    if (!m_tempDir->isValid()) {
        emitFailed(tr("Failed to create temporary directory for Git clone."));
        return;
    }
    m_cloneDir = FS::PathCombine(m_tempDir->path(), QStringLiteral("repo"));

    const QString gitExe = QStandardPaths::findExecutable(QStringLiteral("git"));
    if (!gitExe.isEmpty()) {
        startGitClone(gitExe);
    } else {
        startArchiveFallback();
    }
}

void GitModpackImportTask::startGitClone(const QString& gitExe)
{
    setStatus(tr("Cloning Git modpack repository..."));
    setDetails(m_repoUrl);

    auto* proc = new QProcess(this);
    m_gitProcess = proc;

    QStringList args{ QStringLiteral("clone"), QStringLiteral("--depth"), QStringLiteral("1"), QStringLiteral("--progress") };
    if (!m_branchOrRef.isEmpty()) {
        args << QStringLiteral("--branch") << m_branchOrRef;
    }
    args << m_repoUrl << m_cloneDir;

    connect(proc, &QProcess::readyReadStandardError, this, [this, proc] {
        const QString text = QString::fromUtf8(proc->readAllStandardError()).trimmed();
        if (!text.isEmpty()) {
            const auto lines = text.split(QRegularExpression(QStringLiteral("[\r\n]+")), Qt::SkipEmptyParts);
            if (!lines.isEmpty()) {
                setDetails(lines.last());
            }
        }
    });

    connect(proc, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this, proc, gitExe](int exitCode, QProcess::ExitStatus status) {
                const QString stderrText = QString::fromUtf8(proc->readAllStandardError()).trimmed();
                proc->deleteLater();
                m_gitProcess.clear();

                if (!isRunning()) {
                    return;
                }

                if (status != QProcess::NormalExit || exitCode != 0) {
                    emitFailed(tr("Git clone failed (exit %1): %2")
                                   .arg(exitCode)
                                   .arg(stderrText.isEmpty() ? tr("Check the repository URL, branch, and permissions.") : stderrText));
                    return;
                }

                processClonedRepo();
            });

    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError err) {
        if (!isRunning()) {
            return;
        }
        proc->deleteLater();
        m_gitProcess.clear();
        emitFailed(tr("Failed to run git process (error %1).").arg(static_cast<int>(err)));
    });

    proc->start(gitExe, args);
}

void GitModpackImportTask::startArchiveFallback()
{
    const auto parsed = parseGitUrl(m_repoUrl);
    const QString ref = m_branchOrRef.isEmpty() ? QStringLiteral("HEAD") : m_branchOrRef;
    QUrl archiveUrl;

    if (parsed.host == QStringLiteral("github.com")) {
        archiveUrl = QUrl(QStringLiteral("https://github.com/%1/archive/%2.zip").arg(parsed.ownerRepo, ref));
    } else if (parsed.host == QStringLiteral("gitlab.com")) {
        const QString repoName = parsed.ownerRepo.section('/', -1);
        archiveUrl = QUrl(QStringLiteral("https://gitlab.com/%1/-/archive/%2/%3-%2.zip").arg(parsed.ownerRepo, ref, repoName));
    } else if (parsed.host == QStringLiteral("codeberg.org")) {
        archiveUrl = QUrl(QStringLiteral("https://codeberg.org/%1/archive/%2.zip").arg(parsed.ownerRepo, ref));
    } else {
        emitFailed(tr("Git is not installed in PATH, and direct ZIP fallback is only supported for GitHub, GitLab, and Codeberg."));
        return;
    }

    setStatus(tr("Downloading repository archive..."));
    setDetails(archiveUrl.toString());

    const QString zipPath = FS::PathCombine(m_tempDir->path(), QStringLiteral("repo.zip"));
    auto netJob = makeShared<NetJob>(tr("Git repository archive download"), APPLICATION->network());
    netJob->addNetAction(Net::ApiRequest::makeFile(archiveUrl, zipPath));

    connect(netJob.get(), &NetJob::succeeded, this, [this, zipPath] {
        setStatus(tr("Extracting repository archive..."));
        QDir extractDir(m_cloneDir);
        extractDir.mkpath(QStringLiteral("."));
        auto extractTask = makeShared<MMCZip::ExtractZipTask>(zipPath, extractDir);
        connect(extractTask.get(), &Task::succeeded, this, [this] {
            // GitHub/GitLab zips wrap contents in a single top-level directory
            QDir dir(m_cloneDir);
            const auto entries = dir.entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot);
            if (entries.size() == 1 && entries.first().isDir()) {
                m_cloneDir = entries.first().absoluteFilePath();
            }
            processClonedRepo();
        });
        connect(extractTask.get(), &Task::failed, this, &GitModpackImportTask::emitFailed);
        connect(extractTask.get(), &Task::aborted, this, &GitModpackImportTask::emitAborted);
        m_subTask = extractTask;
        extractTask->start();
    });
    connect(netJob.get(), &NetJob::failed, this, &GitModpackImportTask::emitFailed);
    connect(netJob.get(), &NetJob::aborted, this, &GitModpackImportTask::emitAborted);
    connect(netJob.get(), &NetJob::progress, this, &GitModpackImportTask::setProgress);

    m_subTask = netJob;
    netJob->start();
}

void GitModpackImportTask::processClonedRepo()
{
    setStatus(tr("Inspecting repository modpack format..."));
    m_commitSha = detectGitCommitSha();

    QString packRoot = m_cloneDir;
    if (!m_subPath.isEmpty()) {
        if (!isSafeRelativePath(m_subPath)) {
            emitFailed(tr("Invalid subdirectory path: %1").arg(m_subPath));
            return;
        }
        packRoot = FS::PathCombine(m_cloneDir, m_subPath);
        if (!QDir(packRoot).exists()) {
            emitFailed(tr("Subdirectory '%1' does not exist in the repository.").arg(m_subPath));
            return;
        }
    }

    // 1. PrismPlus Standard Git Modpack Manifest (prismpack.json or gitpack.json)
    const QString prismPackPath = FS::PathCombine(packRoot, QStringLiteral("prismpack.json"));
    const QString gitPackPath = FS::PathCombine(packRoot, QStringLiteral("gitpack.json"));
    if (QFile::exists(prismPackPath)) {
        processPrismPackManifest(packRoot, prismPackPath);
        return;
    }
    if (QFile::exists(gitPackPath)) {
        processPrismPackManifest(packRoot, gitPackPath);
        return;
    }

    // 2. Modrinth pack layout in repo
    if (QFile::exists(FS::PathCombine(packRoot, QStringLiteral("modrinth.index.json")))) {
        processModrinthDir(packRoot);
        return;
    }

    // 3. CurseForge pack layout in repo
    if (QFile::exists(FS::PathCombine(packRoot, QStringLiteral("manifest.json")))) {
        processFlameDir(packRoot);
        return;
    }

    // 4. MultiMC / Prism exported layout in repo
    if (QFile::exists(FS::PathCombine(packRoot, QStringLiteral("instance.cfg")))) {
        processMultiMCDir(packRoot);
        return;
    }

    // 5. Single .mrpack archive in repo root
    QDir rootDir(packRoot);
    const auto mrpacks = rootDir.entryInfoList({ QStringLiteral("*.mrpack") }, QDir::Files);
    if (mrpacks.size() == 1) {
        processArchiveFile(mrpacks.first().absoluteFilePath());
        return;
    }

    // 6. Raw modpack folder (mods/, config/, or mmc-pack.json)
    if (QDir(FS::PathCombine(packRoot, QStringLiteral("mods"))).exists() ||
        QDir(FS::PathCombine(packRoot, QStringLiteral("config"))).exists() ||
        QFile::exists(FS::PathCombine(packRoot, QStringLiteral("mmc-pack.json")))) {
        processRawModpackDir(packRoot);
        return;
    }

    emitFailed(tr("Repository does not contain a recognized modpack format.\n"
                  "Expected prismpack.json, modrinth.index.json, manifest.json, instance.cfg, a .mrpack file, or a mods/ folder."));
}

void GitModpackImportTask::copyDirectoryContents(const QString& srcDir,
                                                 const QString& dstDir,
                                                 bool skipGit,
                                                 QStringList* recordedRelPaths,
                                                 const QString& relPrefix)
{
    QDir src(srcDir);
    if (!src.exists()) {
        return;
    }
    QDir().mkpath(dstDir);

    const auto entries = src.entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot);
    for (const auto& entry : entries) {
        const QString fileName = entry.fileName();
        if (skipGit && (fileName == QStringLiteral(".git") || fileName == QStringLiteral(".github"))) {
            continue;
        }
        const QString target = FS::PathCombine(dstDir, fileName);
        const QString relPath = relPrefix.isEmpty() ? fileName : (relPrefix + QLatin1Char('/') + fileName);
        if (entry.isDir()) {
            copyDirectoryContents(entry.absoluteFilePath(), target, skipGit, recordedRelPaths, relPath);
        } else {
            if (QFile::exists(target)) {
                QFile::remove(target);
            }
            QFile::copy(entry.absoluteFilePath(), target);
            if (recordedRelPaths != nullptr) {
                recordedRelPaths->append(relPath);
            }
        }
    }
}

QString GitModpackImportTask::detectGitCommitSha() const
{
    if (!QDir(FS::PathCombine(m_cloneDir, QStringLiteral(".git"))).exists()) {
        return {};
    }
    const QString gitExe = QStandardPaths::findExecutable(QStringLiteral("git"));
    if (gitExe.isEmpty()) {
        return {};
    }
    QProcess proc;
    proc.start(gitExe, { QStringLiteral("-C"), m_cloneDir, QStringLiteral("rev-parse"), QStringLiteral("--short"), QStringLiteral("HEAD") });
    if (proc.waitForFinished(5000) && proc.exitCode() == 0) {
        return QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
    }
    return {};
}

void GitModpackImportTask::saveInstalledManifest(const QStringList& installedRelPaths) const
{
    QJsonArray filesArr;
    for (const auto& p : installedRelPaths) {
        filesArr.append(p);
    }
    QJsonObject root;
    root.insert(QStringLiteral("repoUrl"), m_repoUrl);
    root.insert(QStringLiteral("ref"), m_branchOrRef);
    root.insert(QStringLiteral("commit"), m_commitSha);
    root.insert(QStringLiteral("files"), filesArr);

    QFile out(FS::PathCombine(m_stagingPath, QStringLiteral(".prismpack-installed.json")));
    if (out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        out.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    }
}

void GitModpackImportTask::prepareInPlaceUpdate(const QStringList& newInstalledRelPaths)
{
    if (m_originalInstanceId.isEmpty()) {
        return;
    }
    BaseInstance* oldInst = APPLICATION->instances()->getInstanceById(m_originalInstanceId);
    if (!oldInst) {
        return;
    }

    setOverride(true, m_originalInstanceId);

    const QString oldManifestPath = FS::PathCombine(oldInst->instanceRoot(), QStringLiteral(".prismpack-installed.json"));
    QFile oldFile(oldManifestPath);
    if (!oldFile.open(QIODevice::ReadOnly)) {
        return;
    }
    const QJsonDocument oldDoc = QJsonDocument::fromJson(oldFile.readAll());
    if (!oldDoc.isObject()) {
        return;
    }

    QSet<QString> newSet(newInstalledRelPaths.cbegin(), newInstalledRelPaths.cend());
    const QJsonArray oldFiles = oldDoc.object().value(QStringLiteral("files")).toArray();
    const QDir oldGameDir(oldInst->gameRoot());
    for (const auto& val : oldFiles) {
        const QString relPath = val.toString();
        if (!relPath.isEmpty() && !newSet.contains(relPath) && isSafeRelativePath(relPath)) {
            scheduleToDelete(m_parent, oldGameDir, relPath, true);
        }
    }
}

void GitModpackImportTask::applyGitMetadata(BaseInstance* instance, const QString& packDisplayName, const QString& packVersion)
{
    instance->settings()->registerSetting(QStringLiteral("GitRepoUrl"), QString());
    instance->settings()->registerSetting(QStringLiteral("GitRepoRef"), QString());
    instance->settings()->registerSetting(QStringLiteral("GitRepoSubPath"), QString());
    instance->settings()->set(QStringLiteral("GitRepoUrl"), m_repoUrl);
    instance->settings()->set(QStringLiteral("GitRepoRef"), m_branchOrRef);
    instance->settings()->set(QStringLiteral("GitRepoSubPath"), m_subPath);

    const QString versionId = !m_commitSha.isEmpty() ? m_commitSha : (!m_branchOrRef.isEmpty() ? m_branchOrRef : QStringLiteral("HEAD"));
    QString versionName = packVersion;
    if (versionName.isEmpty()) {
        versionName = !m_branchOrRef.isEmpty() ? m_branchOrRef : QStringLiteral("default");
        if (!m_commitSha.isEmpty()) {
            versionName += QStringLiteral(" (%1)").arg(m_commitSha);
        }
    } else if (!m_commitSha.isEmpty() && !versionName.contains(m_commitSha)) {
        versionName += QStringLiteral(" (%1)").arg(m_commitSha);
    }

    instance->setManagedPack(QStringLiteral("git"), m_repoUrl, packDisplayName.isEmpty() ? name() : packDisplayName, versionId, versionName);
}

void GitModpackImportTask::installRepoIcon(const QString& packRoot, const QString& explicitIconRelPath, BaseInstance* instance)
{
    if (m_instIcon != QStringLiteral("default")) {
        instance->setIconKey(m_instIcon);
        return;
    }

    QString iconPath;
    if (!explicitIconRelPath.isEmpty() && isSafeRelativePath(explicitIconRelPath)) {
        const QString candidate = FS::PathCombine(packRoot, explicitIconRelPath);
        if (QFile::exists(candidate)) {
            iconPath = candidate;
        }
    }
    if (iconPath.isEmpty()) {
        iconPath = IconUtils::findBestIconIn(packRoot, QStringLiteral("icon.png"));
    }
    if (!iconPath.isEmpty() && QFile::exists(iconPath)) {
        const QString iconKey = QStringLiteral("Git_%1_Icon").arg(FS::RemoveInvalidFilenameChars(name()));
        auto* iconList = APPLICATION->icons();
        if (iconList->iconFileExists(iconKey)) {
            iconList->deleteIcon(iconKey);
        }
        iconList->installIcon(iconPath, iconKey + QStringLiteral(".") + QFileInfo(iconPath).suffix());
        m_instIcon = iconKey;
        instance->setIconKey(iconKey);
    }
}

void GitModpackImportTask::processPrismPackManifest(const QString& packRoot, const QString& manifestPath)
{
    setStatus(tr("Parsing prismpack.json manifest..."));

    QFile file(manifestPath);
    if (!file.open(QIODevice::ReadOnly)) {
        emitFailed(tr("Failed to open %1").arg(manifestPath));
        return;
    }

    QJsonParseError parseErr;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseErr);
    if (parseErr.error != QJsonParseError::NoError || !doc.isObject()) {
        emitFailed(tr("Invalid JSON in prismpack.json: %1").arg(parseErr.errorString()));
        return;
    }

    const QJsonObject obj = doc.object();

    // Optional pointer to an archive inside the repo
    const QString archiveRel = obj.value(QStringLiteral("archive")).toString().trimmed();
    if (!archiveRel.isEmpty()) {
        if (!isSafeRelativePath(archiveRel)) {
            emitFailed(tr("Invalid archive path in prismpack.json: %1").arg(archiveRel));
            return;
        }
        const QString fullArchive = FS::PathCombine(packRoot, archiveRel);
        if (!QFile::exists(fullArchive)) {
            emitFailed(tr("Archive '%1' referenced in prismpack.json does not exist.").arg(archiveRel));
            return;
        }
        processArchiveFile(fullArchive);
        return;
    }

    const QString mcVersion = obj.value(QStringLiteral("minecraft")).toString().trimmed();
    if (mcVersion.isEmpty()) {
        emitFailed(tr("prismpack.json is missing the required 'minecraft' version field."));
        return;
    }

    QString configPath = FS::PathCombine(m_stagingPath, QStringLiteral("instance.cfg"));
    auto instanceSettings = std::make_unique<INISettingsObject>(configPath);
    m_newInstance = std::make_unique<MinecraftInstance>(m_globalSettings, std::move(instanceSettings), m_stagingPath);

    auto* components = m_newInstance->getPackProfile();
    components->buildingFromScratch();
    components->setComponentVersion(QStringLiteral("net.minecraft"), mcVersion, true);

    // Optional mod loader: { "type": "fabric"|"neoforge"|"forge"|"quilt", "version": "..." }
    if (obj.contains(QStringLiteral("loader")) && obj.value(QStringLiteral("loader")).isObject()) {
        const QJsonObject loaderObj = obj.value(QStringLiteral("loader")).toObject();
        const QString loaderTypeStr = loaderObj.value(QStringLiteral("type")).toString().trimmed().toLower();
        const QString loaderVersion = loaderObj.value(QStringLiteral("version")).toString().trimmed();
        if (!loaderTypeStr.isEmpty() && !loaderVersion.isEmpty()) {
            const auto loader = ModLoaderType::fromString(loaderTypeStr);
            if (loader.isValid() && loader.componentId().has_value()) {
                components->setComponentVersion(loader.componentId().value(), loaderVersion);
            } else {
                logWarning(tr("Unknown mod loader type '%1' in prismpack.json").arg(loaderTypeStr));
            }
        }
    }

    m_newInstance->setName(name());
    installRepoIcon(packRoot, obj.value(QStringLiteral("icon")).toString().trimmed(), m_newInstance.get());
    applyGitMetadata(m_newInstance.get(), obj.value(QStringLiteral("name")).toString().trimmed(),
                     obj.value(QStringLiteral("version")).toString().trimmed());
    m_newInstance->saveNow();

    const QString gameRoot = m_newInstance->gameRoot();
    QDir().mkpath(gameRoot);
    QStringList installedRelPaths;

    // Copy overrides directory if present
    const QString overridesRel = obj.value(QStringLiteral("overrides")).toString(QStringLiteral("overrides")).trimmed();
    if (!overridesRel.isEmpty() && isSafeRelativePath(overridesRel)) {
        const QString overridesSrc = FS::PathCombine(packRoot, overridesRel);
        if (QDir(overridesSrc).exists()) {
            setStatus(tr("Copying modpack overrides..."));
            copyDirectoryContents(overridesSrc, gameRoot, true, &installedRelPaths);
        }
    }

    // Also copy standard top-level Minecraft folders/files if directly committed to repo root
    const QStringList directFolders = { QStringLiteral("mods"), QStringLiteral("config"), QStringLiteral("resourcepacks"),
                                        QStringLiteral("shaderpacks"), QStringLiteral("datapacks"), QStringLiteral("kubejs"),
                                        QStringLiteral("scripts") };
    for (const auto& folder : directFolders) {
        const QString src = FS::PathCombine(packRoot, folder);
        if (QDir(src).exists()) {
            copyDirectoryContents(src, FS::PathCombine(gameRoot, folder), true, &installedRelPaths, folder);
        }
    }
    const QStringList directFiles = { QStringLiteral("options.txt"), QStringLiteral("servers.dat") };
    for (const auto& fname : directFiles) {
        const QString src = FS::PathCombine(packRoot, fname);
        if (QFile::exists(src)) {
            const QString dst = FS::PathCombine(gameRoot, fname);
            if (QFile::exists(dst)) {
                QFile::remove(dst);
            }
            QFile::copy(src, dst);
            installedRelPaths.append(fname);
        }
    }

    // Download remote mods/files declared in "mods" or "files" arrays
    QJsonArray remoteEntries;
    if (obj.contains(QStringLiteral("files")) && obj.value(QStringLiteral("files")).isArray()) {
        for (const auto& v : obj.value(QStringLiteral("files")).toArray()) {
            remoteEntries.append(v);
        }
    }
    if (obj.contains(QStringLiteral("mods")) && obj.value(QStringLiteral("mods")).isArray()) {
        for (const auto& v : obj.value(QStringLiteral("mods")).toArray()) {
            remoteEntries.append(v);
        }
    }

    for (const auto& val : remoteEntries) {
        if (val.isObject()) {
            const QString relPath = val.toObject().value(QStringLiteral("path")).toString().trimmed();
            if (!relPath.isEmpty()) {
                installedRelPaths.append(relPath);
            }
        }
    }

    saveInstalledManifest(installedRelPaths);
    prepareInPlaceUpdate(installedRelPaths);

    if (remoteEntries.isEmpty()) {
        emitSucceeded();
        return;
    }

    auto downloadJob = makeShared<NetJob>(tr("Downloading Git modpack files"), APPLICATION->network());
    const QUrl rootUrl = QUrl::fromLocalFile(gameRoot);

    for (const auto& val : remoteEntries) {
        if (!val.isObject()) {
            continue;
        }
        const QJsonObject fObj = val.toObject();
        const QString relPath = fObj.value(QStringLiteral("path")).toString().trimmed();
        const QUrl dlUrl(fObj.value(QStringLiteral("url")).toString().trimmed());
        if (relPath.isEmpty() || !dlUrl.isValid() || !isSafeRelativePath(relPath)) {
            emitFailed(tr("Invalid remote file entry in prismpack.json: path='%1', url='%2'").arg(relPath, dlUrl.toString()));
            return;
        }

        const QString targetPath = FS::PathCombine(gameRoot, relPath);
        if (!rootUrl.isParentOf(QUrl::fromLocalFile(targetPath))) {
            emitFailed(tr("Unsafe file path in prismpack.json: %1").arg(relPath));
            return;
        }
        QDir().mkpath(QFileInfo(targetPath).absolutePath());

        auto dl = Net::ApiRequest::makeFile(dlUrl, targetPath);
        const QString sha256 = fObj.value(QStringLiteral("sha256")).toString().trimmed();
        const QString sha512 = fObj.value(QStringLiteral("sha512")).toString().trimmed();
        const QString sha1 = fObj.value(QStringLiteral("sha1")).toString().trimmed();
        if (!sha256.isEmpty()) {
            dl->addValidator(new Net::ChecksumValidator(QCryptographicHash::Sha256, QByteArray::fromHex(sha256.toUtf8())));
        } else if (!sha512.isEmpty()) {
            dl->addValidator(new Net::ChecksumValidator(QCryptographicHash::Sha512, QByteArray::fromHex(sha512.toUtf8())));
        } else if (!sha1.isEmpty()) {
            dl->addValidator(new Net::ChecksumValidator(QCryptographicHash::Sha1, QByteArray::fromHex(sha1.toUtf8())));
        }
        downloadJob->addNetAction(dl);
    }

    setStatus(tr("Downloading modpack files..."));
    delegateSubTask(downloadJob);
}

void GitModpackImportTask::processModrinthDir(const QString& packRoot)
{
    setStatus(tr("Importing Modrinth modpack from Git repository..."));
    copyDirectoryContents(packRoot, m_stagingPath, true);

    auto task = makeShared<ModrinthCreationTask>(m_stagingPath, false, m_globalSettings, m_parent, QString());
    task->setName(modifiedName());
    task->setOriginalName(originalName(), version());
    task->setIcon(m_instIcon);
    task->setGroup(m_instGroup);
    task->setConfirmUpdate(shouldConfirmUpdate());
    delegateSubTask(task);
}

void GitModpackImportTask::processFlameDir(const QString& packRoot)
{
    setStatus(tr("Importing CurseForge modpack from Git repository..."));
    copyDirectoryContents(packRoot, m_stagingPath, true);

    auto task = makeShared<FlameCreationTask>(m_stagingPath, false, m_globalSettings, m_parent, QString(), QString());
    task->setName(modifiedName());
    task->setOriginalName(originalName(), version());
    task->setIcon(m_instIcon);
    task->setGroup(m_instGroup);
    task->setConfirmUpdate(shouldConfirmUpdate());
    delegateSubTask(task);
}

void GitModpackImportTask::processMultiMCDir(const QString& packRoot)
{
    setStatus(tr("Importing Prism/MultiMC instance from Git repository..."));
    copyDirectoryContents(packRoot, m_stagingPath, true);

    QString configPath = FS::PathCombine(m_stagingPath, QStringLiteral("instance.cfg"));
    auto instanceSettings = std::make_unique<INISettingsObject>(configPath);
    NullInstance instance(m_globalSettings, std::move(instanceSettings), m_stagingPath);
    instance.resetTimePlayed();
    instance.regenerateUuid();
    instance.setName(name());
    installRepoIcon(packRoot, {}, &instance);
    applyGitMetadata(&instance, name(), {});
    if (!m_originalInstanceId.isEmpty()) {
        setOverride(true, m_originalInstanceId);
    }
    emitSucceeded();
}

void GitModpackImportTask::processArchiveFile(const QString& archivePath)
{
    setStatus(tr("Importing modpack archive from Git repository..."));
    auto task = makeShared<InstanceImportTask>(QUrl::fromLocalFile(archivePath), false, m_parent);
    task->setStagingPath(m_stagingPath);
    task->setParentSettings(m_globalSettings);
    task->setName(modifiedName());
    task->setOriginalName(originalName(), version());
    task->setIcon(m_instIcon);
    task->setGroup(m_instGroup);
    task->setConfirmUpdate(shouldConfirmUpdate());
    delegateSubTask(task);
}

void GitModpackImportTask::processRawModpackDir(const QString& packRoot)
{
    setStatus(tr("Creating instance from raw Git modpack directory..."));

    QString configPath = FS::PathCombine(m_stagingPath, QStringLiteral("instance.cfg"));
    auto instanceSettings = std::make_unique<INISettingsObject>(configPath);
    m_newInstance = std::make_unique<MinecraftInstance>(m_globalSettings, std::move(instanceSettings), m_stagingPath);

    const QString mmcPackSrc = FS::PathCombine(packRoot, QStringLiteral("mmc-pack.json"));
    if (QFile::exists(mmcPackSrc)) {
        QFile::copy(mmcPackSrc, FS::PathCombine(m_stagingPath, QStringLiteral("mmc-pack.json")));
    }

    m_newInstance->setName(name());
    installRepoIcon(packRoot, {}, m_newInstance.get());
    applyGitMetadata(m_newInstance.get(), name(), {});
    m_newInstance->saveNow();

    const QString gameRoot = m_newInstance->gameRoot();
    QStringList installedRelPaths;
    copyDirectoryContents(packRoot, gameRoot, true, &installedRelPaths);
    QFile::remove(FS::PathCombine(gameRoot, QStringLiteral("mmc-pack.json")));
    installedRelPaths.removeAll(QStringLiteral("mmc-pack.json"));
    saveInstalledManifest(installedRelPaths);
    prepareInPlaceUpdate(installedRelPaths);

    emitSucceeded();
}

void GitModpackImportTask::delegateSubTask(Task::Ptr subTask)
{
    connect(subTask.get(), &Task::succeeded, this, &GitModpackImportTask::emitSucceeded);
    connect(subTask.get(), &Task::failed, this, &GitModpackImportTask::emitFailed);
    connect(subTask.get(), &Task::aborted, this, &GitModpackImportTask::emitAborted);
    connect(subTask.get(), &Task::progress, this, &GitModpackImportTask::setProgress);
    connect(subTask.get(), &Task::stepProgress, this, &GitModpackImportTask::propagateStepProgress);
    connect(subTask.get(), &Task::status, this, &GitModpackImportTask::setStatus);
    connect(subTask.get(), &Task::details, this, &GitModpackImportTask::setDetails);
    connect(subTask.get(), &Task::warningLogged, this, [this](const QString& line) { m_Warnings.append(line); });

    m_subTask = std::move(subTask);
    setAbortable(true);
    m_subTask->start();
}
