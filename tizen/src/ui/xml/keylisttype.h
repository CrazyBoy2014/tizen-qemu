#ifndef KEYLISTTYPE_H
#define KEYLISTTYPE_H

#include <QObject>
#include <QQmlListProperty>

#include "xml/hardwarekeytype.h"

class KeyListType : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQmlListProperty<HardwareKeyType> keylist READ keylist)
    Q_CLASSINFO("DefaultProperty", "keylist")

public:
    explicit KeyListType(QObject *parent = 0);

    QQmlListProperty<HardwareKeyType> keylist();

    QList<HardwareKeyType *> list;
};

#endif // KEYLISTTYPE_H
