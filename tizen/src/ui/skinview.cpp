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
    this->win = ((MainWindow *)parent);
    this->kbdHelper = new KeyboardHelper(this);
    this->grabWinPos = QPoint(-1, -1);
    this->grabPos = QPoint(-1, -1);

    setStyleSheet("border-style: none");
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAlignment(Qt::AlignLeft | Qt::AlignTop);

    updateLayout();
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
            new SkinKeyItem(bezelItem, hwKey,
                form->skinImg[MainForm::pressed].copy(hwKey->getRegion()),
                form->getHoverType());
        }
    }
}

KeyboardHelper *SkinView::getKbdHelper()
{
    return kbdHelper;
}

bool SkinView::isGrabWindow()
{
    return (grabPos != QPoint(-1, -1));
}

void SkinView::grabWindow(QPoint globalPos)
{
    grabWinPos = parentWidget()->pos();
    grabPos = globalPos;
}

void SkinView::releaseWindow()
{
    grabPos = QPoint(-1, -1);
}

void SkinView::updateLayout()
{
    qDebug("update skin view layout");

    scene()->clear();

    /* resizing */
    resize(win->uiInfo->getUiSize());
    scene()->setSceneRect(0, 0, size().width(), size().height());

    createItems(win->uiInfo->getMainForm());
}

/* override */
void SkinView::resizeEvent(QResizeEvent *event)
{
    qDebug() << "resize skin view :" << size();

    /* scaling */
    const qreal sx = win->getUIState()->getScaleFactor();
    const qreal sy = win->getUIState()->getScaleFactor();
    setTransform(QTransform(sx, 0, 0, 0, sy, 0, 0, 0, 1));

    QGraphicsView::resizeEvent(event);
}

/* override */
void SkinView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        grabWindow(event->globalPos());
    }

    QGraphicsView::mousePressEvent(event);
}

/* override */
void SkinView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        releaseWindow();
    }

    QGraphicsView::mouseReleaseEvent(event);
}

/* override */
void SkinView::mouseMoveEvent(QMouseEvent *event)
{
    if (isGrabWindow() == true) {
        win->move(grabWinPos + (event->globalPos() - grabPos));
    }

    QGraphicsView::mouseMoveEvent(event);
}

/* override */
void SkinView::focusOutEvent(QFocusEvent *event)
{
    qDebug() << "focus out!";
    kbdHelper->autoKeyRelease();
}

/* override */
void SkinView::keyPressEvent(QKeyEvent *event)
{
    kbdHelper->keyPressed(event);
}

/* override */
void SkinView::keyReleaseEvent(QKeyEvent *event)
{
    kbdHelper->keyReleased(event);
}

SkinView::~SkinView()
{
    qDebug("destroy skin view");

    if (kbdHelper != NULL) {
        delete kbdHelper;
    }
}
