#ifndef HARDWAREKEYTYPE_H
#define HARDWAREKEYTYPE_H

#include <QObject>

#include "regiontype.h"

class HardwareKeyType : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int keycode READ keycode WRITE setKeycode)
    Q_PROPERTY(QString tooltip READ tooltip WRITE setTooltip)
    Q_PROPERTY(RegionType *keyRegion WRITE setRegionType)
    Q_CLASSINFO("DefaultProperty", "keyRegion")

public:
    explicit HardwareKeyType(QObject *parent = 0);

    int keycode() const;
    void setKeycode(int keycode);
    QString tooltip() const;
    void setTooltip(const QString &tooltip);
    void setRegionType(RegionType *regionType);

    QRect region();

private:
    int code;
    QString tip;
    RegionType *regionType;
};

#endif // HARDWAREKEYTYPE_H
