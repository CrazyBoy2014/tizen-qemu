#include "formtype.h"

FormType::FormType(QObject *parent) :
    QObject(parent), keyList(NULL)
{
}

void FormType::setRegionType(RegionType *regionType)
{
    this->regionType = regionType;
}

QString FormType::mainImageName() const
{
    return mainImgName;
}

void FormType::setMainImageName(QString imgFileName)
{
    mainImgName = imgFileName;
}

QString FormType::pressedImageName() const
{
    return pressedImgName;
}

void FormType::setPressedImageName(QString imgFileName)
{
    pressedImgName = imgFileName;
}

KeyListType *FormType::keyListType()
{
    return keyList;
}

void FormType::setKeyListType(KeyListType *keyList)
{
    this->keyList = keyList;
}

QRect FormType::displayRegion()
{
    if (regionType == NULL) {
        return QRect(0, 0, 0, 0);
    }

    return regionType->region();
}
