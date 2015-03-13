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

SkinPainter::SkinPainter(QString patchPath,
    unsigned int displayWidth, unsigned int displayHeight)
{
    QString path = ":/images/" + patchPath + "/";

    drawSkinPatch(path, displayWidth, displayHeight);
}

void SkinPainter::drawSkinPatch(QString patchPath,
    unsigned int displayWidth, unsigned int displayHeight)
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

    displayRect.setRect(LT.width(), LT.height(), displayWidth, displayHeight);

    skin = new QPixmap(displayWidth + (LT.width() * 2), displayHeight + (LT.height() * 2));
    skin->fill(Qt::transparent);

    QPainter painter(skin);

    /* top side */
    painter.drawImage(0, 0, LT);
    painter.drawImage(QRect(LT.width(), 0, displayWidth, LT.height()), TC);
    painter.drawImage(displayWidth + LT.width(), 0, RT);

    /* middle side */
    painter.drawImage(QRect(0, LT.height(), LT.width(), displayHeight), LC);
    painter.fillRect(displayRect, Qt::SolidPattern);
    painter.drawImage(QRect(displayWidth + LT.width(), LT.height(), RT.width(), displayHeight), RC);

    /* bottom side */
    painter.drawImage(0, displayHeight + LT.height(), LB);
    painter.drawImage(QRect(LT.width(), displayHeight + LT.height(), displayWidth, LB.height()), BC);
    painter.drawImage(displayWidth + LT.width(), displayHeight + LT.height(), RB);
}

QImage SkinPainter::getSkinImage()
{
    return skin->toImage();
}

QRect SkinPainter::getDisplayRect()
{
    return displayRect;
}
