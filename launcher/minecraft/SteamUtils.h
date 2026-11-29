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

#include <QString>
#include <QStringList>
#include <QWidget>

namespace SteamUtils {

/// Returns all detected Steam userdata/<id>/config directory paths.
QStringList findSteamUserConfigDirs();

/// Returns true if the given instance is currently registered in at least one Steam shortcuts.vdf.
bool isInstanceInSteam(const BaseInstance* instance);

/// Adds the given instance to Steam's shortcuts.vdf across all detected Steam user configs.
/// Shows an error or success dialog (prompting to restart Steam) if parent is provided.
bool addInstanceToSteam(BaseInstance* instance, QWidget* parent = nullptr);

/// Removes the given instance from Steam's shortcuts.vdf across all detected Steam user configs.
/// Shows an error or success dialog (prompting to restart Steam) if parent is provided.
bool removeInstanceFromSteam(BaseInstance* instance, QWidget* parent = nullptr);

/// Toggles the given instance in Steam (adds if absent, removes if present).
bool toggleInstanceInSteam(BaseInstance* instance, QWidget* parent = nullptr);

/// Returns true if the Steam client process appears to be running.
bool isSteamRunning();

/// Requests Steam to shut down cleanly and relaunch.
void restartSteam();

}  // namespace SteamUtils
