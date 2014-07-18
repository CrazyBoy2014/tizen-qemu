#ifndef REGIONTYPE_H
#define REGIONTYPE_H

#include <QObject>
#include <QRect>

class RegionType : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int left WRITE setLeft)
    Q_PROPERTY(int top WRITE setTop)
    Q_PROPERTY(int width WRITE setWidth)
    Q_PROPERTY(int height WRITE setHeight)

public:
    explicit RegionType(QObject *parent = 0);

    void setLeft(int left);
    void setTop(int top);
    void setWidth(int width);
    void setHeight(int height);

    QRect region() const;

private:
    int x;
    int y;
    int w;
    int h;
};

#endif // REGIONTYPE_H
