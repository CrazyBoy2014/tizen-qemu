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

SkinKeyItem::SkinKeyItem(QImage pressedImg, HardwareKey *key, SkinBezelItem *parent) :
    QGraphicsRectItem(key->region, (QGraphicsItem *)parent)
{
    this->bezelParent = parent;
    this->pressedImg = pressedImg;
    this->key = key;
    isPressed = false;
    hoverColor = Qt::white; // TODO:
    pen.setColor(Qt::transparent);

    longPressTimer = new QTimer();
    longPressTimer->setInterval(2 * 1000);
    longPressTimer->setSingleShot(true);
    connect(longPressTimer, SIGNAL(timeout()), this, SLOT(longPressDetected()));

    setToolTip("<span style=background-color:white><font color=black>"
        + key->tooltip + "</font></span>");

    setAcceptHoverEvents(true);
}

void SkinKeyItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    Q_UNUSED(event)

    isPressed = true;
    bezelParent->setKeyHandling(true);
    pen.setColor(Qt::transparent);

    update();

    /* check long press key */
    if (key->keycode == LONGPRESS_KEYCODE) {
        longPressTimer->start();
        return;
    }
    qDebug("key pressed : %s", key->name.toLocal8Bit().data());

    do_hw_key_event(KEY_PRESSED, key->keycode);
}

void SkinKeyItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    Q_UNUSED(event)
    int keyCode = 0;
    isPressed = false;
    bezelParent->setKeyHandling(false);

    update();

    if (key->keycode == LONGPRESS_KEYCODE) {
        if (longPressTimer->remainingTime() <= 0) {
            /* long press key */
            if (key->name.compare("KEY_RETURN", Qt::CaseInsensitive) == 0) {
                qDebug("key released : KEY_EXIT");
                keyCode = 174;
            } else if (key->name.compare("KEY_YELLOW", Qt::CaseInsensitive) == 0) {
                qDebug("key released : KEY_MENU");
                keyCode = 125;
            } else if (key->name.compare("KEY_CYAN", Qt::CaseInsensitive) == 0) {
                qDebug("key released : KEY_INFO");
                keyCode = 188;
            }
            do_hw_key_event(KEY_RELEASED, keyCode);
            return;
        } else {
            /* short press key */
            longPressTimer->stop();
            if (key->name.compare("KEY_RETURN", Qt::CaseInsensitive) == 0) {
                keyCode = 1;
            } else if (key->name.compare("KEY_YELLOW", Qt::CaseInsensitive) == 0) {
                keyCode = 61;
            } else if (key->name.compare("KEY_CYAN", Qt::CaseInsensitive) == 0) {
                keyCode = 62;
            }
            qDebug("key pressed : %s", key->name.toLocal8Bit().data());
            do_hw_key_event(KEY_PRESSED, keyCode);
        }
    } else {
        keyCode = key->keycode;
    }

    qDebug("key released : %s", key->name.toLocal8Bit().data());
    do_hw_key_event(KEY_RELEASED, keyCode);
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

void SkinKeyItem::longPressDetected()
{
    int keyCode = 0;

    qDebug("long press detected");
    if (key->name.compare("KEY_RETURN", Qt::CaseInsensitive) == 0) {
        qDebug("key pressed : KEY_EXIT");
        keyCode = 174;
    } else if (key->name.compare("KEY_YELLOW", Qt::CaseInsensitive) == 0) {
        qDebug("key pressed : KEY_MENU");
        keyCode = 125;
    } else if (key->name.compare("KEY_CYAN", Qt::CaseInsensitive) == 0) {
        qDebug("key pressed : KEY_INFO");
        keyCode = 188;
    }
    do_hw_key_event(KEY_PRESSED, keyCode);
}

SkinKeyItem::~SkinKeyItem()
{
    if (longPressTimer) {
        delete longPressTimer;
        longPressTimer = NULL;
    }
    //qDebug("destory key item");
}
