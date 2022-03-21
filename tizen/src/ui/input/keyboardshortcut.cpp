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
#include "emul_state.h"    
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

void KeyboardShortcut::slotAmbiguousShortcut()
{
    /* When a shortcut's key sequence is completed, activatedAmbiguously()
     * is emitted if the key sequence is still ambiguous (i.e., it is the
     * start of one or more other shortcuts). */
    qWarning("one shortcut key was overlapped with another");

    QMessageBox::warning(win, EMULATOR_TITLE,
        "When a key sequence is being typed at the keyboard, "\
        "it is said to be ambiguous as long as it matches the start of more than one shortcut.");
}

void KeyboardShortcut::registerHwKeyShortcuts(QList<HardwareKey *> &list)
{
    for (int index = 0; index < list.count(); index++) {
        HardwareKey *hwKey = list.at(index);
        if (hwKey && hwKey->getKeySequence().isEmpty() == false) {
            QShortcut *shortcut = new QShortcut(hwKey->getKeySequence(), win);

            mapper->setMapping(shortcut, hwKey->getKeycode());
            connect(shortcut, SIGNAL(activated()), mapper, SLOT(map()));
            connect(shortcut, SIGNAL(activatedAmbiguously()),
                this, SLOT(slotAmbiguousShortcut()));

            hwKeyShortcutMap.insert(hwKey, shortcut);
        }
    }

    qDebug() << hwKeyShortcutMap.count() << "shortcuts have been registered";
}

void KeyboardShortcut::cancelHwKeyShortcuts(QList<HardwareKey *> &list)
{
    for (int index = 0; index < list.count(); index++) {
        delete hwKeyShortcutMap.take(list.at(index));
    }

    qDebug() << hwKeyShortcutMap.count() << "shortcuts have been unregistered";
}

void KeyboardShortcut::slotHwKeyShortcut(int keycode)
{
    qDebug() << "shortcut: \"HW key\"" << keycode;
    MainView *mainView = win->getMainView();
    if (mainView) {
        mainView->getKbdHelper()->autoKeyRelease();
    } else {
        qWarning() << "mainView is not ready.";
    }
    do_hw_key_event(KEY_PRESSED, keycode);
    do_hw_key_event(KEY_RELEASED, keycode);
}

KeyboardShortcut::~KeyboardShortcut()
{
    hwKeyShortcutMap.clear();
}
