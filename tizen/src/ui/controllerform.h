#ifndef CONTROLLERFORM_H
#define CONTROLLERFORM_H

#include <QWidget>

#include "hardwarekey.h"

class ControllerForm
{
    Q_ENUMS(ConImgType)

public:
    ControllerForm(QString name);
    ~ControllerForm();

    QString name;
    QImage conImg[2];
    QList<HardwareKey *> keyList;

    enum ConImgType {
        normal = 0,
        pressed = 1
    };
};

#endif // CONTROLLERFORM_H
