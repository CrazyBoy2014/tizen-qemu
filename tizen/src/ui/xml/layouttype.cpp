#include "layouttype.h"

LayoutType::LayoutType(QObject *parent) :
    QObject(parent), keyList(NULL)
{
}

void LayoutType::setRegionType(RegionType *regionType)
{
    this->regionType = regionType;
}

QString LayoutType::mainImageName() const
{
    return mainImgName;
}

void LayoutType::setMainImageName(QString imgFileName)
{
    mainImgName = imgFileName;
}

QString LayoutType::pressedImageName() const
{
    return pressedImgName;
}

void LayoutType::setPressedImageName(QString imgFileName)
{
    pressedImgName = imgFileName;
}

KeyListType *LayoutType::keyListType()
{
    return keyList;
}

void LayoutType::setKeyListType(KeyListType *keyList)
{
    this->keyList = keyList;
}

QRect LayoutType::displayRegion()
{
    if (regionType == NULL) {
        return QRect(0, 0, 0, 0);
    }

    return regionType->region();
}
