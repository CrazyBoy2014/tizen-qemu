#ifndef SKINFORM_H
#define SKINFORM_H

#include <QtWidgets>

#include "hardwarekey.h"

class SkinForm
{
    Q_ENUMS(SkinImgType)

public:
    SkinForm();
    ~SkinForm();

    QImage skinImg[2];
    QRect displayRegion;
    QList<HardwareKey *> keyList;

    enum SkinImgType {
        normal = 0,
        pressed = 1
    };
};

#endif // SKINFORM_H
