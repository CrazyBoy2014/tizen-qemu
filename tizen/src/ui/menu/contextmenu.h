#ifndef CONTEXTMENU_H
#define CONTEXTMENU_H

#include <QMenu>

extern "C" {
#include "qemu/thread.h"
#include "skin/maruskin_operation.h"
}

class ContextMenu : public QMenu
{
    Q_OBJECT

public:
    explicit ContextMenu(QWidget *parent = 0);
    ~ContextMenu();

signals:

public slots:
    void slotDetailedInfo();
    void slotTopMost(bool check);
    void slotRotate(int angle);
    void slotScale(int scale);
    void slotShell();
    void slotAbout();
    void slotForceClose();
    void slotClose();

    static void* closeThread(void* args) {
        request_close();
        return NULL;
    }
private:
};

#endif // CONTEXTMENU_H
