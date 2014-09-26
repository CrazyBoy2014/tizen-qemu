/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Hyunjin Lee <hyunjin816.lee@samsung.com>
 * SungMin Ha <sungmin82.ha@samsung.com>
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

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include <QGLContext>

#include "menu/contextmenu.h"
#include "skinview.h"
#include "displaybase.h"
#include "skinbezelitem.h"
#include "uiinformation.h"
#include "skincontrollerview.h"
#include "dockingcontroller.h"
#include "floatingcontroller.h"

extern "C" {
#include "skin/maruskin_operation.h"
}

class DisplaySwapper : public QObject
{
    Q_OBJECT

public:
    DisplaySwapper(QGLContext* context, QObject* parent = 0);

    inline void setTerminating() { terminating = true; }

public slots:
    void display();

private:
    QGLContext *context;
    bool terminating;
};

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(UIInformation *uiInfo, QWidget *parent = 0);
    ~MainWindow();

    UIState *getUIState(void);
    void rotate(int angle);
    void scale(int scale);
    DockingController *getDockingCon();
    FloatingController *getFloatingCon();
    void openController(int index, bool docking);
    void closeController();
    void startSwapper();

    UIInformation *uiInfo;
    QLabel *getLabel();

public slots:
    void showContextMenu(const QPoint& pos);

protected:
    void resizeEvent(QResizeEvent *event);
    void closeEvent(QCloseEvent *);

    void setRegion();
    QLabel *label;

private:
    /* windowing */
    QHBoxLayout *winLayout;
    QGraphicsScene *skinScene;
    QGraphicsScene *conScene; /* for docking controller */
    SkinView* skinView;
    DisplayBase *display;
    ContextMenu *popupMenu;

    QThread *swapperThread;
    DisplaySwapper *swapper;
};

#endif // MAINWINDOW_H
