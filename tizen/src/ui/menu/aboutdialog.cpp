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
#include "resource/ui_strings.h"
#include "build_info.h"
#include "mainwindow.h"
#include "emul_state.h"

AboutDialog::AboutDialog(QWidget *parent) :
    QDialog(parent, Qt::Dialog | Qt::WindowStaysOnTopHint)
{
    setWindowTitle(ABOUT_TITLE);

    // remove ? button
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    QVBoxLayout *baseLayout = new QVBoxLayout(this);
    baseLayout->setMargin(0);
    baseLayout->setSpacing(5);

    /* upside */
    QHBoxLayout *upsideLayout = new QHBoxLayout();
    upsideLayout->setMargin(0);
    upsideLayout->setSpacing(0);

    QLabel *imageLabel = new QLabel(this);
    QString sdkImagePath = QDir(QCoreApplication::applicationDirPath() +
        QDir::separator() + SDK_EMULATOR_IMAGES_PATH + SDK_ABOUT_IMAGE_FILE).absolutePath();
    QPixmap sdkImage(sdkImagePath);
    if (sdkImage.isNull() == false) {
        imageLabel->setPixmap(sdkImage);
    } else {
        qWarning() << "failed to load image from" << sdkImagePath;
    }
    upsideLayout->addWidget(imageLabel);

    /* Emulator platform version*/
    QString platformVersion = QString(get_platform_version()).section('-', 1).trimmed();

    /* SDK version */
    QString versionFilePath = QDir(QCoreApplication::applicationDirPath() +
        QDir::separator() + SDK_ROOT_PATH + SDK_VERSION_FILE).absolutePath();
    QSettings versionFile(versionFilePath, QSettings::IniFormat);
    QString sdkVer = versionFile.value(SDK_VERSION_FILE_KEY).toString();
    if (sdkVer.isEmpty() == true) {
        qWarning() << "failed to load SDK version file from" << versionFilePath;
        sdkVer = GENERIC_TEXT_UNDEFINED;
    }

    /* Package version */
    QString pkgVer = QString(pkginfo_version).section(':', 1);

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

    QString aboutText =
        "<b>" + QString(EMULATOR_TITLE) + " for " +  platformVersion + "</b><p>" +
        ABOUT_SDK_VERSION_TEXT + " : " + sdkVer + "<br>" +
        ABOUT_PKG_VERSION_TEXT + " : " + pkgVer + "<br>" +
        /* "Snapshot : " + SnapshotName + "<br>" + */
        ABOUT_BUILD_DATE_TEXT + " : " + QString(build_date) + "<p><br>" +
        ABOUT_VISIT_TEXT + " <a href=\"" + SDK_OFFICIAL_URL + "\">" +
        SDK_OFFICIAL_URL + "</a>";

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

    setFixedSize(size());

    QWidget *win = parentWidget();
    move(win->geometry().center().x() - (geometry().size().width() / 2),
        win->geometry().center().y() - (geometry().size().height() / 2));
}

AboutDialog::~AboutDialog()
{
    qDebug("destroy about dialog");
}
