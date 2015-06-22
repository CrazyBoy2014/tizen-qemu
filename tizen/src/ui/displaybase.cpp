/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * Sangho Park <sangho1206.park@samsung.com>
 * Stanislav Vorobiov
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

#include "displaybase.h"
#include "mainwindow.h"

extern "C" {
#include "emul_state.h"
#include "skin/maruskin_operation.h"
}

#define BLANK_GUIDE_IMAGE_PATH "../images/"
#define BLANK_GUIDE_IMAGE_NAME "blank-guide.png"

uint32_t qt5_window_width = 0;
uint32_t qt5_window_height = 0;
int qt5_window_angle = 0;

DisplayBase::DisplayBase(DisplayType *displayForm, qreal scaleFactor,
    QWidget *w) : widget(w)
{
    this->rect = displayForm->getRect();
    this->maskImage = displayForm->getMask();
    this->rotateAngle = displayForm->getAngle();
    this->scaleFactor = scaleFactor;
    this->isDragging = false;
    this->gImgState = false;

    this->tsHelper = new TouchScreenHelper(this);
    this->gImg = new QImage();
    this->gPxmImg = new QPixmap();

    loadGuideImg();

    MainWindow *win = (MainWindow *)widget->parentWidget();
    win->getSkinView()->getKbdHelper()->setMtTracker(tsHelper->getMtTracker());

    updateGeometry();
}

void DisplayBase::loadGuideImg()
{
    QString guide_img_path(BLANK_GUIDE_IMAGE_PATH);
    guide_img_path.append(BLANK_GUIDE_IMAGE_NAME);

    bool ret = gImg->load(guide_img_path);
    if (ret == false) {
        qDebug() << guide_img_path << ": No such file";
        isGimgReady = false;
    } else {
        isGimgReady = true;
    }
}

void DisplayBase::startGuideImg()
{
    MainWindow *win = (MainWindow *)widget->parentWidget();
    int rWidth = rect.width() * scaleFactor;
    int rHeight = rect.height() * scaleFactor;
    int x = rect.x() * scaleFactor;
    int y = rect.y() * scaleFactor;

    gLabel = new QLabel(win);
    gLabel->setAttribute(Qt::WA_DeleteOnClose);
    gLabel->setStyleSheet("background-color: black");

    *gPxmImg = QPixmap::fromImage(*gImg);
    *gPxmImg = gPxmImg->scaled(rWidth, rHeight, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    gLabel->setPixmap(*gPxmImg);
    gLabel->setGeometry(x, y, rWidth, rHeight);
    gLabel->setAlignment(Qt::AlignCenter);
    gLabel->show();

    gImgState = true;
}

void DisplayBase::stopGuideImg()
{
    gLabel->close();
    gImgState = false;
}

bool DisplayBase::getIsGimgReady()
{
    return isGimgReady;
}

bool DisplayBase::getGimgState()
{
    return gImgState;
}

void DisplayBase::switchForm(DisplayType *displayForm)
{
    qDebug() << "display switch angle :" << displayForm->getAngle();

    qt5_window_angle = rotateAngle = displayForm->getAngle();

    rect = displayForm->getRect();
    maskImage = displayForm->getMask();

    /* update sensor */
    // TODO: use degree
    switch(rotateAngle) {
    case 0:
        do_rotation_event(ROTATION_PORTRAIT);
        break;
    case 90:
        do_rotation_event(ROTATION_REVERSE_LANDSCAPE);
        break;
    case 180:
        do_rotation_event(ROTATION_REVERSE_PORTRAIT);
        break;
    case 270:
        do_rotation_event(ROTATION_LANDSCAPE);
        break;
    default:
        qWarning() << "invalid angle :" << rotateAngle;
        break;
    }

    updateGeometry();
    update();

    widget->repaint();
}

void DisplayBase::scaleForm(qreal scaleFactor)
{
    qDebug() << "display scale factor :" << scaleFactor;

    this->scaleFactor = scaleFactor;

    updateGeometry();
    update();

    widget->repaint();
}

void DisplayBase::update()
{
    qt5_graphic_hw_invalidate();
}

void DisplayBase::updateGeometry()
{
    widget->setGeometry(rect.x() * scaleFactor,
        rect.y() * scaleFactor,
        rect.width() * scaleFactor,
        rect.height() * scaleFactor);
}

const QRect &DisplayBase::getGeometry()
{
    return widget->geometry();
}

QRegion DisplayBase::getMask()
{
    return widget->mask();
}

void DisplayBase::handlePaint(QPaintEvent *event)
{
    /* do nothing */
}

void DisplayBase::handleResize(QResizeEvent *event)
{
    qDebug() << "resize display :" << event->size();

    qt5_window_width = widget->width();
    qt5_window_height = widget->height();

    qt5_graphic_hw_invalidate();

    /* masking */
    if (maskImage.size() != QSize(0, 0)) {
        qDebug("set a mask to display");

        widget->setMask(maskImage.scaled(
            maskImage.width() * scaleFactor,
            maskImage.height() * scaleFactor).mask());
    }
}

QPoint DisplayBase::getGuestPos(QPoint hostPos)
{
    QPoint guestPos = hostPos / scaleFactor;

    const int guestPosX = guestPos.x();
    const int guestPosY = guestPos.y();

    /* TODO: calculate for all angle (x*cos(rad)-y*sin(rad)) */
    switch(rotateAngle) {
    case 90: /* Reverse Landscape */
        guestPos.setX(guestPosY);
        guestPos.setY(rect.width() - guestPosX);
        break;
    case 180: /* Reverse Portrait */
        guestPos.setX(rect.width() - guestPosX);
        guestPos.setY(rect.height() - guestPosY);
        break;
    case 270: /* Landscape */
        guestPos.setX(rect.height() - guestPosY);
        guestPos.setY(guestPosX);
        break;
    case 0:
    default:
        break;
    }

    return guestPos;
}

TouchScreenHelper *DisplayBase::getTouchScreenHelper()
{
    return tsHelper;
}

void DisplayBase::handleMousePress(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        isDragging = true;

        tsHelper->mousePressed(event, getGuestPos(event->pos()));
    }
}

void DisplayBase::handleMouseRelease(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        if (isDragging) {
            isDragging = false;
        }

        tsHelper->mouseReleased(event, getGuestPos(event->pos()));
    }
}

void DisplayBase::handleMouseMove(QMouseEvent *event)
{
    if (isDragging == true) {
        int hostPosX = event->x();
        int hostPosY = event->y();

        /* bounds checking */
        if (hostPosX < 0) {
            hostPosX = 0;
            isDragging = false;
        } else if (hostPosX >= widget->width()) {
            hostPosX = widget->width() - 1;
            isDragging = false;
        }

        if (hostPosY < 0) {
            hostPosY = 0;
            isDragging = false;
        } else if (hostPosY >= widget->height()) {
            hostPosY = widget->height() - 1;
            isDragging = false;
        }

        if (isDragging == false) {
            QPoint clientPos(hostPosX, hostPosY);
            qDebug() << "drag out of touch screen :" << clientPos;

            // TODO: modify event
            tsHelper->mouseReleased(event, getGuestPos(clientPos));
        } else {
            tsHelper->mouseMoved(event, getGuestPos(event->pos()));
        }
    }
}

DisplayBase::~DisplayBase()
{
    qDebug("destroy display");

    if (tsHelper != NULL) {
        delete tsHelper;
    }
}
