/*
 * Qt mouse helper
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * Sangho Park <sangho.p@samsung.com>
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

#include <QWidget>
#include <QMouseEvent>

#include "mousehelper.h"

extern "C" {
#include "emul_state.h"
#include "util/ui_operations.h"

void maru_tablet_event(int event_type, int x, int y, int btn, int btn_status);
}

#define CURSOR_RESET_TIME (6) /* TV spec (sec) */

MouseHelper::MouseHelper(void *parent, QSize resolution)
{
    this->parent = parent;
    this->resolution = resolution;

    this->prevX = 0;
    this->prevY = 0;
    this->mouseStatus = MOUSE_LEAVE;
    this->lastMouseTime.tv_sec = 0;

    this->tv.tv_sec = 0;
    this->tv.tv_usec = 0;
}

void *MouseHelper::getParent()
{
    return parent;
}

void MouseHelper::mouseSync(QPoint guestPos)
{
    qDebug("sync");

    /* absoluteness coordinates */
    prevX = guestPos.x();
    prevY = guestPos.y();
    maru_tablet_event(INPUT_MOVE, prevX, prevY, 0, 0);
}

void MouseHelper::mousePressed()
{
    do_mouse_event(1, PS2_PRESS, 0, 0, 0, 0, 0);
}

void MouseHelper::mouseReleased()
{
    do_mouse_event(1, PS2_RELEASE, 0, 0, 0, 0, 0);
}

void MouseHelper::mouseMoved(QPoint hostPos, QPoint guestPos)
{
    const int absX = guestPos.x();
    const int absY = guestPos.y();

    /* Because the TV usb mouse pointer is moved to center after a couple of seconds.
     * Also the mouse pointer can be entered before emulator skin is initialized.
     */

    gettimeofday(&tv, NULL);
    if (tv.tv_sec - lastMouseTime.tv_sec > CURSOR_RESET_TIME ||
        mouseStatus != MOUSE_ENTERED)
    {
        mouseSync(guestPos);
        mouseStatus = MOUSE_ENTERED;
    }
    gettimeofday(&lastMouseTime, NULL);

    prevX = qMin(resolution.width(), prevX);
    prevX = qMax(0, prevX);
    prevY = qMin(resolution.height(), prevY);
    prevY = qMax(0, prevY);

    /* relative coordinates */
    const int relX = absX - prevX;
    const int relY = absY - prevY;
    do_mouse_event(1, MOUSE_MOVE, hostPos.x(), hostPos.y(), relX, relY, 0);

    prevX = absX;
    prevY = absY;
}

void MouseHelper::mouseEnter()
{
    if (mouseStatus == MOUSE_LEAVE) {
        mouseStatus = MOUSE_ENTER;
    }
}

void MouseHelper::mouseLeave()
{
    mouseStatus = MOUSE_LEAVE;
}

MouseHelper::~MouseHelper()
{
    qDebug("destroy mouse helper");
}
