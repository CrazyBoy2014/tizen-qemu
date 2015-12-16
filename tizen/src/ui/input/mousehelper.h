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

#ifndef MOUSEHELPER_H
#define MOUSEHELPER_H

#include <sys/time.h>

enum {
    PS2_MOVE = 6,
    PS2_PRESS = 8,
    PS2_RELEASE = 9,
};

enum {
    MOUSE_LEAVE = 0,
    MOUSE_ENTER = 1,
    MOUSE_ENTERED = 2,
};

/* keep it consistent with emulator-kernel tablet definition */
enum {
    INPUT_MOVE = 1,
    INPUT_BTN = 2,
};

class MouseHelper
{
public:
    MouseHelper(void *parent, QSize resolution);
    ~MouseHelper();

    void *getParent();

    void mousePressed(QMouseEvent *event);
    void mouseReleased(QMouseEvent *event);
    void mouseMoved(QMouseEvent *event, QPoint hostPos, QPoint guestPos);

    void mouseEnter(QEvent *event);
    void mouseLeave(QEvent *event);

private:
    void *parent;
    QSize resolution;

    int prevX;
    int prevY;
    int mouseStatus;
    struct timeval tv;
    struct timeval lastMouseTime;
};

#endif // MOUSEHELPER_H
