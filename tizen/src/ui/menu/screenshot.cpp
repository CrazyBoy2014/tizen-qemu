/*
 * Qt Screenshot
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Munkyu Im <munkyu.im@samsung.com>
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
#include <qtoolbutton.h>
#include "screenshot.h"
#include "screenshotview.h"
#include "mainwindow.h"

void Screenshot::copy() {
    qDebug("copy");
    QClipboard* clipboard = QApplication::clipboard();
    QPixmap pixmap(screenshotPixmap);
    clipboard->clear();
    clipboard->setPixmap(pixmap);
}

QString Screenshot::getRatio() {
    return ratioStr;
}

void Screenshot::setRatio(int level) {
    switch (level) {
    case 0:
        ratio = 0.125;
        break;
    case 1:
        ratio = 0.25;
        break;
    case 2:
        ratio = 0.50;
        break;
    case 3:
        ratio = 1;
        break;
    case 4:
        ratio = 2;
        break;
    case 5:
        ratio = 4;
        break;
    }
    ratioStr = QString::number(ratio * 100).append("%");
}

void Screenshot::scaleChanged(int level) {
    qDebug("scale changed: %d", level);
    sliderLevel = level;
    QPixmap pixmap(screenshotPixmap);
    setRatio(level);
    scene->clear();
    scene->addPixmap(pixmap.scaled(pixmap.size() * ratio, Qt::KeepAspectRatio, Qt::FastTransformation));
    slider->setToolTip(ratioStr);

    updateStatusBar();
}

int Screenshot::getSliderLevel() {
    return sliderLevel;
}

void Screenshot::refresh(const QPixmap &pixmap) {
    qDebug("refresh");

    this->frameBuf = pixmap;

    ratioStr = "100%";
    sliderLevel = 3;
    slider->setValue(3);
    scene->clear();

    QMatrix rm;
    rm.rotate(getRotateAngle());
    screenshotPixmap = screenshotPixmap.transformed(rm);
    scene->addPixmap(screenshotPixmap);
    slider->setToolTip(ratioStr);
}

void Screenshot::setStatusBar(qreal posX, qreal posY) {
    this->posX = QString::number(posX);
    this->posY = QString::number(posY);

    statusBar->showMessage("x: " + this->posX + ", y:" + this->posY
                           + " (Resolution: " +  QString::number(screenshotPixmap.width()) + "x" + QString::number(screenshotPixmap.height())
                           + ", " + qPrintable(getRatio()) + ")");
}

void Screenshot::updateStatusBar() {
    statusBar->showMessage("x: " + this->posX + ", y:" + this->posY
                           + " (Resolution: " +  QString::number(screenshotPixmap.width()) + "x" + QString::number(screenshotPixmap.height())
                           + ", " + qPrintable(getRatio()) + ")");
}

bool Screenshot::save() {
    qDebug("save");
    QString vmname = ((MainWindow *) this->parent()->parent())->uiInfo->vmName;
    QDateTime currentDateTime = QDateTime::currentDateTime();
    QString date = currentDateTime.toString("yyyy-MM-dd-HHmmss");
    QString defaultFile = QDir::homePath() + QDir::separator() + vmname + "-" + date + ".png";
    QString filterName = "Image files (*.png *.jpg *.jpeg *.bmp)";
    QString filename = QFileDialog::getSaveFileName(this, "Save Image", defaultFile, filterName);

    if(filename.isEmpty()) {
        qDebug("can not have file");
        return false;
    } else {
        QPixmap pixmap(screenshotPixmap);
        qDebug() << filename;
        pixmap.save(filename);
        return true;
    }
}

int Screenshot::getRotateAngle() {
    int rotateAngle = ((MainWindow *)(this->parent()->parent()))->getUIState()->mainFormAngle;
    // Too many logs are printed while mouse is moved.
    // Thus comment out this line.
    //qDebug("rotatedAngle: %d", rotateAngle);
    return rotateAngle;
}

void Screenshot::makeWidgets() {
    toolbar = new QToolBar(this);

    slider = new QSlider(Qt::Horizontal, this);
    slider->setRange(0, 5);
    slider->setValue(3);
    sliderLevel = 3;
    slider->setFixedWidth(100);
    slider->setToolTip("100%");
    connect(slider, SIGNAL(valueChanged(int)), this, SLOT(scaleChanged(int)));

    gridlayout = new QGridLayout;
    gridlayout->setContentsMargins(0, 0, 0, 0);

    saveAct = new QAction(tr("&Save"), this);
    saveAct->setShortcuts(QKeySequence::Save);
    saveAct->setIcon(QIcon(":/icons/save_screenshot_dialog.png"));
    saveAct->setToolTip("Save to file");
    connect(saveAct, SIGNAL(triggered()), this, SLOT(save()));

    copyAct = new QAction(tr("&Copy"), this);
    copyAct->setShortcuts(QKeySequence::Copy);
    copyAct->setIcon(QIcon(":/icons/copy_screenshot_dialog.png"));
    copyAct->setToolTip("Copy to clipboard");
    connect(copyAct, SIGNAL(triggered()), this, SLOT(copy()));

    refreshAct = new QAction(tr("&Refresh"), this);
    refreshAct->setShortcuts(QKeySequence::Refresh);
    refreshAct->setIcon(QIcon(":/icons/refresh_screenshot_dialog.png"));
    refreshAct->setToolTip("Refresh Image");
    connect(refreshAct, SIGNAL(triggered()), this->parent(),
            SLOT(slotRequestScreenshot()));
}

void Screenshot::setImage() {
    scene = new QGraphicsScene(this);

    qDebug() << screenshotPixmap;

    QMatrix rm;
    rm.rotate(getRotateAngle());
    screenshotPixmap = screenshotPixmap.transformed(rm);
    scene->addPixmap(screenshotPixmap);

    view = new ScreenshotView(scene, this);
    ratioStr = "100%";
    view->setScene(scene);
    view->setMouseTracking(true);

    QScrollArea *area = new QScrollArea(this);
    area->setFixedSize(screenshotPixmap.width(), screenshotPixmap.height());
    view->setCornerWidget(area);
    view->verticalScrollBar()->setValue(1);
    view->horizontalScrollBar()->setValue(1);
}

Screenshot::Screenshot(QWidget *parent, const QPixmap &pixmap) :
    QDialog(parent), screenshotPixmap(pixmap) {
    QString vmname = ((MainWindow *) parent->parent())->uiInfo->vmName + " : "
        + QString::number(get_device_serial_number());
    MainWindow *mainWindow = (MainWindow *) parent->parent();
    this->resize(mainWindow->uiInfo->getMainSize());
    setWindowTitle("Screen Shot - " + vmname);

    makeWidgets();

    setImage();

    statusBar = new QStatusBar;

    toolbar->addAction(saveAct);
    toolbar->addAction(copyAct);
    toolbar->addAction(refreshAct);
    toolbar->addWidget(slider);
    gridlayout->addWidget(toolbar, 0, 0);
    gridlayout->addWidget(view, 1, 0);
    gridlayout->addWidget(statusBar, 2, 0);

    this->setLayout(gridlayout);
}

void Screenshot::showEvent(QShowEvent *event) {
    Q_UNUSED(event)

    QWidget *win = ((QWidget *) this->parent());
    move(win->geometry().center().x(),
            win->geometry().center().y() - (geometry().size().height() / 2));
}

Screenshot::~Screenshot() {
    qDebug("distructor");
    ((ContextMenu *)this->parent())->screenshotDialog = NULL;
}
