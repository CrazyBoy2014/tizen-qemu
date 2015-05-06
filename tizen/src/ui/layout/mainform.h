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

#ifndef MAINFORM_H
#define MAINFORM_H

#include <QWidget>

#include "layoutform.h"
#include "displaytype.h"
#include "hardwarekey.h"

class MainForm : public LayoutForm
{
    Q_ENUMS(SkinImgType)

public:
    MainForm(const QString &name);
    ~MainForm();

    void setRotaryImage(QPixmap *image);
    QPixmap *getRotaryImage();

    DisplayType *displayType;
    QImage skinImg[2];
    QList<HardwareKey *> keyList;

    enum SkinImgType {
        normal = 0,
        pressed = 1
    };

private:
    QPixmap *rotaryImg;
};

#endif // MAINFORM_H
