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
#include "HoldToQuitButton.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

HoldToQuitButton::HoldToQuitButton(const QString& label, QWidget* parent) : QPushButton(label, parent), m_baseLabel(label)
{
    setToolTip(tr("Press and hold for 1 second to confirm"));
    setStyleSheet(QStringLiteral(
        "QPushButton { background-color: rgba(239, 68, 68, 0.16); border: 1.5px solid rgba(239, 68, 68, 0.55); "
        "color: #FCA5A5; border-radius: 8px; padding: 6px 14px; font-weight: 600; } "
        "QPushButton:hover { background-color: rgba(239, 68, 68, 0.25); } "
        "QPushButton:focus { border: 2px solid #EF4444; }"));

    connect(&m_timer, &QTimer::timeout, this, &HoldToQuitButton::updateProgress);
    m_timer.setInterval(16);
}

void HoldToQuitButton::startHold()
{
    if (m_holding)
        return;
    m_holding = true;
    m_progress = 0.0;
    m_elapsed.start();
    m_timer.start();
    setText(tr("Holding..."));
    update();
}

void HoldToQuitButton::cancelHold()
{
    if (!m_holding)
        return;
    m_holding = false;
    m_timer.stop();
    m_progress = 0.0;
    setText(m_baseLabel);
    update();
}

void HoldToQuitButton::updateProgress()
{
    if (!m_holding)
        return;

    m_progress = qMin(1.0, static_cast<qreal>(m_elapsed.elapsed()) / static_cast<qreal>(m_holdDurationMs));
    update();

    if (m_progress >= 1.0) {
        m_holding = false;
        m_timer.stop();
        m_progress = 0.0;
        setText(m_baseLabel);
        update();
        emit holdConfirmed();
    }
}

void HoldToQuitButton::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        startHold();
        event->accept();
        return;
    }
    QPushButton::mousePressEvent(event);
}

void HoldToQuitButton::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        cancelHold();
        event->accept();
        return;
    }
    QPushButton::mouseReleaseEvent(event);
}

void HoldToQuitButton::keyPressEvent(QKeyEvent* event)
{
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Space) && !event->isAutoRepeat()) {
        startHold();
        event->accept();
        return;
    }
    QPushButton::keyPressEvent(event);
}

void HoldToQuitButton::keyReleaseEvent(QKeyEvent* event)
{
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Space) && !event->isAutoRepeat()) {
        cancelHold();
        event->accept();
        return;
    }
    QPushButton::keyReleaseEvent(event);
}

void HoldToQuitButton::paintEvent(QPaintEvent* event)
{
    QPushButton::paintEvent(event);
    if (m_progress > 0.0) {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        QPainterPath clip;
        clip.addRoundedRect(rect().adjusted(1, 1, -1, -1), 7, 7);
        painter.setClipPath(clip);
        QRectF fillRect(0, 0, width() * m_progress, height());
        painter.fillRect(fillRect, QColor(239, 68, 68, 125));
    }
}
