#ifndef SKINKEYITEM_H
#define SKINKEYITEM_H

#include <QGraphicsRectItem>
#include <QPainter>

#include "hardwarekey.h"

extern "C" {
#include "skin/maruskin_operation.h"
}

/* keep it consistent with emulator-skin definition */
enum {
    KEY_PRESSED = 1,
    KEY_RELEASED = 2,
};

class SkinKeyItem : public QGraphicsRectItem
{
public:
    SkinKeyItem(QImage pressedImg, HardwareKey *key, QGraphicsItem *parent = 0);
    ~SkinKeyItem();

    HardwareKey *key;
    QImage pressedImg;

signals:

public slots:

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event);
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event);
    void hoverEnterEvent(QGraphicsSceneHoverEvent *event);
    void hoverLeaveEvent(QGraphicsSceneHoverEvent *event);

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget);

private:
    bool isPressed;
    QColor hoverColor;
    QPen pen;
    QBrush brush;
};

#endif // SKINKEYITEM_H
