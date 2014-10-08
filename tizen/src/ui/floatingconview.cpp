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

#include "floatingconview.h"
#include "mainwindow.h"
#include "skinkeyitem.h"

#define DOCKABLE_AREA_WIDTH 30

FloatingConView::FloatingConView(ControllerForm *conForm, QGraphicsScene *scene, QWidget *parent) :
    QGraphicsView(scene, parent)
{
    setStyleSheet("background: transparent");
    setStyleSheet("border-style: none");

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAlignment(Qt::AlignLeft | Qt::AlignTop);

    conPos = QPoint(-1, -1);
    grabPos = QPoint(-1, -1);

    createItems(conForm);
}

void FloatingConView::createItems(ControllerForm *conForm)
{
    /* bezel */
    bezelItem = new SkinBezelItem(conForm->conImg[ControllerForm::normal]);
    scene()->addItem(bezelItem);

    /* HW keys */
    QList<HardwareKey *> keyList = conForm->keyList;

    HardwareKey *hwKey = NULL;
    for (int i = 0; i < keyList.count(); i++) {
        hwKey = keyList.at(i);
        if (hwKey != NULL) {
            new SkinKeyItem(conForm->conImg[ControllerForm::pressed].copy(hwKey->region),
                    hwKey, bezelItem);
        }
    }
}

void FloatingConView::resizeEvent(QResizeEvent *event)
{
    //qDebug("resize con view");

    Q_UNUSED(event)
}

int FloatingConView::isDockable(QWidget *object, QWidget *subject)
{
    const int heightOneThird = object->size().height() / 3;

    /* MainWindow */
    QRect rectDockableRC(object->pos().x() + object->size().width() - 1,
        object->pos().y() + heightOneThird,
        DOCKABLE_AREA_WIDTH,
        heightOneThird);

    QRect rectDockableRT(object->pos().x() + object->size().width() - 1,
            object->pos().y(),
            DOCKABLE_AREA_WIDTH,
            heightOneThird);

    QRect rectDockableRB(object->pos().x() + object->size().width() - 1,
            object->pos().y() + (heightOneThird * 2),
            DOCKABLE_AREA_WIDTH,
            heightOneThird);

    /* ControllerWidget */
    QRect rectTarget(subject->pos().x() - 1,
        subject->pos().y(),
        DOCKABLE_AREA_WIDTH,
        subject->size().height());

    if (rectTarget.intersects(rectDockableRC) == true) {
        return Qt::AlignRight | Qt::AlignCenter;
    } else if (rectTarget.intersects(rectDockableRT) == true) {
        return Qt::AlignRight | Qt::AlignTop;
    } else if (rectTarget.intersects(rectDockableRB) == true) {
        return Qt::AlignRight | Qt::AlignBottom;
    }

    return -1;
}

void FloatingConView::mousePressEvent(QMouseEvent *event)
{
    QGraphicsView::mousePressEvent(event);

    if (bezelItem->isKeyHandling() == true) {
        return;
    }

    if (event->button() == Qt::LeftButton) {
        QWidget *con = ((QWidget *) this->parent());

        grabPos = event->globalPos();
        conPos = con->pos();
    }
}

void FloatingConView::mouseReleaseEvent(QMouseEvent *event)
{
    QGraphicsView::mouseReleaseEvent(event);

    if (bezelItem->isKeyHandling() == true) {
        return;
    }

    if (event->button() == Qt::LeftButton) {
        grabPos = QPoint(-1, -1);
    }

    QWidget *con = ((QWidget *)this->parent());
    QWidget *dst = ((QWidget *)con->parent());

    int dockPos = isDockable(dst, con);
    if (dockPos != -1) {
        /* toggle */
        MainWindow *win = (MainWindow *)dst;
        win->openController(win->getUIState()->conState.conFormIndex, dockPos);
        return;
    }
}

void FloatingConView::mouseMoveEvent(QMouseEvent *event)
{
    QGraphicsView::mouseMoveEvent(event);

    if (bezelItem->isKeyHandling() == true) {
        return;
    }

    QWidget *con = ((QWidget *)this->parent());
    if (grabPos != QPoint(-1, -1)) {
        con->move(conPos + (event->globalPos() - grabPos));
    }
}

FloatingConView::~FloatingConView()
{
    qDebug("destroy floating controller view");
}
