#ifndef UIINFORMATION_H
#define UIINFORMATION_H

#include <QtWidgets>

#include "skinlayout.h"
#include "uistate.h"
#include "controllerlayout.h"

class UIInformation
{
public:
    UIInformation();
    ~UIInformation();

    QString vmName;
    QSize resolution;
    int basePort;

    QString skinPath;
    QString skinName;
    QList<SkinLayout *> layoutList;
    QList<ControllerLayout *> controllerList;
    QColor hoverColor;

    UIState uiState; /* runtime information */

    SkinLayout *getLayout(); /* current */
    QSize getLayoutSize(); /* current */
};

#endif // UIINFORMATION_H
