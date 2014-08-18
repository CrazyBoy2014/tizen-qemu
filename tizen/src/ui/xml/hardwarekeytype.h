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

#ifndef HARDWAREKEYTYPE_H
#define HARDWAREKEYTYPE_H

#include <QObject>

#include "regiontype.h"

class HardwareKeyType : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int keycode READ keycode WRITE setKeycode)
    Q_PROPERTY(QString tooltip READ tooltip WRITE setTooltip)
    Q_PROPERTY(RegionType *keyRegionType READ keyRegionType WRITE setKeyRegionType)
    Q_CLASSINFO("DefaultProperty", "keyRegionType")

public:
    explicit HardwareKeyType(QObject *parent = 0);

    int keycode() const;
    QString tooltip() const;

    QRect region();

private:
    void setKeycode(int keycode);
    void setTooltip(const QString &tooltip);
    RegionType *keyRegionType();
    void setKeyRegionType(RegionType *regionType);

    int code;
    QString tip;
    RegionType *keyRegion;
};

#endif // HARDWAREKEYTYPE_H
