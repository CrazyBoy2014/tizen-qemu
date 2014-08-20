/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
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

#include "skinkeyitem.h"

SkinKeyItem::SkinKeyItem(QImage pressedImg, HardwareKey *key, QGraphicsItem *parent) :
    QGraphicsRectItem(key->region, parent)
{
    this->pressedImg = pressedImg;
    this->key = key;
    isPressed = false;
    hoverColor = Qt::white; // TODO:
    pen.setColor(Qt::transparent);

    setToolTip("<span style=background-color:white><font color=black>"
        + key->tooltip + "</font></span>");

    setAcceptHoverEvents(true);
}

void SkinKeyItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    Q_UNUSED(event)
    qDebug("key pressed : %s", key->name.toLocal8Bit().data());

    isPressed = true;
    pen.setColor(Qt::transparent);

    update();

    do_hw_key_event(KEY_PRESSED, key->keycode);
}

void SkinKeyItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    Q_UNUSED(event)
    qDebug("key released : %s", key->name.toLocal8Bit().data());

    isPressed = false;

    update();

    do_hw_key_event(KEY_RELEASED, key->keycode);
}

void SkinKeyItem::hoverEnterEvent(QGraphicsSceneHoverEvent *event)
{
    Q_UNUSED(event)
    //qDebug("key entered");

    pen.setColor(hoverColor);

    update();
}

void SkinKeyItem::hoverLeaveEvent(QGraphicsSceneHoverEvent *event)
{
    Q_UNUSED(event)
    //qDebug("key leaved");

    pen.setColor(Qt::transparent);

    update();
}

void SkinKeyItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    if (pen.color() != Qt::transparent) {
        painter->setPen(pen);
        painter->drawRect(rect());
    }

    if (isPressed == true) {
        painter->drawImage(rect().x(), rect().y(), pressedImg);
    }
}

SkinKeyItem::~SkinKeyItem()
{
    //qDebug("destory key item");
}
