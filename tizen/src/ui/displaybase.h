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

#ifndef DISPLAYBASE_H
#define DISPLAYBASE_H

#include <QWidget>
#include <QLabel>
#include <QImage>
#include <QPixmap>

#include "layout/displaytype.h"
#include "input/touchscreenhelper.h"

extern "C" {
void qt5_graphic_hw_invalidate(void);
}

class DisplayBase
{
public:
    void loadGuideImg();
    void startGuideImg();
    void stopGuideImg();
    bool getIsGimgReady();
    bool getGimgState();

    void switchForm(DisplayType *displayForm);
    void scaleForm(qreal scaleFactor);
    void update();
    void updateGeometry();
    const QRect &getGeometry();
    QRegion getMask();

    QPoint getGuestPos(QPoint hostPos);
    TouchScreenHelper *getTouchScreenHelper();

protected:
    DisplayBase(DisplayType *displayForm, qreal scaleFactor, QWidget *w);
    virtual ~DisplayBase();

    void handlePaint(QPaintEvent *event);
    void handleResize(QResizeEvent *event);

    void handleMousePress(QMouseEvent *event);
    void handleMouseRelease(QMouseEvent *event);
    void handleMouseMove(QMouseEvent *event);

    int rotateAngle;
    qreal scaleFactor;
    bool isDragging;

private:
    QLabel *gLabel;
    QPixmap *gPxmImg;
    QImage *gImg;
    QWidget *widget;
    TouchScreenHelper *tsHelper;

    QRect rect;
    QPixmap maskImage;
    bool isGimgReady;
    bool gImgState;
};

#endif
