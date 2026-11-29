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

#include "BaseInstance.h"
#include "ui/ControllerManager.h"

#include <QList>
#include <QWidget>

class MainWindow;
class QGridLayout;
class QHBoxLayout;
class QLabel;
class QListWidget;
class QPushButton;
class QScrollArea;
class QStackedWidget;
class QToolButton;
class HoldToQuitButton;

class ControllerModeWidget : public QWidget {
    Q_OBJECT

   public:
    explicit ControllerModeWidget(MainWindow* mainWindow, ControllerManager* controller, QWidget* parent = nullptr);

    void refreshAll();
    void refreshInstances();
    void refreshAccount();
    void refreshFooter();

    // Controller navigation entrypoints
    void navigateGrid(int dx, int dy);
    void scrollGrid(int deltaY);
    void handleConfirm();
    void handleBack();
    void handleEdit();
    void handleSteamToggle();
    void handleNewInstance();
    void handleMoreActions();
    void handleAccounts();
    void handleSettings();

    bool isOverlayOpen() const;
    HoldToQuitButton* quitButton() const { return m_quitBtn; }

   signals:
    void desktopModeRequested();

   protected:
    void resizeEvent(QResizeEvent* event) override;

   private:
    enum class OverlayMode { None, Actions, Accounts };

    void rebuildGridLayout();
    void selectIndex(int index);
    void openActionsOverlay();
    void openAccountsOverlay();
    void closeOverlay();
    void executeSelectedOverlayItem();
    int gridColumns() const;

    MainWindow* m_mainWindow = nullptr;
    ControllerManager* m_controller = nullptr;

    QToolButton* m_accountBtn = nullptr;
    QToolButton* m_controllerBtn = nullptr;
    QToolButton* m_settingsBtn = nullptr;
    QToolButton* m_desktopBtn = nullptr;
    HoldToQuitButton* m_quitBtn = nullptr;

    QStackedWidget* m_bodyStack = nullptr;
    QScrollArea* m_scrollArea = nullptr;
    QWidget* m_gridContainer = nullptr;
    QGridLayout* m_gridLayout = nullptr;

    QWidget* m_overlayContainer = nullptr;
    QLabel* m_overlayTitle = nullptr;
    QListWidget* m_overlayList = nullptr;
    OverlayMode m_overlayMode = OverlayMode::None;

    QHBoxLayout* m_footerLayout = nullptr;
    QWidget* m_footerBar = nullptr;

    QList<BaseInstance*> m_instances;
    QList<QWidget*> m_cards;
    int m_selectedIndex = 0;
};
