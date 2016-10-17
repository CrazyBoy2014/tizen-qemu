#include "clipboard.h"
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
    qWarning() << "length: " << left;

    c = g_strdup_printf("%s", data.toStdString().c_str());
    gchar *start = c;
    //TODO: support large size of text data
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
        qWarning() << "data: " << c;
        qWarning() << "length: " << length;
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
    qDebug("Clipboard start");
    if(!instance){
        instance = new Clipboard();
        qclipboard = QApplication::clipboard();
        instanceFlag = true;
    }
    return instance;

#if 0
    if (!connection) {
        connection = connect(this->clipboard, SIGNAL(dataChanged()),
                this, SLOT(clipboardDataChange()));
    }
#endif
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

void Clipboard::setDataToHost(QString data)
{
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
