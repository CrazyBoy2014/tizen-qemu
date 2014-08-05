#ifndef CONTROLLERLAYOUT_H
#define CONTROLLERLAYOUT_H

#include <QWidget>

#include "hardwarekey.h"

class ControllerLayout
{
    Q_ENUMS(ConImgType)

public:
    ControllerLayout(QString name);
    ~ControllerLayout();

    QString name;
    QImage conImg[2];
    QList<HardwareKey *> keyList;

    enum ConImgType {
        normal = 0,
        pressed = 1
    };
};

#endif // CONTROLLERLAYOUT_H
