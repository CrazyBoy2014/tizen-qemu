#ifndef LAYOUTTYPE_H
#define LAYOUTTYPE_H

#include <QObject>

#include "keylisttype.h"
#include "regiontype.h"

class LayoutType : public QObject
{
    Q_OBJECT
    Q_PROPERTY(RegionType *display WRITE setRegionType)
    Q_PROPERTY(QString mainImage READ mainImageName WRITE setMainImageName)
    Q_PROPERTY(QString pressedImage READ pressedImageName WRITE setPressedImageName)
    Q_PROPERTY(KeyListType *hwKeyList READ keyListType WRITE setKeyListType)
    Q_CLASSINFO("DefaultProperty", "hwKeyList")

public:
    explicit LayoutType(QObject *parent = 0);

    void setRegionType(RegionType *regionType);
    QString mainImageName() const;
    void setMainImageName(QString imgFileName);
    QString pressedImageName() const;
    void setPressedImageName(QString imgFileName);
    KeyListType *keyListType();
    void setKeyListType(KeyListType *keyList);

    QRect displayRegion();

private:
    RegionType *regionType;
    QString mainImgName;
    QString pressedImgName;
    KeyListType *keyList;
};

#endif // LAYOUTTYPE_H
