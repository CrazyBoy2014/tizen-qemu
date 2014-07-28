#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>

#include "menu/contextmenu.h"
#include "skinview.h"
#include "displaywidget.h"
#include "skinbezelitem.h"
#include "uiinformation.h"
#include "skincontrollerview.h"

QT_BEGIN_NAMESPACE
class QLabel;
QT_END_NAMESPACE

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(UIInformation *uiInfo, QWidget *parent = 0);
    ~MainWindow();

    UIState *getUIState(void);
    void rotate(int angle);
    void scale(int scale);

    UIInformation *uiInfo;
    QLabel *getLabel();
    QImage *image;

    void makeCurrent(bool value);

public slots:
    void showContextMenu(const QPoint& pos);

protected:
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
};

#endif // MAINWINDOW_H
