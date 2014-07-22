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

#include <QApplication>
#include "qt5_supplement.h"

//using namespace std;

static QApplication *app;

QT5Console::QT5Console()
{
    label = new QLabel();
    label->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    label->setAlignment(Qt::AlignCenter);
    label->setFixedSize(720 / 2, 1280 / 2);

    layout = new QVBoxLayout();
    layout->addWidget(label);
    layout->setContentsMargins( 0, 0, 0, 0);
    setLayout(layout);

    setWindowTitle(tr("Emulator with Qt5"));
}

QLabel *QT5Console::getLabel()
{
    return label;
}

static int argc = 0;
static char *argv[0];
static QT5Console *console;

void qt5_prepare(void)
{
    app = new QApplication(argc, argv);
    console = new QT5Console();
    console->show();
}

int qt5_get_win_id(void)
{
    return console->winId();
}

void qt5_update_internal(void *data, int width, int height)
{
    QPixmap pixmap = QPixmap();
    QLabel *label = console->getLabel();

    QImage image = QImage((uchar *)data, width, height, QImage::Format_ARGB32);
    pixmap.convertFromImage(image);

    label->setPixmap(pixmap.scaled(label->size(), Qt::KeepAspectRatio,
                Qt::SmoothTransformation));
}

void qt5_switch_internal(void)
{
}

void qt5_refresh_internal(void)
{
    app->processEvents();
}

void qt5_mouse_warp(void)
{
}

void sdl_mouse_define(void)
{
}
