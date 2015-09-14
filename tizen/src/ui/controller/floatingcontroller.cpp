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

#include "floatingcontroller.h"
#include "mainwindow.h"

FloatingController::FloatingController(ControllerForm *conForm,
    QAction *menu, QWidget *parent) : QDialog(parent)
{
    this->conForm = conForm;
    this->menu = menu;

    setStyleSheet("border-style: none");
    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);

    setWindowTitle(conForm->getName());

    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setMargin(0);
    layout->setSpacing(0);
    layout->setSizeConstraint(QLayout::SetFixedSize);

    QGraphicsScene *conScene = new QGraphicsScene(this);
    conScene->setBackgroundBrush(Qt::black);

    conView = new FloatingConView(this, conForm, conScene);
    conView->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
    layout->addWidget(conView);
}

ControllerForm *FloatingController::getConForm()
{
    return conForm;
}

FloatingConView *FloatingController::getConView()
{
    return conView;
}

/* override */
void FloatingController::showEvent(QShowEvent *event)
{
    if (menu != NULL) {
        menu->setChecked(true);
    }

    QImage *baseImage = &(conForm->skinImg[LayoutForm::normal]);
    if (baseImage->isNull() == true) {
        qWarning("invalid image for region");
    } else {
        setMask(QRegion(QBitmap::fromImage(baseImage->createAlphaMask())));
    }

    QWidget::showEvent(event);
}

/* override */
void FloatingController::setMask(const QRegion &region)
{
    if (region.isEmpty() == false) {
        QWidget::setMask(region);
    }
}

/* override */
void FloatingController::closeEvent(QCloseEvent *event) {
    qDebug("close the floating controller");

    if (menu != NULL) {
        menu->setChecked(false);
    }

    MainWindow *win = ((MainWindow *)this->parent());
    win->getUiState()->getConState()->setFloatingCon(NULL);

    deleteLater();
    event->accept();
}

/* override */
void FloatingController::reject()
{
    /* do nothing */
}

FloatingController::~FloatingController()
{
    qDebug("destroy floating controller");
}
