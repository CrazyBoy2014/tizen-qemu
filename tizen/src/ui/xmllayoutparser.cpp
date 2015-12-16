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
#include "xmllayoutkeyword.h"
#include "skinpainter.h"
#include "layout/keycodetype.h"
#include "controller/generalpurposecon.h"
#include "resource/ui_strings.h"

/* Qt Qlayout has a minimum size */
#define QT_LAYOUT_MINIMUM (73)

XmlLayoutParser::XmlLayoutParser(const QString &path, UiInformation *uiInfo)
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

        if (attributes.hasAttribute(COLOR_RED_ATTR_KEYWORD)) {
            red = attributes.value(COLOR_RED_ATTR_KEYWORD).toString().toInt();
        }
        if (attributes.hasAttribute(COLOR_GREEN_ATTR_KEYWORD)) {
            green = attributes.value(COLOR_GREEN_ATTR_KEYWORD).toString().toInt();
        }
        if (attributes.hasAttribute(COLOR_BLUE_ATTR_KEYWORD)) {
            blue = attributes.value(COLOR_BLUE_ATTR_KEYWORD).toString().toUInt();
        }
    }

    return QColor(red, green, blue, 255);
}

HoverType XmlLayoutParser::parseHover(QXmlStreamReader &xml)
{
    QColor color(255, 255, 255);

    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == HOVER_KEYWORD &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </hover> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == COLOR_KEYWORD) {
                /* color */
                color = parseColor(xml);
                qDebug() << "hover color:" << color.name();
            } else {
                qWarning() << "undefined element:" << xml.name();
            }
        }

        token = xml.readNext();
    }

    return HoverType(color);
}

QRect XmlLayoutParser::parseRegion(QXmlStreamReader &xml)
{
    int left = 0, top = 0;
    unsigned int width = 0, height = 0;

    if (xml.name() == REGION_KEYWORD &&
        xml.tokenType() == QXmlStreamReader::StartElement) {
        QXmlStreamAttributes attributes = xml.attributes();

        if (attributes.hasAttribute(REGION_LEFT_ATTR_KEYWORD)) {
            left = attributes.value(REGION_LEFT_ATTR_KEYWORD).toString().toInt();
        }
        if (attributes.hasAttribute(REGION_TOP_ATTR_KEYWORD)) {
            top = attributes.value(REGION_TOP_ATTR_KEYWORD).toString().toInt();
        }
        if (attributes.hasAttribute(REGION_WIDTH_ATTR_KEYWORD)) {
            width = attributes.value(REGION_WIDTH_ATTR_KEYWORD).toString().toUInt();
        }
        if (attributes.hasAttribute(REGION_HEIGHT_ATTR_KEYWORD)) {
            height = attributes.value(REGION_HEIGHT_ATTR_KEYWORD).toString().toUInt();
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
                qDebug("- rect: (%d,%d %dx%d)",
                    displayRect.x(), displayRect.y(),
                    displayRect.width(), displayRect.height());
            } else if (xml.name() == ANGLE_KEYWORD) {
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
            } else {
                qWarning() << "undefined element:" << xml.name();
            }
        }

        token = xml.readNext();
    }

    qDebug("** }");

    return new DisplayType(displayRect, angle, maskImage);
}

KeycodeType XmlLayoutParser::parseKeycode(QXmlStreamReader &xml)
{
    int longPress = -1, shortPress = 0;

    /* attribute */
    longPress = xml.attributes().value(KEYCODE_LONGPRESS_ATTR_KEYWORD).toString().toInt();

    shortPress = xml.readElementText().toInt();

    return KeycodeType(shortPress, longPress);
}

HardwareKey *XmlLayoutParser::parseKey(QXmlStreamReader &xml)
{
    QRect keyRegion;
    KeycodeType keycodeType;
    QString keyTooptip;
    QKeySequence keySequence;

    /* attribute */
    QString keyName = xml.attributes().value(NAME_ATTR_KEYWORD).toString();

    QXmlStreamReader::TokenType token = xml.readNext();

    while (xml.atEnd() == false && (xml.name() == KEY_KEYWORD &&
        token == QXmlStreamReader::EndElement) == false) /* ~ </key> */
    {
        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == REGION_KEYWORD) {
                /* region */
                keyRegion = parseRegion(xml);
            } else if (xml.name() == KEYCODE_KEYWORD) {
                /* keycode */
                keycodeType = parseKeycode(xml);
            } else if (xml.name() == TOOLTIP_KEYWORD) {
                /* tooltip */
                keyTooptip = xml.readElementText();
            } else if (xml.name() == SHORTCUT_KEYWORD) {
                /* shortcut */
                keySequence = QKeySequence::fromString(xml.readElementText());
            } else {
                qWarning() << "undefined element:" << xml.name();
            }
        }

        token = xml.readNext();
    }

    return new HardwareKey(keyName, keycodeType, keyRegion, keyTooptip, keySequence);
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
            if (xml.name() == KEY_KEYWORD) {
                hwKey = parseKey(xml);
                if (hwKey != NULL) {
                    list.append(hwKey);
                }
            } else {
                qWarning() << "undefined element:" << xml.name();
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
                form->setDpyType(parseDisplay(xml));
            } else if (xml.name() == NORMAL_IMG_KEYWORD) {
                /* normal image */
                QString normalImageFileName = xml.readElementText();
                qDebug() << "-" << NORMAL_IMG_KEYWORD << ":" << normalImageFileName;

                if (form->skinImg[LayoutForm::normal].load(
                    xmlPath + QDir::separator() + normalImageFileName) == false) {
                    qWarning() << "failed to load normal image";
                }
            } else if (xml.name() == PRESSED_IMG_KEYWORD) {
                /* key pressed image */
                QString pressedImageFileName = xml.readElementText();
                qDebug() << "-" << PRESSED_IMG_KEYWORD << ":" << pressedImageFileName;

                if (form->skinImg[LayoutForm::pressed].load(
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
                int cnt = parseKeyList(xml, form->getKeyList());
                qDebug() << "-" << KEYLIST_KEYWORD << ":" << cnt;
            } else if (xml.name() == HOVER_KEYWORD) {
                /* hover */
                form->setHoverType(parseHover(xml));
            } else {
                qWarning() << "undefined element:" << xml.name();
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
                    if (form->skinImg[LayoutForm::normal].size() == QSize(0, 0)) {
                        qDebug("- general purpose skin form");

                        SkinPainter painter("main-skin",
                            uiInfo->getResolution(), form->getDpyType()->getAngle(),
                            QPoint(30, 16), uiInfo->getVMColor());
                        form->setGeneralPurpose(true);

                        form->skinImg[LayoutForm::normal] = painter.getSkinImage();
                        form->getDpyType()->setRect(painter.getCenteralRect());
                    }

                    list.append(form);
                }
            } else {
                qWarning() << "undefined element:" << xml.name();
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
            if (xml.name() == FACTOR_KEYWORD) {
                QString value = xml.attributes().value(NAME_ATTR_KEYWORD).toString();
                map.insert(xml.readElementText().toInt(), value);
            } else {
                qWarning() << "undefined element:" << xml.name();
            }
        }

        token = xml.readNext();
    }

    return map.count();
}

int XmlLayoutParser::parseShortcuts(
    QXmlStreamReader &xml, QMap<QString, QKeySequence> &map)
{
    QString key = xml.attributes().value(PROP_ATTR_KEYWORD).toString();
    map.insert(key, QKeySequence::fromString(xml.readElementText()));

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
                parseShortcuts(xml, item->getShortcuts());
            } else if (xml.name() == MENULIST_KEYWORD) {
                int cnt = parseMenuList(xml, item->getMenuList());
                qDebug("- advanced menuList: %d", cnt);
            } else {
                qWarning() << "undefined element:" << xml.name();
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
                parseShortcuts(xml, item->getShortcuts());
            } else if (xml.name() == FACTORLIST_KEYWORD) {
                int defaultFactor = 0;
                int cnt = parseFactorList(xml, item->getFactorMap(), &defaultFactor);
                qDebug("- scale factorList: %d", cnt);

                item->setDefaultScaleFactor(defaultFactor);
            } else {
                qWarning() << "undefined element:" << xml.name();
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
                parseShortcuts(xml, item->getShortcuts());
            } else {
                qWarning() << "undefined element:" << xml.name();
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
            if (xml.name() == SEPARATOR_MENU_KEYWORD) {
                item = new MenuItem(MenuItemType::separator, NULL);
            } else if (xml.name() == ADVANCED_MENU_KEYWORD) {
                item = (MenuItem *)parseAdvancedMenuItem(xml);
            } else if (xml.name() == INFO_MENU_KEYWORD) {
                item = parseGeneralMenuItem(xml, MenuItemType::infoItem);
            } else if (xml.name() == ONTOP_MENU_KEYWORD) {
                item = parseGeneralMenuItem(xml, MenuItemType::onTopItem);
            } else if (xml.name() == MOVE_MENU_KEYWORD) {
                item = parseGeneralMenuItem(xml, MenuItemType::moveItem);
            } else if (xml.name() == SWITCH_MENU_KEYWORD) {
                item = parseGeneralMenuItem(xml, MenuItemType::switchItem);
            } else if (xml.name() == SCALE_MENU_KEYWORD) {
                item = (MenuItem *)parseScaleMenuItem(xml);
            } else if (xml.name() == CONTROLLER_MENU_KEYWORD) {
                item = parseGeneralMenuItem(xml, MenuItemType::controllerItem);
            } else if (xml.name() == HOSTKBD_MENU_KEYWORD) {
                item = parseGeneralMenuItem(xml, MenuItemType::hostKeyboardItem);
            } else if (xml.name() == SHELL_MENU_KEYWORD) {
                item = parseGeneralMenuItem(xml, MenuItemType::shellItem);
            } else if (xml.name() == ECP_MENU_KEYWORD) {
                item = parseGeneralMenuItem(xml, MenuItemType::controlPanelItem);
            } else if (xml.name() == SCREENSHOT_MENU_KEYWORD) {
                item = parseGeneralMenuItem(xml, MenuItemType::screenShotItem);
            } else if (xml.name() == ABOUT_MENU_KEYWORD) {
                item = parseGeneralMenuItem(xml, MenuItemType::aboutItem);
            } else if (xml.name() == SYSTEM_RESET_MENU_KEYWORD) {
                item = parseGeneralMenuItem(xml, MenuItemType::systemResetItem);
            } else if (xml.name() == FORCECLOSE_MENU_KEYWORD) {
                item = parseGeneralMenuItem(xml, MenuItemType::forceCloseItem);
            } else if (xml.name() == CLOSE_MENU_KEYWORD) {
                item = parseGeneralMenuItem(xml, MenuItemType::closeItem);
            } else {
                qWarning() << "undefined element:" << xml.name();
            }

            if (item != NULL) {
                list.append(item);
            }
        }

        token = xml.readNext();
    }

    return list.count();
}

QString XmlLayoutParser::parseEmulatorUI(QXmlStreamReader &xml)
{
    QString layoutVersion = GENERIC_TEXT_UNDEFINED;

    QXmlStreamReader::TokenType token;

    while (xml.atEnd() == false && xml.hasError() == false) {
        token = xml.readNext();

        /* If token is just StartDocument, go to next. */
        if (token == QXmlStreamReader::StartDocument) {
            continue;
        }

        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == EMULATOR_UI_KEYWORD) {
                continue;
            }

            if (xml.name() == LAYOUTVER_KEYWORD) {
                layoutVersion = xml.readElementText();
                continue;
            } else if (xml.name() == FORMLIST_KEYWORD) {
                int cnt = parseMainFormList(xml, uiInfo->getMainFormList());
                qDebug() << FORMLIST_KEYWORD << ":" << cnt;
            } else if (xml.name() == MENULIST_KEYWORD) {
                int cnt = parseMenuList(xml, uiInfo->getMenuList());
                qDebug() << MENULIST_KEYWORD << ":" << cnt;
            } else {
                qWarning() << "undefined element:" << xml.name();
            }
        }
    }

    if (xml.hasError() == true) {
        printError(xml.error());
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

                if (form->skinImg[LayoutForm::normal].load(
                    xmlPath + QDir::separator() + normalImageFileName) == false) {
                    qWarning() << "failed to load normal image";
                }
            } else if (xml.name() == PRESSED_IMG_KEYWORD) {
                /* key pressed image */
                QString pressedImageFileName = xml.readElementText();
                qDebug() << "-" << PRESSED_IMG_KEYWORD << ":" << pressedImageFileName;

                if (form->skinImg[LayoutForm::pressed].load(
                    xmlPath + QDir::separator() + pressedImageFileName) == false) {
                    qWarning() << "failed to load pressed image";
                }
            } else if (xml.name() == KEYLIST_KEYWORD) {
                /* HW keys */
                int cnt = parseKeyList(xml, form->getKeyList());
                qDebug() << "-" << KEYLIST_KEYWORD << ":" << cnt;
            } else if (xml.name() == HOVER_KEYWORD) {
                /* hover */
                form->setHoverType(parseHover(xml));
            } else {
                qWarning() << "undefined element:" << xml.name();
            }
        }

        token = xml.readNext();
    }

    qDebug("}");

    return form;
}

QString XmlLayoutParser::parseControllerUI(QXmlStreamReader &xml)
{
    QString layoutVersion = GENERIC_TEXT_UNDEFINED;

    ControllerForm *form = NULL;
    QXmlStreamReader::TokenType token;

    while (xml.atEnd() == false && xml.hasError() == false) {
        token = xml.readNext();

        /* If token is just StartDocument, go to next. */
        if (token == QXmlStreamReader::StartDocument) {
            continue;
        }

        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == CONTROLLER_UI_KEYWORD) {
                continue;
            }

            if (xml.name() == LAYOUTVER_KEYWORD) {
                layoutVersion = xml.readElementText();
                continue;
            } else if (xml.name() == FORM_KEYWORD) {
                form = parseControllerForm(xml);
                if (form != NULL) {
                    /* image validation */
                    if (form->skinImg[LayoutForm::normal].size() == QSize(0, 0)) {
                        qDebug("- general purpose con form");
                        makeGeneralCon(form);
                    }

                    uiInfo->getConFormList().append(form);
                }
            } else {
                qWarning() << "undefined element:" << xml.name();
            }
        }
    }

    if (xml.hasError() == true) {
        printError(xml.error());
    }

    return layoutVersion;
}

void XmlLayoutParser::makeGeneralCon(ControllerForm *form)
{
    const int keyCount = form->getKeyList().count();

    int width = GPC_KEYBUTTON_WIDTH;
    int height = GPC_HEAD_SPACING;
    if (keyCount < GPC_KEYBUTTON_DEFAULT_CNT) {
        height += (GPC_KEYBUTTON_HEIGHT * keyCount) +
            (GPC_KEYBUTTON_VSPACING * (keyCount - 1)) + GPC_TAIL_SPACING;
    } else {
        width += (GPC_SCROLLBAR_WIDTH + GPC_SCROLLBAR_HSPACING);
        height += (GPC_KEYBUTTON_HEIGHT * GPC_KEYBUTTON_DEFAULT_CNT)
            + (GPC_KEYBUTTON_VSPACING * (GPC_KEYBUTTON_DEFAULT_CNT - 1)) +
            GPC_TAIL_SPACING;
    }

    SkinPainter painter("controller-skin",
        QSize(width, qMax(height, QT_LAYOUT_MINIMUM - 20)), 0,
        QPoint(14, GPC_HEAD_SPACING - 1), uiInfo->getVMColor());

    form->skinImg[LayoutForm::normal] = painter.getSkinImage();
    form->setCenteralRect(painter.getCenteralRect());
    form->setGeneralPurpose(true);
}

void XmlLayoutParser::printError(QXmlStreamReader::Error err)
{
    switch (err) {
    case QXmlStreamReader::NoError:
        /* do nothing */
        break;
    case QXmlStreamReader::UnexpectedElementError:
        qCritical("The parser encountered an element that was different to those it expected.");
        break;
    case QXmlStreamReader::CustomError:
        qCritical("A custom error has been raised with raiseError()");
        break;
    case QXmlStreamReader::NotWellFormedError:
        qCritical("The parser internally raised an error due to the read XML not being well-formed.");
        break;
    case QXmlStreamReader::PrematureEndOfDocumentError:
        qCritical("The input stream ended before a well-formed XML document was parsed.");
        break;
    default:
        qFatal("invalid error type");
        break;
    }
}
