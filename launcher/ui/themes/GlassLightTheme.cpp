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
#include "GlassLightTheme.h"

#include <QObject>

QString GlassLightTheme::id()
{
    return QStringLiteral("glass_light");
}

QString GlassLightTheme::name()
{
    return QObject::tr("Apple Glass (Light)");
}

QString GlassLightTheme::tooltip()
{
    return QObject::tr("Modern light frosted-glass theme inspired by Apple Liquid Glass.");
}

QPalette GlassLightTheme::colorScheme()
{
    QPalette p;
    p.setColor(QPalette::Window, QColor(238, 242, 250));
    p.setColor(QPalette::WindowText, QColor(24, 28, 38));
    p.setColor(QPalette::Base, QColor(248, 250, 254));
    p.setColor(QPalette::AlternateBase, QColor(236, 241, 249));
    p.setColor(QPalette::ToolTipBase, QColor(250, 252, 255));
    p.setColor(QPalette::ToolTipText, QColor(24, 28, 38));
    p.setColor(QPalette::Text, QColor(24, 28, 38));
    p.setColor(QPalette::Button, QColor(244, 247, 252));
    p.setColor(QPalette::ButtonText, QColor(24, 28, 38));
    p.setColor(QPalette::BrightText, QColor(255, 59, 48));
    p.setColor(QPalette::Link, QColor(0, 122, 255));
    p.setColor(QPalette::Highlight, QColor(0, 122, 255));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::PlaceholderText, QColor(120, 130, 148));
    return fadeInactive(p, fadeAmount(), fadeColor());
}

double GlassLightTheme::fadeAmount()
{
    return 0.35;
}

QColor GlassLightTheme::fadeColor()
{
    return QColor(238, 242, 250);
}

bool GlassLightTheme::hasStyleSheet()
{
    return true;
}

QString GlassLightTheme::appStyleSheet()
{
    return QStringLiteral(R"QSS(
/* ===== PrismPlus — Apple Liquid Glass (Light) ===== */

QWidget {
    color: #181C26;
    selection-background-color: rgba(0, 122, 255, 0.80);
    selection-color: #FFFFFF;
}

QMainWindow, QDialog {
    background-color: qlineargradient(
        x1: 0, y1: 0, x2: 1, y2: 1,
        stop: 0 #EDF2FB,
        stop: 0.5 #F5F7FC,
        stop: 1 #E6EEF9
    );
}

QMainWindow::separator {
    background: rgba(20, 30, 55, 0.10);
    width: 1px;
    height: 1px;
}

QToolBar {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 0, y2: 1,
        stop: 0 rgba(255, 255, 255, 0.88),
        stop: 1 rgba(238, 243, 252, 0.82)
    );
    border: none;
    border-bottom: 1px solid rgba(20, 35, 70, 0.12);
    padding: 6px 10px;
    spacing: 6px;
}

QToolBar#newsToolBar {
    border-bottom: none;
    border-top: 1px solid rgba(20, 35, 70, 0.10);
    padding: 4px 10px;
}

QToolBar#instanceToolBar {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 1, y2: 0,
        stop: 0 rgba(255, 255, 255, 0.78),
        stop: 1 rgba(242, 246, 253, 0.88)
    );
    border-bottom: none;
    border-left: 1px solid rgba(20, 35, 70, 0.12);
    padding: 10px 8px;
    spacing: 4px;
}

QToolBar::separator {
    background: rgba(20, 35, 70, 0.12);
    width: 1px;
    height: 1px;
    margin: 6px 6px;
}

QToolButton {
    background-color: transparent;
    border: 1px solid transparent;
    border-radius: 10px;
    padding: 6px 10px;
    color: #1A202E;
    font-weight: 500;
}

QToolButton:hover {
    background: rgba(255, 255, 255, 0.82);
    border: 1px solid rgba(20, 35, 70, 0.14);
}

QToolButton:pressed, QToolButton:checked {
    background: rgba(0, 122, 255, 0.18);
    border: 1px solid rgba(0, 122, 255, 0.42);
    color: #005AC8;
}

QToolButton::menu-indicator {
    image: none;
    width: 0px;
}

QToolButton#changeIconButton {
    background: rgba(255, 255, 255, 0.72);
    border: 1px solid rgba(20, 35, 70, 0.14);
    border-radius: 16px;
    padding: 8px;
}

QStatusBar {
    background: rgba(245, 248, 254, 0.88);
    border-top: 1px solid rgba(20, 35, 70, 0.10);
    color: rgba(24, 28, 38, 0.78);
    padding: 2px 8px;
}

QStatusBar::item {
    border: none;
}

QMenu {
    background-color: rgba(250, 252, 255, 0.96);
    border: 1px solid rgba(20, 35, 70, 0.16);
    border-radius: 12px;
    padding: 6px;
}

QMenu::item {
    padding: 7px 22px 7px 14px;
    border-radius: 8px;
    color: #181C26;
}

QMenu::item:selected {
    background-color: #007AFF;
    color: #FFFFFF;
}

QMenu::separator {
    height: 1px;
    background: rgba(20, 35, 70, 0.10);
    margin: 5px 8px;
}

QPushButton {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 0, y2: 1,
        stop: 0 rgba(255, 255, 255, 0.94),
        stop: 1 rgba(240, 244, 251, 0.88)
    );
    border: 1px solid rgba(20, 35, 70, 0.16);
    border-radius: 10px;
    padding: 7px 16px;
    color: #181C26;
    font-weight: 500;
    min-height: 20px;
}

QPushButton:hover {
    background: #FFFFFF;
    border: 1px solid rgba(0, 122, 255, 0.45);
}

QPushButton:default {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 0, y2: 1,
        stop: 0 #1E8FFF,
        stop: 1 #0070EC
    );
    border: 1px solid #0066D6;
    color: #FFFFFF;
    font-weight: 600;
}

QPushButton:default:hover {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 0, y2: 1,
        stop: 0 #349BFF,
        stop: 1 #0A7BF5
    );
}

QLineEdit, QPlainTextEdit, QTextEdit, QSpinBox, QDoubleSpinBox, QComboBox {
    background-color: rgba(255, 255, 255, 0.84);
    border: 1px solid rgba(20, 35, 70, 0.16);
    border-radius: 10px;
    padding: 6px 11px;
    color: #181C26;
}

QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus,
QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {
    border: 1.5px solid #007AFF;
    background-color: #FFFFFF;
}

EditableLabel QTextEdit {
    background-color: transparent;
    border: 1px solid transparent;
    border-radius: 6px;
    padding: 0px 4px;
}

EditableLabel QTextEdit:hover {
    background-color: rgba(20, 35, 70, 0.06);
    border: 1px solid rgba(20, 35, 70, 0.12);
}

EditableLabel QTextEdit:focus {
    background-color: #FFFFFF;
    border: 1px solid #007AFF;
}

QComboBox::drop-down {
    border: none;
    width: 24px;
}

QListView, QTreeView, QTableView {
    background-color: rgba(255, 255, 255, 0.72);
    alternate-background-color: rgba(20, 35, 70, 0.03);
    border: 1px solid rgba(20, 35, 70, 0.12);
    border-radius: 12px;
    padding: 4px;
    outline: none;
}

QListView::item, QTreeView::item {
    border-radius: 8px;
    padding: 5px 8px;
}

QListView::item:hover, QTreeView::item:hover {
    background-color: rgba(0, 122, 255, 0.10);
}

QListView::item:selected, QTreeView::item:selected {
    background-color: #007AFF;
    color: #FFFFFF;
}

InstanceView {
    background: transparent;
    border: none;
}

QTabWidget::pane {
    background: rgba(255, 255, 255, 0.72);
    border: 1px solid rgba(20, 35, 70, 0.12);
    border-radius: 12px;
    top: -1px;
}

QTabBar::tab {
    background: rgba(255, 255, 255, 0.55);
    border: 1px solid rgba(20, 35, 70, 0.10);
    border-radius: 9px;
    padding: 6px 14px;
    margin: 2px 3px;
    color: rgba(24, 28, 38, 0.78);
}

QTabBar::tab:selected {
    background: rgba(0, 122, 255, 0.16);
    border: 1px solid rgba(0, 122, 255, 0.45);
    color: #005AC8;
    font-weight: 600;
}

QGroupBox {
    background: rgba(255, 255, 255, 0.58);
    border: 1px solid rgba(20, 35, 70, 0.12);
    border-radius: 12px;
    margin-top: 14px;
    padding: 12px 10px 10px 10px;
    font-weight: 600;
}

QGroupBox::title {
    subcontrol-origin: margin;
    subcontrol-position: top left;
    left: 12px;
    padding: 0 6px;
}

QProgressBar {
    background: rgba(20, 35, 70, 0.08);
    border: 1px solid rgba(20, 35, 70, 0.12);
    border-radius: 8px;
    text-align: center;
    min-height: 16px;
}

QProgressBar::chunk {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 1, y2: 0,
        stop: 0 #007AFF,
        stop: 1 #32ADE6
    );
    border-radius: 7px;
}

QScrollBar:vertical {
    background: transparent;
    width: 10px;
    margin: 4px 2px 4px 2px;
}

QScrollBar::handle:vertical {
    background: rgba(20, 35, 70, 0.22);
    border-radius: 3px;
    min-height: 28px;
}

QScrollBar::handle:vertical:hover {
    background: rgba(20, 35, 70, 0.38);
}

QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: none;
    height: 0px;
}

QToolTip {
    background-color: rgba(252, 253, 255, 0.96);
    color: #181C26;
    border: 1px solid rgba(20, 35, 70, 0.16);
    border-radius: 8px;
    padding: 6px 10px;
}
)QSS");
}
