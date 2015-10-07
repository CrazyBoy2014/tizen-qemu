/*
 * Qt UI
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Jihye Won <jihye.won1@samsung.com>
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

#include "transwidget.h"
#include <QDesktopWidget>
#include <QMouseEvent>
#include "mainwindow.h"

TransWidget::TransWidget(QWidget *parent) : QWidget(parent)
{
    qDebug("transparent widget is created.");

#if defined(CONFIG_DARWIN)
    setWindowFlags(Qt::Window);
    setWindowFlags(Qt::FramelessWindowHint);
#elif defined(CONFIG_LINUX)
    setWindowFlags(Qt::FramelessWindowHint);
#endif

    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_DeleteOnClose);
    resize(parent->size());
    qDebug() << "transparent widget size: " << parent->size();
    installEventFilter(this);
    isGrab = false;
}

/* override */
bool TransWidget::eventFilter(QObject *obj, QEvent *event)
{
    TransWidget *widget = dynamic_cast<TransWidget *>(obj);

    if (widget != NULL) {

        QMouseEvent *mouseEvent = dynamic_cast<QMouseEvent *>(event);
        if (mouseEvent == NULL) {
            return QObject::eventFilter(obj, event);
        }

        MainWindow *parent = qobject_cast<MainWindow*>(this->parent());
        if (parent == NULL) {
            qWarning() << "parent object(MainWindow) is null.";
            return QObject::eventFilter(obj, event);
        }

        if (event->type() == QEvent::MouseButtonPress) {
            if (mouseEvent->button() == Qt::LeftButton) {
                isGrab = true;
                grabPos = parent->mapToGlobal(QPoint(0,0)) - mouseEvent->globalPos();
            }
            if (mouseEvent->button() == Qt::RightButton) {
                mouseEvent->ignore(); /* filtering */
                return true;
            }
        } else if (event->type() == QEvent::MouseMove) {
            if(isGrab == true) {
                parent->move(mouseEvent->globalPos() + grabPos);
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            qDebug() << "The position of the emulator: " << this->mapToGlobal(QPoint(0,0));
            close();
            return true;
        }
    }

    return QObject::eventFilter(obj, event);
}

TransWidget::~TransWidget()
{
    qDebug("destroy transparent widget");
    removeEventFilter(this);
    MainWindow *parent = qobject_cast<MainWindow*>(this->parent());
    if (parent == NULL) {
        qWarning() << "parent object(MainWindow) is null.";
    } else {
        parent->setTransWidget(NULL);
    }
}
