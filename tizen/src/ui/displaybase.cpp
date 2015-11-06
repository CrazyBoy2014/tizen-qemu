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
#include "resource/ui_strings.h"
#include "mainwindow.h"

extern "C" {
#include "util/ui_operations.h"

void qt5_graphic_hw_invalidate(void);
void req_set_sensor_accel_angle(int angle);
void maru_tablet_event(int event_type, int x, int y, int btn, int btn_status);
}

uint32_t qt5_window_width = 0;
uint32_t qt5_window_height = 0;
int qt5_window_angle = 0;

DisplayBase::DisplayBase(DisplayType *displayForm, QSize resolution, qreal scaleFactor,
    QWidget *w) : resolution(resolution), widget(w)
{
    this->win = (MainWindow *)widget->parentWidget();
    this->rect = displayForm->getRect();
    this->maskImage = displayForm->getMask();
    this->rotateAngle = displayForm->getAngle();
    this->scaleFactor = scaleFactor;
    this->isDragging = false;

    this->offGuide = NULL;
    this->offGuideShown = false;

    this->isTouch = is_touchscreen_enabled();

    /* touch screen */
    this->tsHelper = new TouchScreenHelper(this);

    /* mouse */
    this->prevX = 0;
    this->prevY = 0;
    this->lastMouseTime.tv_sec = 0;
    this->mouseStatus = MOUSE_LEAVE;

    win->getMainView()->getKbdHelper()->setMtTracker(tsHelper->getMtTracker());

    loadGuideImg();

    updateGeometry();

    /* update sensor */
    req_set_sensor_accel_angle(rotateAngle);
}

void DisplayBase::loadGuideImg()
{
    QString offImage = QDir(QCoreApplication::applicationDirPath() +
        QDir::separator() + SDK_EMULATOR_IMAGES_PATH +
        DISPLAY_OFF_GUIDE_IMAGE_FILE).absolutePath();

    if (offGuideImg.load(offImage) == false) {
        qWarning() << "failed to load image from" << offImage;
    }
}

bool DisplayBase::isOffGuideReady()
{
    return !offGuideImg.isNull();
}

void DisplayBase::showOffGuideImg()
{
    /* destroy transparent widget before OffGuideImage shows */
    TransWidget *widget = win->getTransWidget();
    if (widget != NULL) {
        qDebug() << "move: delete transparent widget because of offGuideImg";
        delete widget;
    }

    offGuideShown = true;

    offGuide = new QLabel(win);
    offGuide->setAttribute(Qt::WA_DeleteOnClose);
    offGuide->setStyleSheet(
        "background-color: black; border-style: none;");
    offGuide->setAlignment(Qt::AlignCenter);

    offGuide->setGeometry(getGeometry());
    offGuide->setPixmap(offGuideImg.scaled(
        getGeometry().width(), getGeometry().height(),
        Qt::KeepAspectRatio, Qt::SmoothTransformation));

    if (maskImage.size() != QSize(0, 0)) {
        offGuide->setMask(maskImage.scaled(
            maskImage.width() * scaleFactor,
            maskImage.height() * scaleFactor).mask());
    }

    offGuide->show();
}

void DisplayBase::hideOffGuideImg()
{
    if (offGuide != NULL) {
        offGuide->close();
        offGuide = NULL;
    }

    offGuideShown = false;
}

bool DisplayBase::isOffGuideShown()
{
    return offGuideShown;
}

void DisplayBase::switchForm(DisplayType *displayForm)
{
    qDebug() << "display switch angle:" << displayForm->getAngle();

    qt5_window_angle = rotateAngle = displayForm->getAngle();

    rect = displayForm->getRect();
    maskImage = displayForm->getMask();

    /* update sensor */
    req_set_sensor_accel_angle(rotateAngle);

    updateGeometry();
    update();

    widget->repaint();
}

void DisplayBase::scaleForm(qreal scaleFactor)
{
    qDebug() << "display scale factor:" << scaleFactor;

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
    if (isOffGuideShown() == true) {
        hideOffGuideImg();
    }

    qreal sx = rect.x() * scaleFactor;
    qreal sy = rect.y() * scaleFactor;
    widget->setGeometry(qRound(sx), qRound(sy),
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
    qDebug() << "resize display:" << event->size();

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

        if (isTouch) {
            tsHelper->mousePressed(event, getGuestPos(event->pos()));
        } else {
            do_mouse_event(1, PS2_PRESS, 0, 0, 0, 0, 0);
        }
    }
}

void DisplayBase::handleMouseRelease(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        if (isDragging) {
            isDragging = false;
        }

        if (isTouch) {
            tsHelper->mouseReleased(event, getGuestPos(event->pos()));
        } else {
            do_mouse_event(1, PS2_RELEASE, 0, 0, 0, 0, 0);
        }
    }
}

void DisplayBase::handleMouseMove(QMouseEvent *event)
{
    if (isTouch) { /* touch device */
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
                qDebug() << "drag out of touch screen:" << clientPos;

                // TODO: modify event
                tsHelper->mouseReleased(event, getGuestPos(clientPos));
            } else {
                tsHelper->mouseMoved(event, getGuestPos(event->pos()));
            }
        }
    } else {
        int event_type = MOUSE_MOVE;
        int clientX = event->x();
        int clientY = event->y();

        if (clientX < 0 || clientX > widget->width() ||
                    clientY < 0 || clientY > widget->height()) {
            if (isDragging == true) {
                isDragging = false;
                qDebug("auto released...");
                do_mouse_event(1, PS2_RELEASE, 0, 0, 0, 0, 0);
                return;
            } else {
                /* do nothing */
            }
        }
        sendMouseEvent(event_type, clientX, clientY);
    }
}

void DisplayBase::handleMouseInit(QMouseEvent *event)
{
    do_mouse_event(1, MOUSE_MOVE, -widget->width()/scaleFactor,
            -widget->height()/scaleFactor,
            -widget->width()/scaleFactor,
            -widget->height()/scaleFactor, 0);
    prevX = 0;
    prevY = 0;
}

void DisplayBase::handleMouseEnter(QEvent *event)
{
    if (!isTouch) {
        if (mouseStatus == MOUSE_LEAVE) {
            mouseStatus = MOUSE_ENTER;
        }
    }
}

void DisplayBase::handleMouseLeave(QEvent *event)
{
    if (!isTouch) {
        mouseStatus = MOUSE_LEAVE;
    }
}

void DisplayBase::sendMouseEvent(int eventType, int clientX, int clientY)
{
    int xx = clientX / scaleFactor;
    int yy = clientY / scaleFactor;
    int absX = xx;
    int absY = yy;

    /* TODO: x*cos(rad)-y*sin(rad) */
    switch(rotateAngle) {
    case 90: /* Reverse Landscape */
        absX = yy;
        absY = resolution.height() - xx;
        break;
    case 180: /* Reverse Portrait */
        absX = resolution.width() - xx;
        absY = resolution.height() - yy;
        break;
    case 270: /* Landscape */
        absX = resolution.width() - yy;
        absY = xx;
        break;
    case 0:
    default:
        break;
    }

    /* Because the TV usb mouse pointer is moved to center after a couple of seconds.
     * Also the mouse pointer can be entered before emulator skin is initialized.
     */
    struct timeval tv;
    gettimeofday(&tv, NULL);
    if (tv.tv_sec - lastMouseTime.tv_sec > CURSOR_RESET_TIME || mouseStatus != MOUSE_ENTERED) {
        maru_tablet_event(INPUT_MOVE, absX, absY, 0, 0);
        prevX = absX;
        prevY = absY;
        mouseStatus = MOUSE_ENTERED;
    }
    gettimeofday(&lastMouseTime, NULL);

    prevX = (prevX > resolution.width()) ? resolution.width() : prevX;
    prevX = (prevX < 0) ? 0 : prevX;

    prevY = (prevY > resolution.height()) ? resolution.height() : prevY;
    prevY = (prevY < 0) ? 0 : prevY;

    int relX = absX - prevX;
    int relY = absY - prevY;

    do_mouse_event(1, MOUSE_MOVE, clientX, clientY, relX, relY, 0);
    prevX = absX;
    prevY = absY;
}

DisplayBase::~DisplayBase()
{
    qDebug("destroy display");

    hideOffGuideImg();

    if (tsHelper != NULL) {
        delete tsHelper;
    }
}
