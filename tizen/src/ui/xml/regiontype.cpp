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

#include "regiontype.h"

RegionType::RegionType(QObject *parent) :
    QObject(parent), x(0), y(0), w(0), h(0)
{
    /* do nothing */
}

int RegionType::left()
{
    return x;
}

void RegionType::setLeft(int left)
{
    x = left;
}

int RegionType::top()
{
    return y;
}

void RegionType::setTop(int top)
{
    y = top;
}

int RegionType::width()
{
    return w;
}

void RegionType::setWidth(int width)
{
    w = width;
}

int RegionType::height()
{
    return h;
}

void RegionType::setHeight(int height)
{
    h = height;
}

QRect RegionType::region() const
{
    return QRect(x, y, w, h);
}
