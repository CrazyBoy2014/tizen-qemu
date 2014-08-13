#ifndef KEYLISTTYPE_H
#define KEYLISTTYPE_H

#include <QObject>
#include <QQmlListProperty>

#include "hardwarekeytype.h"

class KeyListType : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQmlListProperty<HardwareKeyType> keyListType READ keyListType)
    Q_CLASSINFO("DefaultProperty", "keyListType")

public:
    explicit KeyListType(QObject *parent = 0);

    QList<HardwareKeyType *> *getKeyList();

private:
    QQmlListProperty<HardwareKeyType> keyListType();

    QList<HardwareKeyType *> list;
};

#endif // KEYLISTTYPE_H
