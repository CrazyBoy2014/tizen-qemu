/*
 * Qt UI
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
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

#ifndef GENERALPURPOSECON_H
#define GENERALPURPOSECON_H

#include "layout/hardwarekey.h"
#include "controller/hwkeybutton.h"
#include "layout/controllerform.h"
#include "mainwindow.h"

#define GPC_HEAD_BAR_HEIGHT (5)
#define GPC_BORDER_SIZE (1.0)
#define GPC_HEAD_SPACING (8) + GPC_HEAD_BAR_HEIGHT
#define GPC_LEFT_SPACING (8)
#define GPC_TAIL_SPACING (8)
#define GPC_KEYBUTTON_WIDTH (35)
#define GPC_KEYBUTTON_HEIGHT (35)
#define GPC_KEYBUTTON_VSPACING (15)
#define GPC_KEYBUTTON_HSPACING (15)
#define GPC_MINIUM_HEIGHT (272)

class GeneralPurposeCon
{

public:
    GeneralPurposeCon(MainWindow *window);
    ~GeneralPurposeCon();
    void createHeaderBarAndBorder(QGraphicsScene *scene, bool isFloating);
    QList<HWKeyButton *> createButtons(QGraphicsScene *scene, QWidget *parent, ControllerForm *form);

private:
    void createKeyList(QWidget *parent, QList<HardwareKey *> keyList, QPoint topLeft, int count, QList<HWKeyButton *> &buttonList);
    bool setMenuSlot(HWKeyButton *dbutton, QString name, QList<MenuItem *> &list);
    MainWindow *mainWindow;
};

#endif // GENERALPURPOSECON_H
