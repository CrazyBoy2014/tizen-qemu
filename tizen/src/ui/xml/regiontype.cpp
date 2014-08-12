#include "regiontype.h"

RegionType::RegionType(QObject *parent) :
    QObject(parent), x(0), y(0), w(0), h(0)
{
    /* do nothing */
}

int RegionType::left()
{
    return x;
}

void RegionType::setLeft(int left)
{
    x = left;
}

int RegionType::top()
{
    return y;
}

void RegionType::setTop(int top)
{
    y = top;
}

int RegionType::width()
{
    return w;
}

void RegionType::setWidth(int width)
{
    w = width;
}

int RegionType::height()
{
    return h;
}

void RegionType::setHeight(int height)
{
    h = height;
}

QRect RegionType::region() const
{
    return QRect(x, y, w, h);
}
