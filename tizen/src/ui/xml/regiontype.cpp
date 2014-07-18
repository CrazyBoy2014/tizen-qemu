#include "regiontype.h"

RegionType::RegionType(QObject *parent) :
    QObject(parent), x(0), y(0), w(0), h(0)
{
}

void RegionType::setLeft(int left)
{
    x = left;
}

void RegionType::setTop(int top)
{
    y = top;
}

void RegionType::setWidth(int width)
{
    w = width;
}

void RegionType::setHeight(int height)
{
    h = height;
}

QRect RegionType::region() const
{
    return QRect(x, y, w, h);
}
