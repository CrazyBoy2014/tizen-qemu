#ifndef HARDWAREKEYTYPE_H
#define HARDWAREKEYTYPE_H

#include <QObject>

#include "regiontype.h"

class HardwareKeyType : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int keycode READ keycode WRITE setKeycode)
    Q_PROPERTY(QString tooltip READ tooltip WRITE setTooltip)
    Q_PROPERTY(RegionType *keyRegionType READ keyRegionType WRITE setKeyRegionType)
    Q_CLASSINFO("DefaultProperty", "keyRegionType")

public:
    explicit HardwareKeyType(QObject *parent = 0);

    int keycode() const;
    QString tooltip() const;

    QRect region();

private:
    void setKeycode(int keycode);
    void setTooltip(const QString &tooltip);
    RegionType *keyRegionType();
    void setKeyRegionType(RegionType *regionType);

    int code;
    QString tip;
    RegionType *keyRegion;
};

#endif // HARDWAREKEYTYPE_H
