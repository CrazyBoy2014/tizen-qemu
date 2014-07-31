#include <QtWidgets>

#include "controllerwidget.h"

ControllerWidget::ControllerWidget(ControllerLayout *conLayout, QWidget *parent) :
    QLabel(parent)
{
    setStyleSheet("border-style: none");

    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setMargin(0);
    layout->setSpacing(0);

    QGraphicsScene *conScene = new QGraphicsScene(this);

    conView = new SkinControllerView(conLayout, conScene, this);
    conView->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
    layout->addWidget(conView);
}

ControllerWidget::~ControllerWidget()
{
    qDebug("destroy contoller");
}
