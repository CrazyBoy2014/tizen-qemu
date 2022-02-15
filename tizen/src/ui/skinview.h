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

#ifndef SKINVIEW_H
#define SKINVIEW_H

#include <QGraphicsView>

#include "skinbezelitem.h"
#include "skinkeyitem.h"
#include "layout/layoutform.h"

#define SKINVIEW_NULLITY_POSITION QPoint(-1, -1)

class SkinView : public QGraphicsView
{
public:
    SkinView(QWidget *parent, QGraphicsScene *scene);
    ~SkinView();

    bool isGrabWindow();

    virtual QRegion getKeyWinRegion(
        QWidget *base, QRect &keyRect, LayoutForm::SkinImgType type) = 0;

protected:
    SkinBezelItem *createBezelItem(QGraphicsItem *parent, LayoutForm *form);
    SkinKeyItem *createKeyItem(QGraphicsItem *parent,
        LayoutForm *form, HardwareKey *hwKey);

    void grabWindow(QPoint pos);
    void releaseWindow();

    QPoint grabPos;
};

#endif // SKINVIEW_H
