/*
 * Qt UI
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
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

#ifndef MULTITOUCHTRACKER_H
#define MULTITOUCHTRACKER_H

class TouchScreenHelper;

#define MT_SYMM_MAX_POINT (2)

class TouchPoint
{
public:
    TouchPoint();
    TouchPoint(int id, QPoint hostPos, QPoint guestPos);

    int getID();
    QPoint getHostPos();
    QPoint getGuestPos();
    void updatePos(QPoint hostPos, QPoint guestPos);

private:
    int id; /* 1 ~ */
    QPoint hostPos;
    QPoint guestPos;
};

class MultiTouchTracker
{
    Q_ENUMS(MultiTouchMode)

public:
    MultiTouchTracker(TouchScreenHelper* parent, int maxTouchPoint);
    ~MultiTouchTracker();

    int getPointRadius();
    const QImage &getPointImage();
    int getMaxTouchPoint();
    QList<TouchPoint *> getTouchPointList();
    bool isTrackingReady();

    enum MultiTouchMode {
        MT_OFF = 0,
        MT_SEPA,
        MT_PARA,
        MT_SYMM,
        MT_MAX
    };
    void setMtMode(MultiTouchMode mode);
    int getMtMode();

    int addTouchPoint(QPoint hostPos, QPoint guestPos);
    TouchPoint *searchTouchPoint(QPoint targetPos);
    TouchPoint *searchTouchPoint(int targetID);
    int limitTouchCnt(int remainCnt);

    void mtProcessing(QPoint hostPos, QPoint guestPos);
    void releaseSelectedTouchPoint();
    void finishTracking();

private:
    void processingOff(QPoint hostPos, QPoint guestPos);
    void processingSepa(QPoint hostPos, QPoint guestPos);
    void processingPara(QPoint hostPos, QPoint guestPos);
    void processingSymm(QPoint hostPos, QPoint guestPos);
    void (MultiTouchTracker::*mtProcessingFunc[MT_MAX])(QPoint, QPoint);

    TouchScreenHelper *parent;
    int maxTouchPoint;
    int pointRadius;
    QImage touchPointImage;

    int mtMode;
    TouchPoint *selectedTouchPoint;
    QList<TouchPoint *> touchPointList;
};

#endif // MULTITOUCHTRACKER_H
