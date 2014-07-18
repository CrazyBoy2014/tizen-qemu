#include "skincontrollerview.h"
#include "mainwindow.h"
#include "skinkeyitem.h"

SkinControllerView::SkinControllerView(QGraphicsScene *scene, QWidget *parent) :
    QGraphicsView(scene, parent)
{
    setAlignment(Qt::AlignLeft | Qt::AlignTop);

    createItems();
}

void SkinControllerView::createItems()
{
    MainWindow *win = ((MainWindow *)this->parent());

    /* bezel */
    SkinBezelItem *bezelItem = new SkinBezelItem(
                win->uiInfo->controllerList.at(0)->conImg[0]);
    scene()->addItem(bezelItem);

    /* HW keys */
    QList<HardwareKey *> keyList = win->uiInfo->controllerList.at(0)->keyList;

    HardwareKey *hwKey = NULL;
    for (int i = 0; i < keyList.count(); i++) {
        hwKey = keyList.at(i);
        if (hwKey != NULL) {
            new SkinKeyItem(win->uiInfo->controllerList.at(0)->conImg[0].copy(hwKey->region),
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
