#include "controllerlayout.h"

ControllerLayout::ControllerLayout(QString name)
{
    this->name = name;
}

ControllerLayout::~ControllerLayout()
{
    qDebug("destroy con layout");
}
