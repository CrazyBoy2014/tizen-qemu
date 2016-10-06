/*
 * Qt UI
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * Sangho Park <sangho.p@samsung.com>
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

#include "qt5_supplement.h"
#include "multitouchtracker.h"
#include "displaybase.h"

float *qt5_mt_points = 0;
int qt5_mt_count = 0;
const void *qt5_mt_pixels = 0;
int qt5_mt_width = 0;
int qt5_mt_height = 0;

extern "C" {
bool virtio_touchscreen_ready(void);
void virtio_touchscreen_event(int x, int y, int z, int buttons_state);
}

TouchPoint::TouchPoint()
{
    this->id = 0;
    this->hostPos = QPoint(0, 0);
    this->guestPos = QPoint(0, 0);
}

TouchPoint::TouchPoint(int id, QPoint hostPos, QPoint guestPos)
{
    this->id = id;
    this->hostPos = hostPos;
    this->guestPos = guestPos;
}

int TouchPoint::getID()
{
    return id;
}

QPoint TouchPoint::getHostPos()
{
    return hostPos;
}

QPoint TouchPoint::getGuestPos()
{
    return guestPos;
}

void TouchPoint::updatePos(QPoint hostPos, QPoint guestPos)
{
    this->hostPos = hostPos;
    this->guestPos = guestPos;

    qt5_mt_points[2 * (this->id - 1) + 0] = hostPos.x();
    qt5_mt_points[2 * (this->id - 1) + 1] = hostPos.y();
    qt5_graphic_hw_invalidate();
}


MultiTouchTracker::MultiTouchTracker(
    TouchScreenHelper* parent, int maxTouchPoint):
        touchPointImage(32, 32, QImage::Format_ARGB32)
{
    this->parent = parent;
    this->maxTouchPoint = maxTouchPoint;
    this->pointRadius = 16; // TODO:

    this->mtMode = MT_OFF;
    this->selectedTouchPoint = NULL;

    mtProcessingFunc[MT_OFF] = &MultiTouchTracker::processingOff;
    mtProcessingFunc[MT_SEPA] = &MultiTouchTracker::processingSepa;
    mtProcessingFunc[MT_PARA] = &MultiTouchTracker::processingPara;
    mtProcessingFunc[MT_SYMM] = &MultiTouchTracker::processingSymm;

    /* touch point image */
    touchPointImage.fill(Qt::transparent);

    QPainter painter(&touchPointImage);
    painter.setPen(QColor(255, 255, 255, 255));
    painter.setBrush(QBrush(QColor(128, 128, 128, 128)));
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.drawEllipse(1, 1, 30, 30);

    qt5_mt_points = new float[2 * maxTouchPoint]();
    qt5_mt_count = 0;
    qt5_mt_pixels = touchPointImage.constBits();
    qt5_mt_width = qt5_mt_height = 32;
}

int MultiTouchTracker::getPointRadius()
{
    return pointRadius;
}

const QImage &MultiTouchTracker::getPointImage()
{
    return touchPointImage;
}

int MultiTouchTracker::getMaxTouchPoint()
{
    return maxTouchPoint;
}

QList<TouchPoint *> MultiTouchTracker::getTouchPointList()
{
    return touchPointList;
}

bool MultiTouchTracker::isTrackingReady()
{
    if (touchPointImage.isNull() == true) {
        qWarning() << "touch point image is null";
        return false;
    }

    return virtio_touchscreen_ready();
}

void MultiTouchTracker::setMtMode(MultiTouchMode mode)
{
    mtMode = mode;
}

int MultiTouchTracker::getMtMode()
{
    return mtMode;
}

int MultiTouchTracker::addTouchPoint(QPoint hostPos, QPoint guestPos)
{
    const int touchCnt = touchPointList.count();

    if (touchCnt >= getMaxTouchPoint()) {
        qWarning() << "support multi-touch up to" << getMaxTouchPoint();
        return -1;
    }

    TouchPoint *point = new TouchPoint(touchCnt + 1, hostPos, guestPos);
    touchPointList.append(point);
    qDebug() << "ID" << point->getID() << "point touching" << hostPos << guestPos;

    qt5_mt_points[2 * qt5_mt_count + 0] = hostPos.x();
    qt5_mt_points[2 * qt5_mt_count + 1] = hostPos.y();
    qt5_mt_count++;
    qt5_graphic_hw_invalidate();

    return touchPointList.count();
}

TouchPoint *MultiTouchTracker::searchTouchPoint(QPoint targetPos)
{
    TouchPoint *point = NULL;

    for (int i = 0; i < touchPointList.count(); i++) {
        point = touchPointList.at(i);
        if (point != NULL) {
            if (targetPos.x() >= point->getHostPos().x() - pointRadius &&
                targetPos.x() < point->getHostPos().x() + pointRadius &&
                targetPos.y() >= point->getHostPos().y() - pointRadius &&
                targetPos.y() < point->getHostPos().y() + pointRadius) {

                /* more precise distinction with circular region */
                qreal distance = qSqrt(
                    qPow(targetPos.x() - point->getHostPos().x(), 2) +
                    qPow(targetPos.y() - point->getHostPos().y(), 2));
                if (distance <= pointRadius) {
                    return point;
                }
            }
        }
    }

    return NULL;
}

TouchPoint *MultiTouchTracker::searchTouchPoint(int targetID)
{
    TouchPoint *point = NULL;

    for (int i = 0; i < touchPointList.count(); i++) {
        point = touchPointList.at(i);
        if (point != NULL) {
            if (targetID == point->getID()) {
                return point;
            }
        }
    }

    return NULL;
}

int MultiTouchTracker::limitTouchCnt(int max)
{
    releaseSelectedTouchPoint();

    const int beforeCnt = touchPointList.count();
    TouchPoint *point = NULL;
    int diff = 0;

    while (touchPointList.count() > max) {
        point = touchPointList.last();
        if (point != NULL) {
            qDebug() << "ID" << point->getID() << "point releasing";

            virtio_touchscreen_event(
                point->getGuestPos().x(), point->getGuestPos().y(),
                point->getID() - 1, 0);

            delete point;
        }
        touchPointList.removeLast();

        qt5_mt_count--;
    }

    diff = beforeCnt - touchPointList.count();

    if (diff) {
        qt5_graphic_hw_invalidate();
    }

    return diff;
}

void MultiTouchTracker::mtProcessing(QPoint hostPos, QPoint guestPos)
{
    if (mtMode >= MT_OFF && mtMode < MT_MAX) {
        (this->*(mtProcessingFunc[mtMode]))(hostPos, guestPos);
    } else {
        qWarning() << "invalid MT mode:" << mtMode;
    }
}

void MultiTouchTracker::processingOff(QPoint hostPos, QPoint guestPos)
{
    qWarning("MT mode in not activated");

    /* do nothing */
}

/* separated moving mode */
void MultiTouchTracker::processingSepa(QPoint hostPos, QPoint guestPos)
{
    TouchPoint *point = NULL;
    const int touchCnt = touchPointList.count();

    if (selectedTouchPoint != NULL) {
        selectedTouchPoint->updatePos(hostPos, guestPos);

        virtio_touchscreen_event(guestPos.x(), guestPos.y(),
            selectedTouchPoint->getID() - 1, 1);
        return;
    }

    if (touchCnt == 0) { /* first touch input */
        qDebug("MT_SEPA mode processing");

        if (addTouchPoint(hostPos, guestPos) == -1) {
            return;
        }

        virtio_touchscreen_event(guestPos.x(), guestPos.y(), 0, 1);
    } else if ((point = searchTouchPoint(hostPos)) != NULL) { /* grab a touch */
        qDebug() << "ID" << point->getID() << "point is taken";
        selectedTouchPoint = point;
    } else if (touchCnt == getMaxTouchPoint()) { /* last touch */
        point = touchPointList.last();
        if (point != NULL) {
            /* re-input */
            qDebug() << "ID" << point->getID() << "point re-touching";

            virtio_touchscreen_event(
                point->getGuestPos().x(), point->getGuestPos().y(),
                point->getID() - 1, 0);

            point->updatePos(hostPos, guestPos);
            virtio_touchscreen_event(
                point->getGuestPos().x(), point->getGuestPos().y(),
                point->getID() - 1, 1);
        }
    } else { /* additional touch */
        if (addTouchPoint(hostPos, guestPos) == -1) {
            return;
        }

        point = touchPointList.last();
        virtio_touchscreen_event(guestPos.x(), guestPos.y(),
            point->getID() - 1, 1);
    }
}

/* parallel moving mode */
void MultiTouchTracker::processingPara(QPoint hostPos, QPoint guestPos)
{
    TouchPoint *point = NULL;
    const int touchCnt = touchPointList.count();

    if (selectedTouchPoint != NULL) {
        const int hostPosDiffX = hostPos.x() - selectedTouchPoint->getHostPos().x();
        const int hostPosDiffY = hostPos.y() - selectedTouchPoint->getHostPos().y();

        /* out of bounds checking */
        const QRect screenRect(QPoint(0, 0),
            ((DisplayBase *)parent->getParent())->getGeometry().size());
        const QRegion screenRegion =
            ((DisplayBase *)parent->getParent())->getMask();

        for (int i = 0; i < touchPointList.count(); i++) {
            point = touchPointList.at(i);
            if (point != NULL) {
                if (screenRegion.isNull() == false &&
                    screenRegion.contains(QPoint(
                        point->getHostPos().x() + hostPosDiffX,
                        point->getHostPos().y() + hostPosDiffY)) == false) {
                    /* do nothing */
                    return;
                } else if (screenRect.contains(
                    point->getHostPos().x() + hostPosDiffX,
                    point->getHostPos().y() + hostPosDiffY, false) == false) {
                    /* do nothing */
                    return;
                }
            }
        }

        /* move whole touch points */
        for (int i = 0; i < touchPointList.count(); i++) {
            point = touchPointList.at(i);
            if (point != NULL) {
                const QPoint hostMovedPos(
                    point->getHostPos().x() + hostPosDiffX,
                    point->getHostPos().y() + hostPosDiffY);
                const QPoint guestMovedPos =
                    ((DisplayBase *)parent->getParent())->getGuestPos(hostMovedPos);
                point->updatePos(hostMovedPos, guestMovedPos);

                virtio_touchscreen_event(
                    point->getGuestPos().x(), point->getGuestPos().y(),
                    point->getID() - 1, 1);
            }
        }

        return;
    }

    if (touchCnt == 0) { /* first touch input */
        qDebug("MT_PARA mode processing");

        if (addTouchPoint(hostPos, guestPos) == -1) {
            return;
        }

        virtio_touchscreen_event(guestPos.x(), guestPos.y(), 0, 1);
    } else if ((point = searchTouchPoint(hostPos)) != NULL) { /* grab a touch */
        qDebug() << "ID" << point->getID() << "point is taken";
        selectedTouchPoint = point;
    } else if (touchCnt == getMaxTouchPoint()) { /* last touch */
        /* do nothing */
        return;
    } else { /* additional touch */
        if (addTouchPoint(hostPos, guestPos) == -1) {
            return;
        }

        point = touchPointList.last();
        virtio_touchscreen_event(guestPos.x(), guestPos.y(),
            point->getID() - 1, 1);
    }
}

/* symmetrical moving mode */
void MultiTouchTracker::processingSymm(QPoint hostPos, QPoint guestPos)
{
    TouchPoint *point = NULL;
    const int touchCnt = touchPointList.count();

    if (selectedTouchPoint != NULL) {
        const int hostPosDiffX = hostPos.x() - selectedTouchPoint->getHostPos().x();
        const int hostPosDiffY = hostPos.y() - selectedTouchPoint->getHostPos().y();

        /* move selected point */
        selectedTouchPoint->updatePos(hostPos, guestPos);
        virtio_touchscreen_event(guestPos.x(), guestPos.y(),
            selectedTouchPoint->getID() - 1, 1);

        /* out of bounds checking */
        const QRect screenRect(QPoint(0, 0),
            ((DisplayBase *)parent->getParent())->getGeometry().size());
        const QRegion screenRegion =
            ((DisplayBase *)parent->getParent())->getMask();

        for (int i = 0; i < touchPointList.count(); i++) {
            point = touchPointList.at(i);
            if (point != NULL && point != selectedTouchPoint) {
                if (screenRegion.isNull() == false &&
                    screenRegion.contains(QPoint(
                        point->getHostPos().x() - hostPosDiffX,
                        point->getHostPos().y() - hostPosDiffY)) == false) {
                    /* do nothing */
                    return;
                } else if (screenRect.contains(
                    point->getHostPos().x() - hostPosDiffX,
                    point->getHostPos().y() - hostPosDiffY, false) == false) {
                    /* do nothing */
                    return;
                }
            }
        }

        /* move other points */
        for (int i = 0; i < touchPointList.count(); i++) {
            point = touchPointList.at(i);
            if (point != NULL && point != selectedTouchPoint) {
                const QPoint hostMovedPos(
                    point->getHostPos().x() - hostPosDiffX,
                    point->getHostPos().y() - hostPosDiffY);
                const QPoint guestMovedPos =
                    ((DisplayBase *)parent->getParent())->getGuestPos(hostMovedPos);
                point->updatePos(hostMovedPos, guestMovedPos);

                virtio_touchscreen_event(
                    point->getGuestPos().x(), point->getGuestPos().y(),
                    point->getID() - 1, 1);
            }
        }

        return;
    }

    if (touchCnt == 0) { /* first touch input */
        qDebug("MT_SYMM mode processing");

        if (addTouchPoint(hostPos, guestPos) == -1) {
            return;
        }

        virtio_touchscreen_event(guestPos.x(), guestPos.y(), 0, 1);
    } else if ((point = searchTouchPoint(hostPos)) != NULL) { /* grab a touch */
        qDebug() << "ID" << point->getID() << "point is taken";
        selectedTouchPoint = point;
    } else if (touchCnt >= MT_SYMM_MAX_POINT) { /* last touch */
        /* supports up to 2 touch points */
        point = touchPointList.last();
        if (point != NULL) {
            /* re-input */
            qDebug() << "ID" << point->getID() << "point re-touching";

            virtio_touchscreen_event(
                point->getGuestPos().x(), point->getGuestPos().y(),
                point->getID() - 1, 0);

            point->updatePos(hostPos, guestPos);
            virtio_touchscreen_event(
                point->getGuestPos().x(), point->getGuestPos().y(),
                point->getID() - 1, 1);
        }
    } else { /* additional touch */
        if (addTouchPoint(hostPos, guestPos) == -1) {
            return;
        }

        point = touchPointList.last();
        virtio_touchscreen_event(guestPos.x(), guestPos.y(),
            point->getID() - 1, 1);
    }
}

void MultiTouchTracker::releaseSelectedTouchPoint()
{
    if (selectedTouchPoint != NULL) {
        qDebug() << "ID" << selectedTouchPoint->getID() << "point let go";
        selectedTouchPoint = NULL;
    }
}

void MultiTouchTracker::finishTracking()
{
    setMtMode(MT_OFF);

    releaseSelectedTouchPoint();

    TouchPoint *point = NULL;
    for (int i = 0; i < touchPointList.count(); i++) {
        point = touchPointList.at(i);
        if (point != NULL) {
            virtio_touchscreen_event(
                point->getGuestPos().x(), point->getGuestPos().y(),
                point->getID() - 1, 0);

            delete point;
        }
    }
    touchPointList.clear();

    qt5_mt_count = 0;
    qt5_graphic_hw_invalidate();
}

MultiTouchTracker::~MultiTouchTracker()
{
    qDebug("destroy multi-touch tracker");

    finishTracking();

    delete[] qt5_mt_points;
    qt5_mt_points = 0;
    qt5_mt_count = 0;
    qt5_mt_pixels = 0;
    qt5_mt_width = qt5_mt_height = 0;
}
