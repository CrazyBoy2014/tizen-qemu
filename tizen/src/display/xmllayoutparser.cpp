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
#include "skinpainter.h"
#include "controller/generalpurposecon.h"

#define NAME_ATTR_KEYWORD "name"
#define PROP_ATTR_KEYWORD "property"
#define DEFAULT_ATTR_KEYWORD "default"

#define LAYOUTVER_KEYWORD "layoutVersion"
#define COLOR_KEYWORD "color"
#define REGION_KEYWORD "region"
#define DISPLAY_KEYWORD "display"
#define NORMAL_IMG_KEYWORD "normalImage"
#define PRESSED_IMG_KEYWORD "pressedImage"
#define MASK_IMG_KEYWORD "maskImage"
#define ROTARY_IMG_KEYWORD "rotaryImage"
#define KEYLIST_KEYWORD "keyList"
#define HOVER_KEYWORD "hover"
#define FORM_KEYWORD "form"
#define FORMLIST_KEYWORD "formList"
#define SHORTCUT_KEYWORD "shortcut"
#define MENULIST_KEYWORD "menuList"

/* Qt Qlayout has a minimum size */
#define QT_LAYOUT_MINIMUM (73)

XmlLayoutParser::XmlLayoutParser(QString path, UIInformation *uiInfo)
{
    this->xmlPath = path;
    this->uiInfo = uiInfo;
}

QColor XmlLayoutParser::parseColor(QXmlStreamReader &xml)
{
    int red = 0, green = 0, blue = 0;

    if (xml.name() == COLOR_KEYWORD &&
        xml.tokenType() == QXmlStreamReader::StartElement) {
        QXmlStreamAttributes attributes = xml.attributes();

        if (attributes.hasAttribute("R")) {
            red = attributes.value("R").toString().toInt();
            qDebug() << red;
        }
        if (attributes.hasAttribute("G")) {
            green = attributes.value("G").toString().toInt();
            qDebug() << green;
        }
        if (attributes.hasAttribute("B")) {
            blue = attributes.value("B").toString().toUInt();
            qDebug() << blue;
        }
    }

    return QColor(red, green, blue, 255);
}

HoverType *XmlLayoutParser::parseHover(QXmlStreamReader &xml)
{
    QColor color;

    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == HOVER_KEYWORD &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </hover> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == COLOR_KEYWORD) {
                /* color */
                color = parseColor(xml);
                qDebug() << "hover color :" << color;
            }
        }

        token = xml.readNext();
    }

    return new HoverType(color);
}

QRect XmlLayoutParser::parseRegion(QXmlStreamReader &xml)
{
    int left = 0, top = 0;
    unsigned int width = 0, height = 0;

    if (xml.name() == REGION_KEYWORD &&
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
    QRect displayRect;
    int angle = 0;
    QPixmap maskImage;

    qDebug() << "**" << DISPLAY_KEYWORD << "{";

    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == DISPLAY_KEYWORD &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </display> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == REGION_KEYWORD) {
                /* region */
                displayRect = parseRegion(xml);
                qDebug("- rect : (%d,%d %dx%d)",
                    displayRect.x(), displayRect.y(),
                    displayRect.width(), displayRect.height());
            } else if (xml.name() == "angle") {
                /* angle */
                angle = xml.readElementText().toInt();
            } else if (xml.name() == MASK_IMG_KEYWORD) {
                /* display mask */
                QString maskImageFileName = xml.readElementText();
                qDebug() << "-" << MASK_IMG_KEYWORD << ":" << maskImageFileName;

                if (maskImage.load(
                    xmlPath + QDir::separator() + maskImageFileName) == false) {
                    qWarning() << "failed to load mask image";
                }
            }
        }

        token = xml.readNext();
    }

    qDebug("** }");

    return new DisplayType(displayRect, angle, maskImage);
}

HardwareKey *XmlLayoutParser::parseKey(QXmlStreamReader &xml)
{
    QRect keyRegion;
    int keycode = 0;
    QString keyTooptip;
    QString keySequence;

    /* attribute */
    QString keyName = xml.attributes().value(NAME_ATTR_KEYWORD).toString();

    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == "key" &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </key> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == REGION_KEYWORD) {
                /* region */
                keyRegion = parseRegion(xml);
            } else if (xml.name() == "keycode") {
                /* keycode */
                keycode = xml.readElementText().toInt();
            } else if (xml.name() == "tooltip") {
                /* tooltip */
                keyTooptip = xml.readElementText();
            } else if (xml.name() == "shortcut") {
                /* shortcut */
                keySequence = xml.readElementText();
            }
        }

        token = xml.readNext();
    }

    return new HardwareKey(keyName, keycode, keyRegion, keyTooptip, keySequence);
}

int XmlLayoutParser::parseKeyList(
    QXmlStreamReader &xml, QList<HardwareKey *> &list)
{
    HardwareKey *hwKey = NULL;
    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == KEYLIST_KEYWORD &&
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
    /* attribute */
    QString formName = xml.attributes().value(NAME_ATTR_KEYWORD).toString();
    MainForm *form = new MainForm(formName);

    qDebug() << '*' << form->getName() << '{';

    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == FORM_KEYWORD &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </form> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == DISPLAY_KEYWORD) {
                /* display */
                form->displayType = parseDisplay(xml);
            } else if (xml.name() == NORMAL_IMG_KEYWORD) {
                /* normal image */
                QString normalImageFileName = xml.readElementText();
                qDebug() << "-" << NORMAL_IMG_KEYWORD << ":" << normalImageFileName;

                if (form->skinImg[MainForm::normal].load(
                    xmlPath + QDir::separator() + normalImageFileName) == false) {
                    qWarning() << "failed to load normal image";
                }
            } else if (xml.name() == PRESSED_IMG_KEYWORD) {
                /* key pressed image */
                QString pressedImageFileName = xml.readElementText();
                qDebug() << "-" << PRESSED_IMG_KEYWORD << ":" << pressedImageFileName;

                if (form->skinImg[MainForm::pressed].load(
                    xmlPath + QDir::separator() + pressedImageFileName) == false) {
                    qWarning() << "failed to load pressed image";
                }
            }  else if (xml.name() == ROTARY_IMG_KEYWORD) {
                /* rotary image */
                QString rotaryImageFileName = xml.readElementText();
                qDebug() << "-" << ROTARY_IMG_KEYWORD << ":" << rotaryImageFileName;

                form->setRotaryImage(new QPixmap(
                    xmlPath + QDir::separator() + rotaryImageFileName));
                if (form->getRotaryImage()->isNull() == true) {
                    qWarning() << "failed to load rotary image";
                }
            } else if (xml.name() == KEYLIST_KEYWORD) {
                /* HW keys */
                int cnt = parseKeyList(xml, form->keyList);
                qDebug() << "-" << KEYLIST_KEYWORD << ":" << cnt;
            } else {
                qWarning() << "undefined element :" << xml.name();
            }
        }

        token = xml.readNext();
    }

    qDebug("}");

    return form;
}

int XmlLayoutParser::parseMainFormList(
    QXmlStreamReader &xml, QList<MainForm *> &list)
{
    MainForm *form = NULL;
    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == FORMLIST_KEYWORD &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </formList> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == FORM_KEYWORD) {
                form = parseMainForm(xml);
                if (form != NULL) {
                    /* image validation */
                    if (form->skinImg[MainForm::normal].size() == QSize(0, 0)) {
                        qDebug("- general purpose skin form");

                        SkinPainter painter("main-skin",
                            uiInfo->resolution, form->displayType->getAngle(),
                            QPoint(30, 16), uiInfo->getVMColor());
                        form->setGeneralPurpose(true);

                        form->skinImg[MainForm::normal] = painter.getSkinImage();
                        form->displayType->setRect(painter.getCenterRect());
                    }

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
    QXmlStreamReader &xml, QMap<int, QString> &map, int *defaultFactor)
{
    QString defaultValue = xml.attributes().value(DEFAULT_ATTR_KEYWORD).toString();
    *defaultFactor = defaultValue.toInt();

    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == "factorList" &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </factorList> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == "factor") {
                QString value = xml.attributes().value(NAME_ATTR_KEYWORD).toString();
                map.insert(xml.readElementText().toInt(), value);
            }
        }

        token = xml.readNext();
    }

    return map.count();
}

int XmlLayoutParser::parseShortcut(
    QXmlStreamReader &xml, QMap<QString, QString> &map)
{
    QString key = xml.attributes().value(PROP_ATTR_KEYWORD).toString();
    map.insert(key, xml.readElementText());

    return map.count();
}

AdvancedMenuItem *XmlLayoutParser::parseAdvancedMenuItem(QXmlStreamReader &xml)
{
    /* attribute */
    QString menuName = xml.attributes().value(NAME_ATTR_KEYWORD).toString();
    AdvancedMenuItem *item = new AdvancedMenuItem(menuName);

    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == "advancedItem" &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </advancedItem> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == SHORTCUT_KEYWORD) {
                parseShortcut(xml, item->getShortcutMap());
            } else if (xml.name() == MENULIST_KEYWORD) {
                int cnt = parseMenuList(xml, item->getMenuList());
                qDebug("- advanced menuList : %d", cnt);
            }
        }

        token = xml.readNext();
    }

    return item;
}

ScaleMenuItem *XmlLayoutParser::parseScaleMenuItem(QXmlStreamReader &xml)
{
    /* attribute */
    QString menuName = xml.attributes().value(NAME_ATTR_KEYWORD).toString();
    ScaleMenuItem *item = new ScaleMenuItem(menuName);

    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == "scaleItem" &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </scaleItem> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == SHORTCUT_KEYWORD) {
                parseShortcut(xml, item->getShortcutMap());
            } else if (xml.name() == "factorList") {
                int defaultFactor = 0;
                int cnt = parseFactorList(xml, item->getFactorMap(), &defaultFactor);
                qDebug("- scale factorList : %d", cnt);

                item->setDefaultScaleFactor(defaultFactor);
            }
        }

        token = xml.readNext();
    }

    return item;
}

MenuItem *XmlLayoutParser::parseGeneralMenuItem(
    QXmlStreamReader &xml, int menuType)
{
    QString itemKeyword = xml.name().toString();

    /* attribute */
    QString menuName = xml.attributes().value(NAME_ATTR_KEYWORD).toString();
    MenuItem *item = new MenuItem(menuType, menuName);

    QString shortcut;
    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name().compare(itemKeyword) == 0 &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </xxItem> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == SHORTCUT_KEYWORD) {
                parseShortcut(xml, item->getShortcutMap());
            }
        }

        token = xml.readNext();
    }

    return item;
}

int XmlLayoutParser::parseMenuList(
    QXmlStreamReader &xml, QList<MenuItem *> &list)
{
    MenuItem *item = NULL;
    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == MENULIST_KEYWORD &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </menuList> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == "separator") {
                item = new MenuItem(MenuItemType::separator, NULL);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "advancedItem") {
                item = (MenuItem *)parseAdvancedMenuItem(xml);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "infoItem") {
                item = parseGeneralMenuItem(xml, MenuItemType::infoItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "onTopItem") {
                item = parseGeneralMenuItem(xml, MenuItemType::onTopItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "switchItem") {
                item = parseGeneralMenuItem(xml, MenuItemType::switchItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "scaleItem") {
                item = (MenuItem *)parseScaleMenuItem(xml);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "controllerItem") {
                item = parseGeneralMenuItem(xml, MenuItemType::controllerItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "hostKeyboardItem") {
                item = parseGeneralMenuItem(xml, MenuItemType::hostKeyboardItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "shellItem") {
                item = parseGeneralMenuItem(xml, MenuItemType::shellItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "controlPanelItem") {
                item = parseGeneralMenuItem(xml, MenuItemType::controlPanelItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "screenShotItem") {
                item = parseGeneralMenuItem(xml, MenuItemType::screenShotItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "aboutItem") {
                item = parseGeneralMenuItem(xml, MenuItemType::aboutItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "forceCloseItem") {
                item = parseGeneralMenuItem(xml, MenuItemType::forceCloseItem);
                if (item != NULL) {
                    list.append(item);
                }
            } else if (xml.name() == "closeItem") {
                item = parseGeneralMenuItem(xml, MenuItemType::closeItem);
                if (item != NULL) {
                    list.append(item);
                }
            }
        }

        token = xml.readNext();
    }

    return list.count();
}

QString XmlLayoutParser::parseEmulatorUI(QXmlStreamReader &xml)
{
    QString layoutVersion = "undefined";

    QXmlStreamReader::TokenType token;

    while (xml.atEnd() == false && xml.hasError() == false) {
        token = xml.readNext();
        /* If token is just StartDocument, go to next.*/
        if (token == QXmlStreamReader::StartDocument) {
            continue;
        }

        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == "EmulatorUI") {
                continue;
            }

            if (xml.name() == LAYOUTVER_KEYWORD) {
                layoutVersion = xml.readElementText();
                continue;
            } else if (xml.name() == FORMLIST_KEYWORD) {
                int cnt = parseMainFormList(xml, uiInfo->mainFormList);
                qDebug() << FORMLIST_KEYWORD << ":" << cnt;
            } else if (xml.name() == MENULIST_KEYWORD) {
                int cnt = parseMenuList(xml, uiInfo->menuList);
                qDebug() << MENULIST_KEYWORD << ":" << cnt;
            }
        }
    }

    return layoutVersion;
}

/* controller */
ControllerForm *XmlLayoutParser::parseControllerForm(QXmlStreamReader &xml)
{
    /* attribute */
    QString formName = xml.attributes().value(NAME_ATTR_KEYWORD).toString();
    ControllerForm *form = new ControllerForm(
        formName.isEmpty() ? xmlPath.section(QDir::separator(), -1) : formName);

    qDebug() << '*' << form->getName() << "{";

    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == FORM_KEYWORD &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </form> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == NORMAL_IMG_KEYWORD) {
                /* normal image */
                QString normalImageFileName = xml.readElementText();
                qDebug() << "-" << NORMAL_IMG_KEYWORD << ":" <<  normalImageFileName;

                if (form->conImg[ControllerForm::normal].load(
                    xmlPath + QDir::separator() + normalImageFileName) == false) {
                    qWarning() << "failed to load normal image";
                }
            } else if (xml.name() == PRESSED_IMG_KEYWORD) {
                /* key pressed image */
                QString pressedImageFileName = xml.readElementText();
                qDebug() << "-" << PRESSED_IMG_KEYWORD << ":" << pressedImageFileName;

                if (form->conImg[ControllerForm::pressed].load(
                    xmlPath + QDir::separator() + pressedImageFileName) == false) {
                    qWarning() << "failed to load pressed image";
                }
            } else if (xml.name() == KEYLIST_KEYWORD) {
                /* HW keys */
                int cnt = parseKeyList(xml, form->keyList);
                qDebug() << "-" << KEYLIST_KEYWORD << ":" << cnt;
            } else if (xml.name() == HOVER_KEYWORD) {
                /* hover */
                form->setHoverType(parseHover(xml));
            } else {
                qWarning() << "undefined element :" << xml.name();
            }
        }

        token = xml.readNext();
    }

    qDebug("}");

    return form;
}

QString XmlLayoutParser::parseControllerUI(QXmlStreamReader &xml)
{
    QString layoutVersion = "undefined";

    ControllerForm *form = NULL;
    QXmlStreamReader::TokenType token;

    while (xml.atEnd() == false && xml.hasError() == false) {
        token = xml.readNext();
        /* If token is just StartDocument, go to next.*/
        if (token == QXmlStreamReader::StartDocument) {
            continue;
        }

        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == "ControllerUI") {
                continue;
            }

            if (xml.name() == LAYOUTVER_KEYWORD) {
                layoutVersion = xml.readElementText();
                continue;
            } else if (xml.name() == FORM_KEYWORD) {
                form = parseControllerForm(xml);
                if (form != NULL) {
                    /* image validation */
                    if (form->conImg[ControllerForm::normal].size() == QSize(0, 0)) {
                        qDebug("- general purpose con form");

                        int keyCount = form->keyList.count();

                        int width = GPC_KEYBUTTON_WIDTH;
                        int height = GPC_HEAD_SPACING;
                        if (keyCount < GPC_KEYBUTTON_DEFAULT_CNT) {
                            height += (GPC_KEYBUTTON_HEIGHT * keyCount) +
                                (GPC_KEYBUTTON_VSPACING * (keyCount - 1)) +
                                GPC_TAIL_SPACING;
                        } else {
                            width += (GPC_SCROLLBAR_WIDTH + GPC_SCROLLBAR_HSPACING);
                            height += (GPC_KEYBUTTON_HEIGHT * GPC_KEYBUTTON_DEFAULT_CNT) +
                                (GPC_KEYBUTTON_VSPACING * (GPC_KEYBUTTON_DEFAULT_CNT - 1)) +
                                GPC_TAIL_SPACING;
                        }

                        SkinPainter painter("controller-skin",
                            QSize(width, qMax(height, QT_LAYOUT_MINIMUM - 20)),
                            0, QPoint(14, GPC_HEAD_SPACING - 1),
                            uiInfo->getVMColor());
                        form->setGeneralPurpose(true);

                        form->conImg[ControllerForm::normal] = painter.getSkinImage();
                        form->centerRect = painter.getCenterRect();
                    }

                    uiInfo->conFormList.append(form);
                }
            }
        }
    }

    return layoutVersion;
}
