#include "emulatoruitype.h"

EmulatorUIType::EmulatorUIType(QObject *parent) :
    QObject(parent)
{
    /* do nothing */
}

FormListType *EmulatorUIType::formListType()
{
    return formList;
}

void EmulatorUIType::setFormListType(FormListType *formList)
{
    this->formList = formList;
}
