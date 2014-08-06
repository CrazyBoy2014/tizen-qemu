#include "uiinformation.h"

UIInformation::UIInformation() :
    resolution(0, 0), basePort(0)
{
    skinPath = "./";
}

SkinForm *UIInformation::getForm()
{
    if (uiState.getFormIndex() > (formList.count() - 1)
            || uiState.getFormIndex() < 0) {
        qWarning("invalid form found");

        uiState.formAngle = 0;
    }

    return formList.at(uiState.getFormIndex());
}

QSize UIInformation::getFormSize()
{
    SkinForm *form = getForm();
    if (form == NULL) {
        return QSize(0, 0);
    }

    return form->skinImg[SkinForm::normal].size() * uiState.getScaleFactor();
}

UIInformation::~UIInformation()
{
    qDebug("destroy UI info");

    for (int i = 0; i < formList.count(); i++) {
        delete formList.at(i);
    }
    formList.clear();

    for (int i = 0; i < controllerList.count(); i++) {
        delete controllerList.at(i);
    }
    controllerList.clear();
}
