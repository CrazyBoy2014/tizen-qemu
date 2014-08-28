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

#ifndef SKINVIEW_H
#define SKINVIEW_H

#include <QGraphicsView>
#include <QMap>

extern "C" {
void virtio_keyboard_event(int keycode);
}

enum KbdLedState {
    OFF,
    ON
};

class SkinView : public QGraphicsView
{
public:
    SkinView(QGraphicsScene *scene, QWidget *parent = 0);
    ~SkinView();

    void rotate();

protected:
    void resizeEvent(QResizeEvent *event);

    void mousePressEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
    void keyPressEvent(QKeyEvent *event);
    void keyReleaseEvent(QKeyEvent *event);
    void focusOutEvent(QFocusEvent *event);
    void autoKeyRelease(void);
    bool isSpecialKey(int keyCode);
    int keyCodeOperation(QKeyEvent *event, int keyCode);

    QPoint grabWinPos;
    QPoint grabPos;
    QList<int> keyCodeList;
    QMap<int, int> keyMap;
    QMap<int, int> keypadMap;
    bool numLockState;
    bool capsLockState;

private:
    void createItems();
    void createKeyMap();
    void createKeypadMap();
};

#endif // SKINVIEW_H
