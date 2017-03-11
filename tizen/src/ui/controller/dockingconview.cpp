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
    this->conViewStat = CONVIEW_NORMAL;

    setFocusPolicy(Qt::NoFocus);
    setStyleSheet("DockingConView { background: transparent; border-style: none; }" +
        QString(STYLE_TOOLTIP));

    rubberPos = SKINVIEW_NULLITY_POSITION;
    rubberBand = new QRubberBand(QRubberBand::Rectangle, NULL);

    createItems(conForm);
}

void DockingConView::createItems(ControllerForm *conForm)
{
    /* bezel */
    bezelItem = createBezelItem(NULL, conForm);
    scene()->addItem(bezelItem);

    if (conForm->isGeneralPurpose() == false) {
        /* HW keys */
        QList<HardwareKey *> &keyList = conForm->getKeyList();
        HardwareKey *hwKey = NULL;
        for (int i = 0; i < keyList.count(); i++) {
            hwKey = keyList.at(i);
            if (hwKey != NULL) {
                createKeyItem(bezelItem, conForm, hwKey);
            }
        }
    } else {
        GeneralPurposeCon *generalCon = new GeneralPurposeCon();

        generalCon->createHeaderBarAndBorder(scene(), parent->getMainWindow()->getUiInfo(), false);
        QList<HWKeyButton *> buttons
                    = generalCon->createButtons(scene(), parentWidget(), conForm);

        for (int i = 0; i < buttons.count(); i++) {
            HWKeyButton *button = buttons.at(i);
            if (button->getSlot() == NULL) {
                continue;
            }
            connect(button, SIGNAL(clicked()),
               parent->getMainWindow()->getPopupMenu(), button->getSlot());
       }
    }
}

void DockingConView::grabWindow(QMouseEvent *event)
{
    SkinView::grabWindow(event->globalPos());

    eventPos = event->pos();
}

/* override */
void DockingConView::releaseWindow()
{
    SkinView::releaseWindow();

    eventPos = SKINVIEW_NULLITY_POSITION;
    setConViewStatus(CONVIEW_NORMAL);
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
        grabWindow(event);

        QWidget *win = parent->parentWidget();
        rubberPos.setX(win->pos().x() + parent->pos().x());
        rubberPos.setY(win->pos().y() + parent->pos().y());

        if (rubberBand != NULL) {
            rubberBand->setGeometry(QRect(rubberPos, size()));
            rubberBand->show();
        }
    }
}

/* override */
void DockingConView::mouseDoubleClickEvent(QMouseEvent *event)
{
    SkinView::mouseDoubleClickEvent(event);

    /* do nothing */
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
        if (isGrabWindow() == true) {
            if (rubberBand != NULL) {
                rubberBand->hide();
            }

            if (getConViewStatus() == CONVIEW_DRAG_OUT) {
                /* toggle */
                MainWindow *win = ((MainWindow *)parent->parent());
                win->getUiState()->getConState()->setRecentlyFloatPos(
                    event->globalPos() - eventPos);
                win->openController(
                    win->getUiState()->getConState()->getConFormIndex(), -1);
            }
        }
    }

    releaseWindow();
}

/* override */
void DockingConView::mouseMoveEvent(QMouseEvent *event)
{
    SkinView::mouseMoveEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (isGrabWindow() == true) {
        if (rubberBand != NULL) {
            rubberBand->setGeometry(
                QRect(rubberPos + (event->globalPos() - grabPos), size()));
        }
        setConViewStatus(CONVIEW_DRAG_OUT);
    }
}

void DockingConView::setConViewStatus(conViewStatus status)
{
    conViewStat = status;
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
