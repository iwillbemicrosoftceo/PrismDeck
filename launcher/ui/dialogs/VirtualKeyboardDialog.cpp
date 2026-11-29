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
#include "VirtualKeyboardDialog.h"

#include "ui/widgets/HoldToQuitButton.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

VirtualKeyboardDialog::VirtualKeyboardDialog(const QString& initialText, const ControllerManager::ButtonIcons& icons, QWidget* parent)
    : QDialog(parent), m_icons(icons)
{
    setWindowTitle(tr("On-Screen Keyboard"));
    setModal(true);
    setMinimumWidth(680);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 18, 18, 14);
    root->setSpacing(12);

    m_preview = new QLineEdit(initialText, this);
    m_preview->setMinimumHeight(44);
    QFont pf = m_preview->font();
    pf.setPointSize(pf.pointSize() + 3);
    m_preview->setFont(pf);
    m_preview->setFocusPolicy(Qt::NoFocus);
    root->addWidget(m_preview);

    m_grid = new QGridLayout();
    m_grid->setSpacing(6);
    root->addLayout(m_grid);

    auto* footer = new QHBoxLayout();
    footer->setSpacing(8);
    auto addHint = [this, footer](const QString& iconPath, const QString& label) {
        auto* iconLbl = new QLabel(this);
        iconLbl->setPixmap(QIcon(iconPath).pixmap(18, 18));
        footer->addWidget(iconLbl);
        auto* textLbl = new QLabel(label, this);
        textLbl->setStyleSheet(QStringLiteral("opacity: 0.82; margin-right: 6px;"));
        footer->addWidget(textLbl);
    };
    addHint(m_icons.confirm, tr("Type"));
    addHint(m_icons.edit, tr("Backspace"));
    addHint(m_icons.steam, tr("Space"));
    addHint(m_icons.lb, tr("Shift"));
    addHint(m_icons.start, tr("Done"));
    footer->addStretch();

    m_holdCloseBtn = new HoldToQuitButton(tr("Hold to Close"), this);
    m_holdCloseBtn->setIcon(QIcon(m_icons.back));
    m_holdCloseBtn->setIconSize(QSize(18, 18));
    m_holdCloseBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_holdCloseBtn, &HoldToQuitButton::holdConfirmed, this, &QDialog::reject);
    footer->addWidget(m_holdCloseBtn);
    root->addLayout(footer);

    buildKeys();
    updateSelectionVisual();
}

QString VirtualKeyboardDialog::text() const
{
    return m_preview->text();
}

void VirtualKeyboardDialog::buildKeys()
{
    while (QLayoutItem* item = m_grid->takeAt(0)) {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }
    m_rows.clear();

    const QList<QStringList> layout = {
        { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "=" },
        m_shift ? QStringList{ "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "[", "]" }
                : QStringList{ "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "[", "]" },
        m_shift ? QStringList{ "A", "S", "D", "F", "G", "H", "J", "K", "L", ";", "'", "\\" }
                : QStringList{ "a", "s", "d", "f", "g", "h", "j", "k", "l", ";", "'", "\\" },
        m_shift ? QStringList{ "Z", "X", "C", "V", "B", "N", "M", ",", ".", "/", "_", ":" }
                : QStringList{ "z", "x", "c", "v", "b", "n", "m", ",", ".", "/", "_", ":" },
    };

    for (int r = 0; r < layout.size(); ++r) {
        QList<QPushButton*> rowBtns;
        for (int c = 0; c < layout[r].size(); ++c) {
            const QString ch = layout[r][c];
            auto* btn = new QPushButton(ch, this);
            btn->setMinimumSize(46, 44);
            btn->setFocusPolicy(Qt::NoFocus);
            connect(btn, &QPushButton::clicked, this, [this, ch] { m_preview->insert(ch); });
            m_grid->addWidget(btn, r, c);
            rowBtns.append(btn);
        }
        m_rows.append(rowBtns);
    }

    QList<QPushButton*> actionRow;
    auto addActionKey = [this, &actionRow](const QString& iconPath, const QString& label, int col, int span, auto onClick) {
        auto* btn = new QPushButton(label, this);
        if (!iconPath.isEmpty()) {
            btn->setIcon(QIcon(iconPath));
            btn->setIconSize(QSize(18, 18));
        }
        btn->setMinimumHeight(44);
        btn->setFocusPolicy(Qt::NoFocus);
        connect(btn, &QPushButton::clicked, this, onClick);
        m_grid->addWidget(btn, 4, col, 1, span);
        for (int i = 0; i < span; ++i)
            actionRow.append(btn);
    };

    addActionKey(m_icons.lb, m_shift ? tr("Shift (ON)") : tr("Shift"), 0, 2, [this] { toggleShift(); });
    addActionKey(m_icons.steam, tr("Space"), 2, 4, [this] { insertSpace(); });
    addActionKey(m_icons.edit, tr("Backspace"), 6, 2, [this] { backspace(); });
    addActionKey(QString(), tr("Clear"), 8, 2, [this] { m_preview->clear(); });
    addActionKey(m_icons.start, tr("Done"), 10, 2, [this] { accept(); });
    actionRow.last()->setDefault(true);

    m_rows.append(actionRow);
}

void VirtualKeyboardDialog::updateSelectionVisual()
{
    QPushButton* selected =
        (m_row >= 0 && m_row < m_rows.size() && m_col >= 0 && m_col < m_rows[m_row].size()) ? m_rows[m_row][m_col] : nullptr;

    for (int r = 0; r < m_rows.size(); ++r) {
        for (int c = 0; c < m_rows[r].size(); ++c) {
            QPushButton* btn = m_rows[r][c];
            if (btn == selected) {
                btn->setStyleSheet(QStringLiteral(
                    "QPushButton { border: 2.5px solid #0A84FF; background-color: rgba(10, 132, 255, 0.30); "
                    "border-radius: 8px; font-weight: 700; padding: 4px; }"));
            } else {
                btn->setStyleSheet(QStringLiteral("QPushButton { border-radius: 8px; padding: 4px; }"));
            }
        }
    }
}

void VirtualKeyboardDialog::moveSelection(int dx, int dy)
{
    if (m_rows.isEmpty())
        return;

    m_row = (m_row + dy + m_rows.size()) % m_rows.size();
    const int cols = m_rows[m_row].size();
    if (cols == 0)
        return;

    if (dx != 0) {
        QPushButton* startBtn = m_rows[m_row][qBound(0, m_col, cols - 1)];
        int nextCol = m_col;
        for (int step = 0; step < cols; ++step) {
            nextCol = (nextCol + dx + cols) % cols;
            if (m_rows[m_row][nextCol] != startBtn)
                break;
        }
        m_col = nextCol;
    } else {
        m_col = qBound(0, m_col, cols - 1);
    }
    updateSelectionVisual();
}

void VirtualKeyboardDialog::pressSelectedKey()
{
    if (m_row >= 0 && m_row < m_rows.size() && m_col >= 0 && m_col < m_rows[m_row].size()) {
        m_rows[m_row][m_col]->click();
    }
}

void VirtualKeyboardDialog::backspace()
{
    m_preview->backspace();
}

void VirtualKeyboardDialog::insertSpace()
{
    m_preview->insert(QStringLiteral(" "));
}

void VirtualKeyboardDialog::toggleShift()
{
    m_shift = !m_shift;
    buildKeys();
    updateSelectionVisual();
}
