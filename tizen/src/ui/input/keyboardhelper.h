/*
 * Qt keyboard helper
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Sungmin Ha <sungmin82.ha@samsung.com>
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

#ifndef KEYBOARDHELPER_H
#define KEYBOARDHELPER_H

#include <QMap>

#include "multitouchtracker.h"

class KeyboardHelper
{
public:
    KeyboardHelper(QWidget *parent);
    ~KeyboardHelper();

    void setMtTracker(MultiTouchTracker *mtTracker);
    void keyPressed(QKeyEvent *event);
    void keyReleased(QKeyEvent *event);
    void autoKeyRelease(void);
    bool isSpecialKey(int keyCode);
    int keyCodeOperation(QKeyEvent *event, int keyCode);

protected:
    QWidget *parent;
    MultiTouchTracker *mtTracker;

    QList<int> keyCodeList;
    QMap<int, int> keyMap;
    QMap<int, int> keypadMap;

    bool hostNumLockState;
    bool guestNumLockState;
    bool hostCapsLockState;
    bool guestCapsLockState;

private:
    void createKeyMap();
    void createKeypadMap();

    void pressFilterMtChecking(QKeyEvent *event);
    void releaseFilterMtChecking(QKeyEvent *event);
    void changeCapsLockState(void);
};

#endif // KEYBOARDHELPER_H
