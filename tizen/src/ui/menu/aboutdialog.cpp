#include "aboutdialog.h"

#define SDK_NAME "Tizen SDK"
#define URL_TIZEN_ORG "https://developer.tizen.org";

AboutDialog::AboutDialog(QWidget *parent) :
    QDialog(parent)
{
    setWindowTitle("About Emulator");

    QVBoxLayout *baseLayout = new QVBoxLayout(this);
    baseLayout->setMargin(0);
    baseLayout->setSpacing(5);

    /* upside */
    QHBoxLayout *upsideLayout = new QHBoxLayout();
    upsideLayout->setMargin(0);
    upsideLayout->setSpacing(5);

    QLabel *imageLabel = new QLabel(this);
    imageLabel->setPixmap(QPixmap(":about.png"));
    upsideLayout->addWidget(imageLabel);

    QSettings *sdkVersion = new QSettings("../../../sdk.version", QSettings::IniFormat);
    QString version = sdkVersion->value("TIZEN_SDK_VERSION").toString();
    if (version.isEmpty() == true) {
        version = "Undefined";
    }

    QString aboutText = QString(SDK_NAME) + "\n\n"
        + "Version : " + version + '\n'
        + "Build ID : " + '\n' //TODO:
        + "SDK Snapshot Name : " + '\n' //TODO:
        + "\n\nVisit " + URL_TIZEN_ORG;

    QLabel *textLabel = new QLabel(this);
    textLabel->setStyleSheet("background-color: white");
    textLabel->setText(aboutText);
    upsideLayout->addWidget(textLabel);

    baseLayout->addLayout(upsideLayout);

    /* downside */
    QHBoxLayout *downsideLayout = new QHBoxLayout();
    downsideLayout->setAlignment(Qt::AlignRight);
    downsideLayout->setMargin(10);

    QPushButton *okBtn = new QPushButton("OK", this);
    connect(okBtn, SIGNAL(clicked()), this, SLOT(close()));
    downsideLayout->addWidget(okBtn);

    baseLayout->addLayout(downsideLayout);
}

void AboutDialog::showEvent(QShowEvent *event)
{
    Q_UNUSED(event)

    QWidget *win = ((QWidget *)this->parent());
    move(win->geometry().center().x() - (geometry().size().width() / 2),
        win->geometry().center().y() - (geometry().size().height() / 2));
}

AboutDialog::~AboutDialog()
{
    qDebug("destroy about dialog");
}
