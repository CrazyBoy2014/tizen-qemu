#ifndef CONTEXTMENU_H
#define CONTEXTMENU_H

#include <QMenu>
#include <QTimer>
#include "detailedinfodialog.h"
#include "aboutdialog.h"

extern "C" {
#include "skin/maruskin_operation.h"
#include "skin/maruskin_server.h"
#include "emul_state.h"
}

#define CLOSE_POWER_KEY_INTERVAL 1200 /* milli-seconds */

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
    void slotController(int index);
    void slotShell();
    void slotControlPanel();
    void slotAbout();
    void slotForceClose();
    void slotForceCloseSelected(QAbstractButton *);
    void slotClose();
    void slotPwkeyRelease();

private:
    QTimer *longPressTimer;
    DetailedInfoDialog *infoDialog;
    AboutDialog *aboutDialog;
};
#endif // CONTEXTMENU_H
