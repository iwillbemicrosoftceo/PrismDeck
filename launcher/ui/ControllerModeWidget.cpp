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
#include "ControllerModeWidget.h"

#include "Application.h"
#include "BuildConfig.h"
#include "InstanceList.h"
#include "icons/IconList.h"
#include "minecraft/SteamUtils.h"
#include "minecraft/auth/AccountList.h"
#include "ui/MainWindow.h"
#include "ui/widgets/HoldToQuitButton.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QMouseEvent>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

class InstanceCardWidget : public QFrame {
   public:
    explicit InstanceCardWidget(BaseInstance* inst, bool inSteam, bool selected, QWidget* parent = nullptr)
        : QFrame(parent), m_instance(inst)
    {
        setFixedSize(196, 174);
        setCursor(Qt::PointingHandCursor);
        setObjectName(QStringLiteral("controllerInstanceCard"));

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(14, 16, 14, 12);
        layout->setSpacing(8);
        layout->setAlignment(Qt::AlignCenter);

        auto* iconLbl = new QLabel(this);
        iconLbl->setAlignment(Qt::AlignCenter);
        auto icon = APPLICATION->icons()->getIcon(inst->iconKey());
        iconLbl->setPixmap(icon.pixmap(72, 72));
        layout->addWidget(iconLbl);

        auto* nameLbl = new QLabel(inst->name(), this);
        nameLbl->setAlignment(Qt::AlignCenter);
        nameLbl->setWordWrap(true);
        nameLbl->setMaximumHeight(36);
        QFont nf = nameLbl->font();
        nf.setPointSize(nf.pointSize() + 1);
        nf.setBold(true);
        nameLbl->setFont(nf);
        layout->addWidget(nameLbl);

        QString statusText = inst->isRunning() ? QObject::tr("Running") : (inSteam ? QObject::tr("In Steam") : QObject::tr("Ready"));
        auto* statusLbl = new QLabel(statusText, this);
        statusLbl->setAlignment(Qt::AlignCenter);
        QFont sf = statusLbl->font();
        sf.setPointSize(qMax(8, sf.pointSize() - 1));
        statusLbl->setFont(sf);
        statusLbl->setStyleSheet(inSteam ? QStringLiteral("color: #66C0F4;") : QStringLiteral("opacity: 0.72;"));
        layout->addWidget(statusLbl);

        setSelected(selected);
    }

    void setSelected(bool selected)
    {
        if (selected) {
            setStyleSheet(QStringLiteral(
                "QFrame#controllerInstanceCard { background-color: palette(alternate-base); "
                "border: 2.5px solid palette(highlight); border-radius: 16px; }"));
        } else {
            setStyleSheet(QStringLiteral(
                "QFrame#controllerInstanceCard { background-color: rgba(128, 128, 128, 0.10); "
                "border: 2px solid transparent; border-radius: 16px; } "
                "QFrame#controllerInstanceCard:hover { background-color: rgba(128, 128, 128, 0.20); }"));
        }
    }

    std::function<void()> onClick;
    std::function<void()> onDoubleClick;

   protected:
    void mousePressEvent(QMouseEvent* ev) override
    {
        if (ev->button() == Qt::LeftButton && onClick)
            onClick();
        QFrame::mousePressEvent(ev);
    }

    void mouseDoubleClickEvent(QMouseEvent* ev) override
    {
        if (ev->button() == Qt::LeftButton && onDoubleClick)
            onDoubleClick();
        QFrame::mouseDoubleClickEvent(ev);
    }

   private:
    BaseInstance* m_instance = nullptr;
};

}  // namespace

ControllerModeWidget::ControllerModeWidget(MainWindow* mainWindow, ControllerManager* controller, QWidget* parent)
    : QWidget(parent), m_mainWindow(mainWindow), m_controller(controller)
{
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // 1. Top Header Bar
    auto* header = new QWidget(this);
    header->setFixedHeight(60);
    header->setStyleSheet(QStringLiteral("border-bottom: 1px solid rgba(128, 128, 128, 0.20);"));
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(20, 8, 20, 8);
    headerLayout->setSpacing(12);

    auto* logoLbl = new QLabel(header);
    logoLbl->setPixmap(APPLICATION->logo().pixmap(28, 28));
    logoLbl->setStyleSheet(QStringLiteral("border: none;"));
    headerLayout->addWidget(logoLbl);

    auto* titleLbl = new QLabel(BuildConfig.LAUNCHER_DISPLAYNAME, header);
    QFont tf = titleLbl->font();
    tf.setPointSize(tf.pointSize() + 3);
    tf.setBold(true);
    titleLbl->setFont(tf);
    titleLbl->setStyleSheet(QStringLiteral("border: none;"));
    headerLayout->addWidget(titleLbl);

    m_accountBtn = new QToolButton(header);
    m_accountBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_accountBtn->setIconSize(QSize(20, 20));
    m_accountBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_accountBtn, &QToolButton::clicked, this, &ControllerModeWidget::handleAccounts);
    headerLayout->addWidget(m_accountBtn);

    headerLayout->addStretch();

    m_controllerBtn = new QToolButton(header);
    m_controllerBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_controllerBtn->setIconSize(QSize(18, 18));
    m_controllerBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_controllerBtn, &QToolButton::clicked, m_controller, &ControllerManager::showControllerOnboarding);
    headerLayout->addWidget(m_controllerBtn);

    m_settingsBtn = new QToolButton(header);
    m_settingsBtn->setText(tr("Settings"));
    m_settingsBtn->setIcon(QIcon::fromTheme(QStringLiteral("settings")));
    m_settingsBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_settingsBtn->setIconSize(QSize(18, 18));
    m_settingsBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_settingsBtn, &QToolButton::clicked, this, &ControllerModeWidget::handleSettings);
    headerLayout->addWidget(m_settingsBtn);

    m_quitBtn = new HoldToQuitButton(tr("Hold to Quit"), header);
    m_quitBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_quitBtn, &HoldToQuitButton::holdConfirmed, APPLICATION, &Application::quit);
    headerLayout->addWidget(m_quitBtn);

    rootLayout->addWidget(header);

    // 2. Body Stack (Page 0 = Instance Grid, Page 1 = Clean In-UI Overlay List)
    m_bodyStack = new QStackedWidget(this);

    m_scrollArea = new QScrollArea(m_bodyStack);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_gridContainer = new QWidget(m_scrollArea);
    m_gridLayout = new QGridLayout(m_gridContainer);
    m_gridLayout->setContentsMargins(28, 24, 28, 24);
    m_gridLayout->setSpacing(18);
    m_gridLayout->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_scrollArea->setWidget(m_gridContainer);
    m_bodyStack->addWidget(m_scrollArea);

    // Overlay Page (Actions / Accounts)
    m_overlayContainer = new QWidget(m_bodyStack);
    auto* overlayOuter = new QVBoxLayout(m_overlayContainer);
    overlayOuter->setContentsMargins(80, 32, 80, 32);
    overlayOuter->setSpacing(14);

    m_overlayTitle = new QLabel(m_overlayContainer);
    QFont otf = m_overlayTitle->font();
    otf.setPointSize(otf.pointSize() + 4);
    otf.setBold(true);
    m_overlayTitle->setFont(otf);
    overlayOuter->addWidget(m_overlayTitle);

    m_overlayList = new QListWidget(m_overlayContainer);
    m_overlayList->setIconSize(QSize(24, 24));
    m_overlayList->setSpacing(4);
    m_overlayList->setStyleSheet(QStringLiteral(
        "QListWidget { border-radius: 14px; padding: 10px; font-size: 15px; } "
        "QListWidget::item { padding: 12px 16px; border-radius: 10px; }"));
    connect(m_overlayList, &QListWidget::itemActivated, this, [this] { executeSelectedOverlayItem(); });
    connect(m_overlayList, &QListWidget::itemClicked, this, [this] { executeSelectedOverlayItem(); });
    overlayOuter->addWidget(m_overlayList);

    m_bodyStack->addWidget(m_overlayContainer);
    rootLayout->addWidget(m_bodyStack, 1);

    // 3. Bottom Controller Dock
    m_footerBar = new QWidget(this);
    m_footerBar->setFixedHeight(58);
    m_footerBar->setStyleSheet(QStringLiteral("border-top: 1px solid rgba(128, 128, 128, 0.20);"));
    m_footerLayout = new QHBoxLayout(m_footerBar);
    m_footerLayout->setContentsMargins(20, 8, 20, 8);
    m_footerLayout->setSpacing(10);
    rootLayout->addWidget(m_footerBar);
}

int ControllerModeWidget::gridColumns() const
{
    int w = qMax(width() - 56, 220);
    return qMax(1, w / 214);
}

void ControllerModeWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    rebuildGridLayout();
}

void ControllerModeWidget::refreshAll()
{
    refreshAccount();
    refreshInstances();
    refreshFooter();
}

void ControllerModeWidget::refreshAccount()
{
    auto acc = APPLICATION->accounts()->defaultAccount();
    if (acc) {
        auto face = acc->getFace();
        m_accountBtn->setIcon(face.isNull() ? QIcon::fromTheme(QStringLiteral("noaccount")) : QIcon(face));
        m_accountBtn->setText(acc->profileName());
    } else {
        m_accountBtn->setIcon(QIcon::fromTheme(QStringLiteral("noaccount")));
        m_accountBtn->setText(tr("No Account"));
    }

    const auto icons = m_controller->buttonIcons();
    m_controllerBtn->setIcon(QIcon(icons.confirm));
    m_controllerBtn->setText(m_controller->controllerName().isEmpty() ? tr("Controller") : m_controller->controllerName());
    if (m_quitBtn) {
        m_quitBtn->setIcon(QIcon(icons.back));
        m_quitBtn->setIconSize(QSize(18, 18));
    }
}

void ControllerModeWidget::refreshInstances()
{
    m_instances.clear();
    const int count = APPLICATION->instances()->count();
    for (int i = 0; i < count; ++i) {
        if (auto inst = APPLICATION->instances()->at(i)) {
            m_instances.append(inst);
        }
    }

    if (m_selectedIndex >= m_instances.size())
        m_selectedIndex = qMax(0, m_instances.size() - 1);

    // Sync selection with MainWindow's current instance if available
    if (m_mainWindow && m_mainWindow->m_selectedInstance) {
        const int idx = m_instances.indexOf(m_mainWindow->m_selectedInstance);
        if (idx >= 0)
            m_selectedIndex = idx;
    }

    rebuildGridLayout();
}

void ControllerModeWidget::rebuildGridLayout()
{
    if (!m_gridLayout)
        return;

    while (QLayoutItem* item = m_gridLayout->takeAt(0)) {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }
    m_cards.clear();

    if (m_instances.isEmpty()) {
        auto* emptyLbl = new QLabel(tr("No Minecraft instances yet.\nPress New Instance to create one."), m_gridContainer);
        emptyLbl->setAlignment(Qt::AlignCenter);
        m_gridLayout->addWidget(emptyLbl, 0, 0);
        return;
    }

    const int cols = gridColumns();
    for (int i = 0; i < m_instances.size(); ++i) {
        BaseInstance* inst = m_instances[i];
        const bool inSteam = SteamUtils::isInstanceInSteam(inst);
        auto* card = new InstanceCardWidget(inst, inSteam, i == m_selectedIndex, m_gridContainer);
        card->onClick = [this, i] { selectIndex(i); };
        card->onDoubleClick = [this, i] {
            selectIndex(i);
            handleConfirm();
        };
        m_cards.append(card);
        m_gridLayout->addWidget(card, i / cols, i % cols);
    }
}

void ControllerModeWidget::selectIndex(int index)
{
    if (m_instances.isEmpty())
        return;
    index = qBound(0, index, m_instances.size() - 1);
    if (m_selectedIndex >= 0 && m_selectedIndex < m_cards.size()) {
        static_cast<InstanceCardWidget*>(m_cards[m_selectedIndex])->setSelected(false);
    }
    m_selectedIndex = index;
    if (m_selectedIndex >= 0 && m_selectedIndex < m_cards.size()) {
        auto* card = static_cast<InstanceCardWidget*>(m_cards[m_selectedIndex]);
        card->setSelected(true);
        m_scrollArea->ensureWidgetVisible(card, 24, 24);
    }
    if (m_mainWindow && m_selectedIndex < m_instances.size()) {
        m_mainWindow->setSelectedInstanceById(m_instances[m_selectedIndex]->id());
    }
    refreshFooter();
}

void ControllerModeWidget::refreshFooter()
{
    if (!m_footerLayout)
        return;

    while (QLayoutItem* item = m_footerLayout->takeAt(0)) {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }

    const auto icons = m_controller->buttonIcons();

    auto addDockBtn = [this](const QString& iconPath, const QString& text, bool primary, auto onClick) {
        auto* btn = new QPushButton(QIcon(iconPath), text, m_footerBar);
        btn->setIconSize(QSize(20, 20));
        btn->setFocusPolicy(Qt::NoFocus);
        if (primary) {
            btn->setDefault(true);
        }
        connect(btn, &QPushButton::clicked, this, onClick);
        m_footerLayout->addWidget(btn);
    };

    if (m_overlayMode != OverlayMode::None) {
        addDockBtn(icons.confirm, tr("Select"), true, [this] { executeSelectedOverlayItem(); });
        addDockBtn(icons.back, tr("Back"), false, [this] { closeOverlay(); });
        m_footerLayout->addStretch();
        return;
    }

    BaseInstance* selected = (m_selectedIndex >= 0 && m_selectedIndex < m_instances.size()) ? m_instances[m_selectedIndex] : nullptr;
    const bool inSteam = selected && SteamUtils::isInstanceInSteam(selected);

    addDockBtn(icons.confirm, (selected && selected->isRunning()) ? tr("Kill") : tr("Launch"), true,
               [this] { handleConfirm(); });
    addDockBtn(icons.edit, tr("Edit"), false, [this] { handleEdit(); });
    addDockBtn(icons.steam, inSteam ? tr("Remove from Steam") : tr("Add to Steam"), false,
               [this] { handleSteamToggle(); });
    addDockBtn(icons.rb, tr("More Actions"), false, [this] { openActionsOverlay(); });
    addDockBtn(icons.lb, tr("New Instance"), false, [this] { handleNewInstance(); });

    m_footerLayout->addStretch();

    addDockBtn(icons.select, tr("Accounts"), false, [this] { openAccountsOverlay(); });
    addDockBtn(icons.start, tr("Settings"), false, [this] { handleSettings(); });
}

bool ControllerModeWidget::isOverlayOpen() const
{
    return m_overlayMode != OverlayMode::None;
}

void ControllerModeWidget::navigateGrid(int dx, int dy)
{
    if (m_overlayMode != OverlayMode::None) {
        if (dy != 0 && m_overlayList->count() > 0) {
            int row = m_overlayList->currentRow();
            row = qBound(0, row + dy, m_overlayList->count() - 1);
            m_overlayList->setCurrentRow(row);
        }
        return;
    }

    if (m_instances.isEmpty())
        return;

    const int cols = gridColumns();
    int next = m_selectedIndex + dx + dy * cols;
    next = qBound(0, next, m_instances.size() - 1);
    selectIndex(next);
}

void ControllerModeWidget::scrollGrid(int deltaY)
{
    if (m_overlayMode != OverlayMode::None) {
        if (auto* sb = m_overlayList->verticalScrollBar())
            sb->setValue(sb->value() + deltaY * 40);
        return;
    }
    if (auto* sb = m_scrollArea->verticalScrollBar())
        sb->setValue(sb->value() + deltaY * 60);
}

void ControllerModeWidget::handleConfirm()
{
    if (m_overlayMode != OverlayMode::None) {
        executeSelectedOverlayItem();
        return;
    }
    if (!m_mainWindow || m_selectedIndex < 0 || m_selectedIndex >= m_instances.size())
        return;
    BaseInstance* inst = m_instances[m_selectedIndex];
    m_mainWindow->setSelectedInstanceById(inst->id());
    if (inst->isRunning()) {
        QMetaObject::invokeMethod(m_mainWindow, "on_actionKillInstance_triggered", Qt::QueuedConnection);
    } else {
        QMetaObject::invokeMethod(m_mainWindow, "on_actionLaunchInstance_triggered", Qt::QueuedConnection);
    }
}

void ControllerModeWidget::handleBack()
{
    if (m_overlayMode != OverlayMode::None) {
        closeOverlay();
    }
}

void ControllerModeWidget::handleEdit()
{
    if (m_overlayMode != OverlayMode::None || !m_mainWindow || m_instances.isEmpty())
        return;
    m_mainWindow->setSelectedInstanceById(m_instances[m_selectedIndex]->id());
    QMetaObject::invokeMethod(m_mainWindow, "on_actionEditInstance_triggered", Qt::QueuedConnection);
}

void ControllerModeWidget::handleSteamToggle()
{
    if (m_overlayMode != OverlayMode::None || !m_mainWindow || m_instances.isEmpty())
        return;
    BaseInstance* inst = m_instances[m_selectedIndex];
    m_mainWindow->setSelectedInstanceById(inst->id());
    QTimer::singleShot(0, this, [this, inst] {
        SteamUtils::toggleInstanceInSteam(inst, this);
        refreshInstances();
        refreshFooter();
    });
}

void ControllerModeWidget::handleNewInstance()
{
    if (m_overlayMode != OverlayMode::None || !m_mainWindow)
        return;
    QMetaObject::invokeMethod(m_mainWindow, "on_actionAddInstance_triggered", Qt::QueuedConnection);
    refreshInstances();
}

void ControllerModeWidget::handleMoreActions()
{
    if (m_overlayMode == OverlayMode::Actions)
        closeOverlay();
    else
        openActionsOverlay();
}

void ControllerModeWidget::handleAccounts()
{
    if (m_overlayMode == OverlayMode::Accounts)
        closeOverlay();
    else
        openAccountsOverlay();
}

void ControllerModeWidget::handleSettings()
{
    if (!m_mainWindow)
        return;
    QMetaObject::invokeMethod(m_mainWindow, "on_actionSettings_triggered", Qt::QueuedConnection);
}

void ControllerModeWidget::openActionsOverlay()
{
    if (m_instances.isEmpty())
        return;

    BaseInstance* inst = m_instances[m_selectedIndex];
    m_overlayMode = OverlayMode::Actions;
    m_overlayTitle->setText(tr("Actions — %1").arg(inst->name()));
    m_overlayList->clear();

    auto addItem = [this](const QString& iconName, const QString& label, const QString& actionId) {
        auto* item = new QListWidgetItem(QIcon::fromTheme(iconName), label, m_overlayList);
        item->setData(Qt::UserRole, actionId);
    };

    if (inst->isRunning())
        addItem(QStringLiteral("kill"), tr("Kill Instance"), QStringLiteral("kill"));
    else
        addItem(QStringLiteral("launch"), tr("Launch Instance"), QStringLiteral("launch"));

    addItem(QStringLiteral("instance-settings"), tr("Edit Instance"), QStringLiteral("edit"));
    addItem(QStringLiteral("steam"),
            SteamUtils::isInstanceInSteam(inst) ? tr("Remove from Steam") : tr("Add to Steam"),
            QStringLiteral("steam"));
    addItem(QStringLiteral("viewfolder"), tr("Open Instance Folder"), QStringLiteral("folder"));
    addItem(QStringLiteral("export"), tr("Export Instance (.zip)"), QStringLiteral("export"));
    addItem(QStringLiteral("copy"), tr("Copy Instance"), QStringLiteral("copy"));
    addItem(QStringLiteral("shortcut"), tr("Create Desktop Shortcut"), QStringLiteral("shortcut"));
    addItem(QStringLiteral("delete"), tr("Delete Instance"), QStringLiteral("delete"));

    m_overlayList->setCurrentRow(0);
    m_bodyStack->setCurrentWidget(m_overlayContainer);
    refreshFooter();
}

void ControllerModeWidget::openAccountsOverlay()
{
    m_overlayMode = OverlayMode::Accounts;
    m_overlayTitle->setText(tr("Switch Account"));
    m_overlayList->clear();

    auto accounts = APPLICATION->accounts();
    auto def = accounts->defaultAccount();
    for (int i = 0; i < accounts->count(); ++i) {
        auto acc = accounts->at(i);
        auto face = acc->getFace();
        QString label = acc->profileName();
        if (acc == def)
            label += tr("  (Active)");
        auto* item = new QListWidgetItem(face.isNull() ? QIcon::fromTheme(QStringLiteral("noaccount")) : QIcon(face), label, m_overlayList);
        item->setData(Qt::UserRole, i);
    }
    auto* manageItem = new QListWidgetItem(QIcon::fromTheme(QStringLiteral("accounts")), tr("Manage Accounts..."), m_overlayList);
    manageItem->setData(Qt::UserRole, -1);

    m_overlayList->setCurrentRow(0);
    m_bodyStack->setCurrentWidget(m_overlayContainer);
    refreshFooter();
}

void ControllerModeWidget::closeOverlay()
{
    m_overlayMode = OverlayMode::None;
    m_bodyStack->setCurrentWidget(m_scrollArea);
    refreshFooter();
}

void ControllerModeWidget::executeSelectedOverlayItem()
{
    auto* item = m_overlayList->currentItem();
    if (!item || !m_mainWindow)
        return;

    if (m_overlayMode == OverlayMode::Accounts) {
        int accIdx = item->data(Qt::UserRole).toInt();
        closeOverlay();
        if (accIdx < 0) {
            QMetaObject::invokeMethod(m_mainWindow, "on_actionManageAccounts_triggered", Qt::QueuedConnection);
        } else if (accIdx < APPLICATION->accounts()->count()) {
            APPLICATION->accounts()->setDefaultAccount(APPLICATION->accounts()->at(accIdx));
            refreshAccount();
        }
        return;
    }

    if (m_overlayMode == OverlayMode::Actions && m_selectedIndex < m_instances.size()) {
        const QString actionId = item->data(Qt::UserRole).toString();
        BaseInstance* inst = m_instances[m_selectedIndex];
        m_mainWindow->setSelectedInstanceById(inst->id());
        closeOverlay();

        if (actionId == QLatin1String("launch"))
            QMetaObject::invokeMethod(m_mainWindow, "on_actionLaunchInstance_triggered", Qt::QueuedConnection);
        else if (actionId == QLatin1String("kill"))
            QMetaObject::invokeMethod(m_mainWindow, "on_actionKillInstance_triggered", Qt::QueuedConnection);
        else if (actionId == QLatin1String("edit"))
            QMetaObject::invokeMethod(m_mainWindow, "on_actionEditInstance_triggered", Qt::QueuedConnection);
        else if (actionId == QLatin1String("steam")) {
            SteamUtils::toggleInstanceInSteam(inst, this);
            refreshInstances();
            refreshFooter();
        } else if (actionId == QLatin1String("folder"))
            QMetaObject::invokeMethod(m_mainWindow, "on_actionViewSelectedInstFolder_triggered", Qt::QueuedConnection);
        else if (actionId == QLatin1String("export"))
            QMetaObject::invokeMethod(m_mainWindow, "on_actionExportInstance_triggered", Qt::QueuedConnection);
        else if (actionId == QLatin1String("copy"))
            QMetaObject::invokeMethod(m_mainWindow, "on_actionCopyInstance_triggered", Qt::QueuedConnection);
        else if (actionId == QLatin1String("shortcut"))
            QMetaObject::invokeMethod(m_mainWindow, "on_actionCreateInstanceShortcut_triggered", Qt::QueuedConnection);
        else if (actionId == QLatin1String("delete")) {
            QMetaObject::invokeMethod(m_mainWindow, "on_actionDeleteInstance_triggered", Qt::QueuedConnection);
            refreshInstances();
        }
    }
}
