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
#include <QString>
#include <QUrl>
#include <QWidget>

#include "ExternalUpdater.h"
#include "tasks/Task.h"

class GitHubReleaseUpdater final : public ExternalUpdater {
    Q_OBJECT

   public:
    static constexpr const char* kCurrentVersion = "1.1.1";
    static constexpr const char* kGitHubRepo = "BryansGlizzy/PrismPlus";

    explicit GitHubReleaseUpdater(QWidget* parent = nullptr);
    ~GitHubReleaseUpdater() override = default;

    void checkForUpdates() override;
    bool getAutomaticallyChecksForUpdates() override;
    double getUpdateCheckInterval() override;
    bool getBetaAllowed() override;
    void setAutomaticallyChecksForUpdates(bool check) override;
    void setUpdateCheckInterval(double seconds) override;
    void setBetaAllowed(bool allowed) override;

   private:
    void checkForUpdatesInternal(bool triggeredByUser);
    void downloadAndInstallAsset(const QString& assetName, const QUrl& assetUrl, bool isPortableZip);

    QPointer<QWidget> m_parent;
    Task::Ptr m_checkJob;
    bool m_checking = false;
};
