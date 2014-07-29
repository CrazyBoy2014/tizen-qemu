#include "skinkeyitem.h"

extern "C" void do_hw_key_event(int event_type, int keycode);

SkinKeyItem::SkinKeyItem(QImage pressedImg, HardwareKey *key, QGraphicsItem *parent) :
    QGraphicsRectItem(key->region, parent)
{
    this->pressedImg = pressedImg;
    this->key = key;
    isPressed = false;
    hoverColor = Qt::white; // TODO:
    pen.setColor(Qt::transparent);

    setToolTip(key->tooltip);

    setAcceptHoverEvents(true);
}

void SkinKeyItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    Q_UNUSED(event)
    qDebug("key pressed : %s", key->name.toLocal8Bit().data());

    isPressed = true;
    pen.setColor(Qt::transparent);

    update();

    do_hw_key_event(KEY_PRESSED, key->keycode);
}

void SkinKeyItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    Q_UNUSED(event)
    qDebug("key released : %s", key->name.toLocal8Bit().data());

    isPressed = false;

    update();

    do_hw_key_event(KEY_RELEASED, key->keycode);
}

void SkinKeyItem::hoverEnterEvent(QGraphicsSceneHoverEvent *event)
{
    Q_UNUSED(event)
    //qDebug("key entered");

    pen.setColor(hoverColor);

    update();
}

void SkinKeyItem::hoverLeaveEvent(QGraphicsSceneHoverEvent *event)
{
    Q_UNUSED(event)
    //qDebug("key leaved");

    pen.setColor(Qt::transparent);

    update();
}

void SkinKeyItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    if (pen.color() != Qt::transparent) {
        painter->setPen(pen);
        painter->drawRect(rect());
    }

    if (isPressed == true) {
        painter->drawImage(rect().x(), rect().y(), pressedImg);
    }
}

SkinKeyItem::~SkinKeyItem()
{
    //qDebug("destory key item");
}
