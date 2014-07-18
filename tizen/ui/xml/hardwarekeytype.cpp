#include "hardwarekeytype.h"

HardwareKeyType::HardwareKeyType(QObject *parent) :
    QObject(parent)
{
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

void HardwareKeyType::setRegionType(RegionType *regionType)
{
    this->regionType = regionType;
}

QRect HardwareKeyType::region()
{
    if (regionType == NULL) {
        return QRect(0, 0, 0, 0);
    }

    return regionType->region();
}
