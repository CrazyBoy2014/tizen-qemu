#ifndef CONTEXTMENU_H
#define CONTEXTMENU_H

#include <QMenu>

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

private:
};

#endif // CONTEXTMENU_H
