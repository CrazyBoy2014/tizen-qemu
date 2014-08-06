#include "controllerform.h"

ControllerForm::ControllerForm(QString name)
{
    this->name = name;
}

ControllerForm::~ControllerForm()
{
    qDebug("destroy con layout");
}
