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

#include <QtWidgets>

#include "skinview.h"
#include "mainwindow.h"
#include "skinkeyitem.h"

SkinView::SkinView(QGraphicsScene *scene, QWidget *parent) :
    QGraphicsView(scene, parent)
{
    setStyleSheet("border-style: none");

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAlignment(Qt::AlignLeft | Qt::AlignTop);

    this->win = ((MainWindow *)parent);
    this->grabWinPos = QPoint(-1, -1);
    this->grabPos = QPoint(-1, -1);

    createItems(win->uiInfo->getMainForm());

    kbd = new KeyboardHelper();
}

void SkinView::createItems(MainForm *form)
{
    /* bezel */
    SkinBezelItem *bezelItem = new SkinBezelItem(form->skinImg[MainForm::normal]);
    scene()->addItem(bezelItem);

    /* HW keys */
    QList<HardwareKey *> keyList = form->keyList;

    HardwareKey *hwKey = NULL;
    for (int i = 0; i < keyList.count(); i++) {
        hwKey = keyList.at(i);
        if (hwKey != NULL) {
            new SkinKeyItem(form->skinImg[MainForm::pressed].copy(hwKey->region),
                    hwKey, bezelItem);
        }
    }
}

void SkinView::update()
{
    scene()->clear();

    createItems(win->uiInfo->getMainForm());

    adjustSize();
}

void SkinView::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event)

    qDebug("resize skin view");

    /* geometry */
    const int width = win->uiInfo->getUiSize().width();
    const int height = win->uiInfo->getUiSize().height();
    setGeometry(0, 0, width, height);

    /* scaling */
    const qreal sx = win->getUIState()->getScaleFactor();
    const qreal sy = win->getUIState()->getScaleFactor();
    QTransform transform(sx, 0, 0, 0, sy, 0, 0, 0, 1);
    setTransform(transform);

    //QGraphicsView::resizeEvent(event);
}

void SkinView::mousePressEvent(QMouseEvent *event)
{
    //qDebug("pressed %dx%d", event->x(), event->y());

    if (event->button() == Qt::LeftButton) {
        //qDebug("grab");

        QWidget *win = ((QWidget *) this->parent());
        grabWinPos = win->pos();
        grabPos = event->globalPos();
    }

    QGraphicsView::mousePressEvent(event);
}

void SkinView::mouseReleaseEvent(QMouseEvent *event)
{
    //qDebug("released %dx%d", event->x(), event->y());

    if (event->button() == Qt::LeftButton) {
        //qDebug("unloose");

        grabPos = QPoint(-1, -1);
    }

    QGraphicsView::mouseReleaseEvent(event);
}

void SkinView::mouseMoveEvent(QMouseEvent *event)
{
    if (grabPos != QPoint(-1, -1)) {
        win->move(grabWinPos + (event->globalPos() - grabPos));
    }

    QGraphicsView::mouseMoveEvent(event);
}

void SkinView::focusOutEvent(QFocusEvent *event)
{
    qDebug() << "focus out!";
    kbd->autoKeyRelease();
}

void SkinView::keyPressEvent(QKeyEvent *event)
{
    kbd->keyPressed(event);
}

void SkinView::keyReleaseEvent(QKeyEvent *event)
{
    kbd->keyReleased(event);
}

SkinView::~SkinView()
{
    qDebug("destroy skin view");
}
