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

#ifndef DOCKINGCONTROLLER_H
#define DOCKINGCONTROLLER_H

#include <QDialog>

#include "controllerform.h"
#include "dockingconview.h"

class DockingController : public DockingConView
{
    Q_OBJECT

public:
    explicit DockingController(int dockPos, ControllerForm *conForm,
        QGraphicsScene *conScene, QAction *menu, QWidget *parent = 0);
    ~DockingController();

    int getDockPos();

protected:
    void showEvent(QShowEvent *event);
    void closeEvent(QCloseEvent *event);

    void setRegion(QImage baseImage);

private:
    int dockPos;
    ControllerForm *conForm;
    QAction *menu;
};

#endif // DOCKINGCONTROLLER_H
