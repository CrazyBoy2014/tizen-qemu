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
    this->win = (MainWindow *)parent;
    this->conForm = conForm;
    this->menu = menu;
    this->dockPos = dockPos;

    setStyleSheet("background: transparent; border-style: none");

    QGraphicsScene *conScene = new QGraphicsScene(this);
    conScene->setBackgroundBrush(Qt::transparent);

    conView = new DockingConView(this, conForm, conScene);
    conView->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
    conView->resize(conForm->skinImg[LayoutForm::normal].size());
}

ControllerForm *DockingController::getConForm()
{
    return conForm;
}

DockingConView *DockingController::getConView()
{
    return conView;
}

MainWindow *DockingController::getMainWindow()
{
    return win;
}

int DockingController::getDockPos()
{
    return dockPos;
}

void DockingController::updateGeometry()
{
    const QSize mainSize = win->getUiInfo()->getMainSize();
    const QSize conSize = win->getUiInfo()->getConSize();

    int vShift = 0;

    if (mainSize.height() > conSize.height()) {
        if (dockPos & Qt::AlignCenter) {
            vShift = (mainSize.height() - conSize.height()) / 2;
        } else if (dockPos & Qt::AlignBottom) {
            vShift = mainSize.height() - conSize.height();
        }
    }

    setGeometry(mainSize.width(), vShift, conSize.width(), conSize.height());
}

/* override */
void DockingController::showEvent(QShowEvent *event)
{
    qDebug("show docking controller");

    updateGeometry();

    if (menu != NULL) {
        menu->setChecked(true);
    }
}

/* override */
void DockingController::closeEvent(QCloseEvent *event) {
    if (menu != NULL) {
        menu->setChecked(false);
    }

    win->getUiState()->getConState()->setDockingCon(NULL);

    deleteLater();
    event->accept();
}

DockingController::~DockingController()
{
    qDebug("destroy docking controller");
}
