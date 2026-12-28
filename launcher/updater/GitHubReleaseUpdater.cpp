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

#include "GitHubReleaseUpdater.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QStandardPaths>
#include <QTextStream>
#include <QTimer>

#include "Application.h"
#include "FileSystem.h"
#include "Version.h"
#include "net/ApiRequest.h"
#include "net/NetJob.h"
#include "settings/SettingsObject.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/dialogs/ProgressDialog.h"
#include "ui/dialogs/UpdateAvailableDialog.h"

namespace {

QString normalizeVersionTag(QString tag)
{
    tag = tag.trimmed();
    if (tag.startsWith('v', Qt::CaseInsensitive)) {
        tag.remove(0, 1);
    }
    return tag;
}

}  // namespace

GitHubReleaseUpdater::GitHubReleaseUpdater(QWidget* parent) : m_parent(parent)
{
    auto* settings = APPLICATION->settings();
    settings->registerSetting(QStringLiteral("AutoUpdate"), true);
    settings->registerSetting(QStringLiteral("UpdateInterval"), 86400);
    settings->registerSetting(QStringLiteral("AllowBetaUpdates"), false);
    settings->registerSetting(QStringLiteral("SkippedUpdateVersion"), QString());

    if (getAutomaticallyChecksForUpdates()) {
        QTimer::singleShot(2500, this, [this] { checkForUpdatesInternal(false); });
    }
}

void GitHubReleaseUpdater::checkForUpdates()
{
    checkForUpdatesInternal(true);
}

bool GitHubReleaseUpdater::getAutomaticallyChecksForUpdates()
{
    return APPLICATION->settings()->get(QStringLiteral("AutoUpdate")).toBool();
}

double GitHubReleaseUpdater::getUpdateCheckInterval()
{
    return APPLICATION->settings()->get(QStringLiteral("UpdateInterval")).toDouble();
}

bool GitHubReleaseUpdater::getBetaAllowed()
{
    return APPLICATION->settings()->get(QStringLiteral("AllowBetaUpdates")).toBool();
}

void GitHubReleaseUpdater::setAutomaticallyChecksForUpdates(bool check)
{
    APPLICATION->settings()->set(QStringLiteral("AutoUpdate"), check);
}

void GitHubReleaseUpdater::setUpdateCheckInterval(double seconds)
{
    APPLICATION->settings()->set(QStringLiteral("UpdateInterval"), static_cast<int>(seconds));
}

void GitHubReleaseUpdater::setBetaAllowed(bool allowed)
{
    APPLICATION->settings()->set(QStringLiteral("AllowBetaUpdates"), allowed);
}

void GitHubReleaseUpdater::checkForUpdatesInternal(bool triggeredByUser)
{
    if (m_checking) {
        return;
    }
    m_checking = true;
    emit canCheckForUpdatesChanged(false);

    auto job = makeShared<NetJob>(tr("Check for PrismPlus updates"), APPLICATION->network());
    const QUrl apiUrl(QStringLiteral("https://api.github.com/repos/%1/releases/latest").arg(QLatin1String(kGitHubRepo)));
    auto [req, response] = Net::ApiRequest::makeByteArray(apiUrl);
    job->addNetAction(req);

    connect(job.get(), &NetJob::finished, this, [this] {
        m_checking = false;
        emit canCheckForUpdatesChanged(true);
    });

    connect(job.get(), &NetJob::failed, this, [this, triggeredByUser](const QString& reason) {
        qWarning() << "[Updater] Failed to check GitHub releases:" << reason;
        if (triggeredByUser) {
            CustomMessageBox::selectable(m_parent, tr("Update Check Failed"),
                                         tr("Could not check GitHub Releases for updates:\n%1").arg(reason), QMessageBox::Warning)
                ->show();
        }
    });

    connect(job.get(), &NetJob::succeeded, this, [this, response, triggeredByUser] {
        const QJsonDocument doc = QJsonDocument::fromJson(*response);
        if (!doc.isObject()) {
            return;
        }
        const QJsonObject rel = doc.object();
        const QString tagName = rel.value(QStringLiteral("tag_name")).toString().trimmed();
        const QString latestVersionStr = normalizeVersionTag(tagName);
        const QString currentVersionStr = QString::fromLatin1(kCurrentVersion);

        if (latestVersionStr.isEmpty()) {
            return;
        }

        const Version latestVer(latestVersionStr);
        const Version currentVer(currentVersionStr);

        if (!(latestVer > currentVer)) {
            if (triggeredByUser) {
                CustomMessageBox::selectable(m_parent, tr("No Updates Available"),
                                             tr("You are already running the latest version of PrismPlus (%1).").arg(currentVersionStr),
                                             QMessageBox::Information)
                    ->show();
            }
            return;
        }

        const QString skipped = APPLICATION->settings()->get(QStringLiteral("SkippedUpdateVersion")).toString().trimmed();
        if (!triggeredByUser && skipped == latestVersionStr) {
            qDebug() << "[Updater] Skipping update version" << latestVersionStr << "per user preference.";
            return;
        }

        const QString releaseNotes = rel.value(QStringLiteral("body")).toString();
        const QUrl htmlUrl(rel.value(QStringLiteral("html_url")).toString());

        QString setupAssetName;
        QUrl setupAssetUrl;
        QString portableAssetName;
        QUrl portableAssetUrl;

        const QJsonArray assets = rel.value(QStringLiteral("assets")).toArray();
        for (const auto& assetVal : assets) {
            const QJsonObject a = assetVal.toObject();
            const QString name = a.value(QStringLiteral("name")).toString();
            const QUrl dlUrl(a.value(QStringLiteral("browser_download_url")).toString());
            if (name.contains(QStringLiteral("Setup"), Qt::CaseInsensitive) && name.endsWith(QStringLiteral(".exe"), Qt::CaseInsensitive)) {
                setupAssetName = name;
                setupAssetUrl = dlUrl;
            } else if (name.contains(QStringLiteral("Portable"), Qt::CaseInsensitive) &&
                       name.endsWith(QStringLiteral(".zip"), Qt::CaseInsensitive)) {
                portableAssetName = name;
                portableAssetUrl = dlUrl;
            }
        }

        UpdateAvailableDialog dialog(currentVersionStr, latestVersionStr, releaseNotes, m_parent);
        const int res = dialog.exec();

        if (res == UpdateAvailableDialog::Skip) {
            APPLICATION->settings()->set(QStringLiteral("SkippedUpdateVersion"), latestVersionStr);
            return;
        }

        if (res != UpdateAvailableDialog::Install) {
            return;
        }

#ifdef Q_OS_WIN
        const QString appDir = QCoreApplication::applicationDirPath();
        const bool isPortable = QFile::exists(FS::PathCombine(appDir, QStringLiteral("portable.txt"))) ||
                                QFile::exists(FS::PathCombine(APPLICATION->root(), QStringLiteral("portable.txt")));
        if (isPortable && portableAssetUrl.isValid()) {
            downloadAndInstallAsset(portableAssetName, portableAssetUrl, true);
            return;
        }
        if (!isPortable && setupAssetUrl.isValid()) {
            downloadAndInstallAsset(setupAssetName, setupAssetUrl, false);
            return;
        }
#endif
        if (htmlUrl.isValid()) {
            QDesktopServices::openUrl(htmlUrl);
        }
    });

    m_checkJob = job;
    job->start();
}

void GitHubReleaseUpdater::downloadAndInstallAsset(const QString& assetName, const QUrl& assetUrl, bool isPortableZip)
{
    const QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    const QString targetFile = FS::PathCombine(tempDir, assetName);
    if (QFile::exists(targetFile)) {
        QFile::remove(targetFile);
    }

    auto dlJob = makeShared<NetJob>(tr("Downloading PrismPlus update"), APPLICATION->network());
    dlJob->addNetAction(Net::ApiRequest::makeFile(assetUrl, targetFile));

    ProgressDialog progress(m_parent);
    const int execRes = progress.execWithTask(dlJob.get());
    if (execRes != QDialog::Accepted || !QFile::exists(targetFile)) {
        return;
    }

#ifdef Q_OS_WIN
    if (!isPortableZip) {
        QProcess::startDetached(targetFile, {});
        QCoreApplication::quit();
        return;
    }

    const QString appDir = QDir::toNativeSeparators(QCoreApplication::applicationDirPath());
    const QString exePath = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
    const QString zipPath = QDir::toNativeSeparators(targetFile);
    const QString scriptPath = FS::PathCombine(tempDir, QStringLiteral("prismplus-update.ps1"));
    const qint64 pid = QCoreApplication::applicationPid();

    QFile scriptFile(scriptPath);
    if (scriptFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        QTextStream out(&scriptFile);
        out << "$ErrorActionPreference = 'Stop'\n";
        out << "try { Wait-Process -Id " << pid << " -Timeout 30 -ErrorAction SilentlyContinue } catch {}\n";
        out << "Start-Sleep -Milliseconds 600\n";
        out << "Expand-Archive -Path '" << QString(zipPath).replace("'", "''") << "' -DestinationPath '"
            << QString(appDir).replace("'", "''") << "' -Force\n";
        out << "Start-Process -FilePath '" << QString(exePath).replace("'", "''") << "'\n";
        scriptFile.close();

        QProcess::startDetached(QStringLiteral("powershell.exe"),
                                { QStringLiteral("-NoProfile"), QStringLiteral("-ExecutionPolicy"), QStringLiteral("Bypass"),
                                  QStringLiteral("-WindowStyle"), QStringLiteral("Hidden"), QStringLiteral("-File"), scriptPath });
        QCoreApplication::quit();
    }
#else
    Q_UNUSED(isPortableZip);
    QDesktopServices::openUrl(QUrl::fromLocalFile(targetFile));
#endif
}
