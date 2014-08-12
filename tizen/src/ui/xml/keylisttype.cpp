#include "keylisttype.h"

KeyListType::KeyListType(QObject *parent) :
    QObject(parent)
{
    /* do nothing */
}

QQmlListProperty<HardwareKeyType> KeyListType::keyListType()
{
    return QQmlListProperty<HardwareKeyType>(this, list);
}

QList<HardwareKeyType *> *KeyListType::getKeyList()
{
    return &list;
}

