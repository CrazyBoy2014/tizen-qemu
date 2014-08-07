#ifndef CONTROLLERWIDGET_H
#define CONTROLLERWIDGET_H

#include <QDialog>

#include "controllerform.h"
#include "skincontrollerview.h"

class ControllerWidget : public QDialog
{
    Q_OBJECT

public:
    explicit ControllerWidget(ControllerForm *conForm, QAction *menu, QWidget *parent = 0);
    ~ControllerWidget();

protected:
    void showEvent(QShowEvent *event);
    void closeEvent(QCloseEvent *event);

    void setRegion(QImage baseImage);

private:
    SkinControllerView *conView;
    ControllerForm *conForm;
    QAction *menu;
};

#endif // CONTROLLERWIDGET_H
