#include "skinlayout.h"

SkinLayout::SkinLayout() :
    displayRegion(0, 0, 0, 0)
{
}

SkinLayout::~SkinLayout()
{
    qDebug("destroy skin layout");

    for (int i = 0; i < keyList.count(); i++) {
        delete keyList.at(i);
    }
    keyList.clear();
}
