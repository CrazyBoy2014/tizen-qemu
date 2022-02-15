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

#include "menuitem.h"

MenuItem::MenuItem(int type, const QString &name)
{
    this->type = type;
    this->name = name;
    this->action = NULL;

    slot = NULL;
}

int MenuItem::getType()
{
    return type;
}

QString MenuItem::getName()
{
    return name;
}

QMap<QString, QKeySequence> &MenuItem::getShortcuts()
{
    return shortcuts;
}

void MenuItem::setAction(QAction *action)
{
    this->action = action;
}

QAction *MenuItem::getAction()
{
    return action;
}

const char *MenuItem::getSlot()
{
    return slot;
}

void MenuItem::setSlot(const char *slot)
{
    this->slot = slot;
}


MenuItem::~MenuItem()
{
    /* do nothing */
}
