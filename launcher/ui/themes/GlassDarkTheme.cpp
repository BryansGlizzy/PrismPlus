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
#include "GlassDarkTheme.h"

#include <QObject>

QString GlassDarkTheme::id()
{
    return QStringLiteral("glass_dark");
}

QString GlassDarkTheme::name()
{
    return QObject::tr("Apple Glass (Dark)");
}

QString GlassDarkTheme::tooltip()
{
    return QObject::tr("Modern dark glassmorphism theme inspired by Apple Liquid Glass.");
}

QPalette GlassDarkTheme::colorScheme()
{
    QPalette p;
    p.setColor(QPalette::Window, QColor(15, 18, 28));
    p.setColor(QPalette::WindowText, QColor(242, 245, 252));
    p.setColor(QPalette::Base, QColor(19, 23, 35));
    p.setColor(QPalette::AlternateBase, QColor(26, 31, 46));
    p.setColor(QPalette::ToolTipBase, QColor(26, 31, 46));
    p.setColor(QPalette::ToolTipText, QColor(245, 247, 252));
    p.setColor(QPalette::Text, QColor(242, 245, 252));
    p.setColor(QPalette::Button, QColor(34, 40, 58));
    p.setColor(QPalette::ButtonText, QColor(242, 245, 252));
    p.setColor(QPalette::BrightText, QColor(255, 69, 58));
    p.setColor(QPalette::Link, QColor(64, 156, 255));
    p.setColor(QPalette::Highlight, QColor(10, 132, 255));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::PlaceholderText, QColor(142, 152, 175));
    return fadeInactive(p, fadeAmount(), fadeColor());
}

double GlassDarkTheme::fadeAmount()
{
    return 0.45;
}

QColor GlassDarkTheme::fadeColor()
{
    return QColor(15, 18, 28);
}

bool GlassDarkTheme::hasStyleSheet()
{
    return true;
}

QString GlassDarkTheme::appStyleSheet()
{
    return QStringLiteral(R"QSS(
/* ===== PrismPlus — Apple Liquid Glass (Dark) ===== */

QWidget {
    color: #F2F5FC;
    selection-background-color: rgba(10, 132, 255, 0.72);
    selection-color: #FFFFFF;
}

QMainWindow, QDialog {
    background-color: qlineargradient(
        x1: 0, y1: 0, x2: 1, y2: 1,
        stop: 0 #0D111C,
        stop: 0.45 #121726,
        stop: 1 #0B0F1A
    );
}

QMainWindow::separator {
    background: rgba(255, 255, 255, 0.08);
    width: 1px;
    height: 1px;
}

/* ---- Glass Toolbars ---- */
QToolBar {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 0, y2: 1,
        stop: 0 rgba(255, 255, 255, 0.11),
        stop: 0.15 rgba(30, 36, 54, 0.78),
        stop: 1 rgba(20, 24, 38, 0.86)
    );
    border: none;
    border-bottom: 1px solid rgba(255, 255, 255, 0.12);
    padding: 6px 10px;
    spacing: 6px;
}

QToolBar#newsToolBar {
    border-bottom: none;
    border-top: 1px solid rgba(255, 255, 255, 0.10);
    padding: 4px 10px;
}

QToolBar#instanceToolBar {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 1, y2: 0,
        stop: 0 rgba(28, 34, 52, 0.82),
        stop: 1 rgba(18, 22, 35, 0.90)
    );
    border-bottom: none;
    border-left: 1px solid rgba(255, 255, 255, 0.12);
    padding: 10px 8px;
    spacing: 4px;
}

QToolBar::separator {
    background: rgba(255, 255, 255, 0.12);
    width: 1px;
    height: 1px;
    margin: 6px 6px;
}

QToolButton {
    background-color: transparent;
    border: 1px solid transparent;
    border-radius: 10px;
    padding: 6px 10px;
    color: #EEF2FA;
    font-weight: 500;
}

QToolButton:hover {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 0, y2: 1,
        stop: 0 rgba(255, 255, 255, 0.16),
        stop: 1 rgba(255, 255, 255, 0.07)
    );
    border: 1px solid rgba(255, 255, 255, 0.20);
}

QToolButton:pressed, QToolButton:checked {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 0, y2: 1,
        stop: 0 rgba(10, 132, 255, 0.42),
        stop: 1 rgba(10, 132, 255, 0.24)
    );
    border: 1px solid rgba(100, 180, 255, 0.45);
}

QToolButton:disabled {
    color: rgba(242, 245, 252, 0.35);
}

QToolButton::menu-indicator {
    image: none;
    width: 0px;
}

QToolButton#changeIconButton {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 0, y2: 1,
        stop: 0 rgba(255, 255, 255, 0.10),
        stop: 1 rgba(255, 255, 255, 0.04)
    );
    border: 1px solid rgba(255, 255, 255, 0.15);
    border-radius: 16px;
    padding: 8px;
}

QToolButton#changeIconButton:hover {
    background: rgba(255, 255, 255, 0.16);
    border: 1px solid rgba(100, 180, 255, 0.45);
}

/* ---- Status Bar & Menu Bar ---- */
QStatusBar {
    background: rgba(16, 20, 32, 0.90);
    border-top: 1px solid rgba(255, 255, 255, 0.09);
    color: rgba(226, 232, 244, 0.80);
    padding: 2px 8px;
}

QStatusBar::item {
    border: none;
}

QMenuBar {
    background: rgba(18, 22, 34, 0.92);
    border-bottom: 1px solid rgba(255, 255, 255, 0.08);
    padding: 2px 6px;
}

QMenuBar::item {
    background: transparent;
    padding: 5px 10px;
    border-radius: 7px;
}

QMenuBar::item:selected {
    background: rgba(255, 255, 255, 0.12);
}

/* ---- Glass Popup Menus ---- */
QMenu {
    background-color: rgba(24, 29, 44, 0.94);
    border: 1px solid rgba(255, 255, 255, 0.18);
    border-radius: 12px;
    padding: 6px;
}

QMenu::item {
    padding: 7px 22px 7px 14px;
    border-radius: 8px;
    color: #F2F5FC;
}

QMenu::item:selected {
    background-color: rgba(10, 132, 255, 0.78);
    color: #FFFFFF;
}

QMenu::item:disabled {
    color: rgba(242, 245, 252, 0.35);
}

QMenu::separator {
    height: 1px;
    background: rgba(255, 255, 255, 0.12);
    margin: 5px 8px;
}

/* ---- Push Buttons ---- */
QPushButton {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 0, y2: 1,
        stop: 0 rgba(255, 255, 255, 0.14),
        stop: 1 rgba(255, 255, 255, 0.07)
    );
    border: 1px solid rgba(255, 255, 255, 0.18);
    border-radius: 10px;
    padding: 7px 16px;
    color: #F5F7FC;
    font-weight: 500;
    min-height: 20px;
}

QPushButton:hover {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 0, y2: 1,
        stop: 0 rgba(255, 255, 255, 0.22),
        stop: 1 rgba(255, 255, 255, 0.11)
    );
    border: 1px solid rgba(255, 255, 255, 0.28);
}

QPushButton:pressed {
    background: rgba(255, 255, 255, 0.08);
}

QPushButton:default {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 0, y2: 1,
        stop: 0 #2E97FF,
        stop: 1 #0A78EC
    );
    border: 1px solid rgba(135, 200, 255, 0.55);
    color: #FFFFFF;
    font-weight: 600;
}

QPushButton:default:hover {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 0, y2: 1,
        stop: 0 #47A4FF,
        stop: 1 #1686FA
    );
}

QPushButton:disabled {
    background: rgba(255, 255, 255, 0.04);
    border: 1px solid rgba(255, 255, 255, 0.08);
    color: rgba(242, 245, 252, 0.35);
}

/* ---- Inputs & Combos ---- */
QLineEdit, QPlainTextEdit, QTextEdit, QSpinBox, QDoubleSpinBox, QComboBox {
    background-color: rgba(14, 18, 28, 0.72);
    border: 1px solid rgba(255, 255, 255, 0.15);
    border-radius: 10px;
    padding: 6px 11px;
    color: #F4F7FC;
}

QLineEdit:hover, QPlainTextEdit:hover, QTextEdit:hover,
QSpinBox:hover, QDoubleSpinBox:hover, QComboBox:hover {
    border: 1px solid rgba(255, 255, 255, 0.26);
    background-color: rgba(18, 23, 36, 0.82);
}

QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus,
QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {
    border: 1.5px solid #0A84FF;
    background-color: rgba(16, 22, 38, 0.90);
}

EditableLabel QTextEdit {
    background-color: transparent;
    border: 1px solid transparent;
    border-radius: 6px;
    padding: 0px 4px;
}

EditableLabel QTextEdit:hover {
    background-color: rgba(255, 255, 255, 0.08);
    border: 1px solid rgba(255, 255, 255, 0.14);
}

EditableLabel QTextEdit:focus {
    background-color: rgba(16, 22, 38, 0.90);
    border: 1px solid #0A84FF;
}

QComboBox::drop-down {
    border: none;
    width: 24px;
    subcontrol-origin: padding;
    subcontrol-position: top right;
}

QComboBox QAbstractItemView {
    background-color: rgba(24, 29, 44, 0.96);
    border: 1px solid rgba(255, 255, 255, 0.18);
    border-radius: 10px;
    padding: 4px;
    outline: none;
}

QComboBox QAbstractItemView::item {
    padding: 6px 10px;
    border-radius: 7px;
}

QComboBox QAbstractItemView::item:selected {
    background-color: rgba(10, 132, 255, 0.78);
    color: #FFFFFF;
}

/* ---- Lists, Trees, Tables ---- */
QListView, QTreeView, QTableView {
    background-color: rgba(16, 20, 32, 0.62);
    alternate-background-color: rgba(255, 255, 255, 0.03);
    border: 1px solid rgba(255, 255, 255, 0.11);
    border-radius: 12px;
    padding: 4px;
    outline: none;
}

QListView::item, QTreeView::item {
    border-radius: 8px;
    padding: 5px 8px;
}

QListView::item:hover, QTreeView::item:hover {
    background-color: rgba(255, 255, 255, 0.08);
}

QListView::item:selected, QTreeView::item:selected {
    background-color: rgba(10, 132, 255, 0.65);
    color: #FFFFFF;
}

QHeaderView::section {
    background-color: rgba(28, 34, 52, 0.85);
    color: rgba(226, 232, 244, 0.85);
    border: none;
    border-bottom: 1px solid rgba(255, 255, 255, 0.10);
    padding: 6px 10px;
    font-weight: 600;
}

/* ---- InstanceView Viewport ---- */
InstanceView {
    background: transparent;
    border: none;
}

/* ---- Tabs & GroupBoxes ---- */
QTabWidget::pane {
    background: rgba(22, 27, 42, 0.56);
    border: 1px solid rgba(255, 255, 255, 0.12);
    border-radius: 12px;
    top: -1px;
}

QTabBar::tab {
    background: rgba(255, 255, 255, 0.05);
    border: 1px solid rgba(255, 255, 255, 0.10);
    border-radius: 9px;
    padding: 6px 14px;
    margin: 2px 3px;
    color: rgba(235, 240, 250, 0.78);
}

QTabBar::tab:hover {
    background: rgba(255, 255, 255, 0.11);
    color: #FFFFFF;
}

QTabBar::tab:selected {
    background: rgba(10, 132, 255, 0.42);
    border: 1px solid rgba(100, 180, 255, 0.50);
    color: #FFFFFF;
    font-weight: 600;
}

QGroupBox {
    background: rgba(255, 255, 255, 0.04);
    border: 1px solid rgba(255, 255, 255, 0.12);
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
    color: rgba(230, 236, 250, 0.90);
}

/* ---- Checkboxes & Radio ---- */
QCheckBox, QRadioButton {
    spacing: 8px;
}

QCheckBox::indicator, QRadioButton::indicator {
    width: 17px;
    height: 17px;
    border: 1.5px solid rgba(255, 255, 255, 0.28);
    background: rgba(16, 20, 32, 0.75);
}

QCheckBox::indicator {
    border-radius: 5px;
}

QRadioButton::indicator {
    border-radius: 9px;
}

QCheckBox::indicator:checked, QRadioButton::indicator:checked {
    background: #0A84FF;
    border: 1.5px solid #5AC8FA;
}

/* ---- Progress Bar ---- */
QProgressBar {
    background: rgba(255, 255, 255, 0.08);
    border: 1px solid rgba(255, 255, 255, 0.12);
    border-radius: 8px;
    text-align: center;
    color: #FFFFFF;
    min-height: 16px;
}

QProgressBar::chunk {
    background: qlineargradient(
        x1: 0, y1: 0, x2: 1, y2: 0,
        stop: 0 #0A84FF,
        stop: 1 #5AC8FA
    );
    border-radius: 7px;
}

/* ---- Floating Apple-style Scrollbars ---- */
QScrollBar:vertical {
    background: transparent;
    width: 10px;
    margin: 4px 2px 4px 2px;
}

QScrollBar::handle:vertical {
    background: rgba(255, 255, 255, 0.22);
    border-radius: 3px;
    min-height: 28px;
}

QScrollBar::handle:vertical:hover {
    background: rgba(255, 255, 255, 0.38);
}

QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: none;
    height: 0px;
}

QScrollBar:horizontal {
    background: transparent;
    height: 10px;
    margin: 2px 4px 2px 4px;
}

QScrollBar::handle:horizontal {
    background: rgba(255, 255, 255, 0.22);
    border-radius: 3px;
    min-width: 28px;
}

QScrollBar::handle:horizontal:hover {
    background: rgba(255, 255, 255, 0.38);
}

QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
    background: none;
    width: 0px;
}

/* ---- ToolTips ---- */
QToolTip {
    background-color: rgba(24, 30, 46, 0.95);
    color: #F4F7FC;
    border: 1px solid rgba(255, 255, 255, 0.20);
    border-radius: 8px;
    padding: 6px 10px;
}

/* ---- Splitter ---- */
QSplitter::handle {
    background: rgba(255, 255, 255, 0.08);
}
)QSS");
}
