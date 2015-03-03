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

#ifndef SCREENSHOT_H
#define SCREENSHOT_H

#include <QtWidgets>

class MainWindow;

class ScreenShotDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ScreenShotDialog(QWidget *parent, const QPixmap &screenshot);
    ~ScreenShotDialog();

    int getRotateAngle();
    QString getRatio();
    int getSliderLevel();
    void setStatusBar(qreal xx, qreal yy);

    QPixmap frameBuf;

public slots:
    bool slotSave();
    void slotCopy();
    void slotRefresh(const QPixmap &);

protected:
    void showEvent(QShowEvent *event);

    QGraphicsScene *scene;

private:
    void createItems();
    void setImage();
    void setRatio(int level);
    void updateStatusBar();

    MainWindow *win;
    QString posX;
    QString posY;
    QGridLayout *gridlayout;
    QGraphicsView *view;
    int sliderLevel;
    QLabel *label;
    QSlider *slider;
    QPixmap screenshotPixmap;
    QToolBar *toolbar;

    QStatusBar *statusBar;
    QMenu *fileMenu;
    QMenu *editMenu;
    QMenu *helpMenu;
    QToolBar *toolBar;
    float ratio;
    QString ratioStr;
    QAction *saveAct;
    QAction *copyAct;
    QAction *refreshAct;

private slots:
    void slotScaleChanged(int level);
};

#endif // SCREENSHOT_H
