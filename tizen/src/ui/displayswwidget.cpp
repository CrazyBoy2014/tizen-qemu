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
#include "input/multitouchtracker.h"

extern "C" {
#include "emul_state.h"
};

DisplaySWWidget::DisplaySWWidget(QWidget *parent,
    DisplayType *displayForm, QSize resolution, qreal scaleFactor) :
    QLabel(parent), DisplayBase(displayForm, resolution, scaleFactor, this)
{
    this->mtTracker = getTouchScreenHelper()->getMtTracker();

    /* fill the screen with black surface */
    QPixmap initImage(
        displayForm->getRect().width() * scaleFactor,
        displayForm->getRect().height() * scaleFactor);
    initImage.fill(Qt::black);
    setPixmap(initImage);

    isMouse = is_emul_input_mouse_enable();
    /* mouse mode */
    if (isMouse) {
        setCursor(Qt::BlankCursor);
        setMouseTracking(true);
    }
}

/* override */
void DisplaySWWidget::paintEvent(QPaintEvent *event)
{
    QLabel::paintEvent(event);
    handlePaint(event);

    /* draw multi-touch points */
    QPainter painter(this);

    QList<TouchPoint *> pointList = mtTracker->getTouchPointList();
    for (int i = 0; i < pointList.count(); i++) {
        TouchPoint *point = pointList.at(i);
        if (point != NULL) {
            painter.drawImage(
                point->getHostPos().x() - mtTracker->getPointRadius(),
                point->getHostPos().y() - mtTracker->getPointRadius(),
                mtTracker->getPointImage());
        }
    }
}

/* override */
void DisplaySWWidget::resizeEvent(QResizeEvent *event)
{
    QLabel::resizeEvent(event);
    handleResize(event);

    repaint();
}

/* override */
void DisplaySWWidget::mousePressEvent(QMouseEvent *event)
{
    handleMousePress(event);
}

/* override */
void DisplaySWWidget::mouseReleaseEvent(QMouseEvent *event)
{
    handleMouseRelease(event);
}

/* override */
void DisplaySWWidget::mouseMoveEvent(QMouseEvent *event)
{
    handleMouseMove(event);
}

void DisplaySWWidget::enterEvent(QEvent *event)
{
    handleMouseEnter(event);
}

void DisplaySWWidget::leaveEvent(QEvent *event)
{
    handleMouseLeave(event);
}

DisplaySWWidget::~DisplaySWWidget()
{
    /* do nothing */
}
