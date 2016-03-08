/*
 * Qt UI
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Jihye Won <jihye.won1@samsung.com>
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * Sangho Park <sangho.p@samsung.com>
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

#include "movingwidget.h"
#include "mainwindow.h"

MovingWidget::MovingWidget(QWidget *parent) : QWidget(parent)
{
    this->win = (MainWindow *)parent;
    this->isGrab = false;

#ifndef CONFIG_WIN32
    setWindowFlags(Qt::FramelessWindowHint);
#endif

    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_DeleteOnClose);

    resize(win->size());
    qDebug() << "moving widget size:" << win->size();

    setCursor(Qt::SizeAllCursor);
}

/* override */
void MovingWidget::showEvent(QShowEvent *event)
{
    if (win->getDisplay()->isOffGuideShown() == false) {
        /* The display cannot have a transparent layer.
         * Because it cause black screen or frozen screen */
        QRegion displayRegion = win->getDisplay()->getMask();
        if (displayRegion.isEmpty() == false) {
            displayRegion.translate(win->getDisplay()->getGeometry().topLeft());
        } else {
            displayRegion = win->getDisplay()->getGeometry();
        }

        setMask(win->getUiInfo()->getUiRegion().subtracted(displayRegion));
    }
}

/* override */
void MovingWidget::mousePressEvent(QMouseEvent *event)
{
    QWidget::mousePressEvent(event);

    if (event->button() == Qt::LeftButton) {
        isGrab = true;
        grabPos = event->pos();
    } else {
        qDebug("cancel the moving mode");
        win->turnOffMovingMode();
    }
}

/* override */
void MovingWidget::mouseReleaseEvent(QMouseEvent *event)
{
    QWidget::mouseReleaseEvent(event);

    qDebug() << "window position:" << win->pos();

    isGrab = false;
    win->turnOffMovingMode();
}

/* override */
void MovingWidget::mouseMoveEvent(QMouseEvent *event)
{
    QWidget::mouseMoveEvent(event);

    if (isGrab == true) {
        win->move(event->globalPos() - grabPos);
    }
}

MovingWidget::~MovingWidget()
{
    qDebug("destroy moving widget");

    /* do nothing */
}
