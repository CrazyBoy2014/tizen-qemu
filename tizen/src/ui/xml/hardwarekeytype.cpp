#include "hardwarekeytype.h"

HardwareKeyType::HardwareKeyType(QObject *parent) :
    QObject(parent)
{
    /* do nothing */
}

int HardwareKeyType::keycode() const
{
    return code;
}

void HardwareKeyType::setKeycode(int keycode)
{
    code = keycode;
}

QString HardwareKeyType::tooltip() const
{
    return tip;
}

void HardwareKeyType::setTooltip(const QString &tooltip)
{
    tip = tooltip;
}

RegionType *HardwareKeyType::keyRegionType()
{
    return keyRegion;
}

void HardwareKeyType::setKeyRegionType(RegionType *keyRegion)
{
    this->keyRegion = keyRegion;
}

QRect HardwareKeyType::region()
{
    if (keyRegion == NULL) {
        return QRect(0, 0, 0, 0);
    }

    return keyRegion->region();
}
