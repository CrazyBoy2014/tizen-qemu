/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * Sangho Park <sangho1206.park@samsung.com>
 * Stanislav Vorobiov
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

#include "displayswwidget.h"

DisplaySWWidget::DisplaySWWidget(QWidget *parent,
    DisplayType *displayForm, qreal scaleFactor) :
    QLabel(parent), DisplayBase(displayForm, scaleFactor, this)
{
    /* do nothing */
}

void DisplaySWWidget::paintEvent(QPaintEvent *event)
{
    QLabel::paintEvent(event);
    handlePaint(event);
}

void DisplaySWWidget::resizeEvent(QResizeEvent *event)
{
    QLabel::resizeEvent(event);
    handleResize(event);
}

void DisplaySWWidget::mousePressEvent(QMouseEvent *event)
{
    handleMousePress(event);
}

void DisplaySWWidget::mouseReleaseEvent(QMouseEvent *event)
{
    handleMouseRelease(event);
}

void DisplaySWWidget::mouseMoveEvent(QMouseEvent *event)
{
    handleMouseMove(event);
}

DisplaySWWidget::~DisplaySWWidget()
{
    /* do nothing */
}
