#include "skincontrollerview.h"
#include "mainwindow.h"
#include "skinkeyitem.h"

SkinControllerView::SkinControllerView(ControllerLayout *conLayout, QGraphicsScene *scene, QWidget *parent) :
    QGraphicsView(scene, parent)
{
    setStyleSheet("background: transparent");
    setStyleSheet("border-style: none");
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    setAlignment(Qt::AlignLeft | Qt::AlignTop);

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
    qDebug("resize con view");

    Q_UNUSED(event)
}

SkinControllerView::~SkinControllerView()
{
    qDebug("destroy scontroller view");
}
