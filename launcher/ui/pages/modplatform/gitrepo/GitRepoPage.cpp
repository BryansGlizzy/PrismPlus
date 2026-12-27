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

#include "GitRepoPage.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>

#include "modplatform/gitrepo/GitModpackImportTask.h"
#include "ui/dialogs/NewInstanceDialog.h"

GitRepoPage::GitRepoPage(NewInstanceDialog* dialog, QWidget* parent) : QWidget(parent), m_dialog(dialog)
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 14, 16, 14);
    mainLayout->setSpacing(14);

    auto* titleLabel = new QLabel(tr("Import Modpack from Git Repository"), this);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(13);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    mainLayout->addWidget(titleLabel);

    auto* subtitleLabel = new QLabel(
        tr("Paste any GitHub, GitLab, Codeberg, Gitea, or standard Git repository URL containing a modpack."), this);
    subtitleLabel->setWordWrap(true);
    mainLayout->addWidget(subtitleLabel);

    auto* formGroup = new QGroupBox(tr("Repository"), this);
    auto* formLayout = new QFormLayout(formGroup);
    formLayout->setSpacing(10);
    formLayout->setContentsMargins(14, 18, 14, 14);

    m_repoUrlEdit = new QLineEdit(formGroup);
    m_repoUrlEdit->setPlaceholderText(QStringLiteral("https://github.com/owner/my-modpack"));
    formLayout->addRow(tr("Repository URL:"), m_repoUrlEdit);

    m_branchEdit = new QLineEdit(formGroup);
    m_branchEdit->setPlaceholderText(tr("Optional — default branch (e.g. main, v1.2.0)"));
    formLayout->addRow(tr("Branch / Tag:"), m_branchEdit);

    m_subPathEdit = new QLineEdit(formGroup);
    m_subPathEdit->setPlaceholderText(tr("Optional — repository root (e.g. pack/)"));
    formLayout->addRow(tr("Subdirectory:"), m_subPathEdit);

    mainLayout->addWidget(formGroup);

    m_statusLabel = new QLabel(tr("Enter a Git repository URL to continue."), this);
    m_statusLabel->setWordWrap(true);
    mainLayout->addWidget(m_statusLabel);

    auto* specGroup = new QGroupBox(tr("Supported Git Modpack Formats"), this);
    auto* specLayout = new QVBoxLayout(specGroup);
    specLayout->setContentsMargins(14, 18, 14, 14);
    specLayout->setSpacing(6);

    auto* specLabel = new QLabel(
        tr("• <b>prismpack.json</b> — PrismPlus standard manifest (Minecraft version, Fabric/NeoForge/Forge/Quilt loader, remote mod URLs + SHA256, and overrides/)<br>"
           "• <b>modrinth.index.json</b> — Unpacked Modrinth modpack repository<br>"
           "• <b>manifest.json</b> — Unpacked CurseForge modpack repository<br>"
           "• <b>instance.cfg</b> — Exported Prism / MultiMC instance repository<br>"
           "• <b>*.mrpack</b> — Single Modrinth pack archive at repository root<br>"
           "• <b>mods/ &amp; config/</b> — Direct raw modpack files (with optional mmc-pack.json)"),
        specGroup);
    specLabel->setTextFormat(Qt::RichText);
    specLabel->setWordWrap(true);
    specLayout->addWidget(specLabel);

    mainLayout->addWidget(specGroup);
    mainLayout->addStretch(1);

    connect(m_repoUrlEdit, &QLineEdit::textChanged, this, &GitRepoPage::updateState);
    connect(m_branchEdit, &QLineEdit::textChanged, this, &GitRepoPage::updateState);
    connect(m_subPathEdit, &QLineEdit::textChanged, this, &GitRepoPage::updateState);
}

void GitRepoPage::setRepoUrl(const QString& url)
{
    m_repoUrlEdit->setText(url);
    updateState();
}

void GitRepoPage::openedImpl()
{
    updateState();
}

void GitRepoPage::updateState()
{
    if (!isOpened) {
        return;
    }

    const QString rawUrl = m_repoUrlEdit->text().trimmed();
    const auto parsed = GitModpackImportTask::parseGitUrl(rawUrl);

    if (!parsed.valid) {
        m_statusLabel->setText(rawUrl.isEmpty() ? tr("Enter a Git repository URL to continue.")
                                                : tr("URL does not look like a valid Git repository."));
        m_dialog->setSuggestedPack();
        return;
    }

    const QString branch = m_branchEdit->text().trimmed().isEmpty() ? parsed.branch : m_branchEdit->text().trimmed();
    const QString subPath = m_subPathEdit->text().trimmed().isEmpty() ? parsed.subPath : m_subPathEdit->text().trimmed();

    QString summary = tr("Ready to import <b>%1</b>").arg(parsed.ownerRepo.isEmpty() ? parsed.suggestedName : parsed.ownerRepo);
    if (!branch.isEmpty()) {
        summary += tr(" (branch: <code>%1</code>)").arg(branch);
    }
    if (!subPath.isEmpty()) {
        summary += tr(" (path: <code>%1</code>)").arg(subPath);
    }
    m_statusLabel->setTextFormat(Qt::RichText);
    m_statusLabel->setText(summary);

    const QString packName = parsed.suggestedName.isEmpty() ? tr("Git Modpack") : parsed.suggestedName;
    m_dialog->setSuggestedPack(packName, new GitModpackImportTask(parsed.cloneUrl, branch, subPath, this));
    m_dialog->setSuggestedIcon(QStringLiteral("default"));
}
