#include <QtWidgets>

#include "controllerwidget.h"

ControllerWidget::ControllerWidget(ControllerLayout *conLayout, QWidget *parent) :
    QLabel(parent)
{
    this->conLayout = conLayout;

    setStyleSheet("border-style: none");
    setWindowFlags(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_DeleteOnClose);

    setWindowTitle(conLayout->name);

    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setMargin(0);
    layout->setSpacing(0);

    QGraphicsScene *conScene = new QGraphicsScene(this);

    conView = new SkinControllerView(conLayout, conScene, this);
    conView->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
    layout->addWidget(conView);
}

void ControllerWidget::showEvent(QShowEvent *event)
{
    setRegion(conLayout->conImg[ControllerLayout::normal]);
}

void ControllerWidget::setRegion(QImage baseImage)
{
    //qDebug("set region");

    if (baseImage.isNull() == true) {
        qWarning("invalid image for region");
        return;
    }

    QImage region = baseImage.createAlphaMask();
    setMask(QRegion(QBitmap::fromImage(region)));
}

ControllerWidget::~ControllerWidget()
{
    qDebug("destroy contoller");
}
