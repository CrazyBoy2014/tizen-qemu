/*
 * Qt clipboard
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * Sangho Park <sangho.p@samsung.com>
 * Stanislav Vorobiov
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

#ifndef CLIPBOARD_H
#define CLIPBOARD_H

#include "config-host.h"
#include <QtWidgets>
#include <QApplication>
#include <QClipboard>
#include <QThread>

#define MSG_TYPE_CLIPBOARD      "clipboard"
#define GROUP_CLIPBOARD_END                   0
#define GROUP_CLIPBOARD_CONTINUE               1
#define ACTION_CLIPBOARD_TEXT                  0
#define ACTION_CLIPBOARD_UNICODETEXT           1
#define MAX_MESSAGE_SIZE                       1008

enum ClipboardType
{
   CLIPBOARD_NONE = 0,
   CLIPBOARD_HOST_TO_VM,
   CLIPBOARD_VM_TO_HOST,
   CLIPBOARD_BIDIRECTIONAL
};

class ClipboardThread: public QThread
{
public:
    ClipboardThread(QString& data);
private:
    QString data;
    void run();
};

class Clipboard : public QObject
{
    Q_OBJECT
public:
    static Clipboard* getInstance();
    void setType(ClipboardType type);
    void setDataToHost(QString data);
    int getType();
    virtual ~Clipboard() {
        instanceFlag = false;
    };

private:
    Clipboard(){};
    static Clipboard* instance;
    static bool instanceFlag;
    static QClipboard* qclipboard;
    int type;
    QMetaObject::Connection connection;
public slots:
    void clipboardDataChange();

};

#endif
