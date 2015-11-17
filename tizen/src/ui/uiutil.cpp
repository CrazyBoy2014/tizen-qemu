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

#include "uiutil.h"

UiUtil::UiUtil()
{
    /* do nothing */
}

QRect UiUtil::getHostScreenBounds()
{
    return QApplication::screens().at(
        QApplication::desktop()->primaryScreen())->virtualGeometry();
}

void UiUtil::setTopMost(QWidget *widget, bool on)
{
    if (widget == NULL) {
        return;
    }

#ifdef CONFIG_WIN32
    HWND hWnd = (HWND)widget->winId();
    HWND hWndInsertAfter = ((on == true) ? HWND_TOPMOST : HWND_NOTOPMOST);
    SetWindowPos(hWnd, hWndInsertAfter, widget->pos().x(), widget->pos().y(), 0, 0, SWP_NOSIZE);
#elif defined(CONFIG_LINUX)
    Display *display = XOpenDisplay(NULL);
    if (display == NULL) {
        qDebug("Error: XOpenDisplay() Failed. Always on top failed.");
        return;
    }

    XClientMessageEvent event;
    memset(&event, 0, sizeof(event));
    event.type = ClientMessage;
    event.window = widget->winId();
    event.message_type = XInternAtom(display, "_NET_WM_STATE", False);
    event.format = 32;
    event.data.l[0] = on ? 1 : 0; /* 1:_NET_WM_STATE_ADD, 0:_NET_WM_STATE_REMOVE */
    event.data.l[1] = XInternAtom(display, "_NET_WM_STATE_ABOVE", False);
    event.data.l[2] = 0; /* unused */
    event.data.l[3] = 0;
    event.data.l[4] = 0;

    XSendEvent(display, DefaultRootWindow(display), False,
        SubstructureRedirectMask | SubstructureNotifyMask, (XEvent *)&event);
    XFlush(display);

    XCloseDisplay(display);
#elif defined(CONFIG_DARWIN)
    if (on == true) {
        widget->setWindowFlags(widget->windowFlags() | Qt::WindowStaysOnTopHint);
    } else {
        widget->setWindowFlags(widget->windowFlags() & ~(Qt::WindowStaysOnTopHint));
    }

    widget->show();
#endif
}
