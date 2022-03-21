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
#include "resource/ui_strings.h"
#include "screenshotview.h"
#include "mainwindow.h"
#include "emul_state.h"

ScreenShotDialog::ScreenShotDialog(QWidget *parent) :
    QDialog(parent, Qt::Window)
{
    this->win = (MainWindow *)parent;
    this->ratio = 1;
    this->posX = "0";
    this->posY = "0";
    this->ratioList <<
        0.25 <<
        0.5 <<
        0.75 <<
        1.0 <<
        2.0 <<
        3.0 <<
        4.0;

    setWindowTitle(QString(SCREENSHOT_TITLE) + " - " +
        win->getUiInfo()->getVmName() + " : " +
        QString::number(get_vm_device_serial_number()));
    setWindowIcon(QIcon(":/icons/screen_shot.png"));

    dialogLayout = new QGridLayout(this);
    dialogLayout->setContentsMargins(0, 0, 0, 0);

    scene = new QGraphicsScene(this);
    view = new ScreenShotView(scene, this);
    view->setCornerWidget(new QScrollArea(this));

    createItems(dialogLayout);

    setLayout(dialogLayout);
    resize(win->getUiInfo()->getMainSize());
}

void ScreenShotDialog::createItems(QGridLayout *layout)
{
    /* === tool bar === */
    toolBar = new QToolBar(this);
    toolBar->setStyleSheet(STYLE_TOOLTIP);

    /* Save */
    actionSave = new QAction(SCREENSHOT_SAVE_TEXT, this);
    actionSave->setShortcuts(QKeySequence::Save);
    QIcon saveIcon = QIcon(":/icons/ss_save_nor.png");
    saveIcon.addPixmap(QPixmap(":/icons/ss_save_mv.png"), QIcon::Active);
    saveIcon.addPixmap(QPixmap(":/icons/ss_save_sel.png"), QIcon::Selected);
    actionSave->setIcon(saveIcon);
    actionSave->setToolTip(SCREENSHOT_SAVE_TOOLTIP);
    connect(actionSave, SIGNAL(triggered()), this, SLOT(slotSave()));
    toolBar->addAction(actionSave);

    /* Copy */
    actionCopy = new QAction(SCREENSHOT_COPY_TEXT, this);
    actionCopy->setShortcuts(QKeySequence::Copy);
    QIcon copyIcon = QIcon(":/icons/ss_copy_nor.png");
    copyIcon.addPixmap(QPixmap(":/icons/ss_copy_mv.png"), QIcon::Active);
    copyIcon.addPixmap(QPixmap(":/icons/ss_copy_sel.png"), QIcon::Selected);
    actionCopy->setIcon(copyIcon);
    actionCopy->setToolTip(SCREENSHOT_COPY_TOOLTIP);
    connect(actionCopy, SIGNAL(triggered()), this, SLOT(slotCopy()));
    toolBar->addAction(actionCopy);

    /* Refresh */
    actionRefresh = new QAction(SCREENSHOT_REFRESH_TEXT, this);
    actionRefresh->setShortcuts(QKeySequence::Refresh);
    QIcon refreshIcon = QIcon(":/icons/ss_refresh_nor.png");
    refreshIcon.addPixmap(QPixmap(":/icons/ss_refresh_mv.png"), QIcon::Active);
    refreshIcon.addPixmap(QPixmap(":/icons/ss_refresh_sel.png"), QIcon::Selected);
    actionRefresh->setIcon(refreshIcon);
    actionRefresh->setToolTip(SCREENSHOT_REFRESH_TOOLTIP);
    connect(actionRefresh, SIGNAL(triggered()),
        win->getPopupMenu(), SLOT(slotRequestScreenshot()));
    toolBar->addAction(actionRefresh);

    toolBar->addSeparator();

    /* zoom in/out */
    slider = new QSlider(Qt::Horizontal, this);
    slider->setFixedWidth(100);
    slider->setTickPosition(QSlider::TicksAbove);
    slider->setRange(0, ratioList.count() - 1);

    slider->setValue((ratioList.count() - 1) / 2 ); /* default */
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
    return win->getUiInfo()->getMainFormDpyType()->getAngle();
}

float ScreenShotDialog::getRatio()
{
    return ratio;
}

QString ScreenShotDialog::getRatioInfo()
{
    return QString::number(getRatio() * 100).append("%");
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

    QString vmname = win->getUiInfo()->getVmName();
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

    QImage image(scene->sceneRect().size().toSize(), QImage::Format_ARGB32);  // Create the image with the exact size of the shrunk scene
    image.fill(Qt::transparent);                                              // Start all pixels transparent
    QPainter painter(&image);
    scene->render(&painter);
    qDebug() << filename;
    image.save(filename);

    return true;
}

void ScreenShotDialog::slotCopy()
{
    qDebug("copy to clipboard");

    QClipboard *clipboard = QApplication::clipboard();
    if (clipboard != NULL) {
	QImage image(scene->sceneRect().size().toSize(), QImage::Format_ARGB32);  // Create the image with the exact size of the shrunk scene
	image.fill(Qt::transparent);                                              // Start all pixels transparent
	QPainter painter(&image);
	scene->render(&painter);
        clipboard->clear();
        clipboard->setImage(image);
    } else {
        qWarning("cannot copy to clipboard");
    }
}

void ScreenShotDialog::slotRefresh(const QPixmap &pixmap)
{
    qDebug("refresh");

    shotData = pixmap;

    /* masking */
    QPixmap maskImage = win->getUiInfo()->getMainFormDpyType()->getMask();
    if (maskImage.size() != QSize(0, 0)) {
        shotData.setMask(maskImage.mask());
    }

    scene->clear();

    /* draw a screenshot */
    updateScreenShot(shotData);
}

void ScreenShotDialog::slotSliderChanged(int level)
{
    qDebug("slider changed: %d", level);

    updateRatio(getSliderLevel());

    scene->clear();

    /* draw a screenshot */
    updateScreenShot(shotData);
}

void ScreenShotDialog::updateRatio(int level)
{
    ratio = ratioList.at(level);
    if (ratio <= 0) {
        qWarning() << "invalid screenshot ratio:" << ratio;
        return;
    }

    slider->setToolTip(getRatioInfo());
}

void ScreenShotDialog::updateScreenShot(QPixmap &shotData)
{
    /* scaling & rotate */
    QTransform transform;
    QPixmap shotImage =
        shotData.transformed(
        transform.scale(ratio, ratio).rotate(getDisplayAngle()),
        Qt::SmoothTransformation);

    /* update */
    scene->setSceneRect(0, 0, shotImage.width(), shotImage.height());
    scene->addPixmap(shotImage);

    updateStatusBar();
}

void ScreenShotDialog::updateMousePosition(const QPoint &pos)
{
    posX = QString::number(pos.x());
    posY = QString::number(pos.y());

    updateStatusBar();
}

void ScreenShotDialog::updateStatusBar()
{
    if (statusBar != NULL) {
        statusBar->showMessage("x: " + posX + ", y:" + posY +
            " (" + QString::number(scene->sceneRect().width() / getRatio()) +
            "x" + QString::number(scene->sceneRect().height() / getRatio()) +
            ", " + getRatioInfo() + ")");
    }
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
}
