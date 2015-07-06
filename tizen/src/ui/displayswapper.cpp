/*
 * Qt UI
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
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

#include "displayswapper.h"

extern "C" {
void qt5_graphic_hw_update(void);
int qt5_graphic_hw_display(void);
}

DisplaySwapper::DisplaySwapper(QGLContext* context, QObject* parent) :
    QObject(parent), context(context), terminating(false)
{
    /* do nothing */
}

void DisplaySwapper::display()
{
    if (context) {
        while (!terminating) {
            context->makeCurrent();
            if (qt5_graphic_hw_display()) {
                context->swapBuffers();
            }
            context->doneCurrent();
        }
    } else {
        while (!terminating) {
            qt5_graphic_hw_display();
        }
    }

    qDebug("DisplaySwapper::display() terminated");

    emit displayFinished();
}
