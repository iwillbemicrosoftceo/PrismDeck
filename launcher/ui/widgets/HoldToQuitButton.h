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
#include <QPushButton>
#include <QTimer>

class HoldToQuitButton : public QPushButton {
    Q_OBJECT

   public:
    explicit HoldToQuitButton(const QString& label = tr("Hold to Quit"), QWidget* parent = nullptr);

    void setHoldDurationMs(int ms) { m_holdDurationMs = ms; }

   public slots:
    void startHold();
    void cancelHold();

   signals:
    void holdConfirmed();

   protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

   private slots:
    void updateProgress();

   private:
    QString m_baseLabel;
    int m_holdDurationMs = 1000;
    qreal m_progress = 0.0;
    bool m_holding = false;
    QTimer m_timer;
    QElapsedTimer m_elapsed;
};
