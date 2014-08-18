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

#include "skincontrollerview.h"
#include "mainwindow.h"
#include "skinkeyitem.h"

SkinControllerView::SkinControllerView(ControllerForm *conForm, QGraphicsScene *scene, QWidget *parent) :
    QGraphicsView(scene, parent)
{
    setStyleSheet("background: transparent");
    //setAttribute(Qt::WA_TranslucentBackground);
    setStyleSheet("border-style: none");

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAlignment(Qt::AlignLeft | Qt::AlignTop);

    grabWinPos = QPoint(-1, -1);
    grabPos = QPoint(-1, -1);

    createItems(conForm);
}

void SkinControllerView::createItems(ControllerForm *conForm)
{
    /* bezel */
    SkinBezelItem *bezelItem = new SkinBezelItem(conForm->conImg[ControllerForm::normal]);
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

void SkinControllerView::resizeEvent(QResizeEvent *event)
{
    //qDebug("resize con view");

    Q_UNUSED(event)
}

void SkinControllerView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QWidget *win = ((QWidget *) this->parent());
        grabWinPos = win->pos();
        grabPos = event->globalPos();
    }

    QGraphicsView::mousePressEvent(event);
}

void SkinControllerView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        grabPos = QPoint(-1, -1);
    }

    QGraphicsView::mouseReleaseEvent(event);
}

void SkinControllerView::mouseMoveEvent(QMouseEvent *event)
{
    QWidget *win = ((QWidget *)this->parent());

    if (grabPos != QPoint(-1, -1)) {
        win->move(grabWinPos + (event->globalPos() - grabPos));
    }

    QGraphicsView::mouseMoveEvent(event);
}

SkinControllerView::~SkinControllerView()
{
    qDebug("destroy controller view");
}
