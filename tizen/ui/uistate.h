#ifndef UISTATE_H
#define UISTATE_H

#include <QtWidgets>

class UIState
{
public:
    UIState();

    int getLayoutIndex(int angle);
    int getLayoutIndex(); /* current */
    qreal getScaleFactor(int scale);
    qreal getScaleFactor(); /* current */

    int layoutAngle;
    int layoutScale;
};

#endif // UISTATE_H
