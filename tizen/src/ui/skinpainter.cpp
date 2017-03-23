/*
 * Qt UI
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

#include <QPainter>
#include <QDebug>

#include "skinpainter.h"
#include "resource/ui_strings.h"

SkinPainter::SkinPainter(QSize centerPatch, int degree)
{
    drawSkin(centerPatch, degree);
}

void SkinPainter::drawSkin(QSize center, int degree) {
    qDebug() << "draw skin surface";

    QRect centeralRect(0, 0, center.width(), center.height());
    QPixmap image(center.width(), center.height());
    image.fill(Qt::black);

    QPainter painter(&image);
    painter.fillRect(centeralRect, QBrush(QColor(244, 244, 244)));

    /* rotate */
    QTransform transform;
    skin = new QPixmap(image.transformed(transform.rotate(degree)));

    this->centeralRect = QRect(centeralRect.topLeft(),
            transform.mapRect(centeralRect).size());
}

QImage SkinPainter::getSkinImage() const
{
    return skin->toImage();
}

QRect SkinPainter::getCenteralRect()
{
    return centeralRect;
}

SkinPainter::~SkinPainter()
{
    qDebug("destroy skin painter");

    if (skin != NULL) {
        delete skin;
    }
}
