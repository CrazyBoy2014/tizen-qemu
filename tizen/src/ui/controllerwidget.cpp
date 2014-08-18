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

#include <QtWidgets>

#include "controllerwidget.h"
#include "mainwindow.h"

ControllerWidget::ControllerWidget(ControllerForm *conForm,
    QAction *menu, QWidget *parent) : QDialog(parent)
{
    this->conForm = conForm;
    this->menu = menu;

    setStyleSheet("border-style: none");
    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);
    setAttribute(Qt::WA_DeleteOnClose);

    setWindowTitle(conForm->name);

    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setMargin(0);
    layout->setSpacing(0);

    QGraphicsScene *conScene = new QGraphicsScene(this);

    conView = new SkinControllerView(conForm, conScene, this);
    conView->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
    layout->addWidget(conView);
}

void ControllerWidget::showEvent(QShowEvent *event)
{
    menu->setChecked(true);
    setRegion(conForm->conImg[ControllerForm::normal]);
}

void ControllerWidget::closeEvent(QCloseEvent *event) {
    menu->setChecked(false);

    MainWindow *win = ((MainWindow *)this->parent());
    win->getUIState()->activatedCon = NULL;
}

void ControllerWidget::setRegion(QImage baseImage)
{
    //qDebug("set region");

    if (baseImage.isNull() == true) {
        qWarning("invalid image for region");
        return;
    }

    QImage region = baseImage.createAlphaMask();
    setMask(QRegion(QBitmap::fromImage(region)));
}

ControllerWidget::~ControllerWidget()
{
    qDebug("destroy contoller");
}
