/*
 * Qt clipboard
 *
 * Copyright (C) 2017 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Munkyu Im <munkyu.im@samsung.com>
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

#ifndef CLIPBOARDMENUITEM_H
#define CLIPBOARDMENUITEM_H

#include <QMap>

#include "menu/menuitem.h"

class ClipboardMenuItem : public MenuItem
{
public:
    ClipboardMenuItem(QString name);
    ~ClipboardMenuItem();

    QMap<int, QString> &getFactorMap();
    void setDefaultClipboardFactor(int value);
    int getDefaultClipboardFactor();

private:
    QMap<int, QString> factorMap;
    int defaultClipboardFactor;
};

#endif // CLIPBOARDMENUITEM_H
