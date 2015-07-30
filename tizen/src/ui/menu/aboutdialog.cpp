/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * Sangho Park <sangho1206.park@samsung.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#include "aboutdialog.h"
#include "resource/maru_strings.h"
#include "build_info.h"

#define SDK_NAME "Tizen SDK"
#define SDK_VERSION_FILE_KEY "TIZEN_SDK_VERSION"
#define URL_TIZEN_ORG "<a href=\"https://developer.tizen.org\">https://developer.tizen.org</a>";

AboutDialog::AboutDialog(QWidget *parent) :
    QDialog(parent, Qt::WindowTitleHint | Qt::WindowCloseButtonHint | Qt::WindowStaysOnTopHint)
{
    setWindowTitle(ABOUT_TITLE);

    QVBoxLayout *baseLayout = new QVBoxLayout(this);
    baseLayout->setMargin(0);
    baseLayout->setSpacing(5);

    /* upside */
    QHBoxLayout *upsideLayout = new QHBoxLayout();
    upsideLayout->setMargin(0);
    upsideLayout->setSpacing(0);

    QLabel *imageLabel = new QLabel(this);
    imageLabel->setPixmap(QPixmap(
        QString(SDK_EMULATOR_IMAGES_PATH) + QString(SDK_ABOUT_IMAGE_FILE)));
    upsideLayout->addWidget(imageLabel);

    QSettings sdkVersion(
        QString(SDK_ROOT_PATH) + QString(SDK_VERSION_FILE), QSettings::IniFormat);
    QString version = sdkVersion.value(SDK_VERSION_FILE_KEY).toString();
    if (version.isEmpty() == true) {
        qWarning("failed to load SDK version");
        version = "Undefined";
    }

    /*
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
    */

    QString aboutText = QString(SDK_NAME) + "<p>"
        + ABOUT_VERSION_TEXT + " : " + version + "<br>"
        /* + "Snapshot : " + SnapshotName + "<br>" */
        + ABOUT_BUILD_DATE_TEXT + " : " + QString(build_date) + "<p><br>"
        + ABOUT_VISIT_TEXT + " " + URL_TIZEN_ORG;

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

/* override */
void AboutDialog::showEvent(QShowEvent *event)
{
    Q_UNUSED(event)

    QWidget *win = parentWidget();
    move(win->geometry().center().x() - (geometry().size().width() / 2),
        win->geometry().center().y() - (geometry().size().height() / 2));
}

AboutDialog::~AboutDialog()
{
    qDebug("destroy about dialog");
}
