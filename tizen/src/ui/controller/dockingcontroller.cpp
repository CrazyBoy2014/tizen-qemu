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

DockingController::DockingController(ControllerForm *conForm,
    QAction *menu, int dockPos, QWidget *parent) : QWidget(parent)
{
    this->conForm = conForm;
    this->menu = menu;
    this->dockPos = dockPos;

    setStyleSheet("border-style: none");
    setAttribute(Qt::WA_DeleteOnClose);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setMargin(0);
    layout->setSpacing(0);

    if (dockPos & Qt::AlignCenter) {
        layout->setAlignment(Qt::AlignCenter);
    } else if (dockPos & Qt::AlignTop) {
        layout->setAlignment(Qt::AlignTop);
    } else if (dockPos & Qt::AlignBottom) {
        layout->setAlignment(Qt::AlignBottom);
    }

    QGraphicsScene *conScene = new QGraphicsScene(this);
    conScene->setBackgroundBrush(Qt::black);

    conView = new DockingConView(conForm, conScene, this);
    conView->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
    layout->addWidget(conView);
}

DockingConView *DockingController::getConView()
{
    return conView;
}

int DockingController::getDockPos()
{
    return dockPos;
}

/* override */
void DockingController::showEvent(QShowEvent *event)
{
    if (menu != NULL) {
        menu->setChecked(true);
    }

    QWidget::showEvent(event);
}

/* override */
void DockingController::closeEvent(QCloseEvent *event) {
    if (menu != NULL) {
        menu->setChecked(false);
    }

    MainWindow *win = ((MainWindow *)this->parent());
    win->getUIState()->conState.dockingCon = NULL;

    QWidget::closeEvent(event);
}

DockingController::~DockingController()
{
    qDebug("destroy docking controller");
}
