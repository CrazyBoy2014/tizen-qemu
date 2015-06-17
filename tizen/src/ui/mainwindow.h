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
#include "rotaryview.h"
#include "uiinformation.h"
#include "controller/dockingcontroller.h"
#include "controller/floatingcontroller.h"
#include "input/keyboardshortcut.h"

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
    const QMatrix &getDisplayMatrix();
    SkinView *getSkinView();
    ContextMenu *getPopupMenu();
    DisplayBase *getDisplay();
    KeyboardShortcut *getKeyboardShortcut();
    QLabel *getScreenWidget();

    void updateDisplayMatrix();
    void switchForm(int angle);
    void scaleForm(int scale);
    void capture(void);
    void setCaptureRequestHandler(void *data, void (*handler)(void *));
    void unsetCaptureRequestHandler(void *data);
    void processCaptured(bool captured, void *pixels, int width, int height);
    void setTopMost(bool on);
    DockingController *getDockingCon();
    FloatingController *getFloatingCon();
    void openController(int index, int dockPos);
    void closeController();
    void startDisplaySwapper();
    void terminateDisplaySwapper();

    UIInformation *uiInfo;

public slots:
    void showContextMenu(const QPoint& pos);

protected:
    void showEvent(QShowEvent *event);
    void resizeEvent(QResizeEvent *event);
    void setMask(const QRegion &region);
    void closeEvent(QCloseEvent *);

    QLabel *screenWidget;

private:
    DisplayBase *createDisplay(DisplayType *displayForm);
    RotaryView *createRotary();

    /* windowing */
    QHBoxLayout *winLayout;
    QMatrix dpyMatrix;
    QGraphicsScene *skinScene;
    SkinView *skinView;
    DisplayBase *display;
    RotaryView *rotary;

    ContextMenu *popupMenu;
    QThread *swapperThread;
    DisplaySwapper *swapper;
    KeyboardShortcut *keyboardShortcut;

    void (*captureRequestHandler)(void *data);
    void *captureRequestData;
};

#endif // MAINWINDOW_H
