/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * SungMin Ha <sungmin82.ha@samsung.com>
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * Sangho Park <sangho.p@samsung.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#include "contextmenu.h"
#include "resource/ui_strings.h"
#include "emulator_common.h"
#include "mainwindow.h"
#include "uiutil.h"
#include "menu/advancedmenuitem.h"
#include "menu/scalemenuitem.h"
#include "menu/clipboardmenuitem.h"
#include "emul_state.h"

extern "C" {
// FIXME: To avoid very complex header inclusion chains
void qemu_system_graceful_shutdown_request(unsigned int sec);
void qemu_system_reset_request(void);
#define MENU_ACTION_REBOOT      1
void send_shutdown_request(int action);
const char *get_platform_version(void);

#define QObject qemu_QObject
#include "util/net_helper.h"
#include "util/osutil.h"
#include "util/device_hotplug.h"
#include "util/ui_operations.h"
#undef QObject
}

#undef connect

ContextMenu::ContextMenu(QWidget *parent) : QMenu(parent)
{
    this->parent = (MainWindow *)parent;
    this->infoDialog = NULL;
    this->aboutDialog = NULL;
    this->screenshotDialog = NULL;

    this->advancedMenu = NULL;
    this->switchMenu = NULL;
    this->scaleMenu = NULL;
    this->controllerMenu = NULL;
    this->clipboardMenu = NULL;

    this->actionDetailedInfo = NULL;
    this->actionOnTop = NULL;
    this->actionShell = NULL;
    this->actionControlPanel = NULL;
    this->actionScreenShot = NULL;
    this->actionAbout = NULL;
    this->actionForceClose = NULL;
    this->actionClose = NULL;

    this->switchMapper = NULL;
    this->scaleMapper = NULL;
    this->controllerMapper = NULL;
    this->clipboardMapper = NULL;

    vmName = this->parent->getUiInfo()->getVmName() + " : "
        + QString::number(get_vm_device_serial_number());

    /* for SDB shell */
    sdbHelper = new SdbHelper(this->parent, this->parent->getDisplay());

    /* for close */
    longPressTimer = new QTimer(this);

    /* for system reset */
    rebootTimer = new QTimer(this);
    rebootTimer->setInterval(HARDWARE_REBOOT_INTERVAL);
    rebootTimer->setSingleShot(true);
    QObject::connect(rebootTimer, SIGNAL(timeout()), this, SLOT(slotDeviceReset()));

    createItems(this, this->parent->getUiInfo()->getMenuList());

    installEventFilter(this);
}

QAction *ContextMenu::getOnTopAction() {
    return actionOnTop;
}

void ContextMenu::createItems(QMenu *menu, QList<MenuItem *> &list)
{
    MenuItem *item = NULL;
    for (int i = 0; i < list.count(); i++) {
        item = list.at(i);

        switch (item->getType()) {
        case MenuItemType::separator:
            createSeparator(menu);
            break;
        case MenuItemType::advancedItem:
            /* Advanced menu */
            createAdvancedItem(menu, item);
            break;
        case MenuItemType::infoItem:
            /* Detailed Info menu */
            createInfoItem(menu, item);
            break;
        case MenuItemType::onTopItem:
            /* Always On Top menu */
            createOnTopItem(menu, item);
            break;
        case MenuItemType::moveItem:
            /* Move menu */
            createMoveItem(menu, item);
            break;
        case MenuItemType::switchItem:
            /* Rotate menu */
            createSwitchItem(menu, item);
            break;
        case MenuItemType::scaleItem:
            /* Scale menu */
            createScaleItem(menu, item);
            break;
        case MenuItemType::controllerItem:
            /* Controller menu */
            createControllerItem(menu, item);
            break;
        case MenuItemType::clipboardItem:
            {
                /* Clipboard menu supports above tizen-4.0 */
                const char* version = get_platform_version();
                if (strlen(version) > 7 && version[6] >= '4') {
                    createClipboardItem(menu, item);
                } else {
                    qDebug() << "cannot support clipboard sharing";
                }
            }
            break;
        case MenuItemType::hostKeyboardItem:
            /* Host Keyboard menu */
            createHostKeyboardItem(menu, item);
            break;
        case MenuItemType::shellItem:
            /* Shell menu */
            createShellItem(menu, item);
            break;
        case MenuItemType::controlPanelItem:
            /* Control Panel menu */
            createControlPanelItem(menu, item);
            break;
        case MenuItemType::screenShotItem:
            /* Screen Shot menu */
            createScreenShotItem(menu, item);
            break;
        case MenuItemType::aboutItem:
            /* About menu */
            createAboutItem(menu, item);
            break;
        case MenuItemType::systemResetItem:
            /* System Reset menu */
            createSystemResetItem(menu, item);
            break;
        case MenuItemType::forceCloseItem:
            /* Force Close menu */
            createForceCloseItem(menu, item);
            break;
        case MenuItemType::closeItem:
            /* Close menu */
            createCloseItem(menu, item);
            break;
        default:
            qWarning("unknown menu item type: %d", item->getType());
        }
    }
}

void ContextMenu::createSeparator(QMenu *menu)
{
    if (menu == NULL) {
        return;
    }

    menu->addSeparator();
}

void ContextMenu::createAdvancedItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    advancedMenu = menu->addMenu(QIcon(QPixmap(":/icons/advanced.png")),
        menuName.isEmpty() ? "Advanced" : menuName);

    createItems(advancedMenu, ((AdvancedMenuItem *)item)->getMenuList());
}

void ContextMenu::createInfoItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionDetailedInfo = addGeneralAction(
        menu, QIcon(QPixmap(":/icons/detailed_info.png")),
        menuName.isEmpty() ? vmName : menuName,
        item->getShortcuts().isEmpty()? NULL :
        new QShortcut(item->getShortcuts().begin().value(), parent),
        SLOT(slotDetailedInfo()));

    actionDetailedInfo->setIconText(menuName.isEmpty() ? QString(DETAILED_INFO_TITLE) : menuName);

    item->setSlot(SLOT(slotDetailedInfo()));
    item->setAction(actionDetailedInfo);
}

void ContextMenu::createOnTopItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionOnTop = menu->addAction(
        menuName.isEmpty() ? MENU_ONTOP_ITEM_TEXT : menuName);
#ifdef CONFIG_DARWIN
        // add dummy icon
        QPixmap pix = QPixmap(QSize(16, 16));
        pix.fill(Qt::transparent);
        actionOnTop->setIcon(QIcon(pix));
#endif

    actionOnTop->setCheckable(true);
    QObject::connect(actionOnTop, SIGNAL(triggered(bool)), this, SLOT(slotOnTop(bool)));

    /* shortcut */
    if (item->getShortcuts().isEmpty() == false) {
        QShortcut *shortcut = new QShortcut(
            item->getShortcuts().begin().value(), parent);
        attachShortcut(actionOnTop, shortcut, SLOT(slotOnTopShortcut()));
    }

    item->setSlot(SLOT(slotOnTopShortcut()));
    item->setAction(actionOnTop);
}

void ContextMenu::createMoveItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionMove = addGeneralAction(menu, QIcon(QPixmap(":/icons/move.png")),
        menuName.isEmpty() ? MENU_MOVE_ITEM_TEXT : menuName,
        item->getShortcuts().isEmpty() ? NULL
        : new QShortcut(item->getShortcuts().begin().value(), parent),
        SLOT(slotMove()));

    item->setSlot(SLOT(slotMove()));
    item->setAction(actionMove);
}

void ContextMenu::createSwitchItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QList<MainForm *> &mainFormList = parent->getUiInfo()->getMainFormList();

    if (mainFormList.isEmpty() == false) {
        QString menuName = item->getName();
        switchMenu = menu->addMenu(QIcon(QPixmap(":/icons/rotate.png")),
            menuName.isEmpty() ? MENU_SWITCH_ITEM_TEXT : menuName);

        switchGroup = new QActionGroup(this);
        switchMapper = new QSignalMapper(this);
        QObject::connect(switchMapper, SIGNAL(mapped(int)), this, SLOT(slotSwitch(int)));

        /* shortcuts */
        QAction *switchAction = switchMenu->menuAction();
        QMap<QString, QKeySequence> shortcuts = item->getShortcuts();

        if (shortcuts.isEmpty() == false) {
            QMap<QString, QKeySequence>::const_iterator iter;
            if ((iter = shortcuts.find("prev")) != shortcuts.end()) {
                QShortcut *shortcut = new QShortcut(iter.value(), parent);
                attachShortcut(switchAction, shortcut, SLOT(slotSwitchShortcutPrev()));
            }
            if ((iter = shortcuts.find("next")) != shortcuts.end()) {
                QShortcut *shortcut = new QShortcut(iter.value(), parent);
                attachShortcut(switchAction, shortcut, SLOT(slotSwitchShortcutNext()));
            }

            if (switchAction->shortcut().isEmpty() == true) {
                QShortcut *shortcut = new QShortcut(
                    item->getShortcuts().begin().value(), parent);
                attachShortcut(switchAction, shortcut, SLOT(slotSwitchShortcutNext()));
            }
        }

        QAction *action = NULL;
        for (int i = 0; i < mainFormList.count(); i++) {
            action = switchMenu->addAction(mainFormList.at(i)->getName());
            action->setActionGroup(switchGroup);
            action->setCheckable(true);
            switchMapper->setMapping(action, i);
            QObject::connect(action, SIGNAL(triggered()), switchMapper, SLOT(map()));
        }

        action = (QAction *) switchMapper->mapping(
            parent->getUiState()->getMainFormIndex());
        action->setChecked(true);
    } else {
        qWarning("cannot create a switchItem");
    }

    item->setSlot(SLOT(slotSwitchShortcutNext()));
    item->setAction(switchMenu->menuAction());
}

void ContextMenu::createScaleItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QMap<int, QString> factorMap = ((ScaleMenuItem *)item)->getFactorMap();

    if (factorMap.isEmpty() == false) {
        QString menuName = item->getName();
        scaleMenu = menu->addMenu(QIcon(QPixmap(":/icons/scale.png")),
            menuName.isEmpty() ? MENU_SCALE_ITEM_TEXT : menuName);

        scaleGroup = new QActionGroup(this);
        scaleMapper = new QSignalMapper(this);
        QObject::connect(scaleMapper, SIGNAL(mapped(int)), this, SLOT(slotScale(int)));

        /* shortcuts */
        QAction *scaleAction = scaleMenu->menuAction();
        QMap<QString, QKeySequence> shortcuts = item->getShortcuts();

        if (shortcuts.isEmpty() == false) {
            QMap<QString, QKeySequence>::const_iterator shortcutIter;
            if ((shortcutIter = shortcuts.find("prev")) != shortcuts.end()) {
                QShortcut *shortcut = new QShortcut(shortcutIter.value(), parent);
                attachShortcut(scaleAction, shortcut, SLOT(slotScaleShortcutPrev()));
            }
            if ((shortcutIter = shortcuts.find("next")) != shortcuts.end()) {
                QShortcut *shortcut = new QShortcut(shortcutIter.value(), parent);
                attachShortcut(scaleAction, shortcut, SLOT(slotScaleShortcutNext()));
            }

            if (scaleAction->shortcut().isEmpty() == true) {
                QShortcut *shortcut = new QShortcut(
                    item->getShortcuts().begin().value(), parent);
                attachShortcut(scaleAction, shortcut, SLOT(slotScaleShortcutNext()));
            }
        }

        QAction *action = NULL;

        QMapIterator<int, QString> factorIter(factorMap);
        factorIter.toBack();
        while(factorIter.hasPrevious() == true) {
            factorIter.previous();

            QString factorName = factorIter.value();
            action = scaleMenu->addAction(
                factorName.isEmpty() ? (QString::number(factorIter.key()) + '%') : factorName);
            action->setActionGroup(scaleGroup);
            action->setCheckable(true);
            scaleMapper->setMapping(action, factorIter.key());
            QObject::connect(action, SIGNAL(triggered()), scaleMapper, SLOT(map()));
        }

        // TODO: interpolation

        action = (QAction *) scaleMapper->mapping(
            parent->getUiState()->getScalePct());
        action->setChecked(true);
    } else {
        qWarning("cannot create a scaleItem");
    }

    item->setSlot(SLOT(slotScaleShortcutNext()));
    item->setAction(scaleMenu->menuAction());
}

void ContextMenu::createClipboardItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }
    QMap<int, QString> factorMap = ((ClipboardMenuItem *)item)->getFactorMap();

    if (factorMap.isEmpty() == false) {
        QString menuName = item->getName();
        clipboardMenu = menu->addMenu(QIcon(QPixmap(":/icons/shared_clipboard.png")),
                menuName.isEmpty() ? MENU_CLIPBOARD_ITEM_TEXT : menuName);

        clipboardGroup = new QActionGroup(this);
        clipboardMapper = new QSignalMapper(this);
        QObject::connect(clipboardMapper, SIGNAL(mapped(int)), this, SLOT(slotClipboard(int)));

        /* shortcuts */
        QAction *clipboardAction = clipboardMenu->menuAction();
        QMap<QString, QKeySequence> shortcuts = item->getShortcuts();

        if (shortcuts.isEmpty() == false) {
            QMap<QString, QKeySequence>::const_iterator iter;
            if ((iter = shortcuts.find("prev")) != shortcuts.end()) {
                QShortcut *shortcut = new QShortcut(iter.value(), parent);
                attachShortcut(clipboardAction, shortcut, SLOT(slotClipboardShortcutPrev()));
            }
            if ((iter = shortcuts.find("next")) != shortcuts.end()) {
                QShortcut *shortcut = new QShortcut(iter.value(), parent);
                attachShortcut(clipboardAction, shortcut, SLOT(slotClipboardShortcutNext()));
            }

            if (clipboardAction->shortcut().isEmpty() == true) {
                QShortcut *shortcut = new QShortcut(
                        item->getShortcuts().begin().value(), parent);
                attachShortcut(clipboardAction, shortcut, SLOT(slotClipboardShortcutNext()));
            }
        }

        QAction *action = NULL;
        QMapIterator<int, QString> factorIter(factorMap);
        while(factorIter.hasNext()) {
            factorIter.next();

            QString factorName = factorIter.value();
            action = clipboardMenu->addAction(factorName);
            action->setActionGroup(clipboardGroup);
            action->setCheckable(true);
            clipboardMapper->setMapping(action, factorIter.key());
            if (factorIter.key() == CLIPBOARD_NONE) {
                action->setChecked(true);
            }
            QObject::connect(action, SIGNAL(triggered()), clipboardMapper, SLOT(map()));
        }

    } else {
        qWarning("cannot create a clipboardItem");
    }

    item->setAction(clipboardMenu->menuAction());
}

void ContextMenu::createControllerItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QList<ControllerForm *> &conFormList = parent->getUiInfo()->getConFormList();

    if (conFormList.isEmpty() == false) {
        QString menuName = item->getName();

#ifdef CONFIG_DARWIN
        // add dummy icon
        QPixmap pix = QPixmap(QSize(16, 16));
        pix.fill(Qt::transparent);
        controllerMenu = menu->addMenu(QIcon(pix),
                    menuName.isEmpty() ? MENU_CONTROLLER_ITEM_TEXT : menuName);
#else
        controllerMenu = menu->addMenu(
                    menuName.isEmpty() ? MENU_CONTROLLER_ITEM_TEXT : menuName);
#endif
        controllerGroup = new QActionGroup(this);
        controllerMapper = new QSignalMapper(this);
        QObject::connect(controllerMapper, SIGNAL(mapped(int)), this, SLOT(slotController(int)));

        /* shortcuts */
        QAction *conAction = controllerMenu->menuAction();
        QMap<QString, QKeySequence> shortcuts = item->getShortcuts();

        if (shortcuts.isEmpty() == false) {
            QMap<QString, QKeySequence>::const_iterator iter;
            if ((iter = shortcuts.find("prev")) != shortcuts.end()) {
                QShortcut *shortcut = new QShortcut(iter.value(), parent);
                attachShortcut(conAction, shortcut, SLOT(slotConShortcutPrev()));
            }
            if ((iter = shortcuts.find("next")) != shortcuts.end()) {
                QShortcut *shortcut = new QShortcut(iter.value(), parent);
                attachShortcut(conAction, shortcut, SLOT(slotConShortcutNext()));
            }

            if (conAction->shortcut().isEmpty() == true) {
                QShortcut *shortcut = new QShortcut(
                    item->getShortcuts().begin().value(), parent);
                attachShortcut(conAction, shortcut, SLOT(slotConShortcutNext()));
            }
        }

        QAction *action = NULL;
        action = controllerMenu->addAction(GENERIC_TEXT_NONE);
        action->setActionGroup(controllerGroup);
        action->setCheckable(true);
        action->setChecked(true);
        QObject::connect(action, SIGNAL(triggered()), this, SLOT(slotCloseCon()));

        for (int i = 0; i < conFormList.count(); i++) {
            action = controllerMenu->addAction(conFormList.at(i)->getName());
            action->setActionGroup(controllerGroup);
            action->setCheckable(true);
            controllerMapper->setMapping(action, i);
            QObject::connect(action, SIGNAL(triggered()), controllerMapper, SLOT(map()));
        }
    } else {
        qWarning("cannot create a controllerItem");
    }

    item->setSlot(SLOT(slotConShortcutNext()));
    item->setAction(controllerMenu->menuAction());
}

void ContextMenu::createHostKeyboardItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    QMenu *keyboardMenu = menu->addMenu(QIcon(),
        menuName.isEmpty() ? MENU_HOSTKBD_ITEM_TEXT : menuName);
    keyboardGroup = new QActionGroup(this);

    QAction *hostKbdAction = keyboardMenu->addAction(MENU_ON_ITEM_TEXT);
    hostKbdAction->setActionGroup(keyboardGroup);
    hostKbdAction->setCheckable(true);
    QObject::connect(hostKbdAction, SIGNAL(toggled(bool)), this, SLOT(slotHostKeyboard(bool)));

    /* shortcuts */
    // TODO:

    hostKbdAction = keyboardMenu->addAction(MENU_OFF_ITEM_TEXT);
    hostKbdAction->setActionGroup(keyboardGroup);
    hostKbdAction->setCheckable(true);
    hostKbdAction->setChecked(true);

    // item->setSlot(slotHostKeyboardShortcut());
    item->setAction(hostKbdAction);
}

void ContextMenu::createShellItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionShell = addGeneralAction(
        menu, QIcon(QPixmap(":/icons/shell.png")),
        menuName.isEmpty() ? MENU_SHELL_ITEM_TEXT : menuName,
        item->getShortcuts().isEmpty()? NULL :
            new QShortcut(item->getShortcuts().begin().value(), parent),
        SLOT(slotShell()));

    item->setSlot(SLOT(slotShell()));
    item->setAction(actionShell);
}

void ContextMenu::createControlPanelItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionControlPanel = addGeneralAction(
        menu, QIcon(QPixmap(":/icons/control_panel.png")),
        menuName.isEmpty() ? MENU_ECP_ITEM_TEXT : menuName,
        item->getShortcuts().isEmpty()? NULL :
            new QShortcut(item->getShortcuts().begin().value(), parent),
        SLOT(slotControlPanel()));

    item->setSlot(SLOT(slotControlPanel()));
    item->setAction(actionControlPanel);
}

void ContextMenu::createScreenShotItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionScreenShot = addGeneralAction(
        menu, QIcon(QPixmap(":/icons/screen_shot.png")),
        menuName.isEmpty() ? MENU_SCREENSHOT_ITEM_TEXT : menuName,
        item->getShortcuts().isEmpty()? NULL :
            new QShortcut(item->getShortcuts().begin().value(), parent),
        SLOT(slotRequestScreenshot()));

    item->setSlot(SLOT(slotRequestScreenshot()));
    item->setAction(actionScreenShot);
}

void ContextMenu::createAboutItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionAbout = addGeneralAction(
        menu, QIcon(QPixmap(":/icons/about.png")),
        menuName.isEmpty() ? MENU_ABOUT_ITEM_TEXT : menuName,
        item->getShortcuts().isEmpty()? NULL :
            new QShortcut(item->getShortcuts().begin().value(), parent),
        SLOT(slotAbout()));

    item->setSlot(SLOT(slotAbout()));
    item->setAction(actionAbout);
}

void ContextMenu::createSystemResetItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionSystemReset = addGeneralAction(
        menu, QIcon(),
        menuName.isEmpty() ? MENU_FORCECLOSE_ITEM_TEXT : menuName,
        item->getShortcuts().isEmpty()? NULL :
            new QShortcut(item->getShortcuts().begin().value(), parent),
        SLOT(slotSystemReset()));

    item->setSlot(SLOT(slotSystemReset()));
    item->setAction(actionSystemReset);
}

void ContextMenu::createForceCloseItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionForceClose = addGeneralAction(
        menu, QIcon(),
        menuName.isEmpty() ? MENU_FORCECLOSE_ITEM_TEXT : menuName,
        item->getShortcuts().isEmpty()? NULL :
            new QShortcut(item->getShortcuts().begin().value(), parent),
        SLOT(slotForceClose()));

    item->setSlot(SLOT(slotForceClose()));
    item->setAction(actionForceClose);
}

void ContextMenu::createCloseItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionClose = addGeneralAction(
        menu, QIcon(QPixmap(":/icons/close.png")),
        menuName.isEmpty() ? MENU_CLOSE_ITEM_TEXT : menuName,
        item->getShortcuts().isEmpty()? NULL :
            new QShortcut(item->getShortcuts().begin().value(), parent),
        SLOT(slotClose()));

    item->setSlot(SLOT(slotClose()));
    item->setAction(actionClose);
}

QAction *ContextMenu::addGeneralAction(QMenu *menu,
    const QIcon &icon, const QString &text, QShortcut *shortcut, const char *slot)
{
    QAction *action = menu->addAction(text);

#ifdef CONFIG_DARWIN
    // set dummy icon
    if (icon.isNull()) {
        QPixmap pix = QPixmap(QSize(16, 16));
        pix.fill(Qt::transparent);
        action->setIcon(QIcon(pix));
    } else {
        action->setIcon(icon);
    }
#else
    action->setIcon(icon);
#endif
    QObject::connect(action, SIGNAL(triggered()), this, slot);

    attachShortcut(action, shortcut, slot);

    return action;
}

void ContextMenu::attachShortcut(
    QAction *action, QShortcut *shortcut, const char *slot)
{
    if (action != NULL && shortcut != NULL) {
        QObject::connect(shortcut, SIGNAL(activated()), this, slot);
        QObject::connect(shortcut, SIGNAL(activatedAmbiguously()),
            this, SLOT(slotAmbiguousShortcut()));

        action->setShortcut(shortcut->key());
    }
}

/* override */
bool ContextMenu::eventFilter(QObject *obj, QEvent *event)
{
    ContextMenu *menu = dynamic_cast<ContextMenu *>(obj);
    if (menu == NULL) {
        return QObject::eventFilter(obj, event);
    }

    if (event->type() == QEvent::MouseButtonPress ||
        event->type() == QEvent::MouseButtonRelease) {
        QMouseEvent *mouseEvent = dynamic_cast<QMouseEvent *>(event);

        if (mouseEvent != NULL && mouseEvent->button() == Qt::RightButton) {
            /* if menu was selected then filter out the this event */
            if (mouseEvent->x() >= 0 && mouseEvent->y() >= 0 &&
                mouseEvent->x() <= geometry().width() &&
                mouseEvent->y() <= geometry().height()) {
                mouseEvent->ignore(); /* filtering */
                return true;
            }
        }
    } else if (event->type() == QEvent::Show) {
        if (parent->getMainView()->isGrabWindow() == true) {
            parent->getMainView()->releaseWindow();
        }
    }

    return QObject::eventFilter(obj, event);
}

void ContextMenu::slotUndefinedMenu()
{
    QMessageBox::warning(parent, EMULATOR_TITLE, MENU_UNDEFINED_ERROR);
}

void ContextMenu::slotAmbiguousShortcut()
{
    /* When a shortcut's key sequence is completed, activatedAmbiguously()
     * is emitted if the key sequence is still ambiguous (i.e., it is the
     * start of one or more other shortcuts). */
    qWarning("one shortcut key was overlapped with another");

    QMessageBox::warning(parent, EMULATOR_TITLE, MENE_AMBIGUOUS_SHORTCUT);
}

void ContextMenu::slotDetailedInfo()
{
    qDebug("VM info");

    if (infoDialog == NULL) {
        infoDialog = new DetailedInfoDialog((QWidget *)parent);
    }

    infoDialog->show();

#ifdef CONFIG_LINUX
    slotOnTop(parent->getUiState()->isOnTop());
#endif
}

void ContextMenu::slotOnTop(bool on)
{
    qDebug("stays on top: %s", on? "on" : "off");

#ifdef CONFIG_LINUX
    /* On Ubuntu, all of the child windows which are higher than parent window in z-order
     * should be getting a "ABOVE" state. */

    QWidgetList list = QApplication::topLevelWidgets();
    QWidget *widget = NULL;
    for (int i = 0; i < list.count(); i++) {
        widget = list.at(i);
        if (widget->isWindow() && widget->parentWidget() == parent &&
            this != widget) {
            UiUtil::setTopMost(widget, on);
        }
    }
#endif

    UiUtil::setTopMost(parent, on);

    if (actionOnTop != NULL) {
        actionOnTop->setChecked(on);
    }
    parent->getUiState()->setOnTop(on);
}

void ContextMenu::slotOnTopShortcut()
{
    /* toggle */
    slotOnTop(!actionOnTop->isChecked());

    qDebug() << "shortcut:" << actionOnTop->text() << actionOnTop->isChecked();
}

void ContextMenu::slotMove()
{
    parent->turnOnMovingMode();
}

void ContextMenu::slotSwitch(int index)
{
    qDebug("switch: %d", index);

    parent->switchForm(index);
}

void ContextMenu::slotSwitchShortcutPrev()
{
    QList<QAction *> switchActions = switchGroup->actions();
    if (switchActions.count() < 2) {
        return;
    }

    int index = 0;

    QAction *action = switchGroup->checkedAction();
    if (action != NULL) {
        index = switchActions.indexOf(action);
        if (index == 0) {
            index = switchActions.count() - 1;
        } else {
            index--;
        }
    }

    QAction *prevAction = switchActions.at(index);
    prevAction->setChecked(true);
    prevAction->trigger();

    qDebug() << "shortcut: prev" << switchMenu->title() << prevAction->text();
}

void ContextMenu::slotSwitchShortcutNext()
{
    QList<QAction *> switchActions = switchGroup->actions();
    if (switchActions.count() < 2) {
        return;
    }

    int index = 0;

    QAction *action = switchGroup->checkedAction();
    if (action != NULL) {
        index = switchActions.indexOf(action);
        if (index == switchActions.count() - 1) {
            index = 0;
        } else {
            index++;
        }
    }

    QAction *nextAction = switchActions.at(index);
    nextAction->setChecked(true);
    nextAction->trigger();

    qDebug() << "shortcut: next" << switchMenu->title() << nextAction->text();
}

void ContextMenu::slotScale(int scale)
{
    qDebug("scale: %d", scale);

    parent->scaleForm(scale);
}

void ContextMenu::slotClipboardShortcutPrev()
{
    QList<QAction *> clipboardActions = clipboardGroup->actions();
    if (clipboardActions.count() < 2) {
        return;
    }

    int index = 0;

    QAction *action = clipboardGroup->checkedAction();
    if (action != NULL) {
        index = clipboardActions.indexOf(action);
        if (index == 0) {
            index = clipboardActions.count() - 1;
        } else {
            index--;
        }
    }

    QAction *prevAction = clipboardActions.at(index);
    prevAction->setChecked(true);
    prevAction->trigger();

    qDebug() << "shortcut: prev" << clipboardMenu->title() << prevAction->text();
}

void ContextMenu::slotClipboardShortcutNext()
{
    QList<QAction *> clipboardActions = clipboardGroup->actions();
    if (clipboardActions.count() < 2) {
        return;
    }

    int index = 0;

    QAction *action = clipboardGroup->checkedAction();
    if (action != NULL) {
        index = clipboardActions.indexOf(action);
        if (index == clipboardActions.count() - 1) {
            index = 0;
        } else {
            index++;
        }
    }

    QAction *nextAction = clipboardActions.at(index);
    nextAction->setChecked(true);
    nextAction->trigger();

    qDebug() << "shortcut: next" << clipboardMenu->title() << nextAction->text();
}


void ContextMenu::slotScaleShortcutPrev()
{
    QList<QAction *> scaleActions = scaleGroup->actions();
    if (scaleActions.count() < 2) {
        return;
    }

    int index = 0;

    QAction *action = scaleGroup->checkedAction();
    if (action != NULL) {
        index = scaleActions.indexOf(action);
        if (index == 0) {
            index = scaleActions.count() - 1;
        } else {
            index--;
        }
    }

    QAction *prevAction = scaleActions.at(index);
    prevAction->setChecked(true);
    prevAction->trigger();

    qDebug() << "shortcut: prev" << scaleMenu->title() << prevAction->text();
}

void ContextMenu::slotScaleShortcutNext()
{
    QList<QAction *> scaleActions = scaleGroup->actions();
    if (scaleActions.count() < 2) {
        return;
    }

    int index = 0;

    QAction *action = scaleGroup->checkedAction();
    if (action != NULL) {
        index = scaleActions.indexOf(action);
        if (index == scaleActions.count() - 1) {
            index = 0;
        } else {
            index++;
        }
    }

    QAction *nextAction = scaleActions.at(index);
    nextAction->setChecked(true);
    nextAction->trigger();

    qDebug() << "shortcut: next" << scaleMenu->title() << nextAction->text();
}

void ContextMenu::slotController(int index)
{
    qDebug("controller: %d", index);

    parent->openController(index,
        parent->getUiState()->getConState()->getRecentlyDockPos());

    if (infoDialog != NULL && infoDialog->isVisible() == true) {
        /* update controller shortcut info */
        infoDialog->updateShortcutTableItems();
    }
}

void ContextMenu::slotClipboard(int type)
{
    qDebug("shared clipboard: %d", type);
    this->parent->getDisplay()->getClipboard()->setType(static_cast<ClipboardType>(type));
}

void ContextMenu::slotCloseCon()
{
    qDebug("controller: None");

    parent->closeController();
    parent->getUiState()->getConState()->setConFormIndex(-1);

    if (infoDialog != NULL && infoDialog->isVisible() == true) {
        /* update controller shortcut info */
        infoDialog->updateShortcutTableItems();
    }
}

void ContextMenu::slotConShortcutPrev()
{
    QList<QAction *> conActions = controllerGroup->actions();
    if (conActions.count() < 2) {
        return;
    }

    int index = 0;

    QAction *action = controllerGroup->checkedAction();
    if (action != NULL) {
        index = conActions.indexOf(action);
        if (index == 0) {
            index = conActions.count() - 1;
        } else {
            index--;
        }
    }

    QAction *prevAction = conActions.at(index);
    prevAction->setChecked(true);
    prevAction->trigger();

    qDebug() << "shortcut: prev" << controllerMenu->title() << prevAction->text();
}

void ContextMenu::slotConShortcutNext()
{
    QList<QAction *> conActions = controllerGroup->actions();
    if (conActions.count() < 2) {
        return;
    }

    int index = 0;

    QAction *action = controllerGroup->checkedAction();
    if (action != NULL) {
        index = conActions.indexOf(action);
        if (index == conActions.count() - 1) {
            index = 0;
        } else {
            index++;
        }
    }

    QAction *nextAction = conActions.at(index);
    qDebug() << "shortcut next:" << controllerMenu->title() <<
        '<' << nextAction->text();

    nextAction->setChecked(true);
    nextAction->trigger();
}

void ContextMenu::slotShell()
{
    qDebug("SDB shell");

    const QString sdbPath = sdbHelper->getSdbPath();

    QFileInfo sdbFileInfo(sdbPath);
    if (sdbFileInfo.exists() == false) {
        parent->showMsgBox(QMessageBox::Warning, MSG_SDB_NOT_EXIST + sdbPath);
        return;
    }

    if (!is_sdb_daemon_initialized()) {
        parent->showMsgBox(QMessageBox::Warning, MSG_SDB_NOT_READY);
        return;
    }

    /* start command in a new process */
    sdbHelper->openShell(vmName);
}

void ContextMenu::launchControlPanel(QString& command,
        QStringList& arguments)
{
    const char *https_proxy_addr = get_https_proxy_addr();
    if (https_proxy_addr) {
        char **proxy = g_strsplit(https_proxy_addr, ":", 2);
        if (proxy[0] && proxy[1]) {
            QString httpsProxyAddr = "-Dhttps.proxyHost=" + QString(proxy[0]);
            QString httpsProxyPort = "-Dhttps.proxyPort=" + QString(proxy[1]);
            if (httpsProxyAddr != NULL && httpsProxyPort != NULL) {
                arguments << httpsProxyAddr << httpsProxyPort;
            }
        }
        g_strfreev(proxy);
    }


    QString loggingCommand = QString("launching ecp: \"" + command + "\"");

    QStringList wrapArguments;
    for (int i = 0; i < arguments.size(); ++i) {
        QString wrapArgument = QString("\"" + arguments.at(i) + "\"");
         wrapArguments << wrapArgument;
         loggingCommand += " " + wrapArgument;
    }

    qInfo() << loggingCommand;

    QString workingDir = QFileInfo(command).canonicalPath();
#ifndef CONFIG_WIN32
    try {
        QProcess::startDetached(command, arguments, workingDir);
    } catch (QString &error) {
        parent->showMsgBox(QMessageBox::Warning, MSG_INVALID_ECP_OPEN + error);
        return;
    }
#else
    QString winArguments = QString("\"" + command +"\"");
    for (int i = 0; i < arguments.size(); ++i) {
        winArguments += " \"" + arguments.at(i) + "\"";
    }

    PROCESS_INFORMATION pinfo;

    STARTUPINFOW startupInfo = { sizeof(STARTUPINFO), 0, 0, 0,
        (ulong)CW_USEDEFAULT, (ulong)CW_USEDEFAULT,
        (ulong)CW_USEDEFAULT, (ulong)CW_USEDEFAULT,
        0, 0, 0, STARTF_USESHOWWINDOW, SW_HIDE, 0, 0, 0, 0, 0
    };
    bool success = CreateProcessW(0, (LPWSTR)winArguments.utf16(),
            0, 0, FALSE, CREATE_UNICODE_ENVIRONMENT | CREATE_NEW_CONSOLE, 0,
            workingDir.isEmpty() ? 0 : (LPCWSTR)workingDir.utf16(),
            &startupInfo, &pinfo);


    if (!success) {
        QString error = QString::number(GetLastError());
        qWarning() << qPrintable(QString("error occured during launching \
                    ECP: ") + error);
        parent->showMsgBox(QMessageBox::Warning, MSG_INVALID_ECP_OPEN + error);
    }

    CloseHandle(pinfo.hThread);
    CloseHandle(pinfo.hProcess);
#endif
}

void ContextMenu::slotControlPanel()
{
    qDebug("Control Panel");

    QString command;
    QStringList arguments;

    // check for new ECP
#if defined(CONFIG_WIN32)
    QString tmpEcpCommand = QDir(QCoreApplication::applicationDirPath() +
            QDir::separator() + SDK_EMULATOR_TOOLS_BIN_PATH +
            SDK_ECP_FILE + ".cmd").absolutePath();
    QString ecpCommand = QDir::toNativeSeparators(tmpEcpCommand);
#elif defined(CONFIG_LINUX)
    QString ecpCommand = QDir(QCoreApplication::applicationDirPath() +
            QDir::separator() + SDK_EMULATOR_TOOLS_BIN_PATH +
            SDK_ECP_FILE).absolutePath();
#else
    QString ecpCommand = QDir(QCoreApplication::applicationDirPath() +
            QDir::separator() + SDK_EMULATOR_TOOLS_BIN_PATH +
            SDK_ECP_FILE + ".app").absolutePath();
#endif
    if (QFileInfo(ecpCommand).exists()) {
#if defined(CONFIG_DARWIN)
        // In mac os x, launch .app using "open" command
        // ex : open -n  emulator-control-panel.app --args vm_name=... platform_version=...
        command = "open";
        arguments << "-n" << ecpCommand << "--args";
#else
        command = ecpCommand;
#endif
        QString vmNameOpt = "vm_name=" + parent->getUiInfo()->getVmName();
        QString platformVersionOpt = "platform_version=" +
            QString::fromLocal8Bit(get_platform_version());
        QString profileOpt = "profile=" +
            QString::fromLocal8Bit(get_profile_name());
        QString basePortOpt =
            "base_port=" + QString::number(parent->getUiInfo()->getBasePort());

        arguments << vmNameOpt << platformVersionOpt << profileOpt
            << basePortOpt;

        // we have standalone command for ECP
        // we respect standalone command, so nothing to do
        launchControlPanel(command, arguments);

        return;
    }

    // check for old ECP
    QString oldJar = QDir(QCoreApplication::applicationDirPath() +
            QDir::separator() + SDK_EMULATOR_BIN_PATH +
            SDK_ECP_FILE_JAR).absolutePath();
    if (QFileInfo(oldJar).exists()) {
        // we do not have standalone command for ECP
        // we may have SWT based ECP

        // find java path
        const char *path;
        get_java_path(&path);

        if (path) {
            command = QString::fromLocal8Bit(path);
        } else {
            // can not enter here...
            parent->showMsgBox(QMessageBox::Warning, MSG_INVALID_JAVA_PATH);
            return;
        }

#if defined(__x86_64__) || defined(_WIN64)
        arguments << "-d64";
#endif
#ifdef CONFIG_DARWIN
        /* SWT Display must be created on main thread due to Cocoa restrictions */
        arguments << "-XstartOnFirstThread";
#endif
        arguments << "-jar" << oldJar;

        QString vmNameOpt = "vmname=" + parent->getUiInfo()->getVmName();
        QString profileOpt = "profile=" +
            QString::fromLocal8Bit(get_profile_name());
        QString basePortOpt = "base.port=" +
            QString::number(parent->getUiInfo()->getBasePort());

        arguments << vmNameOpt << profileOpt << basePortOpt;

        launchControlPanel(command, arguments);

        return;
    }

    // we can not launch ControlPanel
    parent->showMsgBox(QMessageBox::Warning, MSG_ECP_NOT_EXIST);

    return;
}

void ContextMenu::slotRequestScreenshot()
{
    qDebug("request screenshot");

    parent->capture();
}

void ContextMenu::slotShowScreenshot(const QPixmap &screenshot)
{
    qDebug("show screenshot");

    if (screenshotDialog == NULL) {
        screenshotDialog = new ScreenShotDialog(parent);
    }

    screenshotDialog->slotRefresh(screenshot);
    screenshotDialog->show();

#ifdef CONFIG_LINUX
    slotOnTop(parent->getUiState()->isOnTop());
#endif
}

void ContextMenu::slotHostKeyboard(bool on)
{
    qDebug("host keyboard: %s", on? "on" : "off");

    if (on) {
        do_hotplug(ATTACH_HOST_KEYBOARD, NULL, 0);
    } else {
        do_hotplug(DETACH_HOST_KEYBOARD, NULL, 0);
    }
}

void ContextMenu::slotAbout()
{
    qDebug("about");

    if (aboutDialog == NULL) {
        aboutDialog = new AboutDialog((QWidget *)parent);
    }

    aboutDialog->show();

#ifdef CONFIG_LINUX
    slotOnTop(parent->getUiState()->isOnTop());
#endif
}

void ContextMenu::slotDeviceReset()
{
    qDebug("System reset request.");
    qemu_system_reset_request();
    qDebug("Done for system reset request.");
}

void ContextMenu::slotSystemReset()
{
    int result = QMessageBox::question(this, EMULATOR_TITLE,
        MSG_SYSTEM_RESET_POPUP, QMessageBox::Yes, QMessageBox::No | QMessageBox::Default);

    if (result == QMessageBox::Yes) {
        qDebug() << "Reboot.";

        send_shutdown_request(MENU_ACTION_REBOOT);

        rebootTimer->start();
    } else {
        qDebug() << "cancelled to reboot.";
    }
}

void ContextMenu::slotForceClose()
{
    qDebug("force close");

    parent->close();
}

void ContextMenu::slotPwkeyRelease()
{
    do_hw_key_event(KEY_RELEASED, HARD_KEY_POWER);
}

void ContextMenu::slotClose()
{
    qDebug("close");

    do_hw_key_event(KEY_PRESSED, HARD_KEY_POWER);

    longPressTimer->setInterval(CLOSE_POWER_KEY_INTERVAL);
    longPressTimer->setSingleShot(true);
    QObject::connect(longPressTimer, SIGNAL(timeout()), this, SLOT(slotPwkeyRelease()));
    longPressTimer->start();
}

QSignalMapper *ContextMenu::getSwitchMapper()
{
    return switchMapper;
}

QSignalMapper *ContextMenu::getScaleMapper()
{
    return scaleMapper;
}

QSignalMapper *ContextMenu::getControllerMapper()
{
    return controllerMapper;
}

ContextMenu::~ContextMenu()
{
    qDebug("destroy menu");

    delete sdbHelper;

    longPressTimer->stop();

    rebootTimer->stop();
}
