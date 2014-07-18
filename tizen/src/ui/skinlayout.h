#ifndef SKINLAYOUT_H
#define SKINLAYOUT_H

#include <QtWidgets>

#include "hardwarekey.h"

class SkinLayout
{
    Q_ENUMS(SkinImgType)

public:
    SkinLayout();
    ~SkinLayout();

    QImage skinImg[2];
    QRect displayRegion;
    QList<HardwareKey *> keyList;

    enum SkinImgType {
        normal = 0,
        pressed = 1
    };
};

#endif // SKINLAYOUT_H
