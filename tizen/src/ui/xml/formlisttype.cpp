#include "formlisttype.h"

FormListType::FormListType(QObject *parent) :
    QObject(parent)
{
    /* do nothing */
}

QQmlListProperty<FormType> FormListType::formList()
{
    return QQmlListProperty<FormType>(this, list);
}

QList<FormType *> *FormListType::getFormList()
{
    return &list;
}
