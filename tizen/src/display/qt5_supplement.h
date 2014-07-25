/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * SeokYeon Hwang <syeon.hwang@samsung.com>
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

#ifndef __QT5_INTERNAL_H__
#define __QT5_INTERNAL_H__

#ifdef __cplusplus
#include <QtWidgets>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlProperty>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>

#include "mainwindow.h"
#include "uiinformation.h"
#include "hardwarekey.h"
#include "xml/hardwarekeytype.h"
#include "xml/keylisttype.h"
#include "xml/layouttype.h"

class QT5Console : public QWidget
{
    Q_OBJECT

public:
    QT5Console();
    QLabel *getLabel();

protected:

private:
    QLabel *label;
    QLayout *layout;
};
#endif

#ifdef __cplusplus
extern "C" {
#endif
void qt5_prepare(void);
int qt5_get_win_id(void);

void qt5_update_internal(void *data, int width, int height);
void qt5_switch_internal(void);
void qt5_refresh_internal(void);
void qt5_mouse_warp_internal(void);
void sdl_mouse_define_internal(void);
#ifdef __cplusplus
}
#endif

#endif // __QT5_INTERNAL_H__
