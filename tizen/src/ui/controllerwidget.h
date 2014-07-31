#ifndef CONTROLLERWIDGET_H
#define CONTROLLERWIDGET_H

#include <QLabel>

#include "controllerlayout.h"
#include "skincontrollerview.h"

class ControllerWidget : public QLabel
{
    Q_OBJECT

public:
    explicit ControllerWidget(ControllerLayout *conLayout, QWidget *parent = 0);
    ~ControllerWidget();

private:
    SkinControllerView *conView;
};

#endif // CONTROLLERWIDGET_H
