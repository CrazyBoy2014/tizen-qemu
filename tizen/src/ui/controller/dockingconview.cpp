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

#include "dockingconview.h"
#include "mainwindow.h"
#include "skinkeyitem.h"
#include "controller/generalpurposecon.h"

DockingConView::DockingConView(ControllerForm *conForm, QGraphicsScene *scene, QWidget *parent)
    : QGraphicsView(scene, parent)
{
    this->parent = (DockingController *)parent;

    setFocusPolicy(Qt::NoFocus);
    setStyleSheet("background: transparent");
    setStyleSheet("border-style: none");

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAlignment(Qt::AlignLeft | Qt::AlignTop);

    rubberPos = QPoint(-1, -1);
    grabPos = QPoint(-1, -1);
    rubberBand = new QRubberBand(QRubberBand::Rectangle, NULL);

    createItems(conForm);
}

void DockingConView::createItems(ControllerForm *conForm)
{
    /* bezel */
    bezelItem = new SkinBezelItem(conForm->conImg[ControllerForm::normal]);
    scene()->addItem(bezelItem);

    /* HW keys */
    keyList = conForm->keyList;

    if (conForm->isGeneralPurpose() == false) {
        HardwareKey *hwKey = NULL;
        for (int i = 0; i < keyList.count(); i++) {
            hwKey = keyList.at(i);
            if (hwKey != NULL) {
                new SkinKeyItem(bezelItem, hwKey,
                    conForm->conImg[ControllerForm::pressed].copy(hwKey->getRegion()),
                    conForm->getHoverType());
            }
        }
    } else {
        GeneralPurposeCon *generalCon = new GeneralPurposeCon(parentWidget(), keyList,
            QSize(conForm->centerRect.width(),
                conForm->centerRect.height() - GPC_HEAD_SPACING));

        QPoint topLeft = conForm->centerRect.topLeft();
        generalCon->move(topLeft.x(), topLeft.y() + GPC_HEAD_SPACING);
    }
}

void DockingConView::resizeEvent(QResizeEvent *event)
{
    /* do nothing */

    QGraphicsView::resizeEvent(event);
}

void DockingConView::mousePressEvent(QMouseEvent *event)
{
    QGraphicsView::mousePressEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (event->button() == Qt::LeftButton) {
        QWidget *win = parent->parentWidget();

        grabPos = event->globalPos();
        eventPos = event->pos();
        rubberPos.setX(win->pos().x() + parent->pos().x());
        rubberPos.setY(win->pos().y() + parent->pos().y());

        if (rubberBand != NULL) {
            rubberBand->setGeometry(QRect(rubberPos, size()));
            rubberBand->show();
        }
    }

    setConViewStatus(CONVIEW_PRESSED);
}

void DockingConView::mouseDoubleClickEvent(QMouseEvent *event)
{
    QGraphicsView::mouseDoubleClickEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (event->button() == Qt::LeftButton) {
        grabPos = event->globalPos();
        eventPos = event->pos();
    }

    setConViewStatus(CONVIEW_DOUBLECLICKED);
}

void DockingConView::mouseReleaseEvent(QMouseEvent *event)
{
    QGraphicsView::mouseReleaseEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (event->button() == Qt::LeftButton) {
        if (grabPos != QPoint(-1, -1)) {
            if (rubberBand != NULL) {
                rubberBand->hide();
            }

            if (getConViewStatus() != CONVIEW_PRESSED && getConViewStatus() != CONVIEW_DOUBLECLICKED) {
                /* toggle */
                MainWindow *win = ((MainWindow *)parent->parent());
                win->getUIState()->conState.recentlyFloatPos = event->globalPos() - eventPos;
                win->openController(win->getUIState()->conState.conFormIndex, -1);
            }
        }
    }

    setConViewStatus(CONVIEW_RELEASED);
}

void DockingConView::mouseMoveEvent(QMouseEvent *event)
{
    QGraphicsView::mouseMoveEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (grabPos != QPoint(-1, -1) && rubberBand != NULL) {
        rubberBand->setGeometry(
            QRect(rubberPos + (event->globalPos() - grabPos), size()));
    }

    setConViewStatus(CONVIEW_MOVED);
}

void DockingConView::setConViewStatus(conViewStatus status)
{
    if (conViewStat == CONVIEW_PRESSED && status == CONVIEW_MOVED) {
        conViewStat = CONVIEW_DRAGGED;
    } else {
        conViewStat = status;
    }
}

int DockingConView::getConViewStatus()
{
    return conViewStat;
}

QList<HardwareKey *> DockingConView::getKeyList()
{
    return keyList;
}

DockingConView::~DockingConView()
{
    qDebug("destroy docking controller view");

    if (rubberBand != NULL) {
        rubberBand->close();
        delete rubberBand;
        rubberBand = NULL;
    }
}
