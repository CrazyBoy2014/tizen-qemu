/*
 * vigs
 *
 * Copyright (c) 2000 - 2013 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Stanislav Vorobiov <s.vorobiov@samsung.com>
 * Jinhyung Jo <jinhyung.jo@samsung.com>
 * YeongKyoon Lee <yeongkyoon.lee@samsung.com>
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */


extern "C" {
#define QObject qemu_QObject
#define QList qemu_QList
#include "qemu/osdep.h"
#undef QObject
#undef QList
}

#include <QGuiApplication>
#include <QOpenGLContext>
#include <qpa/qplatformnativeinterface.h>
#include "vigs_qt5.h"

extern bool qt5IsOnscreen;
extern QApplication *qt5App;
extern QOpenGLContext *qt5GLContext;

extern void qt5_register_capture_request_listener(void *listener,
                                                  void (*handler)(void *));
extern void qt5_unregister_capture_request_listener(void *listener);
extern void qt5_process_captured(bool captured, void *pixels,
                                 int width, int height);
extern void qt5_update_texture(void *dpy_item);

bool vigs_qt5_onscreen_enabled(void)
{
    if (qt5App != NULL && qt5IsOnscreen) {
        return true;
    }
    return  false;
}

void *vigs_qt5_display(void)
{
    if (!qt5App) {
        return NULL;
    }

    QPlatformNativeInterface *native =
        QGuiApplication::platformNativeInterface();

    return native->nativeResourceForScreen(QByteArray("display"),
                                           QGuiApplication::primaryScreen());
}

void *vigs_qt5_gl_context_get(void)
{
    if (!qt5App) {
        fprintf(stderr, "QT5 not enabled!\n");
        return NULL;
    }

    if (qt5GLContext) {
        QPlatformNativeInterface *native =
                QGuiApplication::platformNativeInterface();

        void *ret = NULL;

#if defined(CONFIG_LINUX)
        ret = native->nativeResourceForContext(QByteArray("glxcontext"),
                                               qt5GLContext);
#elif defined(CONFIG_WIN32)
        ret = native->nativeResourceForContext(QByteArray("renderingContext"),
                                               qt5GLContext);
#elif defined(CONFIG_DARWIN)
        ret = native->nativeResourceForContext(QByteArray("cglContextObj"),
                                               qt5GLContext);
#endif
        if (!ret) {
            fprintf(stderr, "Cannot get native QT5 GL context!\n");
        }
        return ret;
    }
    return NULL;
}

void vigs_qt5_register_capture_request_listener(void *listener,
                                                void (*handler)(void *))
{
    qt5_register_capture_request_listener(listener, handler);
}

void vigs_qt5_unregister_capture_request_listener(void *listener)
{
    qt5_unregister_capture_request_listener(listener);
}

void vigs_qt5_process_captured(bool captured, void *pixels,
                               int width, int height)
{
    qt5_process_captured(captured, pixels, width, height);
}

void vigs_qt5_dpy_render_texture(void *dpy_item)
{
    qt5_update_texture(dpy_item);
}
