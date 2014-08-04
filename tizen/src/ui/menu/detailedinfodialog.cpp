#include <QtWidgets>

#include "detailedinfodialog.h"
#include "mainwindow.h"

DetailedInfoDialog::DetailedInfoDialog(QWidget *parent) :
    QDialog(parent)
{
    MainWindow *win = ((MainWindow *)this->parent());

    setWindowTitle("Detailed Info - " + win->uiInfo->vmName);

    /* VM information table */
    QTableWidget *info = new QTableWidget(this);
    info->setRowCount(13);
    info->setColumnCount(2);
    info->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QStringList header;
    header << "Feature" << "Value";
    info->setHorizontalHeaderLabels(header);
    info->verticalHeader()->hide();

    /* table items */
    // TODO:
    QTableWidgetItem *item = new QTableWidgetItem("VM Name");
    info->setItem(0, 0, item);
    item = new QTableWidgetItem(win->uiInfo->vmName);
    info->setItem(0, 1, item);

    item = new QTableWidgetItem("Skin name");
    info->setItem(1, 0, item);
    item = new QTableWidgetItem(win->uiInfo->skinName);
    info->setItem(1, 1, item);

    item = new QTableWidgetItem("CPU");
    info->setItem(2, 0, item);
    item = new QTableWidgetItem("x86");
    info->setItem(2, 1, item);

    item = new QTableWidgetItem("Ram Size");
    info->setItem(3, 0, item);

    item = new QTableWidgetItem("Display Resolution");
    info->setItem(4, 0, item);
    item = new QTableWidgetItem(QString::number(win->uiInfo->resolution.width())
        + "x" + QString::number(win->uiInfo->resolution.height()));
    info->setItem(4, 1, item);

    item = new QTableWidgetItem("Display Density");
    info->setItem(5, 0, item);

    item = new QTableWidgetItem("File Sharing");
    info->setItem(6, 0, item);

    item = new QTableWidgetItem("File Shared Path");
    info->setItem(7, 0, item);

    item = new QTableWidgetItem("CPU Virtualization");
    info->setItem(8, 0, item);

    item = new QTableWidgetItem("GPU Virtualization");
    info->setItem(9, 0, item);

    item = new QTableWidgetItem("Image Path");
    info->setItem(10, 0, item);

    item = new QTableWidgetItem("Log Path");
    info->setItem(11, 0, item);

    /* OK button */
    QPushButton *okBtn = new QPushButton("OK", this);
    connect(okBtn, SIGNAL(clicked()), this, SLOT(close()));

    /* okBtn->setStyleSheet("color: blue;"
                        "background-color: yellow;"
                        "selection-color: yellow;"
                        "selection-background-color: blue;"
                        "border-style: outset;"
                        "border-width: 2px;"
                        "border-radius: 10px;"
                        "border-color: beige;"
                        "padding: 1px;"); */

    /* layout */
    QGridLayout *layout = new QGridLayout(this);
    layout->addWidget(info, 0, 0);
    layout->addWidget(okBtn, 1, 0);
    setLayout(layout);
}

void DetailedInfoDialog::showEvent(QShowEvent *event)
{
    Q_UNUSED(event)

    QWidget *parent = ((QWidget *)this->parent());
    move(parent->geometry().center().x() - (geometry().size().width() / 2),
         parent->geometry().center().y() - (geometry().size().height() / 2));
}

DetailedInfoDialog::~DetailedInfoDialog()
{
    qDebug("destroy detailed info dialog");
}
