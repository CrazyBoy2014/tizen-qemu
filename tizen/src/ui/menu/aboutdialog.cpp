#include "aboutdialog.h"
#include "build_info.h"

#define SDK_NAME "Tizen SDK"
#define URL_TIZEN_ORG "<a href=\"https://developer.tizen.org\">https://developer.tizen.org</a>";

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
    upsideLayout->setSpacing(0);

    QLabel *imageLabel = new QLabel(this);
    imageLabel->setPixmap(QPixmap(":about.png"));
    upsideLayout->addWidget(imageLabel);

    QSettings sdkVersion("../../../sdk.version", QSettings::IniFormat);
    QString version = sdkVersion.value("TIZEN_SDK_VERSION").toString();
    if (version.isEmpty() == true) {
        qWarning("failed to load SDK version");
        version = "Undefined";
    }

    QString SnapshotName = "Undefined";
    QFile file("../../../install-manager/installmanager.conf");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text) == true) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            QString line = in.readLine();
            if (line.startsWith("Snapshot-Path", Qt::CaseInsensitive) == true) {
                QStringList snapshotPath = line.split(":", QString::SkipEmptyParts)[1].split("/");
                SnapshotName = snapshotPath.last().trimmed();
                qDebug() << "Snapshot Name :" << SnapshotName;
            }
        }

        file.close();
    } else {
        qWarning("failed to load snapshot name");
    }

    QString aboutText = QString(SDK_NAME) + "<p>"
        + "Version : " + version + "<br>"
        + "Build Date : " + QString(build_date) + "<br>"
        + "SDK Snapshot Name : " + SnapshotName + "<p><br>"
        + "Visit " + URL_TIZEN_ORG;

    QLabel *textLabel = new QLabel(this);
    textLabel->setStyleSheet("background-color: white");
    textLabel->setTextFormat(Qt::RichText);
    //textLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    textLabel->setOpenExternalLinks(true);
    textLabel->setMargin(10);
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
