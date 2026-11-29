// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Prism Launcher Contributors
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
#include "ModernTheme.h"

#include <QApplication>
#include <QGuiApplication>
#include <QObject>
#include <QStyleHints>

namespace {

struct ModernColors {
    QString bgWindow;
    QString bgSurface;
    QString bgElevated;
    QString bgCanvas;
    QString border;
    QString borderStrong;
    QString textPrimary;
    QString textSecondary;
    QString textDisabled;
    QString accent;
    QString accentText;
    QString accentHover;
    QString accentPressed;
    QString hoverFill;
    QString pressedFill;
    QString scrollThumb;
    QString scrollThumbHover;
    QString chevronUp;
    QString chevronDown;
};

QString rgbaCss(const QColor& c, int alpha)
{
    return QStringLiteral("rgba(%1, %2, %3, %4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(alpha / 255.0, 0, 'f', 2);
}

QColor blendColors(const QColor& a, const QColor& b, qreal t)
{
    return QColor::fromRgbF(a.redF() * (1.0 - t) + b.redF() * t, a.greenF() * (1.0 - t) + b.greenF() * t,
                            a.blueF() * (1.0 - t) + b.blueF() * t);
}

ModernColors presetModernColors(bool dark)
{
    ModernColors c;
    c.bgWindow = dark ? QStringLiteral("#1C1C1E") : QStringLiteral("#F5F5F7");
    c.bgSurface = dark ? QStringLiteral("#2C2C2E") : QStringLiteral("#FFFFFF");
    c.bgElevated = dark ? QStringLiteral("#3A3A3C") : QStringLiteral("#E9E9EE");
    c.bgCanvas = dark ? QStringLiteral("#161618") : QStringLiteral("#FFFFFF");
    c.border = dark ? QStringLiteral("rgba(255, 255, 255, 0.10)") : QStringLiteral("rgba(0, 0, 0, 0.10)");
    c.borderStrong = dark ? QStringLiteral("rgba(255, 255, 255, 0.16)") : QStringLiteral("rgba(0, 0, 0, 0.16)");
    c.textPrimary = dark ? QStringLiteral("#F5F5F7") : QStringLiteral("#1D1D1F");
    c.textSecondary = dark ? QStringLiteral("#98989D") : QStringLiteral("#6E6E73");
    c.textDisabled = dark ? QStringLiteral("#636366") : QStringLiteral("#AEAEB2");
    c.accent = dark ? QStringLiteral("#0A84FF") : QStringLiteral("#007AFF");
    c.accentText = QStringLiteral("#FFFFFF");
    c.accentHover = dark ? QStringLiteral("#409CFF") : QStringLiteral("#0071EB");
    c.accentPressed = dark ? QStringLiteral("#0060DF") : QStringLiteral("#005BBF");
    c.hoverFill = dark ? QStringLiteral("rgba(255, 255, 255, 0.08)") : QStringLiteral("rgba(0, 0, 0, 0.06)");
    c.pressedFill = dark ? QStringLiteral("rgba(255, 255, 255, 0.14)") : QStringLiteral("rgba(0, 0, 0, 0.10)");
    c.scrollThumb = dark ? QStringLiteral("rgba(255, 255, 255, 0.22)") : QStringLiteral("rgba(0, 0, 0, 0.22)");
    c.scrollThumbHover = dark ? QStringLiteral("rgba(255, 255, 255, 0.38)") : QStringLiteral("rgba(0, 0, 0, 0.38)");
    c.chevronUp = dark ? QStringLiteral(":/modern/chevron-up-dark.svg") : QStringLiteral(":/modern/chevron-up-light.svg");
    c.chevronDown = dark ? QStringLiteral(":/modern/chevron-down-dark.svg") : QStringLiteral(":/modern/chevron-down-light.svg");
    return c;
}

ModernColors systemModernColors(const QPalette& pal, bool dark)
{
    QColor win = pal.color(QPalette::Window);
    QColor base = pal.color(QPalette::Base);
    QColor btn = pal.color(QPalette::Button);
    if (btn == win)
        btn = dark ? win.lighter(122) : QColor(255, 255, 255);
    QColor elev = dark ? btn.lighter(118) : btn.darker(106);
    QColor txt = pal.color(QPalette::WindowText);
    QColor sec = blendColors(txt, win, 0.38);
    QColor dis = pal.color(QPalette::Disabled, QPalette::Text);
    QColor acc = pal.color(QPalette::Highlight);
    QColor accTxt = pal.color(QPalette::HighlightedText);

    ModernColors c;
    c.bgWindow = win.name();
    c.bgSurface = btn.name();
    c.bgElevated = elev.name();
    c.bgCanvas = base.name();
    c.border = rgbaCss(txt, 26);
    c.borderStrong = rgbaCss(txt, 44);
    c.textPrimary = txt.name();
    c.textSecondary = sec.name();
    c.textDisabled = dis.name();
    c.accent = acc.name();
    c.accentText = accTxt.name();
    c.accentHover = (dark ? acc.lighter(112) : acc.darker(108)).name();
    c.accentPressed = (dark ? acc.darker(115) : acc.darker(120)).name();
    c.hoverFill = rgbaCss(txt, 20);
    c.pressedFill = rgbaCss(txt, 36);
    c.scrollThumb = rgbaCss(txt, 56);
    c.scrollThumbHover = rgbaCss(txt, 96);
    c.chevronUp = dark ? QStringLiteral(":/modern/chevron-up-dark.svg") : QStringLiteral(":/modern/chevron-up-light.svg");
    c.chevronDown = dark ? QStringLiteral(":/modern/chevron-down-dark.svg") : QStringLiteral(":/modern/chevron-down-light.svg");
    return c;
}

QString applyModernColors(QString qss, const ModernColors& c)
{
    qss.replace(QStringLiteral("@bgWindow@"), c.bgWindow);
    qss.replace(QStringLiteral("@bgSurface@"), c.bgSurface);
    qss.replace(QStringLiteral("@bgElevated@"), c.bgElevated);
    qss.replace(QStringLiteral("@bgCanvas@"), c.bgCanvas);
    qss.replace(QStringLiteral("@border@"), c.border);
    qss.replace(QStringLiteral("@borderStrong@"), c.borderStrong);
    qss.replace(QStringLiteral("@textPrimary@"), c.textPrimary);
    qss.replace(QStringLiteral("@textSecondary@"), c.textSecondary);
    qss.replace(QStringLiteral("@textDisabled@"), c.textDisabled);
    qss.replace(QStringLiteral("@accent@"), c.accent);
    qss.replace(QStringLiteral("@accentText@"), c.accentText);
    qss.replace(QStringLiteral("@accentHover@"), c.accentHover);
    qss.replace(QStringLiteral("@accentPressed@"), c.accentPressed);
    qss.replace(QStringLiteral("@hoverFill@"), c.hoverFill);
    qss.replace(QStringLiteral("@pressedFill@"), c.pressedFill);
    qss.replace(QStringLiteral("@scrollThumb@"), c.scrollThumb);
    qss.replace(QStringLiteral("@scrollThumbHover@"), c.scrollThumbHover);
    qss.replace(QStringLiteral("@chevronUp@"), c.chevronUp);
    qss.replace(QStringLiteral("@chevronDown@"), c.chevronDown);
    return qss;
}

QString buildModernStyleSheet(const ModernColors& colors)
{
    QString qss = QStringLiteral(R"QSS(
* {
    outline: none;
}

QMainWindow, QDialog, QWizard {
    background-color: @bgWindow@;
    color: @textPrimary@;
}

QWidget {
    color: @textPrimary@;
}

QWidget:disabled {
    color: @textDisabled@;
}

/* Menu Bar & Menus */
QMenuBar {
    background-color: @bgWindow@;
    border-bottom: 1px solid @border@;
    padding: 4px 8px;
    spacing: 4px;
}

QMenuBar::item {
    background: transparent;
    padding: 5px 10px;
    border-radius: 6px;
}

QMenuBar::item:selected, QMenuBar::item:pressed {
    background-color: @hoverFill@;
}

QMenu {
    background-color: @bgSurface@;
    border: 1px solid @borderStrong@;
    border-radius: 10px;
    padding: 6px;
}

QMenu::item {
    padding: 6px 24px 6px 12px;
    border-radius: 6px;
    margin: 1px 0px;
}

QMenu::item:selected {
    background-color: @accent@;
    color: #FFFFFF;
}

QMenu::item:disabled {
    color: @textDisabled@;
    background: transparent;
}

QMenu::separator {
    height: 1px;
    background-color: @border@;
    margin: 5px 8px;
}

/* Toolbars & Sidebar */
QToolBar {
    background-color: @bgWindow@;
    border: none;
    padding: 6px 8px;
    spacing: 4px;
}

QToolBar#mainToolBar {
    border-bottom: 1px solid @border@;
}

QToolBar#instanceToolBar {
    background-color: @bgWindow@;
    border-left: 1px solid @border@;
    padding: 8px 6px;
    spacing: 3px;
}

QToolBar#newsToolBar {
    border-top: 1px solid @border@;
    padding: 4px 10px;
}

QToolBar::separator {
    background-color: @border@;
    width: 1px;
    height: 1px;
    margin: 6px 8px;
}

/* Toolbar & Action Buttons */
QToolButton {
    background-color: transparent;
    border: 1px solid transparent;
    border-radius: 8px;
    padding: 6px 10px;
    color: @textPrimary@;
}

QToolButton:hover {
    background-color: @hoverFill@;
}

QToolButton:pressed, QToolButton:checked {
    background-color: @pressedFill@;
}

QToolButton:focus {
    border: 2px solid @accent@;
    background-color: @hoverFill@;
}

QToolButton:disabled {
    color: @textDisabled@;
}

QToolButton[popupMode="1"] {
    padding-right: 32px;
}

QToolButton::menu-button {
    subcontrol-origin: border;
    subcontrol-position: top right;
    border: none;
    border-left: 1px solid @border@;
    border-top-right-radius: 8px;
    border-bottom-right-radius: 8px;
    width: 28px;
}

QToolButton::menu-button:hover {
    background-color: @hoverFill@;
}

QToolButton::menu-button:pressed {
    background-color: @pressedFill@;
}

QToolButton::menu-arrow {
    image: url(@chevronDown@);
    width: 14px;
    height: 14px;
}

QToolBar QToolButton#qt_toolbar_ext_button {
    min-width: 28px;
    min-height: 28px;
    padding: 4px;
}

/* Push Buttons */
QPushButton {
    background-color: @bgSurface@;
    border: 1px solid @borderStrong@;
    border-radius: 8px;
    padding: 6px 16px;
    min-height: 20px;
    color: @textPrimary@;
}

QPushButton:hover {
    background-color: @bgElevated@;
}

QPushButton:pressed {
    background-color: @pressedFill@;
}

QPushButton:focus {
    border: 2px solid @accent@;
}

QPushButton:disabled {
    background-color: @bgWindow@;
    border-color: @border@;
    color: @textDisabled@;
}

QPushButton:default, QPushButton#launchButton {
    background-color: @accent@;
    border: 1px solid @accent@;
    color: @accentText@;
}

QPushButton:default:hover, QPushButton#launchButton:hover {
    background-color: @accentHover@;
    border-color: @accentHover@;
}

QPushButton:default:pressed, QPushButton#launchButton:pressed {
    background-color: @accentPressed@;
    border-color: @accentPressed@;
}

/* Text Inputs */
QLineEdit, QTextEdit, QPlainTextEdit {
    background-color: @bgSurface@;
    border: 1px solid @borderStrong@;
    border-radius: 8px;
    padding: 5px 10px;
    color: @textPrimary@;
    selection-background-color: @accent@;
    selection-color: #FFFFFF;
}

QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus {
    border: 1.5px solid @accent@;
}

/* SpinBoxes with crisp up/down buttons */
QSpinBox, QDoubleSpinBox {
    background-color: @bgSurface@;
    border: 1px solid @borderStrong@;
    border-radius: 8px;
    padding: 2px 28px 2px 10px;
    min-height: 28px;
    color: @textPrimary@;
    selection-background-color: @accent@;
    selection-color: #FFFFFF;
}

QSpinBox:focus, QDoubleSpinBox:focus {
    border: 1.5px solid @accent@;
}

QSpinBox:disabled, QDoubleSpinBox:disabled {
    background-color: @bgWindow@;
    border-color: @border@;
    color: @textDisabled@;
}

QSpinBox::up-button, QDoubleSpinBox::up-button {
    subcontrol-origin: border;
    subcontrol-position: top right;
    width: 24px;
    height: 15px;
    border-left: 1px solid @border@;
    border-top-right-radius: 7px;
    background-color: transparent;
}

QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover {
    background-color: @hoverFill@;
}

QSpinBox::up-button:pressed, QDoubleSpinBox::up-button:pressed {
    background-color: @pressedFill@;
}

QSpinBox::down-button, QDoubleSpinBox::down-button {
    subcontrol-origin: border;
    subcontrol-position: bottom right;
    width: 24px;
    height: 15px;
    border-left: 1px solid @border@;
    border-top: 1px solid @border@;
    border-bottom-right-radius: 7px;
    background-color: transparent;
}

QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover {
    background-color: @hoverFill@;
}

QSpinBox::down-button:pressed, QDoubleSpinBox::down-button:pressed {
    background-color: @pressedFill@;
}

QSpinBox::up-arrow, QDoubleSpinBox::up-arrow {
    image: url(@chevronUp@);
    width: 10px;
    height: 10px;
}

QSpinBox::down-arrow, QDoubleSpinBox::down-arrow {
    image: url(@chevronDown@);
    width: 10px;
    height: 10px;
}

/* ComboBoxes */
QComboBox {
    background-color: @bgSurface@;
    border: 1px solid @borderStrong@;
    border-radius: 8px;
    padding: 5px 26px 5px 10px;
    min-height: 20px;
    color: @textPrimary@;
}

QComboBox:hover {
    background-color: @bgElevated@;
}

QComboBox:focus {
    border: 1.5px solid @accent@;
}

QComboBox::drop-down {
    subcontrol-origin: border;
    subcontrol-position: center right;
    border: none;
    width: 22px;
}

QComboBox::down-arrow {
    image: url(@chevronDown@);
    width: 10px;
    height: 10px;
}

QComboBox QAbstractItemView {
    background-color: @bgSurface@;
    border: 1px solid @borderStrong@;
    border-radius: 10px;
    padding: 4px;
    selection-background-color: @accent@;
    selection-color: #FFFFFF;
}

/* Instance Grid & Item Views */
QAbstractItemView {
    background-color: @bgCanvas@;
    border: none;
    selection-background-color: @accent@;
    selection-color: #FFFFFF;
}

QTreeView, QTableView, QListView {
    background-color: @bgCanvas@;
    border: 1px solid @border@;
    border-radius: 10px;
    padding: 4px;
}

QTreeView::item, QListView::item, QTableView::item {
    border-radius: 6px;
    padding: 4px 6px;
}

QTreeView::item:hover, QListView::item:hover {
    background-color: @hoverFill@;
}

QTreeView::item:selected, QListView::item:selected, QTableView::item:selected {
    background-color: @accent@;
    color: #FFFFFF;
}

QHeaderView::section {
    background-color: @bgWindow@;
    color: @textSecondary@;
    border: none;
    border-bottom: 1px solid @border@;
    padding: 6px 10px;
    font-weight: 600;
}

/* Tabs (Segmented Style) */
QTabWidget::pane {
    border: 1px solid @border@;
    border-radius: 10px;
    background-color: @bgWindow@;
    padding: 6px;
    top: -1px;
}

QTabBar::tab {
    background-color: transparent;
    color: @textSecondary@;
    border: none;
    border-radius: 7px;
    padding: 6px 14px;
    margin: 2px 3px;
    font-weight: 500;
}

QTabBar::tab:hover {
    background-color: @hoverFill@;
    color: @textPrimary@;
}

QTabBar::tab:selected {
    background-color: @bgSurface@;
    color: @textPrimary@;
    border: 1px solid @borderStrong@;
    font-weight: 600;
}

/* GroupBox */
QGroupBox {
    background-color: @bgSurface@;
    border: 1px solid @border@;
    border-radius: 10px;
    margin-top: 18px;
    padding: 12px 10px 10px 10px;
    font-weight: 600;
}

QGroupBox::title {
    subcontrol-origin: margin;
    subcontrol-position: top left;
    left: 10px;
    padding: 0px 4px;
    color: @textSecondary@;
}

/* Progress Bar */
QProgressBar {
    background-color: @bgElevated@;
    border: none;
    border-radius: 4px;
    min-height: 8px;
    max-height: 8px;
    text-align: center;
    color: transparent;
}

QProgressBar::chunk {
    background-color: @accent@;
    border-radius: 4px;
}

/* Slim Scrollbars */
QScrollBar:vertical {
    background: transparent;
    width: 10px;
    margin: 2px;
}

QScrollBar::handle:vertical {
    background: @scrollThumb@;
    border-radius: 4px;
    min-height: 28px;
}

QScrollBar::handle:vertical:hover {
    background: @scrollThumbHover@;
}

QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: none;
    height: 0px;
}

QScrollBar:horizontal {
    background: transparent;
    height: 10px;
    margin: 2px;
}

QScrollBar::handle:horizontal {
    background: @scrollThumb@;
    border-radius: 4px;
    min-width: 28px;
}

QScrollBar::handle:horizontal:hover {
    background: @scrollThumbHover@;
}

QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
    background: none;
    width: 0px;
}

/* Status Bar & Tooltips */
QStatusBar {
    background-color: @bgWindow@;
    border-top: 1px solid @border@;
    color: @textSecondary@;
    padding: 2px 8px;
}

QStatusBar::item {
    border: none;
}

QToolTip {
    background-color: @bgSurface@;
    color: @textPrimary@;
    border: 1px solid @borderStrong@;
    border-radius: 7px;
    padding: 5px 9px;
}
)QSS");

    return applyModernColors(qss, colors);
}

QPalette buildModernPalette(bool dark, ITheme* theme)
{
    QPalette p;
    if (dark) {
        p.setColor(QPalette::Window, QColor(0x1C, 0x1C, 0x1E));
        p.setColor(QPalette::WindowText, QColor(0xF5, 0xF5, 0xF7));
        p.setColor(QPalette::Base, QColor(0x16, 0x16, 0x18));
        p.setColor(QPalette::AlternateBase, QColor(0x24, 0x24, 0x26));
        p.setColor(QPalette::ToolTipBase, QColor(0x2C, 0x2C, 0x2E));
        p.setColor(QPalette::ToolTipText, QColor(0xF5, 0xF5, 0xF7));
        p.setColor(QPalette::Text, QColor(0xF5, 0xF5, 0xF7));
        p.setColor(QPalette::Button, QColor(0x2C, 0x2C, 0x2E));
        p.setColor(QPalette::ButtonText, QColor(0xF5, 0xF5, 0xF7));
        p.setColor(QPalette::BrightText, QColor(0xFF, 0x45, 0x3A));
        p.setColor(QPalette::Link, QColor(0x0A, 0x84, 0xFF));
        p.setColor(QPalette::Highlight, QColor(0x0A, 0x84, 0xFF));
        p.setColor(QPalette::HighlightedText, Qt::white);
        p.setColor(QPalette::PlaceholderText, QColor(0x8E, 0x8E, 0x93));
    } else {
        p.setColor(QPalette::Window, QColor(0xF5, 0xF5, 0xF7));
        p.setColor(QPalette::WindowText, QColor(0x1D, 0x1D, 0x1F));
        p.setColor(QPalette::Base, QColor(0xFF, 0xFF, 0xFF));
        p.setColor(QPalette::AlternateBase, QColor(0xF2, 0xF2, 0xF7));
        p.setColor(QPalette::ToolTipBase, QColor(0xFF, 0xFF, 0xFF));
        p.setColor(QPalette::ToolTipText, QColor(0x1D, 0x1D, 0x1F));
        p.setColor(QPalette::Text, QColor(0x1D, 0x1D, 0x1F));
        p.setColor(QPalette::Button, QColor(0xFF, 0xFF, 0xFF));
        p.setColor(QPalette::ButtonText, QColor(0x1D, 0x1D, 0x1F));
        p.setColor(QPalette::BrightText, QColor(0xFF, 0x3B, 0x30));
        p.setColor(QPalette::Link, QColor(0x00, 0x7A, 0xFF));
        p.setColor(QPalette::Highlight, QColor(0x00, 0x7A, 0xFF));
        p.setColor(QPalette::HighlightedText, Qt::white);
        p.setColor(QPalette::PlaceholderText, QColor(0x8E, 0x8E, 0x93));
    }
    return theme->fadeInactive(p, theme->fadeAmount(), theme->fadeColor());
}

}  // namespace

QString ModernDarkTheme::id()
{
    return QStringLiteral("modern_dark");
}

QString ModernDarkTheme::name()
{
    return QObject::tr("Modern Dark");
}

QString ModernDarkTheme::tooltip()
{
    return QObject::tr("Modern dark theme");
}

bool ModernDarkTheme::hasStyleSheet()
{
    return true;
}

QString ModernDarkTheme::appStyleSheet()
{
    return buildModernStyleSheet(presetModernColors(true));
}

QPalette ModernDarkTheme::colorScheme()
{
    return buildModernPalette(true, this);
}

double ModernDarkTheme::fadeAmount()
{
    return 0.35;
}

QColor ModernDarkTheme::fadeColor()
{
    return QColor(0x1C, 0x1C, 0x1E);
}

QString ModernLightTheme::id()
{
    return QStringLiteral("modern_light");
}

QString ModernLightTheme::name()
{
    return QObject::tr("Modern Light");
}

QString ModernLightTheme::tooltip()
{
    return QObject::tr("Modern light theme");
}

bool ModernLightTheme::hasStyleSheet()
{
    return true;
}

QString ModernLightTheme::appStyleSheet()
{
    return buildModernStyleSheet(presetModernColors(false));
}

QPalette ModernLightTheme::colorScheme()
{
    return buildModernPalette(false, this);
}

double ModernLightTheme::fadeAmount()
{
    return 0.35;
}

QColor ModernLightTheme::fadeColor()
{
    return QColor(0xF5, 0xF5, 0xF7);
}

ModernSystemTheme::ModernSystemTheme(const QPalette& systemPalette) : m_systemPalette(systemPalette) {}

bool ModernSystemTheme::isSystemDark() const
{
    return m_systemPalette.color(QPalette::Window).lightness() < 128;
}

QString ModernSystemTheme::id()
{
    return QStringLiteral("modern_system");
}

QString ModernSystemTheme::name()
{
    return QObject::tr("Modern System");
}

QString ModernSystemTheme::tooltip()
{
    return QObject::tr("Modern theme that adopts your system palette (e.g. Catppuccin, Breeze)");
}

bool ModernSystemTheme::hasStyleSheet()
{
    return true;
}

QString ModernSystemTheme::appStyleSheet()
{
    return buildModernStyleSheet(systemModernColors(m_systemPalette, isSystemDark()));
}

QPalette ModernSystemTheme::colorScheme()
{
    return fadeInactive(m_systemPalette, fadeAmount(), fadeColor());
}

double ModernSystemTheme::fadeAmount()
{
    return 0.35;
}

QColor ModernSystemTheme::fadeColor()
{
    return m_systemPalette.color(QPalette::Window);
}
