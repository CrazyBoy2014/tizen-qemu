#ifndef FORMLISTTYPE_H
#define FORMLISTTYPE_H

#include <QObject>
#include <QQmlListProperty>

#include "formtype.h"

class FormListType : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQmlListProperty<FormType> formList READ formList)
    Q_CLASSINFO("DefaultProperty", "formList")

public:
    explicit FormListType(QObject *parent = 0);

    QList<FormType *> *getFormList();

private:
    QQmlListProperty<FormType> formList();

    QList<FormType *> list;
};

#endif // FORMLISTTYPE_H
