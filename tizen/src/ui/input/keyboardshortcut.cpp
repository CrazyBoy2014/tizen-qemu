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

QList<QShortcut *> KeyboardShortcut::getHwKeyShortcutList()
{
    return hwKeyShortcutList;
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

    qDebug("destroy keyboard shortcut");
}
