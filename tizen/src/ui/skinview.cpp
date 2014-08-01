#include <QtWidgets>

#include "skinview.h"
#include "mainwindow.h"
#include "skinkeyitem.h"

SkinView::SkinView(QGraphicsScene *scene, QWidget *parent) :
    QGraphicsView(scene, parent)
{
    setStyleSheet("border-style: none");

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAlignment(Qt::AlignLeft | Qt::AlignTop);

    grabWinPos = QPoint(-1, -1);
    grabPos = QPoint(-1, -1);

    createItems();
}

void SkinView::createItems()
{
    MainWindow *win = ((MainWindow *)this->parent());
    SkinLayout *layout = win->uiInfo->getLayout();
    if (layout == NULL) {
        layout = win->uiInfo->layoutList.at(0);
    }

    /* bezel */
    SkinBezelItem *bezelItem = new SkinBezelItem(layout->skinImg[SkinLayout::normal]);
    scene()->addItem(bezelItem);

    /* HW keys */
    QList<HardwareKey *> keyList = layout->keyList;

    HardwareKey *hwKey = NULL;
    for (int i = 0; i < keyList.count(); i++) {
        hwKey = keyList.at(i);
        if (hwKey != NULL) {
            new SkinKeyItem(layout->skinImg[SkinLayout::pressed].copy(hwKey->region),
                    hwKey, bezelItem);
        }
    }
}

void SkinView::rotate()
{
    scene()->clear();
    createItems();

    adjustSize();
}

void SkinView::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event)

    qDebug("resize skin view");

    MainWindow *win = ((MainWindow *)this->parent());

    /* geometry */
    const int width = win->uiInfo->getLayoutSize().width();
    const int height = win->uiInfo->getLayoutSize().height();
    setGeometry(0, 0, width, height);

    /* scaling */
    const qreal sx = win->getUIState()->getScaleFactor();
    const qreal sy = win->getUIState()->getScaleFactor();
    QTransform transform(sx, 0, 0, 0, sy, 0, 0, 0, 1);
    setTransform(transform);

    //QGraphicsView::resizeEvent(event);
}

void SkinView::mousePressEvent(QMouseEvent *event)
{
    //qDebug("pressed %dx%d", event->x(), event->y());

    if (event->button() == Qt::LeftButton) {
        //qDebug("grab");

        QWidget *win = ((QWidget *) this->parent());
        grabWinPos = win->pos();
        grabPos = event->globalPos();
    }

    QGraphicsView::mousePressEvent(event);
}

void SkinView::mouseReleaseEvent(QMouseEvent *event)
{
    //qDebug("released %dx%d", event->x(), event->y());

    if (event->button() == Qt::LeftButton) {
        //qDebug("unloose");

        grabPos = QPoint(-1, -1);
    }

    QGraphicsView::mouseReleaseEvent(event);
}

void SkinView::mouseMoveEvent(QMouseEvent *event)
{
    QWidget *win = ((QWidget *)this->parent());

    if (grabPos != QPoint(-1, -1)) {
        win->move(grabWinPos + (event->globalPos() - grabPos));
    }

    QGraphicsView::mouseMoveEvent(event);
}

void SkinView::keyPressEvent(QKeyEvent *event)
{
    qDebug() << "key pressed :" <<  event->text();
    //QGraphicsView::keyPressEvent(event);
}

void SkinView::keyReleaseEvent(QKeyEvent *event)
{
    qDebug() << "key released :" <<  event->text();
    //QGraphicsView::keyReleaseEvent(event);
}

SkinView::~SkinView()
{
    qDebug("destroy skin view");
}
