#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include <QGLContext>

#include "menu/contextmenu.h"
#include "skinview.h"
#include "displaybase.h"
#include "skinbezelitem.h"
#include "uiinformation.h"
#include "skincontrollerview.h"
#include "controllerwidget.h"

extern "C" {
#include "skin/maruskin_operation.h"
}

QT_BEGIN_NAMESPACE
class QLabel;
QT_END_NAMESPACE

class DisplaySwapper : public QObject
{
    Q_OBJECT

public:
    DisplaySwapper(QGLContext* context, QObject* parent = 0);

    inline void setTerminating() { terminating = true; }

public slots:
    void display();

private:
    QGLContext *context;
    bool terminating;
};

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(UIInformation *uiInfo, QWidget *parent = 0);
    ~MainWindow();

    UIState *getUIState(void);
    void rotate(int angle);
    void scale(int scale);
    ControllerWidget *getController();
    void openController(int index);
    void closeController();

    UIInformation *uiInfo;
    QLabel *getLabel();

public slots:
    void showContextMenu(const QPoint& pos);

protected:
    void resizeEvent(QResizeEvent *event);

    void setRegion(QImage baseImage);
    void closeEvent(QCloseEvent *);
    QLabel *label;

private:
    /* windowing */
    ContextMenu *popupMenu;
    SkinView* skinView;
    DisplayBase *display;
    SkinControllerView *conView;
    QThread *swapperThread;
    DisplaySwapper *swapper;

    ControllerWidget *con;
};

#endif // MAINWINDOW_H
