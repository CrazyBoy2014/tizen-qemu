/*
 * Qt Screenshot
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Munkyu Im <munkyu.im@samsung.com>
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

#include <QtCore/qmath.h>

#include "screenshotview.h"
#include "screenshotdialog.h"

ScreenShotView::ScreenShotView(QGraphicsScene *scene, QWidget *parent) :
    QGraphicsView(scene, parent)
{
    setBackgroundRole(QPalette::Dark);
}

void ScreenShotView::mouseMoveEvent(QMouseEvent *event)
{
    int max_x;
    int max_y;
    ScreenShotDialog *screenshot = (ScreenShotDialog *)(this->parent());
    QPointF fixedPos = this->mapToScene(event->pos());
    int sliderLevel = screenshot->getSliderLevel();

    switch (screenshot->getRotateAngle()) {
    case 90:
    case 270:
        max_x = screenshot->frameBuf.size().height();
        max_y = screenshot->frameBuf.size().width();
        break;
    case 0:
    case 180:
    default:
        max_x = screenshot->frameBuf.size().width();
        max_y = screenshot->frameBuf.size().height();
        break;
    }

    // Too many logs are printed while mouse is moved.
    // Thus comment out this line.
    //qDebug("sliderLevel: %d", sliderLevel);
    int x;
    int y;
    float expo = 0;
    switch (sliderLevel) {
    case 0:
        expo = 3;
        break;
    case 1:
        expo = 2;
        break;
    case 2:
        expo = 1;
        break;
    case 3:
        expo = 0;
        break;
    case 4:
        expo = -1;
        break;
    case 5:
        expo = -2;
        break;
    default:
        break;
    }

    x = (int)(fixedPos.x() * pow(2, expo));
    y = (int)(fixedPos.y() * pow(2, expo));
    if (x > max_x) {
        x = max_x;
    }
    if (y > max_y) {
        y = max_y;
    }

    if (scene()->sceneRect().contains(fixedPos)) {
        screenshot->setStatusBar(x, y);
    }
}

ScreenShotView::~ScreenShotView()
{
    /* do nothing */
}
