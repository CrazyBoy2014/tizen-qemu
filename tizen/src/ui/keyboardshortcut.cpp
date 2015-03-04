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
#include "mainwindow.h"

KeyboardShortcut::KeyboardShortcut(QWidget *parent) : QWidget(parent)
{
    this->parent = (MainWindow *)parent;
}

void KeyboardShortcut::removeControllerShortcut()
{
    for (int index = 0; index < controllerShortcutList.count(); index++) {
        delete controllerShortcutList.at(index);
    }

    controllerShortcutList.clear();
    controllerShortcutMap.clear();

    /* synchronization of shortcut info tab */
    DetailedInfoDialog *dialog = parent->getPopupMenu()->getInfoDialog();
    if (dialog) {
        dialog->removeDataTable(dialog->getShortcutInfoTable(),
                                    0, dialog->getShortcutInfoTable()->rowCount());
        dialog->setShortcutInfoTable(popupMenuShortcutMap);
        dialog->setShortcutInfoTable(hwKeyShortcutMap);
    } else {
        qDebug() << "InfoDialog is NULL";
    }

    qDebug() << "Removed controller shortcuts";
}

void KeyboardShortcut::removeHwKeyShortcut()
{
    for (int index = 0; index < hwKeyShortcutList.count(); index++) {
        delete hwKeyShortcutList.at(index);
    }

    hwKeyShortcutList.clear();
    hwKeyShortcutMap.clear();

    /* synchronization of shortcut info tab */
    DetailedInfoDialog *dialog = parent->getPopupMenu()->getInfoDialog();
    if (dialog) {
        dialog->removeDataTable(dialog->getShortcutInfoTable(),
                                    0, dialog->getShortcutInfoTable()->rowCount());
        dialog->setShortcutInfoTable(popupMenuShortcutMap);
        dialog->setShortcutInfoTable(controllerShortcutMap);
    } else {
        qDebug() << "InfoDialog is NULL";
    }

    qDebug() << "Removed hwKey shortcuts";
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
            if (!controllerKey->keySequence.isEmpty()) {
                QShortcut *shortcut = new QShortcut(QKeySequence::fromString(controllerKey->keySequence), parent); 
                registShortcutKey(shortcut, controllerKey->name);

                controllerShortcutList.append(shortcut);
                controllerShortcutMap.insert(controllerKey->name, controllerKey->keySequence);

                /* insert shortcut controllerKey into shortcut info tab */
                DetailedInfoDialog *dialog = parent->getPopupMenu()->getInfoDialog();
                if (dialog) {
                    int row = dialog->getShortcutInfoTable()->rowCount();
                    dialog->setDataTable(dialog->getShortcutInfoTable(),
                                            controllerKey->name, controllerKey->keySequence, row);
                } else {
                    qDebug() << "DetailedInfoDialog is NULL";
                }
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
                qDebug() << "hwKey is not exist";
                return;
            } else {
                qDebug() << "hwKeyList is not exist";
                return;
            }
        } else {
            qDebug() << "uiInfo->getMainForm() is NULL";
        }
    } else {
        qDebug() << "uiInfo is NULL";
        return;
    }

    qDebug() << "Set keyboard shortcut HwKeys.";
    for (int index = 0; index < hwKeyList.count(); index++) {
        HardwareKey *hwKey = hwKeyList.at(index);
        if (hwKey) {
            if (!hwKey->keySequence.isEmpty()) {
                QShortcut *shortcut = new QShortcut(QKeySequence::fromString(hwKey->keySequence), parent);
                registShortcutKey(shortcut, hwKey->name);

                hwKeyShortcutList.append(shortcut);
                hwKeyShortcutMap.insert(hwKey->name, hwKey->keySequence);
            }
        } else {
            qDebug() << "hwKeyList.at(" << index << ") is NULL";
        }
    }
}

void KeyboardShortcut::setKeyboardShortcutContextMenu(MenuItem *item, QString property, QString keySequence)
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
        qDebug() << "switch prev failed.";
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
        qDebug() << "switch next failed.";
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
        qDebug() << "scale next failed.";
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
        qDebug() << "scale prev failed.";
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
        qDebug() << "change controller failed.";
        return;
    }

    int last_index = controllerList.count() - 1;
    int index = controllerList.indexOf(action) + 1;

    if (index > last_index) {
        index = 0;
    }

    QAction *nextControllerAction = controllerList.at(index);
    if (!nextControllerAction) {
        qDebug() << "controllerList.at(" << index << ") is NULL";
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
        qDebug() << "HostKeyboard enable/disable failed";
        return;
    }

    int index = 0;
    if (action->text().contains(KEYBOARD_ON)) {
        for (index = 0; index < keyboardStatusList.count(); index++) {
            if (keyboardStatusList.at(index)->text().contains(KEYBOARD_OFF)) {
                break;
            }
        }
    } else {
        for (index = 0; index < keyboardStatusList.count(); index++) {
            if (keyboardStatusList.at(index)->text().contains(KEYBOARD_ON)) {
                break;
            }
        }
    }

    keyboardStatusList.at(index)->setChecked(true);
}

int KeyboardShortcut::getHwKeyCode(const char *item)
{
    int index = 0, keyCode = 0;

    for (index = 0; index < hwKeyList.count(); index++) {
        if (strcmp(hwKeyList.at(index)->name.toLocal8Bit().data(), item) == 0) {
            keyCode = hwKeyList.at(index)->keycode;
            break;
        }
    }

    if (index == hwKeyList.count()) {
        qDebug() << item << "is not exist in KeyList";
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
    int keyCode = getHwKeyCode(name.toLocal8Bit().data());
    doHwKeyEvent(keyCode);
}

QList<QShortcut *> KeyboardShortcut::getControllerShortcutList()
{
    return controllerShortcutList;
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
    qDebug("destroy keyboard shortcut");
}
