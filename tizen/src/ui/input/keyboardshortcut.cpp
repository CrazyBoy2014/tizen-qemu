/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Sungmin Ha <sungmin82.ha@samsung.com>
 * GiWoong Kim <giwoong.kim@samsung.com>
 * Sangho Park <sangho1206.park@samsung.com>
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

#include "keyboardshortcut.h"
#include "resource/ui_strings.h"
#include "mainwindow.h"

extern "C" {
#include "util/ui_operations.h"
}

KeyboardShortcut::KeyboardShortcut(QWidget *parent) : QWidget(parent)
{
    this->parent = (MainWindow *)parent;
    this->hide();
}

void KeyboardShortcut::removeControllerShortcut()
{
    for (int index = 0; index < controllerShortcutList.count(); index++) {
        delete controllerShortcutList.at(index);
    }

    controllerShortcutList.clear();
    controllerShortcutMap.clear();

    qDebug() << "Removed controller shortcuts";
}

void KeyboardShortcut::removeHwKeyShortcut()
{
    for (int index = 0; index < hwKeyShortcutList.count(); index++) {
        delete hwKeyShortcutList.at(index);
    }

    hwKeyShortcutList.clear();
    hwKeyShortcutMap.clear();

    qDebug() << "Removed hwKey shortcuts";
}

void KeyboardShortcut::removePopupMenuShortcut()
{
    for (int index = 0; index < popupMenuShortcutList.count(); index++) {
        delete popupMenuShortcutList.at(index);
    }

    popupMenuShortcutList.clear();
    popupMenuShortcutMap.clear();

    qDebug() << "Removed popupMenu shortcuts";
}

void KeyboardShortcut::registShortcutKey(QShortcut *shortcut, QString item)
{
    QSignalMapper *mapper = new QSignalMapper(this);
    if (!mapper || !shortcut) {
        qDebug() << "regist HwKey shortcut failed.";
        return;
    }

    connect(shortcut, SIGNAL(activated()), mapper, SLOT(map()));
    mapper->setMapping(shortcut, item);
    connect(mapper, SIGNAL(mapped(const QString &)), this, SLOT(slotShortcutHwKey(const QString &)));
}

void KeyboardShortcut::setKeyboardShortcutController()
{
    DockingController *dct = parent->getDockingCon();
    FloatingController *fct = parent->getFloatingCon();

    if (dct) {
        controllerKeyList = dct->getConView()->getKeyList();
    } else if (fct) {
        controllerKeyList = fct->getConView()->getKeyList();
    } else {
        qDebug() << "controllerKeyList is not exist!";
        return;
    }

    qDebug() << "Set keyboard shortcut ControllerKeys.";
    for (int index = 0; index < controllerKeyList.count(); index++) {
        HardwareKey *controllerKey = controllerKeyList.at(index);
        if (controllerKey) {
            if (!controllerKey->getKeySequence().isEmpty()) {
                QShortcut *shortcut = new QShortcut(
                    QKeySequence::fromString(controllerKey->getKeySequence()), parent);
                registShortcutKey(shortcut, controllerKey->getName());

                controllerShortcutList.append(shortcut);
                controllerShortcutMap.insert(
                    controllerKey->getName(), controllerKey->getKeySequence());
            }
        } else {
            qDebug() << "controllerKeyList.at(" << index << ") is NULL";
        }
    }
}

void KeyboardShortcut::setKeyboardShortcutHwKey()
{
    UIInformation *uiInfo = parent->uiInfo;

    if (uiInfo) {
        if (uiInfo->getMainForm() != NULL) {
            if (uiInfo->getMainForm()->keyList.count() > 0) {
                hwKeyList = uiInfo->getMainForm()->keyList;
            } else if (uiInfo->getMainForm()->keyList.count() == 0) {
                qWarning() << "hwKey is not exist";
                return;
            } else {
                qWarning() << "hwKeyList is not exist";
                return;
            }
        } else {
            qWarning() << "uiInfo->getMainForm() is NULL";
        }
    } else {
        qWarning() << "uiInfo is NULL";
        return;
    }

    qDebug() << "Set keyboard shortcut HwKeys.";
    for (int index = 0; index < hwKeyList.count(); index++) {
        HardwareKey *hwKey = hwKeyList.at(index);
        if (hwKey) {
            if (!hwKey->getKeySequence().isEmpty()) {
                QShortcut *shortcut = new QShortcut(
                    QKeySequence::fromString(hwKey->getKeySequence()), parent);
                registShortcutKey(shortcut, hwKey->getName());

                hwKeyShortcutList.append(shortcut);
                hwKeyShortcutMap.insert(hwKey->getName(), hwKey->getKeySequence());
            }
        } else {
            qDebug() << "hwKeyList.at(" << index << ") is NULL";
        }
    }
}

void KeyboardShortcut::setKeyboardShortcutContextMenu(
    MenuItem *item, QString property, QString keySequence)
{
    QShortcut *shortcut = new QShortcut(QKeySequence::fromString(keySequence), parent);
    int itemType = item->getType();
    QString itemName = item->getName();

    switch (itemType) {
        case MenuItemType::closeItem:
            connect(shortcut, SIGNAL(activated()), this, SLOT(slotShortcutClose()));
            break;
        case MenuItemType::infoItem:
            connect(shortcut, SIGNAL(activated()), this, SLOT(slotShortcutDetailedInfo()));
            if (itemName.isEmpty()) {
                itemName = DETAILED_INFO_TITLE;
            }
            break;
        case MenuItemType::onTopItem:
            connect(shortcut, SIGNAL(activated()), this, SLOT(slotShortcutTopMost()));
            break;
        case MenuItemType::hostKeyboardItem:
            connect(shortcut, SIGNAL(activated()), this, SLOT(slotShortcutHostKeyboard()));
            break;
        case MenuItemType::forceCloseItem:
            connect(shortcut, SIGNAL(activated()), this, SLOT(slotShortcutForceClose()));
            break;
        case MenuItemType::shellItem:
            connect(shortcut, SIGNAL(activated()), this, SLOT(slotShortcutShell()));
            break;
        case MenuItemType::controlPanelItem:
            connect(shortcut, SIGNAL(activated()), this, SLOT(slotShortcutControlPanel()));
            break;
        case MenuItemType::screenShotItem:
            connect(shortcut, SIGNAL(activated()), this, SLOT(slotShortcutRequestScreenshot()));
            break;
        case MenuItemType::controllerItem:
            connect(shortcut, SIGNAL(activated()), this, SLOT(slotShortcutController()));
            break;
        case MenuItemType::scaleItem:
            if (property == "prev") {
                connect(shortcut, SIGNAL(activated()), this, SLOT(slotShortcutScalePrev()));
            } else if (property == "next") {
                connect(shortcut, SIGNAL(activated()), this, SLOT(slotShortcutScaleNext()));
            } else {
                qDebug() << "undefined property: " << property;
            }
            break;
        case MenuItemType::switchItem:
            if (property == "prev") {
                connect(shortcut, SIGNAL(activated()), this, SLOT(slotShortcutSwitchPrev()));
            } else if (property == "next") {
                connect(shortcut, SIGNAL(activated()), this, SLOT(slotShortcutSwitchNext()));
            } else {
                qDebug() << "undefined property: " << property;
            }
            break;
        default:
            qDebug() << "undefined item type: " << itemType;
            return;
    }

    if (!property.isEmpty()) {
        itemName.append(" " + property);
    }

    popupMenuShortcutList.append(shortcut);
    popupMenuShortcutMap.insert(itemName, keySequence);
}

void KeyboardShortcut::slotShortcutClose()
{
    parent->getPopupMenu()->slotClose();
}

void KeyboardShortcut::slotShortcutDetailedInfo()
{
    parent->getPopupMenu()->slotDetailedInfo();
}

void KeyboardShortcut::slotShortcutShell()
{
    parent->getPopupMenu()->slotShell();
}

void KeyboardShortcut::slotShortcutRequestScreenshot()
{
    parent->getPopupMenu()->slotRequestScreenshot();
}

void KeyboardShortcut::slotShortcutForceClose()
{
    parent->getPopupMenu()->slotForceClose();
}

void KeyboardShortcut::slotShortcutControlPanel()
{
    parent->getPopupMenu()->slotControlPanel();
}

void KeyboardShortcut::slotShortcutTopMost()
{
    QAction *action = parent->getPopupMenu()->getActionTopMost();
    parent->getPopupMenu()->slotTopMost(!action->isChecked());
}

void KeyboardShortcut::slotShortcutSwitchPrev()
{
    QAction *action = parent->getPopupMenu()->switchGroup->checkedAction();
    QList<QAction *> switchList = parent->getPopupMenu()->switchGroup->actions();

    if (!action) {
        qWarning() << "switch prev failed.";
        return;
    }

    int index = switchList.indexOf(action);
    if (index == switchList.count() - 1) {
        index = 0;
    } else {
        index++;
    }

    QAction *nextSwitchAction = switchList.at(index);
    nextSwitchAction->setChecked(true);
    nextSwitchAction->trigger();
}

void KeyboardShortcut::slotShortcutSwitchNext()
{
    QAction *action = parent->getPopupMenu()->switchGroup->checkedAction();
    QList<QAction *> switchList = parent->getPopupMenu()->switchGroup->actions();

    if (!action) {
        qWarning() << "switch next failed.";
        return;
    }

    int index = switchList.indexOf(action);
    if (index == 0) {
        index = switchList.count() - 1;
    } else {
        index--;
    }

    QAction *nextSwitchAction = switchList.at(index);
    nextSwitchAction->setChecked(true);
    nextSwitchAction->trigger();
}

void KeyboardShortcut::slotShortcutScaleNext()
{
    QAction *action = parent->getPopupMenu()->scaleGroup->checkedAction();
    QList<QAction *> scaleList = parent->getPopupMenu()->scaleGroup->actions();

    if (!action) {
        qWarning() << "scale next failed.";
        return;
    }

    int index = scaleList.indexOf(action);
    if (index == 0) {
        index = scaleList.count() - 1;
    } else {
        index--;
    }

    QAction *nextScaleAction = scaleList.at(index);
    nextScaleAction->setChecked(true);
    nextScaleAction->trigger();
}

void KeyboardShortcut::slotShortcutScalePrev()
{
    QAction *action = parent->getPopupMenu()->scaleGroup->checkedAction();
    QList<QAction *> scaleList = parent->getPopupMenu()->scaleGroup->actions();

    if (!action) {
        qWarning() << "scale prev failed.";
        return;
    }

    int index = scaleList.indexOf(action);
    if (index == scaleList.count() - 1) {
        index = 0;
    } else {
        index++;
    }

    QAction *nextScaleAction = scaleList.at(index);
    nextScaleAction->setChecked(true);
    nextScaleAction->trigger();
}

void KeyboardShortcut::slotShortcutController()
{
    QAction *action = parent->getPopupMenu()->controllerGroup->checkedAction();
    QList<QAction *> controllerList = parent->getPopupMenu()->controllerGroup->actions();

    if (!action) {
        qWarning() << "change controller failed.";
        return;
    }

    int last_index = controllerList.count() - 1;
    int index = controllerList.indexOf(action) + 1;

    if (index > last_index) {
        index = 0;
    }

    QAction *nextControllerAction = controllerList.at(index);
    if (!nextControllerAction) {
        qWarning() << "controllerList.at(" << index << ") is NULL";
        return;
    }

    nextControllerAction->setChecked(true);
    nextControllerAction->trigger();
}

void KeyboardShortcut::slotShortcutHostKeyboard()
{
    QAction *action = parent->getPopupMenu()->keyboardGroup->checkedAction();
    QList<QAction *> keyboardStatusList = parent->getPopupMenu()->keyboardGroup->actions();

    if (!action) {
        qWarning() << "HostKeyboard enable/disable failed";
        return;
    }

    int index = 0;
    if (action->text().contains(MENU_ON_ITEM_TEXT)) {
        for (index = 0; index < keyboardStatusList.count(); index++) {
            if (keyboardStatusList.at(index)->text().contains(MENU_OFF_ITEM_TEXT)) {
                break;
            }
        }
    } else {
        for (index = 0; index < keyboardStatusList.count(); index++) {
            if (keyboardStatusList.at(index)->text().contains(MENU_ON_ITEM_TEXT)) {
                break;
            }
        }
    }

    keyboardStatusList.at(index)->setChecked(true);
}

int KeyboardShortcut::getHwKeyCode(QString item)
{
    int index = 0, keyCode = 0;

    for (index = 0; index < hwKeyList.count(); index++) {
        if (hwKeyList.at(index)->getName().compare(item) == 0) {
            keyCode = hwKeyList.at(index)->
                getKeycodeType()->getShortPressKeycode();
            break;
        }
    }

    if (index == hwKeyList.count()) {
        for (index = 0; index < controllerKeyList.count(); index++) {
            if (controllerKeyList.at(index)->getName().compare(item) == 0) {
                keyCode = controllerKeyList.at(index)->
                    getKeycodeType()->getShortPressKeycode();
                break;
            }
        }

        if (index == controllerKeyList.count()) {
            qWarning() << item << "is not exist in KeyList";
        }
    }

    return keyCode;
}

void KeyboardShortcut::doHwKeyEvent(int keyCode)
{
    do_hw_key_event(KEY_PRESSED, keyCode);
    do_hw_key_event(KEY_RELEASED, keyCode);
}

void KeyboardShortcut::slotShortcutHwKey(const QString &name)
{
    int keyCode = getHwKeyCode(name);
    doHwKeyEvent(keyCode);
}

QList<QShortcut *> KeyboardShortcut::getControllerShortcutList()
{
    return controllerShortcutList;
}

QList<QShortcut *> KeyboardShortcut::getPopupMenuShortcutList()
{
    return popupMenuShortcutList;
}

QList<QShortcut *> KeyboardShortcut::getHwKeyShortcutList()
{
    return hwKeyShortcutList;
}

QMap<QString, QString> KeyboardShortcut::getPopupMenuShortcutMap()
{
    return popupMenuShortcutMap;
}

QMap<QString, QString> KeyboardShortcut::getHwKeyShortcutMap()
{
    return hwKeyShortcutMap;
}

QMap<QString, QString> KeyboardShortcut::getControllerShortcutMap()
{
    return controllerShortcutMap;
}

KeyboardShortcut::~KeyboardShortcut()
{
    removeHwKeyShortcut();
    removeControllerShortcut();
    removePopupMenuShortcut();

    qDebug("destroy keyboard shortcut");
}
