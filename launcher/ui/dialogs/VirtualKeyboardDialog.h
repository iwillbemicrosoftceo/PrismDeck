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

#include "ui/ControllerManager.h"

#include <QDialog>
#include <QList>
#include <QString>

class HoldToQuitButton;
class QGridLayout;
class QLineEdit;
class QPushButton;

class VirtualKeyboardDialog : public QDialog {
    Q_OBJECT

   public:
    explicit VirtualKeyboardDialog(const QString& initialText, const ControllerManager::ButtonIcons& icons, QWidget* parent = nullptr);

    QString text() const;
    HoldToQuitButton* holdCloseButton() const { return m_holdCloseBtn; }

    void moveSelection(int dx, int dy);
    void pressSelectedKey();
    void backspace();
    void insertSpace();
    void toggleShift();

   private:
    void buildKeys();
    void updateSelectionVisual();

    QLineEdit* m_preview = nullptr;
    QGridLayout* m_grid = nullptr;
    HoldToQuitButton* m_holdCloseBtn = nullptr;
    ControllerManager::ButtonIcons m_icons;
    QList<QList<QPushButton*>> m_rows;
    int m_row = 1;
    int m_col = 0;
    bool m_shift = false;
};
