#include "skincontrollerview.h"
#include "mainwindow.h"
#include "skinkeyitem.h"

SkinControllerView::SkinControllerView(ControllerLayout *conLayout, QGraphicsScene *scene, QWidget *parent) :
    QGraphicsView(scene, parent)
{
    setStyleSheet("background: transparent");
    //setAttribute(Qt::WA_TranslucentBackground);
    setStyleSheet("border-style: none");

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAlignment(Qt::AlignLeft | Qt::AlignTop);

    grabWinPos = QPoint(-1, -1);
    grabPos = QPoint(-1, -1);

    createItems(conLayout);
}

void SkinControllerView::createItems(ControllerLayout *conLayout)
{
    /* bezel */
    SkinBezelItem *bezelItem = new SkinBezelItem(conLayout->conImg[ControllerLayout::normal]);
    scene()->addItem(bezelItem);

    /* HW keys */
    QList<HardwareKey *> keyList = conLayout->keyList;

    HardwareKey *hwKey = NULL;
    for (int i = 0; i < keyList.count(); i++) {
        hwKey = keyList.at(i);
        if (hwKey != NULL) {
            new SkinKeyItem(conLayout->conImg[ControllerLayout::pressed].copy(hwKey->region),
                    hwKey, bezelItem);
        }
    }
}

void SkinControllerView::resizeEvent(QResizeEvent *event)
{
    //qDebug("resize con view");

    Q_UNUSED(event)
}

void SkinControllerView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QWidget *win = ((QWidget *) this->parent());
        grabWinPos = win->pos();
        grabPos = event->globalPos();
    }

    QGraphicsView::mousePressEvent(event);
}

void SkinControllerView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        grabPos = QPoint(-1, -1);
    }

    QGraphicsView::mouseReleaseEvent(event);
}

void SkinControllerView::mouseMoveEvent(QMouseEvent *event)
{
    QWidget *win = ((QWidget *)this->parent());

    if (grabPos != QPoint(-1, -1)) {
        win->move(grabWinPos + (event->globalPos() - grabPos));
    }

    QGraphicsView::mouseMoveEvent(event);
}

SkinControllerView::~SkinControllerView()
{
    qDebug("destroy controller view");
}
