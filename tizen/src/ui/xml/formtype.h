#ifndef FORMTYPE_H
#define FORMTYPE_H

#include <QObject>

#include "keylisttype.h"
#include "regiontype.h"

class FormType : public QObject
{
    Q_OBJECT
    Q_PROPERTY(RegionType *display READ displayRegionType WRITE setDisplayRegionType)
    Q_PROPERTY(QString mainImage READ mainImageName WRITE setMainImageName)
    Q_PROPERTY(QString pressedImage READ pressedImageName WRITE setPressedImageName)
    Q_PROPERTY(KeyListType *keyListType READ keyListType WRITE setKeyListType)
    Q_CLASSINFO("DefaultProperty", "keyListType")

public:
    explicit FormType(QObject *parent = 0);

    QString mainImageName() const;
    QString pressedImageName() const;
    KeyListType *keyListType();

    QRect getDisplayRegion();

private:
    RegionType *displayRegionType();
    void setDisplayRegionType(RegionType *displayRegion);
    void setMainImageName(QString imgFileName);
    void setPressedImageName(QString imgFileName);
    void setKeyListType(KeyListType *keyList);

    RegionType *displayRegion;
    QString mainImgName;
    QString pressedImgName;
    KeyListType *keyList;
};

#endif // FORMTYPE_H
