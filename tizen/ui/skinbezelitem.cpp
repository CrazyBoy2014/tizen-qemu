#include <QtWidgets>
#include <QGraphicsSceneMouseEvent>

#include "skinbezelitem.h"

SkinBezelItem::SkinBezelItem(QImage bezelImg, QGraphicsItem *parent) :
    QGraphicsPixmapItem(QPixmap::fromImage(bezelImg), parent)
{
}

SkinBezelItem::~SkinBezelItem()
{
    qDebug("destroy bezel item");
}
