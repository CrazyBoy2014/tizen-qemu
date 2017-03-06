/*
 * Qt UI
 *
 * Copyright (C) 2017 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Jihye Kim <jihye424.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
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

#include <QWidget>

#include "phoneshapeskinview.h"
#include "mainwindow.h"

PhoneShapeSkinView::PhoneShapeSkinView(QGraphicsScene *scene, QWidget *parent)
    : MainView(scene, parent)
{
}

PhoneShapeSkinView::~PhoneShapeSkinView()
{
    qDebug("destroy phone shape skin view");
}

/* override */
void PhoneShapeSkinView::resizeEvent(QResizeEvent *event)
{
    qDebug() << "resize phone shape skin view:" << size();

    /* scaling */
    const qreal sx = win->getUiState()->getScaleFactor();
    const qreal sy = win->getUiState()->getScaleFactor();
    setTransform(QTransform(sx, 0, 0, 0, sy, 0, 0, 0, 1));

    SkinView::resizeEvent(event);
}

/* override */
void PhoneShapeSkinView::mousePressEvent(QMouseEvent *event)
{
    SkinView::mousePressEvent(event);

    if (bezelItem != NULL
            && bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (event->button() == Qt::LeftButton) {
        grabWindow(event->globalPos());
    }
}

/* override */
void PhoneShapeSkinView::mouseReleaseEvent(QMouseEvent *event)
{
    SkinView::mouseReleaseEvent(event);

    if (bezelItem != NULL
            && bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (event->button() == Qt::LeftButton) {
        releaseWindow();
    }
}

/* override */
void PhoneShapeSkinView::mouseMoveEvent(QMouseEvent *event)
{
    SkinView::mouseMoveEvent(event);

    if (bezelItem != NULL
            && bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (isGrabWindow() == true) {
        win->move(grabWinPos + (event->globalPos() - grabPos));
    }
}

void PhoneShapeSkinView::createItems()
{
   MainForm *form = win->getUiInfo()->getMainForm();

    /* bezel */
   bezelItem = createBezelItem(NULL, form);
   scene()->addItem(bezelItem);

   /* HW keys */
   QList<HardwareKey *> &keyList = form->getKeyList();

   HardwareKey *hwKey = NULL;
   for (int i = 0; i < keyList.count(); i++) {
       hwKey = keyList.at(i);
       if (hwKey != NULL) {
           createKeyItem(bezelItem, form, hwKey);
       }
   }
}

QSize PhoneShapeSkinView::getMainSize()
{
    return win->getUiInfo()->getMainForm()->
                skinImg[LayoutForm::normal].size() * win->getUiInfo()->getUiState()->getScaleFactor();
}

QRegion PhoneShapeSkinView::getMainRegion()
{
    QImage *mainImage = &(win->getUiInfo()->getMainForm()->skinImg[LayoutForm::normal]);
    QImage regionImage = mainImage->scaled(
            mainImage->width() * win->getUiInfo()->getUiState()->getScaleFactor(),
            mainImage->height() * win->getUiInfo()->getUiState()->getScaleFactor()).createAlphaMask();

    return QRegion(QBitmap::fromImage(regionImage));
}
