/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * Sangho Park <sangho.p@samsung.com>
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

#ifndef XMLLAYOUTPARSER_H
#define XMLLAYOUTPARSER_H

#include <QXmlStreamReader>

#include "uiinformation.h"
#include "layout/keycodetype.h"
#include "layout/mainform.h"
#include "layout/controllerform.h"
#include "menu/menuitem.h"
#include "menu/advancedmenuitem.h"
#include "menu/scalemenuitem.h"
#include "menu/clipboardmenuitem.h"


class XmlLayoutParser
{
public:
    XmlLayoutParser(const QString &path, UiInformation *uiInfo /* out */);

    QString getIndenting(int depth);
    QString parseEmulatorUI(QXmlStreamReader &xml);
    QString parseControllerUI(QXmlStreamReader &xml);

private:
    QColor parseColor(QXmlStreamReader &xml, const int depth);
    HoverType parseHover(QXmlStreamReader &xml, const int depth);
    QRect parseRegion(QXmlStreamReader &xml, const int depth);
    DisplayType *parseDisplay(QXmlStreamReader &xml, const int depth);
    KeycodeType parseKeycode(QXmlStreamReader &xml, const int depth);
    HardwareKey *parseKey(QXmlStreamReader &xml, const int depth);
    int parseKeyList(QXmlStreamReader &xml,
        const int depth, QList<HardwareKey *> &list);
    MainForm *parseMainForm(QXmlStreamReader &xml, const int depth);
    int parseMainFormList(QXmlStreamReader &xml,
        const int depth, QList<MainForm *> &list);

    int parseFactorList(QXmlStreamReader &xml,
        const int depth, QMap<int, QString> &map, int *defaultFactor);
    QKeySequence parseShortcut(QXmlStreamReader &xml, const int depth);
    int parseShortcuts(QXmlStreamReader &xml,
        const int depth, QMap<QString, QKeySequence> &map);
    AdvancedMenuItem *parseAdvancedMenuItem(QXmlStreamReader &xml, const int depth);
    ScaleMenuItem *parseScaleMenuItem(QXmlStreamReader &xml, const int depth);
    ClipboardMenuItem *parseClipboardMenuItem(QXmlStreamReader &xml, const int depth);
    MenuItem *parseGeneralMenuItem(QXmlStreamReader &xml,
        const int depth, int menuType);
    int parseMenuList(QXmlStreamReader &xml,
        const int depth, QList<MenuItem *> &list);

    ControllerForm *parseControllerForm(QXmlStreamReader &xml, const int depth);
    void makeGeneralCon(ControllerForm *form);

    void printError(QXmlStreamReader::Error err);

    QString xmlPath;
    UiInformation *uiInfo;
    QHash<QString, int> menuItems;
};

#endif // XMLLAYOUTPARSER_H
