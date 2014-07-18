#include "keylisttype.h"

KeyListType::KeyListType(QObject *parent) :
    QObject(parent)
{
}

QQmlListProperty<HardwareKeyType> KeyListType::keylist()
{
    return QQmlListProperty<HardwareKeyType>(this, list);
}
