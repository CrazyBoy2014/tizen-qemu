/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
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

#ifndef UISTATE_H
#define UISTATE_H

#include "dockingcontroller.h"
#include "floatingcontroller.h"

class ControllerState
{
public:
    inline int getConFormIndex() {
        return conFormIndex;
    }

    int conFormIndex;
    DockingController *dockingCon;
    FloatingController *floatingCon;
    int recentlyDockPos;
    QPoint recentlyFloatPos;
};

class UIState
{
public:
    UIState();

    int getMainFormIndex(int angle);
    int getMainFormIndex(); /* current */
    qreal getScaleFactor(int scale);
    qreal getScaleFactor(); /* current */

    void setOnTop(bool on);
    bool isOnTop();

    int mainFormAngle;
    int mainFormScale; /* percentage */

    ControllerState conState;

private:
    bool onTop;
};

#endif // UISTATE_H
