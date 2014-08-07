#ifndef UISTATE_H
#define UISTATE_H

#include <QtWidgets>

#include "controllerwidget.h"

class UIState
{
public:
    UIState();

    int getFormIndex(int angle);
    int getFormIndex(); /* current */
    qreal getScaleFactor(int scale);
    qreal getScaleFactor(); /* current */

    int formAngle;
    int formScale; /* percentage */
    ControllerWidget *activatedCon;
};

#endif // UISTATE_H
