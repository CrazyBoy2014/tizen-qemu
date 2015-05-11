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
#include <QMouseEvent>

#include "touchscreenhelper.h"

extern "C" {
#include "emul_state.h"

void virtio_touchscreen_event(int x, int y, int z, int buttons_state);
}

TouchScreenHelper::TouchScreenHelper(void *parent)
{
    this->parent = parent;
    this->mtTracker =
        new MultiTouchTracker(this, get_emul_max_touch_point());
}

void *TouchScreenHelper::getParent()
{
    return parent;
}

MultiTouchTracker *TouchScreenHelper::getMtTracker()
{
    return mtTracker;
}

void TouchScreenHelper::mousePressed(QMouseEvent *event, QPoint guestPos)
{
    /* multi-touch processing */
    const int mtMode = get_multi_touch_enable();
    if (mtMode != MultiTouchTracker::MT_OFF) {
        mtTracker->mtProcessing(mtMode, QPoint(event->x(), event->y()), guestPos);
        return;
    }

    virtio_touchscreen_event(guestPos.x(), guestPos.y(), 0, 1);
}

void TouchScreenHelper::mouseReleased(QMouseEvent *event, QPoint guestPos)
{
    if (get_multi_touch_enable() != MultiTouchTracker::MT_OFF) {
        mtTracker->releaseGrabTouchPoint();
        return;
    }

    virtio_touchscreen_event(guestPos.x(), guestPos.y(), 0, 0);
}

void TouchScreenHelper::mouseMoved(QMouseEvent *event, QPoint guestPos)
{
    /* multi-touch processing */
    const int mtMode = get_multi_touch_enable();
    if (mtMode != MultiTouchTracker::MT_OFF) {
        mtTracker->mtProcessing(mtMode, QPoint(event->x(), event->y()), guestPos);
        return;
    }

    virtio_touchscreen_event(guestPos.x(), guestPos.y(), 0, 1);
}

TouchScreenHelper::~TouchScreenHelper()
{
    qDebug("destroy touch screen helper");

    if (mtTracker != NULL) {
        delete mtTracker;
        mtTracker = NULL;
    }
}
