#include "skinform.h"

SkinForm::SkinForm() :
    displayRegion(0, 0, 0, 0)
{
}

SkinForm::~SkinForm()
{
    qDebug("destroy skin form");

    for (int i = 0; i < keyList.count(); i++) {
        delete keyList.at(i);
    }
    keyList.clear();
}
