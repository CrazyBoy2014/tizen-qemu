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

ControllerState::ControllerState()
{
    this->conFormIndex = 0;
    this->dockingCon = NULL;
    this->recentlyDockPos = -1;
    this->floatingCon = NULL;
    this->recentlyFloatPos = QPoint(-1, -1);
}

void ControllerState::setConFormIndex(int index) {
    conFormIndex = index;
}

int ControllerState::getConFormIndex() {
    return conFormIndex;
}

/* docking controller */
void ControllerState::setDockingCon(DockingController *con)
{
    dockingCon = con;
}

DockingController *ControllerState::getDockingCon()
{
    return dockingCon;
}

void ControllerState::setRecentlyDockPos(int pos)
{
    recentlyDockPos = pos;
}

int ControllerState::getRecentlyDockPos()
{
    return recentlyDockPos;
}

/* floating controller */
void ControllerState::setFloatingCon(FloatingController *con)
{
  floatingCon = con;
}

FloatingController *ControllerState::getFloatingCon()
{
    return floatingCon;
}

void ControllerState::setRecentlyFloatPos(QPoint pos)
{
    recentlyFloatPos = pos;
}

QPoint ControllerState::getRecentlyFloatPos()
{
    return recentlyFloatPos;
}


UIState::UIState()
{
    this->mainFormIndex = 0;
    this->mainFormScalePct = 100;
    this->onTop = false;
}

void UIState::setMainFormIndex(int index)
{
    mainFormIndex = index;
}

int UIState::getMainFormIndex()
{
    return mainFormIndex;
}

void UIState::setScalePct(int scalePct)
{
    mainFormScalePct = scalePct;
}

int UIState::getScalePct()
{
    return mainFormScalePct;
}

qreal UIState::getScaleFactor(int scale)
{
    return ((qreal)scale) / 100;
}

qreal UIState::getScaleFactor()
{
    return getScaleFactor(mainFormScalePct);
}

void UIState::setOnTop(bool on)
{
    qDebug("set on top: %d", on);

    onTop = on;
}

bool UIState::isOnTop()
{
    return onTop;
}

ControllerState *UIState::getConState()
{
    return &conState;
}
