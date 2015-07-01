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

SkinKeyItem::SkinKeyItem(SkinBezelItem *parent,
    HardwareKey *hwKey, QImage pressedImg, HoverType *hover) :
    QGraphicsRectItem(hwKey->region, (QGraphicsItem *)parent)
{
    this->bezelParent = parent;
    this->pressedImg = pressedImg;
    this->hwKey = hwKey;
    this->isPressed = false;

    if (hover != NULL) {
        hoverColor = hover->getColor();
    } else {
        hoverColor = QColor(Qt::white);
    }

    hoverPen.setColor(Qt::transparent);

    longPressTimer = new QTimer();
    longPressTimer->setInterval(2 * 1000);
    longPressTimer->setSingleShot(true);
    connect(longPressTimer, SIGNAL(timeout()), this, SLOT(longPressHook()));

    setToolTip("<span style=background-color:white><font color=black>"
        + hwKey->tooltip + "</font></span>");

    setAcceptHoverEvents(true);
}

/* override */
void SkinKeyItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    bezelParent->setHWKeyHandling(isPressed = true);

    if (hwKey->keycode == LONGPRESS_KEYCODE) {
        /* long press checking first */
        longPressTimer->start();
        return;
    }

    qDebug("HW key pressed: %s", qPrintable(hwKey->name));
    do_hw_key_event(KEY_PRESSED, hwKey->keycode);

    hoverPen.setColor(Qt::transparent);
    update();
}

/* override */
void SkinKeyItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    bezelParent->setHWKeyHandling(isPressed = false);

    const int keyCode = hwKey->keycode;
    if (keyCode == LONGPRESS_KEYCODE) {
        if (longPressTimer->remainingTime() <= 0) {
            /* long press */
            qDebug("HW key long pressed : %s", qPrintable(hwKey->name));
        } else {
            /* short press */
            longPressTimer->stop();
            qDebug("HW key short pressed : %s", qPrintable(hwKey->name));
        }

        do_hw_key_event(KEY_PRESSED, keyCode);
    }

    qDebug("HW key released: %s", qPrintable(hwKey->name));
    do_hw_key_event(KEY_RELEASED, keyCode);

    update();
}

/* override */
void SkinKeyItem::hoverEnterEvent(QGraphicsSceneHoverEvent *event)
{
    hoverPen.setColor(hoverColor);

    /* default implementation calls update() */
    QGraphicsRectItem::hoverEnterEvent(event);
}

/* override */
void SkinKeyItem::hoverLeaveEvent(QGraphicsSceneHoverEvent *event)
{
    hoverPen.setColor(Qt::transparent);

    /* default implementation calls update() */
    QGraphicsRectItem::hoverLeaveEvent(event);
}

/* Override */
void SkinKeyItem::paint(QPainter *painter,
    const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    if (hoverPen.color() != Qt::transparent) {
        painter->setPen(hoverPen);
        painter->drawRect(rect());
    }

    if (isPressed == true) {
        painter->drawImage(rect().x(), rect().y(), pressedImg);
    }
}

void SkinKeyItem::longPressHook()
{
    qDebug("long press detected");

    /* do nothing */
}

SkinKeyItem::~SkinKeyItem()
{
    if (longPressTimer) {
        delete longPressTimer;
        longPressTimer = NULL;
    }
}
