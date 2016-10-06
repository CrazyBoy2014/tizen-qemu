/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * Sangho Park <sangho.p@samsung.com>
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

#include "displayglwidget.h"

extern "C" {
#include "emul_state.h"
};

DisplayGLWidget::DisplayGLWidget(QWidget *parent, QGLContext *context,
    DisplayType *displayForm, QSize resolution, qreal scaleFactor) :
    QGLWidget(context, parent), DisplayBase(displayForm, resolution, scaleFactor, this)
{
    setAutoBufferSwap(false);
    /* to be enable to drop events */
    setAcceptDrops(true);
}

/* override */
void DisplayGLWidget::initializeGL()
{
    qDebug("initialize GL");
}

/* override */
void DisplayGLWidget::dragEnterEvent(QDragEnterEvent *event)
{
    handleDragEnterEvent(event);
}

/* override */
void DisplayGLWidget::dropEvent(QDropEvent *event)
{
    handleDropEvent(event);
}

/* override */
void DisplayGLWidget::paintEvent(QPaintEvent *event)
{
    /*
     * We offload rendering to separate thread, this must be
     * a no-op, see: http://qt-project.org/doc/qt-5/QGLWidget.html:
     * "3. Using QPainter to draw into a QGLWidget in a thread"
     */

    handlePaint(event);
}

/* override */
void DisplayGLWidget::resizeEvent(QResizeEvent *event)
{
    /*
     * We offload rendering to separate thread, this must be
     * a no-op, see: http://qt-project.org/doc/qt-5/QGLWidget.html:
     * "3. Using QPainter to draw into a QGLWidget in a thread"
     */

    handleResize(event);
}

/* override */
void DisplayGLWidget::mousePressEvent(QMouseEvent *event)
{
    handleMousePress(event);

    if (isMovingMode() == true) {
        /* do nothing */
        return;
    }
}

/* override */
void DisplayGLWidget::mouseReleaseEvent(QMouseEvent *event)
{
    handleMouseRelease(event);

    if (isMovingMode() == true) {
        /* do nothing */
        return;
    }
}

/* override */
void DisplayGLWidget::mouseMoveEvent(QMouseEvent *event)
{
    handleMouseMove(event);

    if (isMovingMode() == true) {
        /* do nothing */
        return;
    }
}

/* override */
void DisplayGLWidget::enterEvent(QEvent *event)
{
    handleMouseEnter(event);

    if (isMovingMode() == true) {
        /* do nothing */
        return;
    }
}

/* override */
void DisplayGLWidget::leaveEvent(QEvent *event)
{
    handleMouseLeave(event);

    if (isMovingMode() == true) {
        /* do nothing */
        return;
    }
}

DisplayGLWidget::~DisplayGLWidget()
{
    /* do nothing */
}
