#include <QtWidgets>

#include "controllerwidget.h"
#include "mainwindow.h"

ControllerWidget::ControllerWidget(ControllerForm *conForm,
    QAction *menu, QWidget *parent) : QDialog(parent)
{
    this->conForm = conForm;
    this->menu = menu;

    setStyleSheet("border-style: none");
    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);
    setAttribute(Qt::WA_DeleteOnClose);

    setWindowTitle(conForm->name);

    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setMargin(0);
    layout->setSpacing(0);

    QGraphicsScene *conScene = new QGraphicsScene(this);

    conView = new SkinControllerView(conForm, conScene, this);
    conView->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
    layout->addWidget(conView);
}

void ControllerWidget::showEvent(QShowEvent *event)
{
    menu->setChecked(true);
    setRegion(conForm->conImg[ControllerForm::normal]);
}

void ControllerWidget::closeEvent(QCloseEvent *event) {
    menu->setChecked(false);

    MainWindow *win = ((MainWindow *)this->parent());
    win->getUIState()->activatedCon = NULL;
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
