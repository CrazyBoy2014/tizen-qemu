#include "hardwarekey.h"

HardwareKey::HardwareKey(QString name, int keycode, QRect region, QString tooltip)
{
    this->name = name;
    this->keycode = keycode;
    this->region = region;
    this->tooltip = tooltip;
}

HardwareKey::~HardwareKey()
{
    qDebug("destroy HW key");
}
