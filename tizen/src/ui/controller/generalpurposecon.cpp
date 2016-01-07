/*
 * Qt UI
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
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

#include "config-host.h"

#include "generalpurposecon.h"
#include "hwkeybutton.h"
#include "resource/ui_strings.h"

GeneralPurposeCon::GeneralPurposeCon(QWidget *parent,
    QList<HardwareKey *> keyList, QSize size) : QWidget(parent)
{
    setStyleSheet("background-color: rgb(38, 38, 38)");

    createItems(keyList, size);
}

void GeneralPurposeCon::createItems(QList<HardwareKey *> keyList, QSize size)
{
    QWidget *buttonGroup = new QWidget(this);
    buttonGroup->setStyleSheet(STYLE_TOOLTIP);

    QVBoxLayout *layout = new QVBoxLayout(buttonGroup);
    layout->setMargin(0);

#ifndef CONFIG_DARWIN
    layout->setSpacing(GPC_KEYBUTTON_VSPACING);
#else
    /* need more spacing on MacOS */
    layout->setSpacing(GPC_KEYBUTTON_VSPACING + 11);
#endif

    HardwareKey *hwKey = NULL;
    HWKeyButton *keyButton = NULL;
    for (int i = 0; i < keyList.count(); i++) {
        hwKey = keyList.at(i);
        if (hwKey != NULL) {
            keyButton = new HWKeyButton(buttonGroup, hwKey,
                QSize(GPC_KEYBUTTON_WIDTH, GPC_KEYBUTTON_HEIGHT));

            QString tooltip = hwKey->getTooltip();
            if (tooltip.isEmpty() == true) {
                if (hwKey->getKeySequence().isEmpty() == false) {
                    tooltip = hwKey->getKeySequence().toString();
#ifdef CONFIG_DARWIN
                    tooltip.replace(XML_QT_METAKEY_STRING, XML_QT_CTRLKEY_STRING);
#endif
                }
            }
            keyButton->setToolTip(tooltip);

            layout->addWidget(keyButton);
        }
    }

    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setFocusPolicy(Qt::NoFocus);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    scrollArea->verticalScrollBar()->setStyleSheet(
        "QScrollBar:vertical {"
            "width: " + QString::number(GPC_SCROLLBAR_WIDTH) + ";" +
            "margin: 14px 0px 14px 0px;"
            "background-color: black;"
        "}"
        "QScrollBar::handle:vertical {"
            "min-height: 24px;"
            "margin: 0px 2px 0px 2px;"
            "background-color: QLinearGradient(x1: 1, y1: 0, x2: 0, y2: 0," +
            "stop: 0 #3C3C3C, stop: 1 #737373);"
            "border-radius: 3px;"
        "}"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {"
            "background: none;"
        "}"
        "QScrollBar::add-line:vertical {"
            "background-color: black;"
            "subcontrol-position: bottom;"
            "subcontrol-origin: margin;"
            "height: 14px;"
        "}"
        "QScrollBar::sub-line:vertical {"
            "background-color: black;"
            "subcontrol-position: top;"
            "subcontrol-origin: margin;"
            "height: 14px;"
        "}"
        "QScrollBar::up-arrow:vertical {"
            "image: url(\":images/controller-skin/scroll_button_up_normal.png\");"
            "border-width: 0px;"
        "}"
        "QScrollBar::up-arrow:vertical:hover {"
            "image: url(\":images/controller-skin/scroll_button_up_hover.png\");"
        "}"
        "QScrollBar::up-arrow:vertical:pressed {"
            "image: url(\":images/controller-skin/scroll_button_up_pushed.png\");"
        "}"
        "QScrollBar::down-arrow:vertical {"
            "image: url(\":images/controller-skin/scroll_button_down_normal.png\");"
        "}"
        "QScrollBar::down-arrow:vertical:hover {"
            "image: url(\":images/controller-skin/scroll_button_down_hover.png\");"
        "}"
        "QScrollBar::down-arrow:vertical:pressed {"
            "image: url(\":images/controller-skin/scroll_button_down_pushed.png\");"
        "}"
        );

    scrollArea->setWidget(buttonGroup);
    scrollArea->resize(size);
}

GeneralPurposeCon::~GeneralPurposeCon()
{
    qDebug("destroy general purpose controller");
}

