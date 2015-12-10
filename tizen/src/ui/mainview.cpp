/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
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

#include "mainview.h"
#include "mainwindow.h"
#include "skinkeyitem.h"

MainView::MainView(QGraphicsScene *scene, QWidget *parent) :
    SkinView(parent, scene)
{
    this->win = ((MainWindow *)parent);
    this->grabWinPos = SKINVIEW_NULLITY_POSITION;
    this->kbdHelper = new KeyboardHelper(this);

    updateLayout();
}

void MainView::createItems(MainForm *form)
{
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

/* override */
QRegion MainView::getKeyWinRegion(
    QWidget *base, QRect &keyRect, LayoutForm::SkinImgType type)
{
    return win->getUiInfo()->getMainKeyRegion(base, keyRect, type);
}

KeyboardHelper *MainView::getKbdHelper()
{
    return kbdHelper;
}

/* override */
void MainView::grabWindow(QPoint pos)
{
    SkinView::grabWindow(pos);

    grabWinPos = parentWidget()->pos();
}

/* override */
void MainView::releaseWindow()
{
    SkinView::releaseWindow();

    grabWinPos = SKINVIEW_NULLITY_POSITION;
}

void MainView::updateLayout()
{
    qDebug("update skin view layout");

    scene()->clear();

    /* resizing */
    resize(win->getUiInfo()->getUiSize());
    scene()->setSceneRect(0, 0, size().width(), size().height());

    createItems(win->getUiInfo()->getMainForm());
}

/* override */
void MainView::resizeEvent(QResizeEvent *event)
{
    qDebug() << "resize skin view:" << size();

    /* scaling */
    const qreal sx = win->getUiState()->getScaleFactor();
    const qreal sy = win->getUiState()->getScaleFactor();
    setTransform(QTransform(sx, 0, 0, 0, sy, 0, 0, 0, 1));

    SkinView::resizeEvent(event);
}

/* override */
void MainView::mousePressEvent(QMouseEvent *event)
{
    SkinView::mousePressEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (event->button() == Qt::LeftButton) {
        grabWindow(event->globalPos());
    }
}

/* override */
void MainView::mouseReleaseEvent(QMouseEvent *event)
{
    SkinView::mouseReleaseEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (event->button() == Qt::LeftButton) {
        releaseWindow();
    }
}

/* override */
void MainView::mouseMoveEvent(QMouseEvent *event)
{
    SkinView::mouseMoveEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (isGrabWindow() == true) {
        win->move(grabWinPos + (event->globalPos() - grabPos));
    }
}

/* override */
void MainView::focusOutEvent(QFocusEvent *event)
{
    kbdHelper->autoKeyRelease();
}

/* override */
void MainView::keyPressEvent(QKeyEvent *event)
{
    kbdHelper->keyPressed(event);
}

/* override */
void MainView::keyReleaseEvent(QKeyEvent *event)
{
    kbdHelper->keyReleased(event);
}

MainView::~MainView()
{
    qDebug("destroy main view");

    if (kbdHelper != NULL) {
        delete kbdHelper;
    }
}
