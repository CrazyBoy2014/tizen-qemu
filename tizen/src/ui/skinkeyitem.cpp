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

#include <QDebug>

#include "skinkeyitem.h"
#include "skinview.h"

extern "C" {
#include "emul_state.h"
#include "util/ui_operations.h"
}

#define LONG_PRESS_TIME (1800)

SkinKeyItem::SkinKeyItem(QGraphicsItem *parent, HardwareKey *hwKey,
    QImage *pressedImg, bool reMasking, HoverType &hover) :
    QGraphicsRectItem(hwKey->getRect(), parent)
{
    this->viewer = (SkinView *)scene()->views().at(0);
    this->bezelParent = (SkinBezelItem *)parent;
    this->hwKey = hwKey;
    this->pressedKeyImg = NULL;
    this->reMasking = reMasking;
    this->isPressed = false;
    this->isHovered = false;

    if (pressedImg != NULL) {
        pressedKeyImg = new QImage(*pressedImg);
    }

    longPressTimer = new QTimer();
    longPressTimer->setInterval(LONG_PRESS_TIME);
    longPressTimer->setSingleShot(true);
    connect(longPressTimer, SIGNAL(timeout()), this, SLOT(longPressHook()));

    hoverOutline.setColor(hover.getColor());
    if (hover.getFill() == true) {
        QColor fill = hoverOutline.color();
        fill.setAlpha(128);
        hoverFill = QBrush(fill);
    }

    setToolTip(hwKey->getTooltip());

    setAcceptHoverEvents(true);
}

/* override */
void SkinKeyItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    bezelParent->setHWKeyHandling(isPressed = true);

    isHovered = false;
    update();

    if (reMasking == true && viewer != NULL) {
        /* re-masking for HW key region */
        qDebug() << "HW key re-masking:" << hwKey->getName();

        QWidget *target = viewer->topLevelWidget();
        target->setMask(viewer->getKeyWinRegion(
            target, hwKey->getRect(), LayoutForm::pressed));
    }

    /* HW key event */
    if (hwKey->hasLongPressKeycode() == true) {
        longPressTimer->start();

        if (hwKey->getKeycodeType().getLongPressKeycode() ==
            hwKey->getKeycodeType().getShortPressKeycode()) { /* double keycode key */
            qDebug() << "double key pressed";
        } else { /* dual keycode key */
            qDebug() << "dual key pressed";

            /* do nothing */
            return;
        }
    }

    const int keycode = hwKey->getKeycode();
    qDebug() << hwKey->getName() << "key pressed:" << keycode;
    do_hw_key_event(KEY_PRESSED, keycode);
}

/* override */
void SkinKeyItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    bezelParent->setHWKeyHandling(isPressed = false);

    update();

    if (reMasking == true && viewer != NULL) {
        /* reset re-masking */
        QWidget *target = viewer->topLevelWidget();
        target->setMask(viewer->getKeyWinRegion(
            target, hwKey->getRect(), LayoutForm::normal));
    }

    const int keycode = hwKey->getKeycode();

    if (hwKey->hasLongPressKeycode() == true) {
        if (hwKey->getKeycodeType().getLongPressKeycode() ==
            hwKey->getKeycodeType().getShortPressKeycode()) { /* double keycode key */
            if (longPressTimer->remainingTime() <= 0) {
                // long press
                qDebug() << "double key released";
            } else {
                // short press
                longPressTimer->stop();
            }
        } else { /* dual keycode key */
            if (longPressTimer->remainingTime() <= 0) {
                // long press
                qDebug() << "dual key released";
                return;
            } else {
                // short press
                longPressTimer->stop();

                qDebug() << hwKey->getName() << "key short pressed:" << keycode;
                do_hw_key_event(KEY_PRESSED, keycode);
            }
        }
    }

    qDebug() << hwKey->getName() << "key released:" << keycode;
    do_hw_key_event(KEY_RELEASED, keycode);
}

void SkinKeyItem::longPressHook()
{
    /* long press detected */

    if (hwKey->hasLongPressKeycode() == true) {
        const int keycode = hwKey->getKeycodeType().getLongPressKeycode();
        qDebug() << hwKey->getName() << "key long pressed:" << keycode;
        do_hw_key_event(KEY_PRESSED, keycode);

        if (hwKey->getKeycodeType().getLongPressKeycode() !=
            hwKey->getKeycodeType().getShortPressKeycode()) {
            qDebug() << hwKey->getName() << "key released:" << keycode;
            do_hw_key_event(KEY_RELEASED, keycode);
        }
    }
}

/* override */
void SkinKeyItem::hoverEnterEvent(QGraphicsSceneHoverEvent *event)
{
    isHovered = true;

    /* default implementation calls update() */
    QGraphicsRectItem::hoverEnterEvent(event);
}

/* override */
void SkinKeyItem::hoverLeaveEvent(QGraphicsSceneHoverEvent *event)
{
    isHovered = false;

    /* default implementation calls update() */
    QGraphicsRectItem::hoverLeaveEvent(event);
}

/* Override */
void SkinKeyItem::paint(QPainter *painter,
    const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    if (isHovered == true) {
        /* draw hover rectangle */
        painter->setPen(hoverOutline);
        painter->setBrush(hoverFill);

        painter->drawRect(rect().x(), rect().y(),
            rect().width() - 1, rect().height() - 1);
    } else if (isPressed == true) {
        if (pressedKeyImg != NULL) {
            painter->drawImage(rect().x(), rect().y(), *pressedKeyImg);
        }
    }
}

SkinKeyItem::~SkinKeyItem()
{
    if (pressedKeyImg != NULL) {
        delete pressedKeyImg;
    }

    if (longPressTimer) {
        delete longPressTimer;
        longPressTimer = NULL;
    }
}
