/*
 * Qt touch screen helper
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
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

#include <QWidget>

#include "touchscreenhelper.h"

extern "C" {
#include "emul_state.h"
#include "skin/maruskin_operation.h"

void virtio_touchscreen_event(int x, int y, int z, int buttons_state);
}

TouchScreenHelper::TouchScreenHelper()
{
    /* do nothing */
}

void TouchScreenHelper::mousePressed(QMouseEvent *event, QPoint guestPos)
{
    // TODO: multi-touch

    virtio_touchscreen_event(guestPos.x(), guestPos.y(), 0, 1);
}

void TouchScreenHelper::mouseReleased(QMouseEvent *event, QPoint guestPos)
{
    // TODO: multi-touch

    virtio_touchscreen_event(guestPos.x(), guestPos.y(), 0, 0);
}

void TouchScreenHelper::mouseMoved(QMouseEvent *event, QPoint guestPos)
{
    // TODO: multi-touch

    virtio_touchscreen_event(guestPos.x(), guestPos.y(), 0, 1);
}

TouchScreenHelper::~TouchScreenHelper()
{
    qDebug("destroy touch screen helper");
}
