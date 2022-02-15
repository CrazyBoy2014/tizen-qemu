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

#include <math.h>
#include "config-host.h"

#include "generalpurposecon.h"
#include "resource/ui_strings.h"
#include "menu/advancedmenuitem.h"

GeneralPurposeCon::GeneralPurposeCon(MainWindow *window)
{
    qDebug("create general purpose controller");
    mainWindow = window;
}

void GeneralPurposeCon::createHeaderBarAndBorder(QGraphicsScene *scene, bool isFloating)
{
    UiInformation *uiInfo = mainWindow->getUiInfo();
    QSize size = uiInfo->getConSize();

    // draw color bar
    scene->addRect(0, 0, size.width(), GPC_HEAD_BAR_HEIGHT, QPen(Qt::NoPen),
            QBrush(uiInfo->getVMColor()));

    if (GPC_BORDER_SIZE > 0) {
        float bsize = GPC_BORDER_SIZE / 2;
        QPen borderPen(QColor(153, 153, 153), GPC_BORDER_SIZE, Qt::SolidLine);
        if (isFloating) { // draw left border
            scene->addLine(bsize, GPC_HEAD_BAR_HEIGHT + bsize, bsize, size.height(), borderPen);
        }
        // draw bottom border
        scene->addLine(bsize, size.height() - bsize, size.width(), size.height() - bsize, borderPen);
        // draw right border
        scene->addLine(size.width() - bsize, GPC_HEAD_BAR_HEIGHT + bsize, size.width() - bsize, size.height(), borderPen);
    }
}

QList<HWKeyButton *> GeneralPurposeCon::createButtons(QGraphicsScene *scene, QWidget *parent, ControllerForm *form)
{
    QPoint topLeft = form->getCenteralRect().topLeft();
    topLeft.setX(topLeft.x() + GPC_LEFT_SPACING + GPC_BORDER_SIZE);
    topLeft.setY(topLeft.y() + GPC_HEAD_SPACING);

    QList<HWKeyButton *> buttonList;

    // H/W key list
    createKeyList(parent, form->getKeyList(), topLeft, form->getRowCount(), buttonList);
    topLeft.setY(topLeft.y()
            + (GPC_KEYBUTTON_HEIGHT + GPC_KEYBUTTON_VSPACING) * form->getRowCount());

    // Menu key list
    for (int i = 0; i < form->getSubFormList().count(); i++) {
        // draw separator
        QPen borderPen(QColor(153, 153, 153), 1, Qt::SolidLine);
        scene->addLine(0, topLeft.y() - (GPC_KEYBUTTON_VSPACING / 2),
                       form->getCenteralRect().width() - GPC_BORDER_SIZE,
                       topLeft.y() - (GPC_KEYBUTTON_VSPACING / 2), borderPen);
        //
        ControllerForm *subForm = form->getSubFormList().at(i);
        createKeyList(parent, subForm->getKeyList(), topLeft, subForm->getRowCount(), buttonList);
        topLeft.setY(topLeft.y()
                + (GPC_KEYBUTTON_HEIGHT + GPC_KEYBUTTON_VSPACING) * form->getRowCount());
    }

    return buttonList;
}

void GeneralPurposeCon::createKeyList(QWidget *parent, QList<HardwareKey *> keyList,
                                        QPoint topLeft, int count, QList<HWKeyButton *> &buttonList)
{
    if (count == 0) {
        return;
    }

    HardwareKey *hwKey = NULL;
    HWKeyButton *keyButton = NULL;

    int index = 0;
    int loop = ceil(keyList.count() / (float) count);

    for (int c = 0; c < loop; c++) {
        for (int i = 0; i < count && index < keyList.count(); i++) {
            hwKey = keyList.at(index++);
            if (hwKey == NULL) {
                continue;
            }

            keyButton = new HWKeyButton(parent, hwKey,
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

            keyButton->setToolTip(hwKey->getName() + "  " + tooltip);
            keyButton->move(topLeft.x() + (GPC_KEYBUTTON_WIDTH + GPC_KEYBUTTON_HSPACING) * c,
                    topLeft.y() + (GPC_KEYBUTTON_HEIGHT + GPC_KEYBUTTON_VSPACING) * i);
            if (hwKey->getKeycode() == 0) {
                // set menu slot
                bool find = setMenuSlot(keyButton, hwKey->getName(), mainWindow->getUiInfo()->getMenuList());
                if (!find) {
                    QObject::connect(keyButton, SIGNAL(clicked()), mainWindow->getPopupMenu(),
                            SLOT(slotUndefinedMenu()));
                }
            }
            buttonList.append(keyButton);
        }
    }
}

bool GeneralPurposeCon::setMenuSlot(HWKeyButton *button, QString name, QList<MenuItem *> &list)
{
    MenuItem *item = NULL;
    bool find = false;
    for (int i = 0; i < list.count(); i++) {
        item = list.at(i);
        if (item->getType() == MenuItemType::advancedItem) {
           find = setMenuSlot(button, name, ((AdvancedMenuItem *)item)->getMenuList());
           if (find == true) {
               break;
           }
        } else {
            if (QString::compare(name, item->getName()) == 0) {
                QObject::connect(button,
                        SIGNAL(clicked()), mainWindow->getPopupMenu(), item->getSlot());
                find = true;
                break;
            }
        }
    }

    return find;
}

GeneralPurposeCon::~GeneralPurposeCon()
{
    qDebug("destroy general purpose controller");
}

