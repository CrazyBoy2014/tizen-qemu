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

#include "uiinformation.h"

UIInformation::UIInformation() :
    resolution(0, 0), basePort(0)
{
    skinPath = "./";
}

SkinForm *UIInformation::getForm()
{
    if (uiState.getFormIndex() > (formList.count() - 1)
            || uiState.getFormIndex() < 0) {
        qWarning("invalid form found");

        uiState.formAngle = 0;
    }

    return formList.at(uiState.getFormIndex());
}

QSize UIInformation::getFormSize()
{
    SkinForm *form = getForm();
    if (form == NULL) {
        return QSize(0, 0);
    }

    return form->skinImg[SkinForm::normal].size() * uiState.getScaleFactor();
}

UIInformation::~UIInformation()
{
    qDebug("destroy UI info");

    for (int i = 0; i < formList.count(); i++) {
        delete formList.at(i);
    }
    formList.clear();

    for (int i = 0; i < controllerList.count(); i++) {
        delete controllerList.at(i);
    }
    controllerList.clear();
}
