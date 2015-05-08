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

#ifndef ROTARYVIEW_H
#define ROTARYVIEW_H

#include <QGraphicsView>

class MainWindow;

class RotaryView : public QGraphicsView
{
    Q_OBJECT

public:
    RotaryView(QWidget *parent);
    ~RotaryView();

    void updateLayout();

protected:
    void resizeEvent(QResizeEvent *event);
    void setMask(const QRegion &region);

    void mousePressEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);

private:
    void createItems();
    int getAngleFromVector(QPoint pos);

    MainWindow *win;
    QPixmap *rotaryImg;
    QGraphicsPixmapItem *rotaryItem;

    QPoint grabPos;
    int grabAngle;
    int rotaryDegree; /* absolute */

    ulong lastTimestamp;
    QTimer *timer;

private slots:
    void rotateRotaryItem();
};

#endif // ROTARYVIEW_H
