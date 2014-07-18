#include "aboutdialog.h"

AboutDialog::AboutDialog(QWidget *parent) :
    QDialog(parent)
{
    setWindowTitle("About Emulator");
}

void AboutDialog::showEvent(QShowEvent *event)
{
    Q_UNUSED(event)

    QWidget *parent = ((QWidget *)this->parent());
    move(parent->geometry().center().x() - (geometry().size().width() / 2),
         parent->geometry().center().y() - (geometry().size().height() / 2));
}

AboutDialog::~AboutDialog()
{
    qDebug("destroy about dialog");
}
