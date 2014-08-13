#ifndef EMULATORUITYPE_H
#define EMULATORUITYPE_H

#include <QObject>

#include "formlisttype.h"

class EmulatorUIType : public QObject
{
    Q_OBJECT
    Q_PROPERTY(FormListType *formListType READ formListType WRITE setFormListType)
    Q_CLASSINFO("DefaultProperty", "formListType")

public:
    explicit EmulatorUIType(QObject *parent = 0);

    FormListType *formListType();

private:
    void setFormListType(FormListType *formList);

    FormListType *formList;
};

#endif // EMULATORUITYPE_H
