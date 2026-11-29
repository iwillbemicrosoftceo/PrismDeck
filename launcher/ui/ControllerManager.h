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
#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <array>

class MainWindow;
class QWidget;
class QHBoxLayout;
class HoldToQuitButton;
struct _SDL_GameController;

class ControllerManager : public QObject {
    Q_OBJECT

   public:
    enum class ControllerType {
        None,
        Xbox,
        PlayStation,
        Nintendo,
        Steam,
    };

    struct ButtonIcons {
        QString confirm;
        QString back;
        QString edit;
        QString steam;
        QString lb;
        QString rb;
        QString select;
        QString start;
    };

    explicit ControllerManager(MainWindow* mainWindow, QObject* parent = nullptr);
    ~ControllerManager() override;

    ControllerType controllerType() const { return m_type; }
    QString controllerName() const { return m_deviceName; }
    ButtonIcons buttonIcons() const;

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

   public slots:
    void refreshActionBar();
    void showControllerOnboarding();

   private slots:
    void pollSdlEvents();

   private:
    void openController(int deviceIndex);
    void closeController();
    void handleControllerButton(int button, bool pressed);
    void handleControllerAxis(int axis, int value);
    void enhancePopupWindow(QWidget* win);
    void sendKey(Qt::Key key, Qt::KeyboardModifiers mods = Qt::NoModifier);
    void scrollFocusedView(int deltaY);
    void navigatePopup(int dx, int dy);
    void openVirtualKeyboardForFocused();
    HoldToQuitButton* activePopupHoldButton() const;
    void ensureBarCreated();
    void hideBar();

    MainWindow* m_mainWindow = nullptr;
#ifdef Q_OS_LINUX
    _SDL_GameController* m_controller = nullptr;
    QTimer m_pollTimer;
    QElapsedTimer m_axisTimer;
    std::array<int, 8> m_axisDir{};
    bool m_sdlInitialized = false;
#endif
    int m_instanceId = -1;
    QElapsedTimer m_modeSwitchTimer;
    ControllerType m_type = ControllerType::None;
    QString m_deviceName;
    QWidget* m_promptBar = nullptr;
    QHBoxLayout* m_promptLayout = nullptr;
    QPointer<HoldToQuitButton> m_activeHoldBtn;
    bool m_onboardingOpen = false;
    bool m_sendingSyntheticKey = false;
};
