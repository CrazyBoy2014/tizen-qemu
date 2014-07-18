#include "uiinformation.h"

UIInformation::UIInformation() :
    resolution(0, 0), basePort(0)
{
    skinPath = "undefined";
    skinName = "undefined";
    skinPath = "./";
}

SkinLayout *UIInformation::getLayout()
{
    if (uiState.getLayoutIndex() > (layoutList.count() - 1)
            || uiState.getLayoutIndex() < 0) {
        qDebug("layout is null");
        return NULL;
    }

    return layoutList.at(uiState.getLayoutIndex());
}

QSize UIInformation::getLayoutSize()
{
    SkinLayout *layout = getLayout();
    if (layout == NULL) {
        return QSize(0, 0);
    }

    return getLayout()->skinImg[SkinLayout::normal].size() * uiState.getScaleFactor();
}

UIInformation::~UIInformation()
{
    qDebug("destroy UI info");

    for (int i = 0; i < layoutList.count(); i++) {
        delete layoutList.at(i);
    }
    layoutList.clear();

    for (int i = 0; i < controllerList.count(); i++) {
        delete controllerList.at(i);
    }
    controllerList.clear();
}
