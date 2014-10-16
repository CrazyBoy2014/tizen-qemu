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

#include "uistate.h"

UIState::UIState() :
    mainFormAngle(0), mainFormScale(100)
{
    onTop = false;
    conState.conFormIndex = 0;
    conState.dockingCon = NULL;
    conState.floatingCon = NULL;
    conState.recentlyDockPos = -1;
    conState.recentlyFloatPos = QPoint(-1, -1);
}

int UIState::getMainFormIndex(int angle)
{
    // TODO: map

    int index = 0;

    switch(angle) {
    case 90: /* Reverse Landscape */
        index = 3;
        break;
    case 180: /* Reverse Portrait */
        index = 2;
        break;
    case 270: /* Landscape */
        index = 1;
        break;
    case 0:
    default:
        index = 0;
        break;
    }

    return index;
}

int UIState::getMainFormIndex()
{
    return getMainFormIndex(mainFormAngle);
}

qreal UIState::getScaleFactor(int scale)
{
    return ((qreal)scale) / 100;
}

qreal UIState::getScaleFactor()
{
    return getScaleFactor(this->mainFormScale);
}

void UIState::setOnTop(bool on)
{
    qDebug("set on top : %d", on);

    onTop = on;
}

bool UIState::isOnTop()
{
    return onTop;
}
