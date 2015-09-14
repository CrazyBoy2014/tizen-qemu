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
    this->win = (MainWindow *)parent;

    mapper = new QSignalMapper(this);
    connect(mapper, SIGNAL(mapped(int)), this, SLOT(slotHwKeyShortcut(int)));

    hide();

    registerHwKeyShortcuts(win->getUiInfo()->getMainForm()->getKeyList());
}

QMap<HardwareKey *, QShortcut *> &KeyboardShortcut::getHwKeyShortcutMap()
{
    return hwKeyShortcutMap;
}

void KeyboardShortcut::registerHwKeyShortcuts(QList<HardwareKey *> &list)
{
    for (int index = 0; index < list.count(); index++) {
        HardwareKey *hwKey = list.at(index);
        if (hwKey && hwKey->getKeySequence().isEmpty() == false) {
            QShortcut *shortcut = new QShortcut(hwKey->getKeySequence(), win);

            connect(shortcut, SIGNAL(activated()), mapper, SLOT(map()));
            mapper->setMapping(shortcut, hwKey->getKeycode());

            hwKeyShortcutMap.insert(hwKey, shortcut);
        }
    }

    qDebug() << hwKeyShortcutMap.count() << "shortcuts have been registered";
}

void KeyboardShortcut::cancelHwKeyShortcuts(QList<HardwareKey *> &list)
{
    for (int index = 0; index < list.count(); index++) {
        delete hwKeyShortcutMap.value(list.at(index));
        hwKeyShortcutMap.remove(list.at(index));
    }

    qDebug() << hwKeyShortcutMap.count() << "shortcuts have been registered";
}

// TODO: move to context menu class
void KeyboardShortcut::slotShortcutHostKeyboard()
{
    QAction *action = win->getPopupMenu()->keyboardGroup->checkedAction();
    QList<QAction *> keyboardStatusList = win->getPopupMenu()->keyboardGroup->actions();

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

void KeyboardShortcut::slotHwKeyShortcut(int keycode)
{
    qDebug() << "shortcut: \"HW key\"" << keycode;

    do_hw_key_event(KEY_PRESSED, keycode);
    do_hw_key_event(KEY_RELEASED, keycode);
}

KeyboardShortcut::~KeyboardShortcut()
{
    qDebug("destroy keyboard shortcut");

    hwKeyShortcutMap.clear();
}
