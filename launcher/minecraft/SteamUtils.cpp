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

#include "SteamUtils.h"

#include "Application.h"
#include "BuildConfig.h"
#include "DesktopServices.h"
#include "FileSystem.h"
#include "icons/IconList.h"

#include <QApplication>
#include <QByteArray>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPair>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QtEndian>
#include <QVBoxLayout>

namespace SteamUtils {

namespace {

enum class VdfType : quint8 {
    Map = 0x00,
    String = 0x01,
    Int32 = 0x02,
    Float32 = 0x03,
    Pointer = 0x04,
    WideString = 0x05,
    Color = 0x06,
    UInt64 = 0x07,
    End = 0x08,
};

struct VdfValue {
    VdfType type = VdfType::Map;
    QString strVal;
    qint32 intVal = 0;
    quint64 uint64Val = 0;
    QByteArray raw4;  // For Float32, Pointer, Color, or WideString raw bytes
    QList<QPair<QString, VdfValue>> mapVal;

    VdfValue* find(const QString& key, Qt::CaseSensitivity cs = Qt::CaseInsensitive)
    {
        for (auto& pair : mapVal) {
            if (QString::compare(pair.first, key, cs) == 0)
                return &pair.second;
        }
        return nullptr;
    }

    const VdfValue* find(const QString& key, Qt::CaseSensitivity cs = Qt::CaseInsensitive) const
    {
        for (const auto& pair : mapVal) {
            if (QString::compare(pair.first, key, cs) == 0)
                return &pair.second;
        }
        return nullptr;
    }

    void set(const QString& key, const VdfValue& value)
    {
        for (auto& pair : mapVal) {
            if (QString::compare(pair.first, key, Qt::CaseInsensitive) == 0) {
                pair.second = value;
                return;
            }
        }
        mapVal.append({ key, value });
    }
};

VdfValue makeString(const QString& val)
{
    VdfValue v;
    v.type = VdfType::String;
    v.strVal = val;
    return v;
}

VdfValue makeInt32(qint32 val)
{
    VdfValue v;
    v.type = VdfType::Int32;
    v.intVal = val;
    return v;
}

VdfValue makeMap(QList<QPair<QString, VdfValue>> entries = {})
{
    VdfValue v;
    v.type = VdfType::Map;
    v.mapVal = std::move(entries);
    return v;
}

bool readCString(const QByteArray& data, int& pos, QString& out)
{
    int end = data.indexOf('\0', pos);
    if (end < 0)
        return false;
    out = QString::fromUtf8(data.constData() + pos, end - pos);
    pos = end + 1;
    return true;
}

bool parseVdfMap(const QByteArray& data, int& pos, VdfValue& outMap)
{
    outMap = makeMap();
    while (pos < data.size()) {
        auto type = static_cast<VdfType>(static_cast<quint8>(data.at(pos++)));
        if (type == VdfType::End)
            return true;

        QString key;
        if (!readCString(data, pos, key))
            return false;

        VdfValue val;
        val.type = type;
        switch (type) {
            case VdfType::Map:
                if (!parseVdfMap(data, pos, val))
                    return false;
                break;
            case VdfType::String:
                if (!readCString(data, pos, val.strVal))
                    return false;
                break;
            case VdfType::Int32:
                if (pos + 4 > data.size())
                    return false;
                val.intVal = qFromLittleEndian<qint32>(reinterpret_cast<const uchar*>(data.constData() + pos));
                pos += 4;
                break;
            case VdfType::Float32:
            case VdfType::Pointer:
            case VdfType::Color:
                if (pos + 4 > data.size())
                    return false;
                val.raw4 = data.mid(pos, 4);
                pos += 4;
                break;
            case VdfType::WideString: {
                int start = pos;
                while (pos + 1 < data.size() && (data.at(pos) != '\0' || data.at(pos + 1) != '\0')) {
                    pos += 2;
                }
                if (pos + 1 >= data.size())
                    return false;
                pos += 2;
                val.raw4 = data.mid(start, pos - start);
                break;
            }
            case VdfType::UInt64:
                if (pos + 8 > data.size())
                    return false;
                val.uint64Val = qFromLittleEndian<quint64>(reinterpret_cast<const uchar*>(data.constData() + pos));
                pos += 8;
                break;
            case VdfType::End:
                return true;
        }
        outMap.mapVal.append({ key, val });
    }
    return true;
}

void writeCString(QByteArray& out, const QString& str)
{
    out.append(str.toUtf8());
    out.append('\0');
}

void serializeVdfMap(QByteArray& out, const VdfValue& mapVal)
{
    for (const auto& pair : mapVal.mapVal) {
        const QString& key = pair.first;
        const VdfValue& val = pair.second;
        out.append(static_cast<char>(val.type));
        writeCString(out, key);

        switch (val.type) {
            case VdfType::Map:
                serializeVdfMap(out, val);
                break;
            case VdfType::String:
                writeCString(out, val.strVal);
                break;
            case VdfType::Int32: {
                char buf[4];
                qToLittleEndian(val.intVal, reinterpret_cast<uchar*>(buf));
                out.append(buf, 4);
                break;
            }
            case VdfType::Float32:
            case VdfType::Pointer:
            case VdfType::Color:
                out.append(val.raw4.leftJustified(4, '\0', true));
                break;
            case VdfType::WideString:
                out.append(val.raw4);
                break;
            case VdfType::UInt64: {
                char buf[8];
                qToLittleEndian(val.uint64Val, reinterpret_cast<uchar*>(buf));
                out.append(buf, 8);
                break;
            }
            case VdfType::End:
                break;
        }
    }
    out.append(static_cast<char>(VdfType::End));
}

bool loadShortcutsVdf(const QString& path, VdfValue& root)
{
    QFile file(path);
    if (!file.exists()) {
        root = makeMap({ { QStringLiteral("shortcuts"), makeMap() } });
        return true;
    }
    if (!file.open(QIODevice::ReadOnly))
        return false;

    QByteArray data = file.readAll();
    file.close();

    if (data.isEmpty()) {
        root = makeMap({ { QStringLiteral("shortcuts"), makeMap() } });
        return true;
    }

    int pos = 0;
    if (!parseVdfMap(data, pos, root))
        return false;

    if (!root.find(QStringLiteral("shortcuts"))) {
        root.set(QStringLiteral("shortcuts"), makeMap());
    }
    return true;
}

bool saveShortcutsVdf(const QString& path, const VdfValue& root)
{
    QFileInfo fi(path);
    QDir().mkpath(fi.absolutePath());

    QByteArray out;
    serializeVdfMap(out, root);

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    bool ok = file.write(out) == out.size();
    file.close();
    return ok;
}

quint32 crc32(const QByteArray& bytes)
{
    quint32 crc = 0xFFFFFFFFu;
    for (unsigned char b : bytes) {
        crc ^= b;
        for (int i = 0; i < 8; ++i) {
            if (crc & 1u)
                crc = (crc >> 1) ^ 0xEDB88320u;
            else
                crc >>= 1;
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

quint32 computeSteamShortcutAppId(const QString& exe, const QString& appName)
{
    QByteArray input = (exe + appName).toUtf8();
    return crc32(input) | 0x80000000u;
}

bool entryMatchesInstance(const VdfValue& entry, const BaseInstance* instance)
{
    if (!instance)
        return false;
    const VdfValue* launchOpts = entry.find(QStringLiteral("LaunchOptions"));
    if (!launchOpts)
        return false;
    const QString opts = launchOpts->strVal;
    return opts.contains(QStringLiteral("--launch")) && opts.contains(instance->uuid());
}

void reindexShortcuts(VdfValue& shortcutsMap)
{
    QList<QPair<QString, VdfValue>> reindexed;
    reindexed.reserve(shortcutsMap.mapVal.size());
    int idx = 0;
    for (const auto& pair : shortcutsMap.mapVal) {
        reindexed.append({ QString::number(idx++), pair.second });
    }
    shortcutsMap.mapVal = std::move(reindexed);
}

bool resolveLauncherCommand(BaseInstance* instance, QString& outExe, QString& outStartDir, QString& outLaunchOptions, QWidget* parent)
{
    QString appPath = QApplication::applicationFilePath();
    QStringList args;

#if defined(Q_OS_LINUX) || defined(Q_OS_FREEBSD) || defined(Q_OS_OPENBSD)
    if (appPath.startsWith(QStringLiteral("/tmp/.mount_"))) {
        appPath = QProcessEnvironment::systemEnvironment().value(QStringLiteral("APPIMAGE"));
        if (appPath.isEmpty()) {
            if (parent) {
                QMessageBox::critical(
                    parent, QObject::tr("Add to Steam"),
                    QObject::tr("Launcher is running as misconfigured AppImage ($APPIMAGE environment variable is missing)."));
            }
            return false;
        }
        if (appPath.endsWith('/'))
            appPath.chop(1);
    }

    if (DesktopServices::isFlatpak()) {
        appPath = QStringLiteral("/usr/bin/flatpak");
        args << QStringLiteral("run") << BuildConfig.LAUNCHER_APPID;
    }
#endif

    args << QStringLiteral("--launch") << QStringLiteral("\"%1\"").arg(instance->uuid()) << QStringLiteral("--show-console");

    outExe = QStringLiteral("\"%1\"").arg(appPath);
    outStartDir = QStringLiteral("\"%1\"").arg(QFileInfo(appPath).absolutePath());
    outLaunchOptions = args.join(' ');
    return true;
}

QString exportInstanceIconPng(BaseInstance* instance)
{
    auto icon = APPLICATION->icons()->icon(instance->iconKey());
    if (!icon) {
        icon = APPLICATION->icons()->icon(QStringLiteral("grass"));
    }
    if (!icon)
        return {};

    QString iconPath = FS::PathCombine(instance->instanceRoot(), QStringLiteral("icon.png"));
    QFile iconFile(iconPath);
    if (!iconFile.open(QFile::WriteOnly))
        return {};

    bool ok = icon->icon().pixmap(256, 256).save(&iconFile, "PNG");
    iconFile.close();
    if (!ok) {
        iconFile.remove();
        return {};
    }
    return iconPath;
}

void showRestartSteamDialog(QWidget* parent, const QString& title, const QString& text)
{
    if (!parent)
        return;

    QDialog dlg(parent);
    dlg.setProperty("_prism_no_hold_close", true);
    dlg.setWindowTitle(title);
    dlg.setModal(true);
    dlg.setMinimumWidth(420);

    auto* root = new QVBoxLayout(&dlg);
    root->setContentsMargins(20, 20, 20, 16);
    root->setSpacing(10);

    auto* titleLbl = new QLabel(text, &dlg);
    titleLbl->setWordWrap(true);
    QFont tf = titleLbl->font();
    tf.setBold(true);
    tf.setPointSize(tf.pointSize() + 1);
    titleLbl->setFont(tf);
    root->addWidget(titleLbl);

    auto* infoLbl = new QLabel(QObject::tr("Please restart Steam for the changes to appear in your library."), &dlg);
    infoLbl->setWordWrap(true);
    infoLbl->setStyleSheet(QStringLiteral("opacity: 0.85;"));
    root->addWidget(infoLbl);

    auto* btnRow = new QHBoxLayout();
    btnRow->setSpacing(10);
    btnRow->addStretch();

    bool doRestart = false;
    if (isSteamRunning()) {
        auto* restartBtn = new QPushButton(QObject::tr("Restart Steam"), &dlg);
        QObject::connect(restartBtn, &QPushButton::clicked, &dlg, [&doRestart, &dlg] {
            doRestart = true;
            dlg.accept();
        });
        btnRow->addWidget(restartBtn);
    }

    auto* okBtn = new QPushButton(QObject::tr("OK"), &dlg);
    okBtn->setDefault(true);
    QObject::connect(okBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    btnRow->addWidget(okBtn);
    root->addLayout(btnRow);

    okBtn->setFocus();
    dlg.exec();

    if (doRestart) {
        restartSteam();
    }
}

}  // namespace

QStringList findSteamUserConfigDirs()
{
    QStringList candidateRoots;

#if defined(Q_OS_LINUX)
    const QString home = QDir::homePath();
    candidateRoots << home + QStringLiteral("/.local/share/Steam")
                   << home + QStringLiteral("/.steam/steam")
                   << home + QStringLiteral("/.steam/debian-installation")
                   << home + QStringLiteral("/.var/app/com.valvesoftware.Steam/.local/share/Steam")
                   << home + QStringLiteral("/snap/steam/common/.local/share/Steam");
#elif defined(Q_OS_MACOS)
    candidateRoots << QDir::homePath() + QStringLiteral("/Library/Application Support/Steam");
#elif defined(Q_OS_WIN)
    QSettings reg(QStringLiteral("HKEY_CURRENT_USER\\Software\\Valve\\Steam"), QSettings::NativeFormat);
    QString regPath = reg.value(QStringLiteral("SteamPath")).toString();
    if (!regPath.isEmpty())
        candidateRoots << regPath;
    candidateRoots << QStringLiteral("C:/Program Files (x86)/Steam");
#endif

    QSet<QString> seenRoots;
    QStringList userConfigDirs;

    for (const QString& root : candidateRoots) {
        QFileInfo rootInfo(root);
        if (!rootInfo.exists() || !rootInfo.isDir())
            continue;

        QString canonicalRoot = rootInfo.canonicalFilePath();
        if (canonicalRoot.isEmpty() || seenRoots.contains(canonicalRoot))
            continue;
        seenRoots.insert(canonicalRoot);

        QDir userdataDir(canonicalRoot + QStringLiteral("/userdata"));
        if (!userdataDir.exists())
            continue;

        const QStringList userIds = userdataDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString& uid : userIds) {
            bool ok = false;
            uid.toULongLong(&ok);
            if (!ok || uid == QStringLiteral("0"))
                continue;

            QString configDir = userdataDir.filePath(uid + QStringLiteral("/config"));
            if (QFileInfo::exists(userdataDir.filePath(uid))) {
                userConfigDirs << configDir;
            }
        }
    }

    return userConfigDirs;
}

bool isInstanceInSteam(const BaseInstance* instance)
{
    if (!instance)
        return false;

    const QStringList configDirs = findSteamUserConfigDirs();
    for (const QString& configDir : configDirs) {
        QString vdfPath = FS::PathCombine(configDir, QStringLiteral("shortcuts.vdf"));
        if (!QFileInfo::exists(vdfPath))
            continue;

        VdfValue root;
        if (!loadShortcutsVdf(vdfPath, root))
            continue;

        const VdfValue* shortcuts = root.find(QStringLiteral("shortcuts"));
        if (!shortcuts)
            continue;

        for (const auto& pair : shortcuts->mapVal) {
            if (entryMatchesInstance(pair.second, instance))
                return true;
        }
    }
    return false;
}

bool addInstanceToSteam(BaseInstance* instance, QWidget* parent)
{
    if (!instance)
        return false;

    const QStringList configDirs = findSteamUserConfigDirs();
    if (configDirs.isEmpty()) {
        if (parent) {
            QMessageBox::critical(
                parent, QObject::tr("Add to Steam"),
                QObject::tr("Could not find any Steam userdata directory.\nMake sure Steam is installed and you have logged in at least once."));
        }
        return false;
    }

    QString exeQuoted;
    QString startDirQuoted;
    QString launchOptions;
    if (!resolveLauncherCommand(instance, exeQuoted, startDirQuoted, launchOptions, parent))
        return false;

    QString iconPath = exportInstanceIconPng(instance);
    quint32 appId = computeSteamShortcutAppId(exeQuoted, instance->name());

    int updatedCount = 0;
    for (const QString& configDir : configDirs) {
        QString vdfPath = FS::PathCombine(configDir, QStringLiteral("shortcuts.vdf"));
        VdfValue root;
        if (!loadShortcutsVdf(vdfPath, root))
            continue;

        VdfValue* shortcuts = root.find(QStringLiteral("shortcuts"));
        if (!shortcuts)
            continue;

        // Remove any stale entry for this instance before adding
        for (int i = shortcuts->mapVal.size() - 1; i >= 0; --i) {
            if (entryMatchesInstance(shortcuts->mapVal.at(i).second, instance)) {
                shortcuts->mapVal.removeAt(i);
            }
        }

        VdfValue entry = makeMap({
            { QStringLiteral("appid"), makeInt32(static_cast<qint32>(appId)) },
            { QStringLiteral("AppName"), makeString(instance->name()) },
            { QStringLiteral("Exe"), makeString(exeQuoted) },
            { QStringLiteral("StartDir"), makeString(startDirQuoted) },
            { QStringLiteral("icon"), makeString(iconPath) },
            { QStringLiteral("ShortcutPath"), makeString(QString()) },
            { QStringLiteral("LaunchOptions"), makeString(launchOptions) },
            { QStringLiteral("IsHidden"), makeInt32(0) },
            { QStringLiteral("AllowDesktopConfig"), makeInt32(1) },
            { QStringLiteral("AllowOverlay"), makeInt32(1) },
            { QStringLiteral("OpenVR"), makeInt32(0) },
            { QStringLiteral("Devkit"), makeInt32(0) },
            { QStringLiteral("DevkitGameID"), makeString(QString()) },
            { QStringLiteral("DevkitOverrideAppID"), makeInt32(0) },
            { QStringLiteral("LastPlayTime"), makeInt32(0) },
            { QStringLiteral("FlatpakAppID"), makeString(QString()) },
            { QStringLiteral("tags"), makeMap() },
        });

        shortcuts->mapVal.append({ QString::number(shortcuts->mapVal.size()), entry });
        reindexShortcuts(*shortcuts);

        if (saveShortcutsVdf(vdfPath, root)) {
            ++updatedCount;
        }
    }

    if (updatedCount == 0) {
        if (parent) {
            QMessageBox::critical(parent, QObject::tr("Add to Steam"),
                                  QObject::tr("Failed to write Steam shortcuts.vdf."));
        }
        return false;
    }

    showRestartSteamDialog(parent, QObject::tr("Add to Steam"),
                           QObject::tr("Added \"%1\" to your Steam library!").arg(instance->name()));
    return true;
}

bool removeInstanceFromSteam(BaseInstance* instance, QWidget* parent)
{
    if (!instance)
        return false;

    const QStringList configDirs = findSteamUserConfigDirs();
    int removedCount = 0;

    for (const QString& configDir : configDirs) {
        QString vdfPath = FS::PathCombine(configDir, QStringLiteral("shortcuts.vdf"));
        if (!QFileInfo::exists(vdfPath))
            continue;

        VdfValue root;
        if (!loadShortcutsVdf(vdfPath, root))
            continue;

        VdfValue* shortcuts = root.find(QStringLiteral("shortcuts"));
        if (!shortcuts)
            continue;

        bool changed = false;
        for (int i = shortcuts->mapVal.size() - 1; i >= 0; --i) {
            if (entryMatchesInstance(shortcuts->mapVal.at(i).second, instance)) {
                shortcuts->mapVal.removeAt(i);
                changed = true;
            }
        }

        if (changed) {
            reindexShortcuts(*shortcuts);
            if (saveShortcutsVdf(vdfPath, root)) {
                ++removedCount;
            }
        }
    }

    if (removedCount == 0) {
        if (parent) {
            QMessageBox::information(parent, QObject::tr("Remove from Steam"),
                                     QObject::tr("\"%1\" was not found in Steam.").arg(instance->name()));
        }
        return false;
    }

    showRestartSteamDialog(parent, QObject::tr("Remove from Steam"),
                           QObject::tr("Removed \"%1\" from your Steam library.").arg(instance->name()));
    return true;
}

bool toggleInstanceInSteam(BaseInstance* instance, QWidget* parent)
{
    if (!instance)
        return false;
    if (isInstanceInSteam(instance))
        return removeInstanceFromSteam(instance, parent);
    return addInstanceToSteam(instance, parent);
}

bool isSteamRunning()
{
#if defined(Q_OS_LINUX)
    QProcess proc;
    proc.start(QStringLiteral("pgrep"), { QStringLiteral("-x"), QStringLiteral("steam") });
    if (proc.waitForFinished(1500) && proc.exitCode() == 0)
        return true;

    QFile pidFile(QDir::homePath() + QStringLiteral("/.steam/steam.pid"));
    if (pidFile.open(QIODevice::ReadOnly)) {
        QString pidStr = QString::fromUtf8(pidFile.readAll()).trimmed();
        if (!pidStr.isEmpty() && QFileInfo::exists(QStringLiteral("/proc/") + pidStr))
            return true;
    }
    return false;
#elif defined(Q_OS_WIN)
    QProcess proc;
    proc.start(QStringLiteral("tasklist"), { QStringLiteral("/FI"), QStringLiteral("IMAGENAME eq steam.exe") });
    if (proc.waitForFinished(1500)) {
        return QString::fromUtf8(proc.readAllStandardOutput()).contains(QStringLiteral("steam.exe"), Qt::CaseInsensitive);
    }
    return false;
#elif defined(Q_OS_MACOS)
    QProcess proc;
    proc.start(QStringLiteral("pgrep"), { QStringLiteral("-x"), QStringLiteral("steam_osx") });
    return proc.waitForFinished(1500) && proc.exitCode() == 0;
#else
    return false;
#endif
}

void restartSteam()
{
#if defined(Q_OS_LINUX)
    QString steamBin = QStandardPaths::findExecutable(QStringLiteral("steam"));
    if (steamBin.isEmpty() && QFileInfo::exists(QStringLiteral("/usr/games/steam"))) {
        steamBin = QStringLiteral("/usr/games/steam");
    }
    if (!steamBin.isEmpty()) {
        QProcess::startDetached(
            QStringLiteral("sh"),
            { QStringLiteral("-c"),
              QStringLiteral("\"%1\" -shutdown; i=0; while pgrep -x steam >/dev/null 2>&1 && [ $i -lt 30 ]; do sleep 0.5; i=$((i+1)); done; nohup \"%1\" >/dev/null 2>&1 &")
                  .arg(steamBin) });
    } else if (!QStandardPaths::findExecutable(QStringLiteral("flatpak")).isEmpty()) {
        QProcess::startDetached(
            QStringLiteral("sh"),
            { QStringLiteral("-c"),
              QStringLiteral("flatpak kill com.valvesoftware.Steam; sleep 1; nohup flatpak run com.valvesoftware.Steam >/dev/null 2>&1 &") });
    }
#elif defined(Q_OS_WIN)
    QSettings reg(QStringLiteral("HKEY_CURRENT_USER\\Software\\Valve\\Steam"), QSettings::NativeFormat);
    QString steamExe = reg.value(QStringLiteral("SteamExe")).toString();
    if (!steamExe.isEmpty()) {
        QProcess::startDetached(QStringLiteral("cmd"),
                                { QStringLiteral("/c"),
                                  QStringLiteral("\"%1\" -shutdown && timeout /t 3 /nobreak >nul && start \"\" \"%1\"").arg(steamExe) });
    }
#elif defined(Q_OS_MACOS)
    QProcess::startDetached(
        QStringLiteral("sh"),
        { QStringLiteral("-c"),
          QStringLiteral("osascript -e 'quit app \"Steam\"'; sleep 2; open -a Steam") });
#endif
}

}  // namespace SteamUtils
