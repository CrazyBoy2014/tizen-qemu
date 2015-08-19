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

#include "hardwarekey.h"

HardwareKey::HardwareKey(QString name, KeycodeType *keycodeType,
    QRect region, QString tooltip, QKeySequence keySequence)
{
    this->name = name;
    this->keycodeType = keycodeType;
    this->region = region;
    this->tooltip = tooltip;
    this->keySequence = keySequence;

    if (keycodeType == NULL) {
        this->keycodeType = new KeycodeType(-1, -1);
    }
}

QString HardwareKey::getName()
{
    return name;
}

KeycodeType *HardwareKey::getKeycodeType()
{
    return keycodeType;
}

int HardwareKey::getKeycode()
{
    return getKeycodeType()->getShortPressKeycode();
}

bool HardwareKey::hasLongPressKeycode()
{
    return (keycodeType->getLongPressKeycode() > 0);
}

QRect HardwareKey::getRegion()
{
    return region;
}

QString HardwareKey::getTooltip()
{
    return tooltip;
}

QKeySequence HardwareKey::getKeySequence()
{
    return keySequence;
}

HardwareKey::~HardwareKey()
{
    if (keycodeType != NULL) {
        delete keycodeType;
    }
}
