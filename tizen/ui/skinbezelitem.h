#ifndef SKINBEZELITEM_H
#define SKINBEZELITEM_H

#include <QGraphicsPixmapItem>

class SkinBezelItem : public QGraphicsPixmapItem
{
public:
    SkinBezelItem(QImage bezelImg, QGraphicsItem *parent = 0);
    ~SkinBezelItem();

protected:

private:
};

#endif // SKINBEZELITEM_H
