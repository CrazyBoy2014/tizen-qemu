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
#include "resource/ui_strings.h"

DockingConView::DockingConView(QWidget *parent,
    ControllerForm *conForm, QGraphicsScene *scene) : SkinView(parent, scene)
{
    this->parent = (DockingController *)parent;
    this->conViewStat = CONVIEW_RELEASED;

    setFocusPolicy(Qt::NoFocus);
    setStyleSheet("DockingConView { background: transparent; border-style: none; }" +
        QString(STYLE_TOOLTIP));

    rubberPos = QPoint(-1, -1);
    rubberBand = new QRubberBand(QRubberBand::Rectangle, NULL);

    createItems(conForm);
}

void DockingConView::createItems(ControllerForm *conForm)
{
    /* bezel */
    bezelItem = createBezelItem(NULL, conForm);
    scene()->addItem(bezelItem);

    /* HW keys */
    QList<HardwareKey *> &keyList = conForm->getKeyList();

    if (conForm->isGeneralPurpose() == false) {
        HardwareKey *hwKey = NULL;
        for (int i = 0; i < keyList.count(); i++) {
            hwKey = keyList.at(i);
            if (hwKey != NULL) {
                createKeyItem(bezelItem, conForm, hwKey);
            }
        }
    } else {
        GeneralPurposeCon *generalCon = new GeneralPurposeCon(parentWidget(), keyList,
            QSize(conForm->getCenteralRect().width(),
                conForm->getCenteralRect().height() - GPC_HEAD_SPACING));

        QPoint topLeft = conForm->getCenteralRect().topLeft();
        generalCon->move(topLeft.x(), topLeft.y() + GPC_HEAD_SPACING);
    }
}

/* override */
QRegion DockingConView::getKeyWinRegion(
    QWidget *base, QRect &keyRect, LayoutForm::SkinImgType type)
{
    return ((MainWindow *)parent->parentWidget())->
        getUiInfo()->getConKeyRegion(base, keyRect, type);
}

/* override */
void DockingConView::resizeEvent(QResizeEvent *event)
{
    /* do nothing */

    SkinView::resizeEvent(event);
}

/* override */
void DockingConView::mousePressEvent(QMouseEvent *event)
{
    SkinView::mousePressEvent(event);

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

/* override */
void DockingConView::mouseDoubleClickEvent(QMouseEvent *event)
{
    SkinView::mouseDoubleClickEvent(event);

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

/* override */
void DockingConView::mouseReleaseEvent(QMouseEvent *event)
{
    SkinView::mouseReleaseEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (event->button() == Qt::LeftButton) {
        if (grabPos != QPoint(-1, -1)) {
            if (rubberBand != NULL) {
                rubberBand->hide();
            }

            if (getConViewStatus() != CONVIEW_PRESSED &&
                getConViewStatus() != CONVIEW_DOUBLECLICKED) {
                /* toggle */
                MainWindow *win = ((MainWindow *)parent->parent());
                win->getUiState()->getConState()->setRecentlyFloatPos(
                    event->globalPos() - eventPos);
                win->openController(
                    win->getUiState()->getConState()->getConFormIndex(), -1);
            }
        }
    }

    setConViewStatus(CONVIEW_RELEASED);
}

/* override */
void DockingConView::mouseMoveEvent(QMouseEvent *event)
{
    SkinView::mouseMoveEvent(event);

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

DockingConView::~DockingConView()
{
    qDebug("destroy docking controller view");

    if (rubberBand != NULL) {
        rubberBand->close();
        delete rubberBand;
        rubberBand = NULL;
    }
}
