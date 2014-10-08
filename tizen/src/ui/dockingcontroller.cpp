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

#include "dockingcontroller.h"
#include "mainwindow.h"

DockingController::DockingController(int dockPos, ControllerForm *conForm,
    QGraphicsScene *conScene, QAction *menu, QWidget *parent)
        : DockingConView(conForm, conScene, parent)
{
    this->dockPos = dockPos;
    this->conForm = conForm;
    this->menu = menu;

    setAttribute(Qt::WA_DeleteOnClose);
    setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
}

int DockingController::getDockPos()
{
    return dockPos;
}

void DockingController::showEvent(QShowEvent *event)
{
    if (menu != NULL) {
        menu->setChecked(true);
    }
}

void DockingController::closeEvent(QCloseEvent *event) {
    if (menu != NULL) {
        menu->setChecked(false);
    }

    MainWindow *win = ((MainWindow *)this->parent());
    win->getUIState()->conState.dockingCon = NULL;
}

void DockingController::setRegion(QImage baseImage)
{
    qDebug("set region");

    /*
    if (baseImage.isNull() == true) {
        qWarning("invalid image for region");
        return;
    }

    QImage region = baseImage.createAlphaMask();
    setMask(QRegion(QBitmap::fromImage(region)));
    */
}

DockingController::~DockingController()
{
    qDebug("destroy docking contoller");
}
