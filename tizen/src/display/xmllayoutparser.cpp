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

#include "xmllayoutparser.h"
#include "menu/advancedmenuitem.h"
#include "menu/scalemenuitem.h"

XmlLayoutParser::XmlLayoutParser(QString path, UIInformation *uiInfo)
{
    this->xmlPath = path;
    this->uiInfo = uiInfo;
}

QRect XmlLayoutParser::parseRegion(QXmlStreamReader &xml)
{
    int left = 0, top = 0;
    unsigned int width = 0, height = 0;

    if (xml.name() == "region" &&
        xml.tokenType() == QXmlStreamReader::StartElement) {
        QXmlStreamAttributes attributes = xml.attributes();
        if (attributes.hasAttribute("left")) {
            left = attributes.value("left").toString().toInt();
        }
        if (attributes.hasAttribute("top")) {
            top = attributes.value("top").toString().toInt();
        }
        if (attributes.hasAttribute("width")) {
            width = attributes.value("width").toString().toUInt();
        }
        if (attributes.hasAttribute("height")) {
            height = attributes.value("height").toString().toUInt();
        }
    }

    return QRect(left, top, width, height);
}

DisplayType *XmlLayoutParser::parseDisplay(QXmlStreamReader &xml)
{
    QRect displayRegion;
    int angle = 0;

    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == "display" &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </display> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == "region") {
                /* region */
                displayRegion = parseRegion(xml);
                qDebug("- display : (%d,%d %dx%d)",
                    displayRegion.x(), displayRegion.y(),
                    displayRegion.width(), displayRegion.height());
            } else if (xml.name() == "angle") {
                /* angle */
                angle = xml.readElementText().toInt();
            }
        }

        token = xml.readNext();
    }

    return new DisplayType(displayRegion, angle);
}

HardwareKey *XmlLayoutParser::parseKey(QXmlStreamReader &xml)
{
    QString keyName;
    QRect keyRegion;
    int keycode = 0;
    QString keyTooptip;

    /* attribute */
    QXmlStreamAttributes attributes = xml.attributes();
    if (attributes.hasAttribute("name")) {
        keyName = attributes.value("name").toString();
    }

    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == "key" &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </key> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == "region") {
                /* region */
                keyRegion = parseRegion(xml);
            } else if (xml.name() == "keycode") {
                /* keycode */
                keycode = xml.readElementText().toInt();
            } else if (xml.name() == "tooltip") {
                /* tooltip */
                keyTooptip = xml.readElementText();
            }
        }

        token = xml.readNext();
    }

    return new HardwareKey(keyName, keycode, keyRegion, keyTooptip);
}

int XmlLayoutParser::parseKeyList(
    QXmlStreamReader &xml, QList<HardwareKey *> &list)
{
    HardwareKey *hwKey = NULL;
    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == "keyList" &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </keyList> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == "key") {
                hwKey = parseKey(xml);
                if (hwKey != NULL) {
                    list.append(hwKey);
                }
            }
        }

        token = xml.readNext();
    }

    return list.count();
}

MainForm *XmlLayoutParser::parseMainForm(QXmlStreamReader &xml)
{
    QString formName = "";

    /* attribute */
    QXmlStreamAttributes attributes = xml.attributes();
    if (attributes.hasAttribute("name")) {
        formName = attributes.value("name").toString();
    }

    MainForm *form = new MainForm(formName);

    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == "form" &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </form> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == "display") {
                /* display */
                form->displayType = parseDisplay(xml);
            } else if (xml.name() == "normalImage") {
                /* normal image */
                QString normalImageFileName = xml.readElementText();
                qDebug() << "- normalImage :" << normalImageFileName;

                form->skinImg[MainForm::normal].load(
                    xmlPath + QDir::separator() + normalImageFileName);
            } else if (xml.name() == "pressedImage") {
                /* key pressed image */
                QString pressedImageFileName = xml.readElementText();
                qDebug() << "- pressedImage :" << pressedImageFileName;

                form->skinImg[MainForm::pressed].load(
                    xmlPath + QDir::separator() + pressedImageFileName);
            } else if (xml.name() == "keyList") {
                /* HW keys */
                int cnt = parseKeyList(xml, form->keyList);
                qDebug("- keyList : %d", cnt);
            } else {
                qWarning() << "undefined element :" << xml.name();
            }
        }

        token = xml.readNext();
    }

    return form;
}

int XmlLayoutParser::parseMainFormList(
    QXmlStreamReader &xml, QList<MainForm *> &list)
{
    MainForm *form = NULL;
    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == "formList" &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </formList> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == "form") {
                form = parseMainForm(xml);
                if (form != NULL) {
                    list.append(form);
                }
            }
        }

        token = xml.readNext();
    }

    return list.count();
}

/* menu */
int XmlLayoutParser::parseFactorList(
    QXmlStreamReader &xml, QList<int> &list)
{
    int factor = 0;
    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == "factorList" &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </factorList> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == "factor") {
                factor = xml.readElementText().toInt();
                if (factor > 0) {
                    list.append(factor);
                }
            }
        }

        token = xml.readNext();
    }

    return list.count();
}

MenuItem *XmlLayoutParser::parseMenuItem(QXmlStreamReader &xml, int menuType)
{
    QString menuName = "";

    /* attribute */
    QXmlStreamAttributes attributes = xml.attributes();
    if (attributes.hasAttribute("name")) {
        menuName = attributes.value("name").toString();
    }

    // TODO: shortcut

    switch (menuType) {
    case MenuItemType::advancedItem:
        return (MenuItem *)new AdvancedMenuItem(menuName);
    case MenuItemType::scaleItem:
        return (MenuItem *)new ScaleMenuItem(menuName);
    }

    return new MenuItem(menuType, menuName);
}

int XmlLayoutParser::parseMenuListItems(QXmlStreamReader &xml,
    const QString &keyword, QList<MenuItem *> &list)
{
    MenuItem *item = NULL;
    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name().compare(keyword) == 0 &&
        token == QXmlStreamReader::EndElement) == false)
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == "separator") {
                item = new MenuItem(MenuItemType::separator, NULL);
                list.append(item);

                item = NULL;
            } else if (xml.name() == "advancedList") {
                item = parseMenuItem(xml, MenuItemType::advancedItem);
                if (item != NULL) {
                    list.append(item);

                    int cnt = parseAdvancedMenuList(xml,
                        ((AdvancedMenuItem *)item)->getMenuList());
                    qDebug("- advanced menuList : %d", cnt);
                }
            } else if (xml.name() == "infoItem") {
                item = parseMenuItem(xml, MenuItemType::infoItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "onTopItem") {
                item = parseMenuItem(xml, MenuItemType::onTopItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "switchItem") {
                item = parseMenuItem(xml, MenuItemType::switchItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "scaleItem") {
                item = parseMenuItem(xml, MenuItemType::scaleItem);
                if (item != NULL) {
                    list.append(item);

                    int cnt = parseFactorList(xml,
                        ((ScaleMenuItem *)item)->getFactorList());
                    qDebug("- scale factorList : %d", cnt);
                }
            } else if (xml.name() == "controllerItem") {
                item = parseMenuItem(xml, MenuItemType::controllerItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "hostKeyboardItem") {
                item = parseMenuItem(xml, MenuItemType::hostKeyboardItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "shellItem") {
                item = parseMenuItem(xml, MenuItemType::shellItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "controlPanelItem") {
                item = parseMenuItem(xml, MenuItemType::controlPanelItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "screenShotItem") {
                item = parseMenuItem(xml, MenuItemType::screenShotItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "aboutItem") {
                item = parseMenuItem(xml, MenuItemType::aboutItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "forceCloseItem") {
                item = parseMenuItem(xml, MenuItemType::forceCloseItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "closeItem") {
                item = parseMenuItem(xml, MenuItemType::closeItem);
                if (item != NULL) {
                    list.append(item);
                }
            }
        }

        token = xml.readNext();
    }

    return list.count();
}

int XmlLayoutParser::parseAdvancedMenuList(
    QXmlStreamReader &xml, QList<MenuItem *> &list)
{
    return parseMenuListItems(xml, "advancedList", list);
}

int XmlLayoutParser::parseMenuList(
    QXmlStreamReader &xml, QList<MenuItem *> &list)
{
    return parseMenuListItems(xml, "menuList", list);
}

/* controller */
ControllerForm *XmlLayoutParser::parseControllerForm(QXmlStreamReader &xml)
{
    QString formName = "";

    /* attribute */
    QXmlStreamAttributes attributes = xml.attributes();
    if (attributes.hasAttribute("name")) {
        formName = attributes.value("name").toString();
    }

    ControllerForm *form = new ControllerForm(
        formName.isEmpty() ? xmlPath.section(QDir::separator(), -1) : formName);

    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == "form" &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </form> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == "normalImage") {
                /* normal image */
                QString normalImageFileName = xml.readElementText();
                qDebug() << "- normalImage :" << normalImageFileName;

                form->conImg[ControllerForm::normal].load(
                    xmlPath + QDir::separator() + normalImageFileName);
            } else if (xml.name() == "pressedImage") {
                /* key pressed image */
                QString pressedImageFileName = xml.readElementText();
                qDebug() << "- pressedImage :" << pressedImageFileName;

                form->conImg[ControllerForm::pressed].load(
                    xmlPath + QDir::separator() + pressedImageFileName);
            } else if (xml.name() == "keyList") {
                /* HW keys */
                int cnt = parseKeyList(xml, form->keyList);
                qDebug("- keyList : %d", cnt);
            } else {
                qWarning() << "undefined element :" << xml.name();
            }
        }

        token = xml.readNext();
    }

    return form;
}
