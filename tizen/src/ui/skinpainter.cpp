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

SkinPainter::SkinPainter(QString patchPath, QSize center, int degree)
{
    QString path = ":/images/" + patchPath + "/";

    drawSkin(path, center, degree);
}

void SkinPainter::drawSkin(QString patchPath, QSize center, int degree)
{
    qDebug() << "load skin patch from :" << patchPath;

    QImage LT(patchPath + "LT.png");
    QImage LC(patchPath + "LC.png");
    QImage LB(patchPath + "LB.png");
    QImage TC(patchPath + "TC.png");
    QImage BC(patchPath + "BC.png");
    QImage RT(patchPath + "RT.png");
    QImage RC(patchPath + "RC.png");
    QImage RB(patchPath + "RB.png");

    QRect centerRect0(LT.width(), LT.height(), center.width(), center.height());

    QPixmap image(center.width() + (LT.width() * 2),
        center.height() + (LT.height() * 2));
    image.fill(Qt::transparent);

    QPainter painter(&image);

    /* top side */
    painter.drawImage(0, 0, LT);
    painter.drawImage(QRect(LT.width(), 0, center.width(), LT.height()), TC);
    painter.drawImage(center.width() + LT.width(), 0, RT);

    /* middle side */
    painter.drawImage(QRect(0, LT.height(), LT.width(), center.height()), LC);
    painter.fillRect(centerRect0, Qt::SolidPattern);
    painter.drawImage(QRect(
        center.width() + LT.width(), LT.height(), RT.width(), center.height()), RC);

    /* bottom side */
    painter.drawImage(0, center.height() + LT.height(), LB);
    painter.drawImage(QRect(
        LT.width(), center.height() + LT.height(), center.width(), LB.height()), BC);
    painter.drawImage(center.width() + LT.width(), center.height() + LT.height(), RB);

    /* rotate */
    QMatrix matrix;
    matrix.rotate(degree);
    skin = new QPixmap(image.transformed(matrix));

    centerRect = QRect(centerRect0.topLeft(), matrix.mapRect(centerRect0).size());
}

QImage SkinPainter::getSkinImage()
{
    return skin->toImage();
}

QRect SkinPainter::getCenterRect()
{
    return centerRect;
}
