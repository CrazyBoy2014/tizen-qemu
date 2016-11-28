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

#include <QDebug>

#include "hwkeybutton.h"

extern "C" {
#include "emul_state.h"
#include "util/ui_operations.h"
}

HWKeyButton::HWKeyButton(QWidget *parent, HardwareKey *hwKey, QSize size) :
    QPushButton(hwKey->getName(), parent)
{
    this->hwKey = hwKey;

    setText("");
    setFocusPolicy(Qt::NoFocus);
    setStyleSheet(
        "QPushButton {"
            "width: " + QString::number(size.width()) + ";" +
            "height: " + QString::number(size.height()) + ";" +
            "border: none; color: white;"
            "background: url(\":images/controller-skin/" + hwKey->getName() +"_normal.png\");"
        "}"
        "QPushButton:hover {"
            "background: url(\":images/controller-skin/" + hwKey->getName() +"_hover.png\");"
        "}"
        "QPushButton:pressed {"
            "background: url(\":images/controller-skin/" + hwKey->getName() +"_pushed.png\");"
        "}"
        "QToolTip {"
            "color:#2E2E2E; background-color:#CCCCCC;"
        "}"
    );

    //FIXME: set slot for menu button
    if (hwKey->getKeycode() == 0) {
        QString name = hwKey->getName();
        if (QString::compare(name, "Control Panel") == 0) {
            slot = SLOT(slotControlPanel());
        } else if (QString::compare(name, "Screen Shot") == 0) {
            slot = SLOT(slotRequestScreenshot());
        } else if (QString::compare(name, "Rotate") == 0) {
            slot = SLOT(slotSwitchShortcutNext());
        } else if (QString::compare(name, "Shell") == 0) {
            slot = SLOT(slotShell());
        } else {
            slot = NULL;
        }
    } else {
        slot = NULL;
    }
}

/* override */
void HWKeyButton::mousePressEvent(QMouseEvent *event)
{
    const int keycode = hwKey->getKeycode();

    if (keycode > 0) {
        qDebug() << hwKey->getName() << "key button pressed:" << keycode;
        do_hw_key_event(KEY_PRESSED, keycode);
    }

    QPushButton::mousePressEvent(event);
}

/* override */
void HWKeyButton::mouseReleaseEvent(QMouseEvent *event)
{
    const int keycode = hwKey->getKeycode();

    if (keycode > 0) {
        qDebug() << hwKey->getName() << "key button released:" << keycode;
        do_hw_key_event(KEY_RELEASED, keycode);
    }

    QPushButton::mouseReleaseEvent(event);
}

const char *HWKeyButton::getSlot()
{
    return slot;
}

HWKeyButton::~HWKeyButton()
{
    /* do nothing */
}
