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

#pragma once

#include <QPointer>
#include <QProcess>
#include <QString>
#include <QTemporaryDir>
#include <QUrl>
#include <memory>

#include "InstanceTask.h"
#include "minecraft/MinecraftInstance.h"

struct ParsedGitRepoUrl {
    bool valid = false;
    QString cloneUrl;
    QString branch;
    QString subPath;
    QString suggestedName;
    QString host;
    QString ownerRepo;
};

class GitModpackImportTask : public InstanceTask {
    Q_OBJECT

   public:
    explicit GitModpackImportTask(QString repoUrl,
                                  QString branchOrRef = {},
                                  QString subPath = {},
                                  QWidget* parent = nullptr,
                                  QString originalInstanceId = {});
    ~GitModpackImportTask() override;

    bool abort() override;

    static ParsedGitRepoUrl parseGitUrl(const QString& input);

   protected:
    void executeTask() override;

   private:
    void startGitClone(const QString& gitExe);
    void startArchiveFallback();
    void processClonedRepo();

    void processPrismPackManifest(const QString& packRoot, const QString& manifestPath);
    void processModrinthDir(const QString& packRoot);
    void processFlameDir(const QString& packRoot);
    void processMultiMCDir(const QString& packRoot);
    void processArchiveFile(const QString& archivePath);
    void processRawModpackDir(const QString& packRoot);

    void delegateSubTask(Task::Ptr subTask);
    void copyDirectoryContents(const QString& srcDir, const QString& dstDir, bool skipGit = true, QStringList* recordedRelPaths = nullptr, const QString& relPrefix = {});
    void installRepoIcon(const QString& packRoot, const QString& explicitIconRelPath, BaseInstance* instance);
    QString detectGitCommitSha() const;
    void saveInstalledManifest(const QStringList& installedRelPaths) const;
    void prepareInPlaceUpdate(const QStringList& newInstalledRelPaths);
    void applyGitMetadata(BaseInstance* instance, const QString& packDisplayName, const QString& packVersion);

   private:
    QString m_repoUrl;
    QString m_branchOrRef;
    QString m_subPath;
    QString m_originalInstanceId;
    QString m_commitSha;
    QWidget* m_parent = nullptr;

    std::unique_ptr<QTemporaryDir> m_tempDir;
    QString m_cloneDir;
    QPointer<QProcess> m_gitProcess;
    Task::Ptr m_subTask;
    std::unique_ptr<MinecraftInstance> m_newInstance;
};
