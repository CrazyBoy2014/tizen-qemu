#ifndef DETAILEDINFODIALOG_H
#define DETAILEDINFODIALOG_H

#include <QDialog>

class DetailedInfoDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DetailedInfoDialog(QWidget *parent = 0);
    ~DetailedInfoDialog();

protected:
    void showEvent(QShowEvent *event);
};

#endif // DETAILEDINFODIALOG_H
