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

    setFocusPolicy(Qt::NoFocus);
    setStyleSheet(
        "QPushButton {"
            "width: " + QString::number(size.width()) + ";" +
            "height: " + QString::number(size.height()) + ";" +
            "border: none; color: white;"
            "background: url(\":images/controller-skin/keybutton_normal.png\");"
        "}"
        "QPushButton:hover {"
            "background: url(\":images/controller-skin/keybutton_hover.png\");"
        "}"
        "QPushButton:pressed {"
            "background: url(\":images/controller-skin/keybutton_pushed.png\");"
        "}"
    );
}

/* override */
void HWKeyButton::showEvent(QShowEvent *event)
{
    // keep 10% space for margin
    setText(fontMetrics().elidedText(text(), Qt::ElideRight, width() * 0.9));
}

/* override */
void HWKeyButton::mousePressEvent(QMouseEvent *event)
{
    const int keycode = hwKey->getKeycode();

    qDebug() << hwKey->getName() << "key button pressed:" << keycode;
    do_hw_key_event(KEY_PRESSED, keycode);

    QPushButton::mousePressEvent(event);
}

/* override */
void HWKeyButton::mouseReleaseEvent(QMouseEvent *event)
{
    const int keycode = hwKey->getKeycode();

    qDebug() << hwKey->getName() << "key button released:" << keycode;
    do_hw_key_event(KEY_RELEASED, keycode);

    QPushButton::mouseReleaseEvent(event);
}

HWKeyButton::~HWKeyButton()
{
    /* do nothing */
}
