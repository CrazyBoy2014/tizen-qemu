#include "uistate.h"

UIState::UIState() :
    formAngle(0), formScale(100)
{
    activatedCon = NULL;
}

int UIState::getFormIndex(int angle)
{
    // TODO: map

    int index = 0;

    switch(angle) {
    case 90: /* Reverse Landscape */
        index = 3;
        break;
    case 180: /* Reverse Portrait */
        index = 2;
        break;
    case 270: /* Landscape */
        index = 1;
        break;
    case 0:
    default:
        index = 0;
        break;
    }

    return index;
}

int UIState::getFormIndex()
{
    return getFormIndex(formAngle);
}

qreal UIState::getScaleFactor(int scale)
{
    return ((qreal)scale) / 100;
}

qreal UIState::getScaleFactor()
{
    return getScaleFactor(this->formScale);
}
