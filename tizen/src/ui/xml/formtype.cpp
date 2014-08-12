#include "formtype.h"

FormType::FormType(QObject *parent) :
    QObject(parent), keyList(NULL)
{
    /* do nothing */
}

RegionType *FormType::displayRegionType()
{
    return displayRegion;
}

void FormType::setDisplayRegionType(RegionType *displayRegion)
{
    this->displayRegion = displayRegion;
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

QRect FormType::getDisplayRegion()
{
    if (displayRegion == NULL) {
        return QRect(0, 0, 0, 0);
    }

    return displayRegion->region();
}
