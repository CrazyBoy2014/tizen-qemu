#ifndef UIINFORMATION_H
#define UIINFORMATION_H

#include <QtWidgets>

#include "skinform.h"
#include "uistate.h"
#include "controllerform.h"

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
    QList<SkinForm *> formList;
    QList<ControllerForm *> controllerList;
    QColor hoverColor;

    UIState uiState; /* runtime information */

    SkinForm *getForm(); /* current */
    QSize getFormSize(); /* current */
};

#endif // UIINFORMATION_H
