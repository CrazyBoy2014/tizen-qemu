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

    setMouseTracking(true);
}

void ScreenShotView::mouseMoveEvent(QMouseEvent *event)
{
    ScreenShotDialog *screenshot = (ScreenShotDialog *)parent();

    QPointF shotPos = mapToScene(event->pos());
    if (scene()->sceneRect().contains(shotPos)) {
        screenshot->updateMousePosition(
            shotPos.toPoint() / screenshot->getRatio());
    }
}

ScreenShotView::~ScreenShotView()
{
    /* do nothing */
}
