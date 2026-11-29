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
#include "ControllerManager.h"

#include "ui/ControllerModeWidget.h"
#include "ui/MainWindow.h"
#include "ui/dialogs/VirtualKeyboardDialog.h"
#include "ui/widgets/HoldToQuitButton.h"
#include "ui_MainWindow.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTextEdit>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

#ifdef Q_OS_LINUX
#include <SDL2/SDL.h>
#endif

namespace {

QString typeToString(ControllerManager::ControllerType type)
{
    switch (type) {
        case ControllerManager::ControllerType::Xbox:
            return QStringLiteral("xbox");
        case ControllerManager::ControllerType::PlayStation:
            return QStringLiteral("playstation");
        case ControllerManager::ControllerType::Nintendo:
            return QStringLiteral("nintendo");
        case ControllerManager::ControllerType::Steam:
            return QStringLiteral("steam");
        case ControllerManager::ControllerType::None:
        default:
            return QStringLiteral("xbox");
    }
}

ControllerManager::ControllerType stringToType(const QString& s)
{
    if (s == QLatin1String("playstation"))
        return ControllerManager::ControllerType::PlayStation;
    if (s == QLatin1String("nintendo"))
        return ControllerManager::ControllerType::Nintendo;
    if (s == QLatin1String("steam"))
        return ControllerManager::ControllerType::Steam;
    return ControllerManager::ControllerType::Xbox;
}

#ifdef Q_OS_LINUX
bool isOfficialController(const QString& lowerName, SDL_GameControllerType sdlType, ControllerManager::ControllerType& outType)
{
    if (lowerName.contains(QLatin1String("valve")) || lowerName.contains(QLatin1String("steam deck")) ||
        lowerName.contains(QLatin1String("steam controller"))) {
        outType = ControllerManager::ControllerType::Steam;
        return true;
    }
    if (sdlType == SDL_CONTROLLER_TYPE_PS3 || sdlType == SDL_CONTROLLER_TYPE_PS4 || sdlType == SDL_CONTROLLER_TYPE_PS5 ||
        lowerName.contains(QLatin1String("sony")) || lowerName.contains(QLatin1String("dualshock")) ||
        lowerName.contains(QLatin1String("dualsense"))) {
        outType = ControllerManager::ControllerType::PlayStation;
        return true;
    }
    if (sdlType == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO || sdlType == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT ||
        sdlType == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT || sdlType == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR ||
        lowerName.contains(QLatin1String("nintendo")) || lowerName.contains(QLatin1String("joy-con"))) {
        outType = ControllerManager::ControllerType::Nintendo;
        return true;
    }
    if (sdlType == SDL_CONTROLLER_TYPE_XBOX360 || sdlType == SDL_CONTROLLER_TYPE_XBOXONE ||
        lowerName.contains(QLatin1String("xbox")) || lowerName.contains(QLatin1String("x-box")) ||
        lowerName.contains(QLatin1String("microsoft"))) {
        outType = ControllerManager::ControllerType::Xbox;
        return true;
    }
    return false;
}
#endif

}  // namespace

ControllerManager::ControllerManager(MainWindow* mainWindow, QObject* parent) : QObject(parent), m_mainWindow(mainWindow)
{
    qApp->installEventFilter(this);
    m_modeSwitchTimer.start();
#ifdef Q_OS_LINUX
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0");
    if (SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK) == 0) {
        m_sdlInitialized = true;
        m_axisTimer.start();

        for (int i = 0; i < SDL_NumJoysticks(); ++i) {
            if (SDL_IsGameController(i)) {
                openController(i);
                break;
            }
        }

        connect(&m_pollTimer, &QTimer::timeout, this, &ControllerManager::pollSdlEvents);
        m_pollTimer.start(16);
    }
#endif
}

ControllerManager::~ControllerManager()
{
    closeController();
#ifdef Q_OS_LINUX
    if (m_sdlInitialized) {
        SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK);
        m_sdlInitialized = false;
    }
#endif
}

ControllerManager::ButtonIcons ControllerManager::buttonIcons() const
{
    switch (m_type) {
        case ControllerType::PlayStation:
            return { QStringLiteral(":/modern/controllers/ps_cross.svg"),  QStringLiteral(":/modern/controllers/ps_circle.svg"),
                     QStringLiteral(":/modern/controllers/ps_square.svg"), QStringLiteral(":/modern/controllers/ps_triangle.svg"),
                     QStringLiteral(":/modern/controllers/ps_l1.svg"),     QStringLiteral(":/modern/controllers/ps_r1.svg"),
                     QStringLiteral(":/modern/controllers/ps_share.svg"),  QStringLiteral(":/modern/controllers/ps_options.svg") };
        case ControllerType::Nintendo:
            return { QStringLiteral(":/modern/controllers/nin_b.svg"),     QStringLiteral(":/modern/controllers/nin_a.svg"),
                     QStringLiteral(":/modern/controllers/nin_y.svg"),     QStringLiteral(":/modern/controllers/nin_x.svg"),
                     QStringLiteral(":/modern/controllers/nin_l.svg"),     QStringLiteral(":/modern/controllers/nin_r.svg"),
                     QStringLiteral(":/modern/controllers/nin_minus.svg"), QStringLiteral(":/modern/controllers/nin_plus.svg") };
        case ControllerType::Steam:
        case ControllerType::Xbox:
        case ControllerType::None:
        default:
            return { QStringLiteral(":/modern/controllers/xbox_a.svg"),    QStringLiteral(":/modern/controllers/xbox_b.svg"),
                     QStringLiteral(":/modern/controllers/xbox_x.svg"),    QStringLiteral(":/modern/controllers/xbox_y.svg"),
                     QStringLiteral(":/modern/controllers/xbox_lb.svg"),   QStringLiteral(":/modern/controllers/xbox_rb.svg"),
                     QStringLiteral(":/modern/controllers/xbox_view.svg"), QStringLiteral(":/modern/controllers/xbox_menu.svg") };
    }
}

void ControllerManager::openController(int deviceIndex)
{
#ifdef Q_OS_LINUX
    if (m_controller)
        return;

    m_controller = SDL_GameControllerOpen(deviceIndex);
    if (!m_controller)
        return;

    SDL_Joystick* joy = SDL_GameControllerGetJoystick(m_controller);
    m_instanceId = SDL_JoystickInstanceID(joy);
    m_axisDir.fill(0);

    const char* rawName = SDL_GameControllerName(m_controller);
    m_deviceName = rawName ? QString::fromUtf8(rawName).trimmed() : QStringLiteral("Controller");

    ControllerType officialType = ControllerType::Xbox;
    const SDL_GameControllerType sdlType = SDL_GameControllerGetType(m_controller);
    if (isOfficialController(m_deviceName.toLower(), sdlType, officialType)) {
        m_type = officialType;
    } else {
        QSettings cfg(QStringLiteral("PrismLauncher"), QStringLiteral("Controllers"));
        cfg.beginGroup(QStringLiteral("KnownControllers"));
        const QString key = QString::fromUtf8(m_deviceName.toUtf8().toHex());
        if (cfg.contains(key)) {
            m_type = stringToType(cfg.value(key).toString());
        } else {
            m_type = ControllerType::Xbox;
            QTimer::singleShot(300, this, &ControllerManager::showControllerOnboarding);
        }
    }

    refreshActionBar();
#else
    Q_UNUSED(deviceIndex);
#endif
}

void ControllerManager::closeController()
{
#ifdef Q_OS_LINUX
    if (m_controller) {
        SDL_GameControllerClose(m_controller);
        m_controller = nullptr;
    }
#endif
    m_instanceId = -1;
    if (m_type != ControllerType::None) {
        m_type = ControllerType::None;
        m_deviceName.clear();
        hideBar();
    }
}

void ControllerManager::showControllerOnboarding()
{
    if (m_onboardingOpen || !m_mainWindow || m_deviceName.isEmpty())
        return;

    m_onboardingOpen = true;

    QDialog dlg(m_mainWindow);
    dlg.setWindowTitle(tr("Controller Setup"));
    dlg.setModal(true);
    dlg.setMinimumWidth(460);

    auto* layout = new QVBoxLayout(&dlg);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(14);

    auto* title = new QLabel(tr("New Controller Detected"), &dlg);
    QFont tf = title->font();
    tf.setPointSize(tf.pointSize() + 3);
    tf.setBold(true);
    title->setFont(tf);
    layout->addWidget(title);

    auto* desc = new QLabel(
        tr("Detected \"%1\".\nChoose which button layout matches your controller:").arg(m_deviceName), &dlg);
    desc->setWordWrap(true);
    layout->addWidget(desc);

    auto* grid = new QGridLayout();
    grid->setSpacing(10);

    struct Option {
        QString label;
        QString iconPath;
        ControllerType type;
    };
    const QList<Option> options = {
        { tr("Xbox"), QStringLiteral(":/modern/controllers/xbox_a.svg"), ControllerType::Xbox },
        { tr("PlayStation"), QStringLiteral(":/modern/controllers/ps_cross.svg"), ControllerType::PlayStation },
        { tr("Nintendo"), QStringLiteral(":/modern/controllers/nin_a.svg"), ControllerType::Nintendo },
        { tr("Steam / Deck"), QStringLiteral(":/modern/controllers/xbox_x.svg"), ControllerType::Steam },
    };

    ControllerType chosen = m_type;
    for (int i = 0; i < options.size(); ++i) {
        const auto& opt = options[i];
        auto* btn = new QPushButton(QIcon(opt.iconPath), opt.label, &dlg);
        btn->setIconSize(QSize(24, 24));
        btn->setMinimumHeight(48);
        connect(btn, &QPushButton::clicked, &dlg, [&chosen, &dlg, t = opt.type] {
            chosen = t;
            dlg.accept();
        });
        grid->addWidget(btn, i / 2, i % 2);
    }
    layout->addLayout(grid);

    if (dlg.exec() == QDialog::Accepted) {
        m_type = chosen;
        QSettings cfg(QStringLiteral("PrismLauncher"), QStringLiteral("Controllers"));
        cfg.beginGroup(QStringLiteral("KnownControllers"));
        cfg.setValue(QString::fromUtf8(m_deviceName.toUtf8().toHex()), typeToString(chosen));
        refreshActionBar();
        if (m_mainWindow->controllerModeWidget())
            m_mainWindow->controllerModeWidget()->refreshAll();
    }

    m_onboardingOpen = false;
}

void ControllerManager::ensureBarCreated()
{
    if (m_promptBar || !m_mainWindow || !m_mainWindow->statusBar())
        return;

    m_promptBar = new QWidget(m_mainWindow);
    m_promptLayout = new QHBoxLayout(m_promptBar);
    m_promptLayout->setContentsMargins(6, 2, 6, 2);
    m_promptLayout->setSpacing(6);
    m_mainWindow->statusBar()->addPermanentWidget(m_promptBar, 1);
}

void ControllerManager::hideBar()
{
    if (m_promptBar)
        m_promptBar->hide();
}

void ControllerManager::refreshActionBar()
{
    if (m_type == ControllerType::None || !m_mainWindow) {
        hideBar();
        return;
    }

    ensureBarCreated();
    if (!m_promptBar || !m_promptLayout)
        return;

    while (QLayoutItem* item = m_promptLayout->takeAt(0)) {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }

    const auto icons = buttonIcons();
    auto addPill = [this](const QString& iconPath, const QString& text, auto onClick) {
        auto* btn = new QToolButton(m_promptBar);
        btn->setIcon(QIcon(iconPath));
        btn->setIconSize(QSize(18, 18));
        btn->setText(text);
        btn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        btn->setAutoRaise(true);
        btn->setFocusPolicy(Qt::NoFocus);
        connect(btn, &QToolButton::clicked, this, onClick);
        m_promptLayout->addWidget(btn);
    };

    addPill(icons.confirm, tr("Controller Mode"), [this] { m_mainWindow->setControllerMode(true); });
    m_promptLayout->addStretch();

    auto* changeTypeBtn = new QToolButton(m_promptBar);
    changeTypeBtn->setText(m_deviceName);
    changeTypeBtn->setToolTip(tr("Click to change controller button layout"));
    changeTypeBtn->setAutoRaise(true);
    changeTypeBtn->setFocusPolicy(Qt::NoFocus);
    connect(changeTypeBtn, &QToolButton::clicked, this, &ControllerManager::showControllerOnboarding);
    m_promptLayout->addWidget(changeTypeBtn);

    m_promptBar->show();
}

void ControllerManager::pollSdlEvents()
{
#ifdef Q_OS_LINUX
    if (!m_sdlInitialized)
        return;

    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
            case SDL_CONTROLLERDEVICEADDED:
                if (!m_controller)
                    openController(ev.cdevice.which);
                break;
            case SDL_CONTROLLERDEVICEREMOVED:
                if (m_controller && ev.cdevice.which == m_instanceId) {
                    closeController();
                    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
                        if (SDL_IsGameController(i)) {
                            openController(i);
                            break;
                        }
                    }
                }
                break;
            case SDL_CONTROLLERBUTTONDOWN:
                if (QApplication::activeWindow() && ev.cbutton.which == m_instanceId)
                    handleControllerButton(ev.cbutton.button, true);
                break;
            case SDL_CONTROLLERBUTTONUP:
                if (QApplication::activeWindow() && ev.cbutton.which == m_instanceId)
                    handleControllerButton(ev.cbutton.button, false);
                break;
            case SDL_CONTROLLERAXISMOTION:
                if (QApplication::activeWindow() && ev.caxis.which == m_instanceId)
                    handleControllerAxis(ev.caxis.axis, ev.caxis.value);
                break;
            default:
                break;
        }
    }
#endif
}

void ControllerManager::sendKey(Qt::Key key, Qt::KeyboardModifiers mods)
{
    QWidget* target = QApplication::focusWidget();
    if (!target)
        target = QApplication::activeWindow();
    if (!target)
        return;

    m_sendingSyntheticKey = true;
    QKeyEvent press(QEvent::KeyPress, key, mods);
    QKeyEvent release(QEvent::KeyRelease, key, mods);
    QApplication::sendEvent(target, &press);
    QApplication::sendEvent(target, &release);
    m_sendingSyntheticKey = false;
}

void ControllerManager::scrollFocusedView(int deltaY)
{
    QWidget* w = QApplication::focusWidget();
    while (w) {
        if (auto* area = qobject_cast<QAbstractScrollArea*>(w)) {
            if (auto* sb = area->verticalScrollBar()) {
                sb->setValue(sb->value() + deltaY * 48);
                return;
            }
        }
        w = w->parentWidget();
    }
    sendKey(deltaY < 0 ? Qt::Key_PageUp : Qt::Key_PageDown);
}

bool ControllerManager::eventFilter(QObject* watched, QEvent* event)
{
    const auto t = event->type();

    // Switch back to Desktop Mode automatically on real keyboard/mouse input
    if (!m_sendingSyntheticKey && m_mainWindow && m_mainWindow->isControllerMode() && m_modeSwitchTimer.elapsed() > 350 &&
        QApplication::activeModalWidget() == nullptr && QApplication::activePopupWidget() == nullptr) {
        if (t == QEvent::KeyPress || t == QEvent::MouseButtonPress || t == QEvent::Wheel || t == QEvent::MouseMove) {
            m_mainWindow->setControllerMode(false);
        }
    }

    // Apply controller-friendly UI + Hold to Close only when in Controller Mode
    if (t == QEvent::Show && m_mainWindow && m_mainWindow->isControllerMode()) {
        if (auto* win = qobject_cast<QWidget*>(watched)) {
            if (win != m_mainWindow && win->isWindow() &&
                (win->inherits("QDialog") || win->inherits("QMainWindow"))) {
                enhancePopupWindow(win);
            }
        }
    }
    return QObject::eventFilter(watched, event);
}

void ControllerManager::enhancePopupWindow(QWidget* win)
{
    if (!win || win->property("_prism_popup_enhanced").toBool() || qobject_cast<VirtualKeyboardDialog*>(win) ||
        qobject_cast<QMessageBox*>(win))
        return;
    win->setProperty("_prism_popup_enhanced", true);

    // Apply controller-friendly spacious sizing and high-visibility focus rings
    QString extraQss = QStringLiteral(
        "QPushButton { min-height: 38px; padding: 8px 18px; border-radius: 10px; font-size: 14px; } "
        "QPushButton:focus, QToolButton:focus, QCheckBox:focus, QRadioButton:focus, "
        "QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus, "
        "QListView:focus, QTreeView:focus, QTableView:focus { border: 2.5px solid #0A84FF; } "
        "QListView::item, QTreeView::item, QTableView::item { min-height: 34px; padding: 6px 10px; } "
        "QTabBar::tab { padding: 8px 16px; min-height: 30px; }");
    if (!win->styleSheet().contains(QStringLiteral("_prism_ctrl_styled"))) {
        win->setStyleSheet(win->styleSheet() + QStringLiteral("\n/* _prism_ctrl_styled */\n") + extraQss);
    }

    const bool noHoldClose = win->property("_prism_no_hold_close").toBool();

    if (auto* mb = qobject_cast<QMessageBox*>(win)) {
        if (auto* defBtn = mb->defaultButton()) {
            defBtn->setFocus(Qt::TabFocusReason);
        } else if (auto* box = mb->findChild<QDialogButtonBox*>()) {
            const auto btns = box->findChildren<QAbstractButton*>();
            if (!btns.isEmpty())
                btns.first()->setFocus(Qt::TabFocusReason);
        }
    }

    auto* footer = new QWidget(win);
    footer->setObjectName(QStringLiteral("_prism_popup_footer"));
    auto* fl = new QHBoxLayout(footer);
    fl->setContentsMargins(10, 6, 10, 6);
    fl->setSpacing(10);

    const auto icons = buttonIcons();
    auto addHint = [footer, fl](const QString& iconPath, const QString& label) {
        auto* iconLbl = new QLabel(footer);
        iconLbl->setPixmap(QIcon(iconPath).pixmap(18, 18));
        fl->addWidget(iconLbl);
        auto* textLbl = new QLabel(label, footer);
        textLbl->setStyleSheet(QStringLiteral("opacity: 0.85;"));
        fl->addWidget(textLbl);
    };
    addHint(icons.confirm, tr("Select"));
    addHint(icons.back, noHoldClose ? tr("Close") : tr("Back"));
    if (!noHoldClose) {
        addHint(icons.lb, tr("Prev"));
        addHint(icons.rb, tr("Next"));
    }
    fl->addStretch();

    if (!noHoldClose) {
        auto* closeHoldBtn = new HoldToQuitButton(tr("Hold to Close"), footer);
        closeHoldBtn->setIcon(QIcon(icons.back));
        closeHoldBtn->setIconSize(QSize(18, 18));
        closeHoldBtn->setFocusPolicy(Qt::StrongFocus);
        connect(closeHoldBtn, &HoldToQuitButton::holdConfirmed, win, &QWidget::close);
        win->setProperty("_prism_hold_close_btn", QVariant::fromValue<QObject*>(closeHoldBtn));
        fl->addWidget(closeHoldBtn);
    }

    if (auto* mw = qobject_cast<QMainWindow*>(win)) {
        if (auto* sb = mw->statusBar()) {
            sb->addPermanentWidget(footer, 1);
            sb->show();
            return;
        }
    }
    if (auto* boxLayout = qobject_cast<QBoxLayout*>(win->layout())) {
        boxLayout->addWidget(footer);
        return;
    }
    if (auto* gridLayout = qobject_cast<QGridLayout*>(win->layout())) {
        gridLayout->addWidget(footer, gridLayout->rowCount(), 0, 1, qMax(1, gridLayout->columnCount()));
        return;
    }
}

HoldToQuitButton* ControllerManager::activePopupHoldButton() const
{
    QWidget* aw = QApplication::activeModalWidget();
    if (!aw)
        aw = QApplication::activeWindow();
    if (!aw || aw == m_mainWindow)
        return nullptr;
    if (auto* vkd = qobject_cast<VirtualKeyboardDialog*>(aw))
        return vkd->holdCloseButton();
    return qobject_cast<HoldToQuitButton*>(aw->property("_prism_hold_close_btn").value<QObject*>());
}

void ControllerManager::openVirtualKeyboardForFocused()
{
    QPointer<QWidget> fw = QApplication::focusWidget();
    if (!fw)
        return;

    const auto icons = buttonIcons();
    QTimer::singleShot(0, this, [fw, icons] {
        if (!fw)
            return;
        if (auto* le = qobject_cast<QLineEdit*>(fw)) {
            if (le->isReadOnly())
                return;
            VirtualKeyboardDialog vkd(le->text(), icons, fw->window());
            if (vkd.exec() == QDialog::Accepted) {
                le->setText(vkd.text());
            }
        } else if (auto* te = qobject_cast<QTextEdit*>(fw)) {
            if (te->isReadOnly())
                return;
            VirtualKeyboardDialog vkd(te->toPlainText(), icons, fw->window());
            if (vkd.exec() == QDialog::Accepted) {
                te->setPlainText(vkd.text());
            }
        } else if (auto* pte = qobject_cast<QPlainTextEdit*>(fw)) {
            if (pte->isReadOnly())
                return;
            VirtualKeyboardDialog vkd(pte->toPlainText(), icons, fw->window());
            if (vkd.exec() == QDialog::Accepted) {
                pte->setPlainText(vkd.text());
            }
        }
    });
}

void ControllerManager::navigatePopup(int dx, int dy)
{
    QWidget* aw = QApplication::activeModalWidget();
    if (!aw)
        aw = QApplication::activeWindow();
    if (!aw || aw == m_mainWindow)
        return;

    if (auto* vkd = qobject_cast<VirtualKeyboardDialog*>(aw)) {
        vkd->moveSelection(dx, dy);
        return;
    }

    QWidget* fw = QApplication::focusWidget();
    if (!fw) {
        sendKey(Qt::Key_Tab);
        return;
    }

    // Detect PageContainer sidebar <-> content navigation (Settings, Accounts, Edit Instance)
    QWidget* pageContainer = fw;
    while (pageContainer && !pageContainer->inherits("PageContainer")) {
        pageContainer = pageContainer->parentWidget();
    }

    if (pageContainer && dx != 0) {
        auto* listView = pageContainer->findChild<QListView*>();
        auto* stack = pageContainer->findChild<QStackedWidget*>();
        if (listView && stack) {
            const bool inSidebar = (fw == listView || listView->isAncestorOf(fw));
            if (inSidebar && dx > 0) {
                if (QWidget* page = stack->currentWidget()) {
                    const auto children = page->findChildren<QWidget*>();
                    for (QWidget* c : children) {
                        if (c->isVisible() && c->isEnabled() && (c->focusPolicy() & Qt::TabFocus)) {
                            c->setFocus(Qt::TabFocusReason);
                            return;
                        }
                    }
                }
            } else if (!inSidebar && dx < 0) {
                // Only jump back to sidebar if not moving a slider/text cursor, or if at a button/checkbox/list
                if (!qobject_cast<QLineEdit*>(fw) && !qobject_cast<QAbstractSlider*>(fw)) {
                    listView->setFocus(Qt::TabFocusReason);
                    return;
                }
            }
        }
    }

    if (dy != 0) {
        if (qobject_cast<QAbstractItemView*>(fw) || qobject_cast<QComboBox*>(fw)) {
            sendKey(dy < 0 ? Qt::Key_Up : Qt::Key_Down);
        } else {
            sendKey(dy < 0 ? Qt::Key_Backtab : Qt::Key_Tab, dy < 0 ? Qt::ShiftModifier : Qt::NoModifier);
        }
    } else if (dx != 0) {
        if (qobject_cast<QLineEdit*>(fw) || qobject_cast<QAbstractSlider*>(fw) || qobject_cast<QTabBar*>(fw)) {
            sendKey(dx < 0 ? Qt::Key_Left : Qt::Key_Right);
        } else {
            sendKey(dx < 0 ? Qt::Key_Backtab : Qt::Key_Tab, dx < 0 ? Qt::ShiftModifier : Qt::NoModifier);
        }
    }
}

void ControllerManager::handleControllerButton(int button, bool pressed)
{
#ifdef Q_OS_LINUX
    if (!pressed) {
        if (button == SDL_CONTROLLER_BUTTON_A) {
            if (auto* holdBtn = qobject_cast<HoldToQuitButton*>(QApplication::focusWidget())) {
                holdBtn->cancelHold();
            }
        } else if (button == SDL_CONTROLLER_BUTTON_B) {
            if (m_activeHoldBtn) {
                m_activeHoldBtn->cancelHold();
                m_activeHoldBtn.clear();
            }
        }
        return;
    }

    const bool inSubWindow =
        QApplication::activeModalWidget() != nullptr || QApplication::activePopupWidget() != nullptr || QApplication::activeWindow() != m_mainWindow;

    if (!inSubWindow && m_mainWindow) {
        if (!m_mainWindow->isControllerMode()) {
            m_modeSwitchTimer.restart();
            m_mainWindow->setControllerMode(true);
            return;
        }
        if (auto* cm = m_mainWindow->controllerModeWidget()) {
            switch (button) {
                case SDL_CONTROLLER_BUTTON_A:
                    cm->handleConfirm();
                    return;
                case SDL_CONTROLLER_BUTTON_B:
                    if (cm->isOverlayOpen()) {
                        cm->handleBack();
                    } else if (auto* qb = cm->quitButton()) {
                        m_activeHoldBtn = qb;
                        qb->startHold();
                    }
                    return;
                case SDL_CONTROLLER_BUTTON_X:
                    cm->handleEdit();
                    return;
                case SDL_CONTROLLER_BUTTON_Y:
                    cm->handleSteamToggle();
                    return;
                case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                    cm->handleNewInstance();
                    return;
                case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                    cm->handleMoreActions();
                    return;
                case SDL_CONTROLLER_BUTTON_BACK:
                    cm->handleAccounts();
                    return;
                case SDL_CONTROLLER_BUTTON_START:
                    cm->handleSettings();
                    return;
                case SDL_CONTROLLER_BUTTON_DPAD_UP:
                    cm->navigateGrid(0, -1);
                    return;
                case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                    cm->navigateGrid(0, 1);
                    return;
                case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                    cm->navigateGrid(-1, 0);
                    return;
                case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                    cm->navigateGrid(1, 0);
                    return;
                default:
                    return;
            }
        }
    }

    // Virtual Keyboard handling
    if (auto* vkd = qobject_cast<VirtualKeyboardDialog*>(QApplication::activeModalWidget())) {
        switch (button) {
            case SDL_CONTROLLER_BUTTON_A:
                vkd->pressSelectedKey();
                return;
            case SDL_CONTROLLER_BUTTON_B:
                if (auto* hc = activePopupHoldButton()) {
                    m_activeHoldBtn = hc;
                    hc->startHold();
                }
                return;
            case SDL_CONTROLLER_BUTTON_X:
                vkd->backspace();
                return;
            case SDL_CONTROLLER_BUTTON_Y:
                vkd->insertSpace();
                return;
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                vkd->toggleShift();
                return;
            case SDL_CONTROLLER_BUTTON_START:
                vkd->accept();
                return;
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                vkd->moveSelection(0, -1);
                return;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                vkd->moveSelection(0, 1);
                return;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                vkd->moveSelection(-1, 0);
                return;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                vkd->moveSelection(1, 0);
                return;
            default:
                return;
        }
    }

    // Modal dialog / popup window navigation
    switch (button) {
        case SDL_CONTROLLER_BUTTON_A:
            if (auto* holdBtn = qobject_cast<HoldToQuitButton*>(QApplication::focusWidget())) {
                holdBtn->startHold();
            } else if (qobject_cast<QLineEdit*>(QApplication::focusWidget()) ||
                       qobject_cast<QTextEdit*>(QApplication::focusWidget()) ||
                       qobject_cast<QPlainTextEdit*>(QApplication::focusWidget())) {
                openVirtualKeyboardForFocused();
            } else if (auto* btn = qobject_cast<QAbstractButton*>(QApplication::focusWidget())) {
                btn->click();
            } else {
                sendKey(Qt::Key_Return);
            }
            break;
        case SDL_CONTROLLER_BUTTON_B:
            if (QApplication::activePopupWidget()) {
                sendKey(Qt::Key_Escape);
            } else {
                QWidget* aw = QApplication::activeModalWidget();
                if (!aw)
                    aw = QApplication::activeWindow();
                if (aw && aw != m_mainWindow && aw->property("_prism_no_hold_close").toBool()) {
                    sendKey(Qt::Key_Escape);
                    break;
                }
                if (aw && aw != m_mainWindow && !aw->property("_prism_popup_enhanced").toBool())
                    enhancePopupWindow(aw);

                if (auto* holdClose = activePopupHoldButton()) {
                    m_activeHoldBtn = holdClose;
                    holdClose->startHold();
                } else {
                    sendKey(Qt::Key_Escape);
                }
            }
            break;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
            sendKey(Qt::Key_Backtab, Qt::ShiftModifier);
            break;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
            sendKey(Qt::Key_Tab);
            break;
        case SDL_CONTROLLER_BUTTON_DPAD_UP:
            navigatePopup(0, -1);
            break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
            navigatePopup(0, 1);
            break;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
            navigatePopup(-1, 0);
            break;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
            navigatePopup(1, 0);
            break;
        default:
            break;
    }
#else
    Q_UNUSED(button);
    Q_UNUSED(pressed);
#endif
}

void ControllerManager::handleControllerAxis(int axis, int value)
{
#ifdef Q_OS_LINUX
    if (axis < 0 || axis >= static_cast<int>(m_axisDir.size()))
        return;

    constexpr int deadzone = 16000;
    int dir = 0;
    if (value > deadzone)
        dir = 1;
    else if (value < -deadzone)
        dir = -1;

    if (dir == m_axisDir[axis] && m_axisTimer.elapsed() < 160)
        return;

    m_axisDir[axis] = dir;
    if (dir == 0)
        return;

    m_axisTimer.restart();

    const bool inSubWindow =
        QApplication::activeModalWidget() != nullptr || QApplication::activePopupWidget() != nullptr || QApplication::activeWindow() != m_mainWindow;

    if (!inSubWindow && m_mainWindow) {
        if (!m_mainWindow->isControllerMode()) {
            m_modeSwitchTimer.restart();
            m_mainWindow->setControllerMode(true);
        }
        if (auto* cm = m_mainWindow->controllerModeWidget()) {
            if (axis == SDL_CONTROLLER_AXIS_LEFTX)
                cm->navigateGrid(dir, 0);
            else if (axis == SDL_CONTROLLER_AXIS_LEFTY)
                cm->navigateGrid(0, dir);
            else if (axis == SDL_CONTROLLER_AXIS_RIGHTY)
                cm->scrollGrid(dir);
            return;
        }
    }

    if (axis == SDL_CONTROLLER_AXIS_LEFTX)
        navigatePopup(dir, 0);
    else if (axis == SDL_CONTROLLER_AXIS_LEFTY)
        navigatePopup(0, dir);
    else if (axis == SDL_CONTROLLER_AXIS_RIGHTY)
        scrollFocusedView(dir);
#else
    Q_UNUSED(axis);
    Q_UNUSED(value);
#endif
}
