/*
 * Qt Screenshot
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Munkyu Im <munkyu.im@samsung.com>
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

#include <qtoolbutton.h>

#include "screenshotdialog.h"
#include "screenshotview.h"
#include "mainwindow.h"

ScreenShotDialog::ScreenShotDialog(QWidget *parent, const QPixmap &pixmap) :
    QDialog(parent), screenshotPixmap(pixmap)
{
    this->win = (MainWindow *)parent;

    setWindowTitle("Screen Shot - " + win->uiInfo->vmName +
        " : " + QString::number(get_device_serial_number()));
    setWindowIcon(QIcon(":/icons/screen_shot.png"));

    createItems();

    setImage();

    toolbar->addAction(saveAct);
    toolbar->addAction(copyAct);
    toolbar->addAction(refreshAct);
    toolbar->addSeparator();
    toolbar->addWidget(slider);
    gridlayout->addWidget(toolbar, 0, 0);
    gridlayout->addWidget(view, 1, 0);
    gridlayout->addWidget(statusBar, 2, 0);

    setLayout(gridlayout);

    resize(win->uiInfo->getMainSize());
}

void ScreenShotDialog::slotCopy()
{
    qDebug("copy to clipboard");

    QClipboard* clipboard = QApplication::clipboard();
    QPixmap pixmap(screenshotPixmap);
    clipboard->clear();
    clipboard->setPixmap(pixmap);
}

QString ScreenShotDialog::getRatio()
{
    return ratioStr;
}

void ScreenShotDialog::setRatio(int level)
{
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

void ScreenShotDialog::slotScaleChanged(int level)
{
    qDebug("scale changed: %d", level);

    sliderLevel = level;
    QPixmap pixmap(screenshotPixmap);
    setRatio(level);
    scene->clear();
    scene->addPixmap(pixmap.scaled(pixmap.size() * ratio,
        Qt::KeepAspectRatio, Qt::FastTransformation));
    slider->setToolTip(ratioStr);

    updateStatusBar();
}

int ScreenShotDialog::getSliderLevel()
{
    return sliderLevel;
}

void ScreenShotDialog::slotRefresh(const QPixmap &pixmap)
{
    qDebug("refresh");

    this->frameBuf = pixmap;

    ratioStr = "100%";
    sliderLevel = 3;
    slider->setValue(3);
    scene->clear();

    // TODO: once
    QMatrix rm;
    rm.rotate(getRotateAngle());
    screenshotPixmap = screenshotPixmap.transformed(rm);
    scene->addPixmap(screenshotPixmap);
    slider->setToolTip(ratioStr);
}

void ScreenShotDialog::setStatusBar(qreal xx, qreal yy)
{
    posX = QString::number(xx);
    posY = QString::number(yy);

    updateStatusBar();
}

void ScreenShotDialog::updateStatusBar()
{
    statusBar->showMessage("x: " + posX + ", y:" + posY +
        " (" + QString::number(screenshotPixmap.width()) +
        "x" + QString::number(screenshotPixmap.height()) +
        ", " + qPrintable(getRatio()) + ")");
}

bool ScreenShotDialog::slotSave()
{
    qDebug("save");

    QString vmname = win->uiInfo->vmName;
    QDateTime currentDateTime = QDateTime::currentDateTime();
    QString date = currentDateTime.toString("yyyy-MM-dd-HHmmss");
    QString filePath = QDir::homePath() + QDir::separator() + vmname + "-" + date + ".png";
    QString filterName = "Image files (*.png *.jpg *.jpeg *.bmp *.ppm *.xbm *.xpm);;"
        "All files (*.*)";
    QString filename = QFileDialog::getSaveFileName(this, "Save Image", filePath, filterName);

    if (filename.isEmpty()) {
        qDebug("can not have file");
        return false;
    } else {
        QPixmap pixmap(screenshotPixmap);
        qDebug() << filename;
        pixmap.save(filename);
    }

    return true;
}

int ScreenShotDialog::getRotateAngle()
{
    return win->uiInfo->getMainFormDisplayType()->getAngle();
}

void ScreenShotDialog::createItems()
{
    statusBar = new QStatusBar(this);
    toolbar = new QToolBar(this);

    slider = new QSlider(Qt::Horizontal, this);
    slider->setTickPosition(QSlider::TicksAbove);
    slider->setRange(0, 5);
    slider->setValue(3);
    sliderLevel = 3;
    slider->setFixedWidth(100);
    slider->setToolTip("100%");
    connect(slider, SIGNAL(valueChanged(int)), this, SLOT(slotScaleChanged(int)));

    gridlayout = new QGridLayout(this);
    gridlayout->setContentsMargins(0, 0, 0, 0);

    saveAct = new QAction(tr("&Save"), this);
    saveAct->setShortcuts(QKeySequence::Save);
    saveAct->setIcon(QIcon(":/icons/save_screenshot_dialog.png"));
    saveAct->setToolTip("Save to file");
    connect(saveAct, SIGNAL(triggered()), this, SLOT(slotSave()));

    copyAct = new QAction(tr("&Copy"), this);
    copyAct->setShortcuts(QKeySequence::Copy);
    copyAct->setIcon(QIcon(":/icons/copy_screenshot_dialog.png"));
    copyAct->setToolTip("Copy to clipboard");
    connect(copyAct, SIGNAL(triggered()), this, SLOT(slotCopy()));

    refreshAct = new QAction(tr("&Refresh"), this);
    refreshAct->setShortcuts(QKeySequence::Refresh);
    refreshAct->setIcon(QIcon(":/icons/refresh_screenshot_dialog.png"));
    refreshAct->setToolTip("Refresh Image");
    connect(refreshAct, SIGNAL(triggered()),
        win->getPopupMenu(), SLOT(slotRequestScreenshot()));
}

void ScreenShotDialog::setImage()
{
    scene = new QGraphicsScene(this);

    qDebug() << screenshotPixmap;

    QMatrix rm;
    rm.rotate(getRotateAngle());
    screenshotPixmap = screenshotPixmap.transformed(rm);
    scene->addPixmap(screenshotPixmap);

    view = new ScreenShotView(scene, this);
    ratioStr = "100%";
    view->setScene(scene);
    view->setMouseTracking(true);

    QScrollArea *area = new QScrollArea(this);
    area->setFixedSize(screenshotPixmap.width(), screenshotPixmap.height());
    view->setCornerWidget(area);
    view->verticalScrollBar()->setValue(1);
    view->horizontalScrollBar()->setValue(1);
}

void ScreenShotDialog::showEvent(QShowEvent *event)
{
    Q_UNUSED(event)

    // TODO:
    move(win->geometry().center().x(),
        win->geometry().center().y() - (geometry().size().height() / 2));
}

ScreenShotDialog::~ScreenShotDialog()
{
    qDebug("destroy screenshot dialog");

    win->getPopupMenu()->screenshotDialog = NULL;
}
