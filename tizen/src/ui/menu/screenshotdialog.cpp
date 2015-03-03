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

ScreenShotDialog::ScreenShotDialog(QWidget *parent) :
    QDialog(parent)
{
    this->win = (MainWindow *)parent;
    this->ratio = 1;
    this->posX = "0";
    this->posY = "0";

    setWindowTitle("Screen Shot - " + win->uiInfo->vmName +
        " : " + QString::number(get_device_serial_number()));
    setWindowIcon(QIcon(":/icons/screen_shot.png"));

    dialogLayout = new QGridLayout(this);
    dialogLayout->setContentsMargins(0, 0, 0, 0);

    scene = new QGraphicsScene(this);
    view = new ScreenShotView(scene, this);
    view->setCornerWidget(new QScrollArea(this));

    createItems(dialogLayout);

    setLayout(dialogLayout);
    resize(win->uiInfo->getMainSize());
}

void ScreenShotDialog::createItems(QGridLayout *layout)
{
    /* === tool bar === */
    toolBar = new QToolBar(this);

    /* Save */
    actionSave = new QAction("&Save", this);
    actionSave->setShortcuts(QKeySequence::Save);
    actionSave->setIcon(QIcon(":/icons/save_screenshot_dialog.png"));
    actionSave->setToolTip("Save to file");
    connect(actionSave, SIGNAL(triggered()), this, SLOT(slotSave()));
    toolBar->addAction(actionSave);

    /* Copy */
    actionCopy = new QAction("&Copy", this);
    actionCopy->setShortcuts(QKeySequence::Copy);
    actionCopy->setIcon(QIcon(":/icons/copy_screenshot_dialog.png"));
    actionCopy->setToolTip("Copy to clipboard");
    connect(actionCopy, SIGNAL(triggered()), this, SLOT(slotCopy()));
    toolBar->addAction(actionCopy);

    /* Refresh */
    actionRefresh = new QAction("&Refresh", this);
    actionRefresh->setShortcuts(QKeySequence::Refresh);
    actionRefresh->setIcon(QIcon(":/icons/refresh_screenshot_dialog.png"));
    actionRefresh->setToolTip("Refresh Image");
    connect(actionRefresh, SIGNAL(triggered()),
        win->getPopupMenu(), SLOT(slotRequestScreenshot()));
    toolBar->addAction(actionRefresh);

    toolBar->addSeparator();

    /* zoom in/out */
    slider = new QSlider(Qt::Horizontal, this);
    slider->setFixedWidth(100);
    slider->setTickPosition(QSlider::TicksAbove);
    slider->setRange(0, 5);

    slider->setValue(3); /* default */
    updateRatio(getSliderLevel());

    connect(slider, SIGNAL(valueChanged(int)), this, SLOT(slotSliderChanged(int)));
    toolBar->addWidget(slider);

    layout->addWidget(toolBar, 0, 0);
    /* ====== */

    /* view */
    layout->addWidget(view, 1, 0);

    /* status bar */
    statusBar = new QStatusBar(this);
    layout->addWidget(statusBar, 2, 0);
}

// TODO: UIState
int ScreenShotDialog::getDisplayAngle()
{
    return win->uiInfo->getMainFormDisplayType()->getAngle();
}

QString ScreenShotDialog::getRatioInfo()
{
    return QString::number(ratio * 100).append("%");
}

QPixmap &ScreenShotDialog::getShotData()
{
    return shotData;
}

int ScreenShotDialog::getSliderLevel()
{
    return slider->value();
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
    }

    QPixmap pixmap(shotData);
    qDebug() << filename;
    pixmap.save(filename);

    return true;
}

void ScreenShotDialog::slotCopy()
{
    qDebug("copy to clipboard");

    QClipboard *clipboard = QApplication::clipboard();
    if (clipboard != NULL) {
        clipboard->clear();
        clipboard->setPixmap(shotData);
    } else {
        qWarning("cannot copy to clipboard");
    }
}

void ScreenShotDialog::slotRefresh(const QPixmap &pixmap)
{
    qDebug("refresh");

    shotData = pixmap;

    scene->clear();

    /* draw a screenshot */
    updateScreenShot(shotData);
}

void ScreenShotDialog::slotSliderChanged(int level)
{
    qDebug("slider changed : %d", level);

    updateRatio(getSliderLevel());

    scene->clear();

    /* draw a screenshot */
    updateScreenShot(shotData);

    updateStatusBar();
}

void ScreenShotDialog::updateRatio(int level)
{
    // TODO: enum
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

    slider->setToolTip(getRatioInfo());
}

void ScreenShotDialog::updateScreenShot(QPixmap &shotData)
{
    /* scaling */
    QPixmap shotImage = shotData.scaled(shotData.size() * ratio,
        Qt::KeepAspectRatio, Qt::FastTransformation);

    /* rotate */
    QMatrix matrix;
    matrix.rotate(getDisplayAngle());
    shotImage = shotImage.transformed(matrix);

    /* update */
    scene->setSceneRect(0, 0, shotImage.width(), shotImage.height());
    scene->addPixmap(shotImage);
}

void ScreenShotDialog::updateMousePosition(int xx, int yy)
{
    posX = QString::number(xx);
    posY = QString::number(yy);

    updateStatusBar();
}

void ScreenShotDialog::updateStatusBar()
{
    if (statusBar != NULL) {
        statusBar->showMessage("x: " + posX + ", y:" + posY +
            " (" + QString::number(shotData.width()) +
            "x" + QString::number(shotData.height()) +
            ", " + getRatioInfo() + ")");
    }
}

void ScreenShotDialog::showEvent(QShowEvent *event)
{
    Q_UNUSED(event)

    updateStatusBar();

    // TODO:
    move(win->geometry().center().x(),
        win->geometry().center().y() - (geometry().size().height() / 2));
}

ScreenShotDialog::~ScreenShotDialog()
{
    qDebug("destroy screenshot dialog");

    win->getPopupMenu()->screenshotDialog = NULL;
}
