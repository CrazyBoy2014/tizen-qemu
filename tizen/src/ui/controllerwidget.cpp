#include <QtWidgets>

#include "controllerwidget.h"

ControllerWidget::ControllerWidget(ControllerLayout *conLayout, QWidget *parent) :
    QLabel(parent)
{
    //setStyleSheet("background: transparent");
    setStyleSheet("border-style: none");

    setWindowFlags(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);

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
