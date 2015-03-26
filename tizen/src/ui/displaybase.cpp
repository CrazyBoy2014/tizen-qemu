/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * Sangho Park <sangho1206.park@samsung.com>
 * Stanislav Vorobiov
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

#include "displaybase.h"
#include "mainwindow.h"

uint32_t qt5_window_width = 0;
uint32_t qt5_window_height = 0;
int qt5_window_angle = 0;

DisplayBase::DisplayBase(QSize resolution, QWidget *w)
    : resolution(resolution), widget(w), isDragging(false)
{
    /* initialize */
    // TODO: compare display region with resolution

    MainWindow *win = ((MainWindow *)w->parent()->parent());
    rotateAngle = win->uiInfo->getMainFormDisplayType()->getAngle();
    scaleFactor = win->getUIState()->getScaleFactor();
}

DisplayBase::~DisplayBase()
{
    qDebug("destory display");
}

void DisplayBase::rotate(int angle)
{
    qDebug("display rotate : %d", angle);

    rotateAngle = angle;

    qt5_window_angle = angle;

    /* adjustSize() doesn't work */
    widget->resize(0, 0);

    widget->repaint();
}

void DisplayBase::scale(int scale)
{
    qDebug("display scale : %d", scale);

    scaleFactor = ((qreal)scale) / 100;

    /* adjustSize() doesn't work */
    widget->resize(0, 0);

    widget->repaint();
}

void DisplayBase::update()
{
    qt5_graphic_hw_invalidate();
}

void DisplayBase::handlePaint(QPaintEvent *event)
{
}

void DisplayBase::handleResize(QResizeEvent *event)
{
    qDebug("resize display");

    MainWindow *win = ((MainWindow *)widget->parent()->parent());
    MainForm *form = win->uiInfo->getMainForm();

    const qreal sx = scaleFactor;
    const qreal sy = scaleFactor;

    widget->setGeometry(form->displayType->getRect().x() * sx,
        form->displayType->getRect().y() * sy,
        form->displayType->getRect().width() * sx,
        form->displayType->getRect().height() * sy);

    qt5_window_width = widget->width();
    qt5_window_height = widget->height();

    qt5_graphic_hw_invalidate();
}

void DisplayBase::handleMousePress(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        isDragging = true;

        sendTouchEvent(TOUCH_PRESS, event->x(), event->y());
    }
}

void DisplayBase::handleMouseRelease(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        if (isDragging) {
            isDragging = false;
        }

        sendTouchEvent(TOUCH_RELEASE, event->x(), event->y());
    }
}

void DisplayBase::handleMouseMove(QMouseEvent *event)
{
    if (isDragging == true) {
        int event_type = TOUCH_PRESS;
        int clientX = event->x();
        int clientY = event->y();

        if (clientX < 0) {
            event_type = TOUCH_RELEASE;
            clientX = 0;
            isDragging = false;
        } else if (clientX >= widget->width()) {
            event_type = TOUCH_RELEASE;
            clientX = widget->width() - 1;
            isDragging = false;
        }

        if (clientY < 0) {
            event_type = TOUCH_RELEASE;
            clientY = 0;
            isDragging = false;
        } else if (clientY >= widget->height()) {
            event_type = TOUCH_RELEASE;
            clientY = widget->height() - 1;
            isDragging = false;
        }

        sendTouchEvent(event_type, clientX, clientY);
    }
}

void DisplayBase::sendTouchEvent(int eventType, int clientX, int clientY)
{
    int xx = clientX / scaleFactor;
    int yy = clientY / scaleFactor;
    int absX = xx;
    int absY = yy;

    /* TODO: x*cos(rad)-y*sin(rad) */
    switch(rotateAngle) {
    case 90: /* Reverse Landscape */
        absX = yy;
        absY = resolution.height() - xx;
        break;
    case 180: /* Reverse Portrait */
        absX = resolution.width() - xx;
        absY = resolution.height() - yy;
        break;
    case 270: /* Landscape */
        absX = resolution.width() - yy;
        absY = xx;
        break;
    case 0:
    default:
        break;
    }

    do_mouse_event(0, eventType, clientX, clientY, absX, absY, 0);
}
