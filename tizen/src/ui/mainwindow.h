#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>

#include "menu/contextmenu.h"
#include "skinview.h"
#include "displaywidget.h"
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

    void lock();
    void unlock();

public slots:
    void swapBuffers();

private:
    QGLContext *context;
    QMutex m;
    QWaitCondition c;
    bool swapping;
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

    void makeCurrent(bool value);

public slots:
    void showContextMenu(const QPoint& pos);

protected:
    void resizeEvent(QResizeEvent *event);

    void updateSkin();
    void setRegion(QImage baseImage);
    void closeEvent(QCloseEvent *);
    QLabel *label;

private:
    /* windowing */
    ContextMenu *popupMenu;
    SkinView* skinView;
    DisplayWidget *display;
    SkinControllerView *conView;
    QThread *swapperThread;
    DisplaySwapper *swapper;

    ControllerWidget *con;
};

#endif // MAINWINDOW_H
