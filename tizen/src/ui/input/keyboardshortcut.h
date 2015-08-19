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

#ifndef KEYBOARDSHORTCUT_H
#define KEYBOARDSHORTCUT_H

#include <QObject>
#include <QShortcut>
#include <QMap>

#include "layout/hardwarekey.h"

class MainWindow;

class KeyboardShortcut : public QWidget
{
    Q_OBJECT

public:
    KeyboardShortcut(QWidget *parent = 0);
    ~KeyboardShortcut();

    void setKeyboardShortcutHwKey();
    void setKeyboardShortcutController();
    void removeControllerShortcut();
    void removeHwKeyShortcut();

    QList<QShortcut *> getControllerShortcutList();
    QList<QShortcut *> getHwKeyShortcutList();
    QMap<QString, QString> getHwKeyShortcutMap();
    QMap<QString, QString> getControllerShortcutMap();

public slots:
    void slotShortcutHwKey(const QString &name);
    void slotShortcutHostKeyboard();

private:
    void registShortcutKey(QShortcut *shortcut, QString item);
    int getHwKeyCode(QString item);
    void doHwKeyEvent(int keyCode);

    MainWindow *parent;
    QList<HardwareKey *> hwKeyList;
    QList<HardwareKey *> controllerKeyList;
    QList<QShortcut *> controllerShortcutList;
    QList<QShortcut *> hwKeyShortcutList;
    QMap<QString, QString> hwKeyShortcutMap;
    QMap<QString, QString> controllerShortcutMap;
};

#endif // KEYBOARDSHORTCUT_H
