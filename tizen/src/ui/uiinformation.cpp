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
#include "resource/ui_strings.h"

UIInformation::UIInformation() :
    resolution(0, 0), basePort(0)
{
    vmDataPath = "./";
    skinPath = "./";
}

QColor UIInformation::getVMColor()
{
    switch(basePort % 10) {
    case 0:
        break;
    case 1:
        return QColor(246, 226, 0);
    case 2:
        return QColor(0, 246, 12);
    case 3:
        return QColor(168, 43, 255);
    case 4:
        return QColor(246, 110, 0);
    case 5:
        return QColor(245, 48, 233);
    case 6:
        return QColor(94, 73, 255);
    case 7:
        return QColor(179, 246, 0);
    case 8:
        return QColor(245, 48, 48);
    case 9:
        return QColor(29, 223, 221);
    }

    return QColor(0, 174, 239);
}

/* form */
MainForm *UIInformation::getMainForm()
{
    int index = uiState.getMainFormIndex();

    if (index > (mainFormList.count() - 1) || index < 0) {
        qWarning("invalid form found");

        uiState.mainFormIndex = 0;
    }

    return mainFormList.at(index);
}

DisplayType *UIInformation::getMainFormDisplayType()
{
    return getMainForm()->displayType;
}

ControllerForm *UIInformation::getConForm()
{
    int index = uiState.conState.getConFormIndex();

    if (index > (conFormList.count() - 1) || index < 0) {
        qWarning("invalid form found");

        uiState.conState.conFormIndex = 0;
    }

    return conFormList.at(index);
}

/* size */
QSize UIInformation::getMainSize()
{
    MainForm *mainForm = getMainForm();
    if (mainForm == NULL) {
        qFatal(MSG_INVALID_MAIN_FORM);
    }

    return mainForm->skinImg[MainForm::normal].size() * uiState.getScaleFactor();
}

QSize UIInformation::getConSize()
{
    ControllerForm *conForm = getConForm();
    if (conForm == NULL) {
        qWarning("controller form is null");
        return QSize(0, 0);
    }

    return conForm->conImg[ControllerForm::normal].size();
}

QSize UIInformation::getUiSize()
{
    QSize uiSize = getMainSize();

    /* docking controller */
    if (uiState.conState.dockingCon != NULL) {
        QSize conSize = getConSize();
        uiSize.setWidth(uiSize.width() + conSize.width());
        uiSize.setHeight(qMax(uiSize.height(), conSize.height()));
    }

    return uiSize;
}

/* region */
QRegion UIInformation::getMainRegion()
{
    MainForm *mainForm = getMainForm();
    if (mainForm == NULL) {
        qWarning("main form is null");
        return QRegion(0, 0, 0, 0);
    }

    QImage *mainImage = &(mainForm->skinImg[MainForm::normal]);
    QImage regionImage = mainImage->scaled(
        mainImage->width() * uiState.getScaleFactor(),
        mainImage->height() * uiState.getScaleFactor()).createAlphaMask();

    return QRegion(QBitmap::fromImage(regionImage));
}

QRegion UIInformation::getConRegion()
{
    ControllerForm *conForm = getConForm();
    if (conForm == NULL) {
        qWarning("controller form is null");
        return QRegion(0, 0, 0, 0);
    }

    QImage *conImage = &(conForm->conImg[ControllerForm::normal]);

    return QRegion(QBitmap::fromImage(conImage->createAlphaMask()));
}

QRegion UIInformation::getUiRegion()
{
    QRegion uiRegion = getMainRegion();

    /* docking controller */
    DockingController *con = uiState.conState.dockingCon;
    if (con != NULL) {
        QRegion conRegion = getConRegion();

        int vShift = 0;
        if (getMainSize().height() > getConSize().height()) {
            if (con->getDockPos() & Qt::AlignCenter) {
                vShift = (getMainSize().height() - getConSize().height()) / 2;
            } else if (con->getDockPos() & Qt::AlignBottom) {
                vShift = getMainSize().height() - getConSize().height();
            }
        }

        conRegion.translate(getMainSize().width() + 1, vShift);
        uiRegion = uiRegion.united(conRegion);
    }

    return uiRegion;
}

UIInformation::~UIInformation()
{
    qDebug("destroy UI info");

    for (int i = 0; i < mainFormList.count(); i++) {
        delete mainFormList.at(i);
    }
    mainFormList.clear();

    for (int i = 0; i < conFormList.count(); i++) {
        delete conFormList.at(i);
    }
    conFormList.clear();

    for (int i = 0; i < menuList.count(); i++) {
        delete menuList.at(i);
    }
    menuList.clear();
}
