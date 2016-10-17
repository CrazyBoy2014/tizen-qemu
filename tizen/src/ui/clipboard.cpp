/*
 * Qt clipboard
 *
 * Copyright (C) 2017 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Munkyu Im <munkyu.im@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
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

#include "clipboard.h"
#include "clipboard_connector.h"
#include <glib.h>
#pragma GCC diagnostic ignored "-Wwrite-strings"

extern "C" {
void make_send_injector_ntf(char *cmd, int group, int action, const char *data, size_t length);
}

bool Clipboard::instanceFlag = false;
Clipboard* Clipboard::instance = NULL;
QClipboard* Clipboard::qclipboard = NULL;

ClipboardThread::ClipboardThread(QString& data)
{
    this->data = data;
}

void ClipboardThread::run()
{
    char *c;
    int status = GROUP_CLIPBOARD_END;
    int left = data.size();
    qDebug() << "length: " << left;

    c = g_strdup_printf("%s", data.toStdString().c_str());
    gchar *start = c;
    //TODO: need a better method to support large size of text data
    while (left) {
        int length = 0;
        if (left > MAX_MESSAGE_SIZE) {
            status = GROUP_CLIPBOARD_CONTINUE;
            left -= MAX_MESSAGE_SIZE;
            length = MAX_MESSAGE_SIZE;
        } else {
            length = left;
            left = 0;
            status = GROUP_CLIPBOARD_END;
        }

        //TODO: unicode support
        make_send_injector_ntf(MSG_TYPE_CLIPBOARD,
                status, ACTION_CLIPBOARD_TEXT, c, length);
        if (length == MAX_MESSAGE_SIZE) {
            c += MAX_MESSAGE_SIZE;
        }
    }
    g_free(start);

}

Clipboard* Clipboard::getInstance()
{
    if (!instance) {
        instance = new Clipboard();
        qclipboard = QApplication::clipboard();
        instanceFlag = true;
   }
    return instance;
}

void Clipboard::setType(ClipboardType type)
{
    switch(type) {
    case CLIPBOARD_HOST_TO_VM:
    case CLIPBOARD_BIDIRECTIONAL:
        if (!connection) {
            connection = connect(qclipboard, SIGNAL(dataChanged()),
                    this, SLOT(clipboardDataChange()));
        }
        break;
    case CLIPBOARD_VM_TO_HOST:
    case CLIPBOARD_NONE:
        disconnect(qclipboard, SIGNAL(dataChanged()), 0, 0);
        break;
    default:
        break;
    }
    this->type = type;
}

int Clipboard::getType()
{
    return this->type;
}

void Clipboard::setDataToHost(const char* data)
{
    //FIXME: need thread
    qclipboard->setText(data);
}

void Clipboard::clipboardDataChange()
{
    qDebug() << qclipboard->mimeData()->hasHtml();
    qDebug() << qclipboard->mimeData()->hasText();
    qDebug() << qclipboard->mimeData()->formats();
    QString text = qclipboard->text(QClipboard::Clipboard);

    ClipboardThread* thread = new ClipboardThread(text);
    connect(thread, SIGNAL(finished()), thread, SLOT(deleteLater()));
    thread->start();
}
