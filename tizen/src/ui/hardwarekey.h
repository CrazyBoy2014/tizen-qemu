#ifndef HARDWAREKEY_H
#define HARDWAREKEY_H

#include <QWidget>

class HardwareKey
{
public:
    HardwareKey(QString name, int keycode, QRect region, QString tooltip);
    ~HardwareKey();

    QString name;
    int keycode;
    QRect region;
    QString tooltip;
};

#endif // HARDWAREKEY_H
