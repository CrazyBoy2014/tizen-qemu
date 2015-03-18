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

#include "generalpurposecon.h"

GeneralPurposeCon::GeneralPurposeCon(QWidget *parent,
    QList<HardwareKey *> keyList, QSize size) : QWidget(parent)
{
    this->parent = parent;

    createItems(keyList, size);
}

void GeneralPurposeCon::createItems(QList<HardwareKey *> keyList, QSize size)
{
    QWidget *buttonGroup = new QWidget(this);

    QVBoxLayout *layout = new QVBoxLayout(buttonGroup);
    layout->setMargin(0);
    layout->setSpacing(GPC_KEYBUTTON_VSPACING);

    HardwareKey *hwKey = NULL;
    QPushButton *keyButton = NULL;
    for (int i = 0; i < keyList.count(); i++) {
        hwKey = keyList.at(i);
        if (hwKey != NULL) {
            // TODO: connect slot
            keyButton = new QPushButton(hwKey->name, buttonGroup);
            keyButton->setStyleSheet(
                "QPushButton {"
                    "width: " + QString::number(GPC_KEYBUTTON_WIDTH) + ";" +
                    "height: " + QString::number(GPC_KEYBUTTON_HEIGHT) + ";" +
                    "border: none; color: white;"
                    "background: url(\":images/controller-skin/keybutton_normal.png\");"
                "}"
                "QPushButton:hover {"
                    "background: url(\":images/controller-skin/keybutton_hover.png\");"
                "}"
                "QPushButton:pressed {"
                    "background: url(\":images/controller-skin/keybutton_pushed.png\");"
                "}");
            //keyButton->setToolTip(hwKey->tooltip);

            layout->addWidget(keyButton);
        }
    }

    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // TODO: customizing
    scrollArea->setStyleSheet(
        "QScrollBar:vertical {"
            " width: " + QString::number(GPC_SCROLLBAR_WIDTH) + ";" +
        "}");

    scrollArea->setWidget(buttonGroup);
    scrollArea->resize(size);
}

GeneralPurposeCon::~GeneralPurposeCon()
{
    qDebug("destroy general purpose controller");
}

