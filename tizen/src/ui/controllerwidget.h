#ifndef CONTROLLERWIDGET_H
#define CONTROLLERWIDGET_H

#include <QLabel>

#include "controllerform.h"
#include "skincontrollerview.h"

class ControllerWidget : public QLabel
{
    Q_OBJECT

public:
    explicit ControllerWidget(ControllerForm *conForm, QWidget *parent = 0);
    ~ControllerWidget();

protected:
    void showEvent(QShowEvent *event);

    void setRegion(QImage baseImage);

private:
    SkinControllerView *conView;
    ControllerForm *conForm;
};

#endif // CONTROLLERWIDGET_H
