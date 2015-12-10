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

#ifndef FLOATINGCONVIEW_H
#define FLOATINGCONVIEW_H

#include <QRubberBand>

#include "skinview.h"
#include "layout/controllerform.h"

class FloatingController;

class FloatingConView : public SkinView
{
public:
    FloatingConView(QWidget *parent,
        ControllerForm *conForm, QGraphicsScene *scene);
    ~FloatingConView();

protected:
    void grabWindow(QPoint pos);
    void releaseWindow();

    QRegion getKeyWinRegion(
        QWidget *base, QRect &keyRect, LayoutForm::SkinImgType type);

    void resizeEvent(QResizeEvent *event);
    void mousePressEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
    void focusInEvent(QFocusEvent *event);

    int isDockable(QWidget *object, QWidget *subject);

    QPoint conPos;

private:
    void createItems(ControllerForm *conForm);

    FloatingController *parent;
    SkinBezelItem *bezelItem;
    QRubberBand *rubberBand;
};

#endif // FLOATINGCONVIEW_H
