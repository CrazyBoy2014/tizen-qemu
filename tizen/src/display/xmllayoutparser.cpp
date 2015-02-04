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

XmlLayoutParser::XmlLayoutParser(QString path)
{
    xmlPath = path;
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
