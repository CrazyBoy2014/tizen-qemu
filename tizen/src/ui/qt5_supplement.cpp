/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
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

#include <QApplication>
#include <QOpenGLContext>

#include "qt5_supplement.h"
#include "propertykeyword.h"
#include "mainwindow.h"
#include "layout/hardwarekey.h"
#include "xmllayoutparser.h"
#include "uiutil.h"
#include "resource/ui_strings.h"
#include "displaybase.h"

extern "C" {
#include "emul_state.h"
#include "emulator_options.h"

int qemu_get_thread_id(void);
bool is_display_off(void);
}

//using namespace std;
void qMessageOutput(QtMsgType, const QMessageLogContext &, const QString &);
void loadMainFormFromXML(QString, UiInformation *);
void loadConFormFromXML(QFile *, UiInformation *);

bool qt5IsOnscreen;
QApplication *qt5App = NULL;
QOpenGLContext *qt5GLContext;
bool isForceLegacy;

static int argc = 0;
static char *argv[0];

#define MAX_DPY_BLANK_FRAME_CNT 10
static unsigned int dpy_blank_cnt;

static void *captureRequestListener;
static void (*captureRequestHandler)(void *);

static MainWindow *mainwindow;
static UiInformation *uiInfo;

class ConFile {
public:
    QFile *formFile;
    int priority;
};

#ifdef CONFIG_WIN32
class EventFilter : public QAbstractNativeEventFilter
{
public:
    virtual bool nativeEventFilter(const QByteArray &eventType, void *message, long *res) Q_DECL_OVERRIDE;
};

EventFilter *eventFilter = NULL;

bool EventFilter::nativeEventFilter(const QByteArray &eventType, void *message, long *res)
{
    if (eventType == "windows_generic_MSG") {
        MSG *msg = static_cast<MSG *>(message);
        if (msg->message == WM_ERASEBKGND) {
            qt5_graphic_hw_invalidate();
        }
    }

    return false;
}
#endif

const char *qt5_get_version(void)
{
    return qVersion();
}

static void qt5_gui_init(void)
{
    QCoreApplication::setApplicationName(EMULATOR_TITLE);

    qDebug() << "* Qt version (compile time):" << QT_VERSION_STR;
    qDebug() << "* Qt version (runtime):" << qVersion();
    qDebug() << "* working path:" << QDir::currentPath();
    qDebug() << "* binary path:" << QCoreApplication::applicationDirPath();

    uiInfo = new UiInformation();

    /* parameter parsing */
    // TODO:

    uiInfo->setVmName(QString(QString::fromLocal8Bit(get_vm_name())).trimmed());
    qDebug() << "VM name:" <<  uiInfo->getVmName();

    uiInfo->setResolution(QSize(
        get_display_resolution_width(), get_display_resolution_height()));
    uiInfo->setBasePort(get_vm_base_port());
    qDebug() << "VM base port:" <<  uiInfo->getBasePort();

    uiInfo->setVmDataPath(QDir(
        QString::fromLocal8Bit(get_vm_data_path())).canonicalPath());
    qDebug() << "VM path:" <<  uiInfo->getVmDataPath();

    uiInfo->setSkinPath(QDir::toNativeSeparators(
        QString::fromLocal8Bit(get_emul_skin_path())));
    qDebug() << "skin path:" <<  uiInfo->getSkinPath();

    /* read skin information */
    QSettings skinInfo(uiInfo->getSkinPath() +
        QDir::separator() + LAYOUT_SKIN_INFO_FILE, QSettings::IniFormat);
    QString skinName = skinInfo.value(SKIN_PROPERTY_NAME).toString();
    if (skinName.isEmpty() == true) {
        skinName = GENERIC_TEXT_UNDEFINED;
    }
    uiInfo->setSkinName(skinName);

    /* open most recently used data information file */
    QFile::remove(uiInfo->getVmDataPath() +
        QDir::separator() + GUI_PROPERTIES_FILE + ".lock");
    const QSettings mruInfo(uiInfo->getVmDataPath() +
        QDir::separator() + GUI_PROPERTIES_FILE, QSettings::IniFormat);

    /* XML layout */
    /* load main form */
    loadMainFormFromXML(uiInfo->getSkinPath() +
        QDir::separator() + LAYOUT_FORM_FILE_NAME, uiInfo);

    /* load controller forms */
    QDir skinDir(uiInfo->getSkinPath() +
        QDir::separator() + LAYOUT_CON_FORM_SUBPATH);
    QFileInfoList entries = skinDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);

    if (entries.isEmpty() == false) {
        /* sort by priority */
        QList<ConFile *> conFileList;

        for (int i = 0; i < entries.size(); i++) {
            ConFile *conFile = new ConFile();

            QString conPath = entries.at(i).filePath() + QDir::separator();
            conFile->formFile = new QFile(conPath + LAYOUT_FORM_FILE_NAME);
            QSettings conInfo(conPath + LAYOUT_SKIN_INFO_FILE, QSettings::IniFormat);
            conFile->priority = conInfo.value("priority").toInt();

            int j = 0;
            for ( ; j < conFileList.size(); j++) {
                if (conFileList.at(j)->priority > conFile->priority) {
                    break;
                }
            }
            conFileList.insert(j, conFile);
        }

        /* loading */
        for (int i = 0; i < conFileList.size(); i++) {
            loadConFormFromXML(conFileList.at(i)->formFile, uiInfo);
            delete conFileList.at(i)->formFile;
            delete conFileList.at(i);
        }
    }

    /* default scale */
    int scale = mruInfo.value(SKIN_PROPERTY_WINDOW_SCALE).toInt();
    qDebug("previous scale value is %d", scale);

    if (scale <= 0) {
        scale = 100;

        MenuItem *item = NULL;
        for (int i = 0; i < uiInfo->getMenuList().count(); i++) {
            item = uiInfo->getMenuList().at(i);
            if (item->getType() == MenuItemType::scaleItem) {
                ScaleMenuItem *scaleItem = (ScaleMenuItem *)item;
                if (scaleItem->getDefaultScaleFactor() > 0) {
                    scale = scaleItem->getDefaultScaleFactor();
                }
            }
        }
    }
    uiInfo->getUiState()->setScalePct(scale);
    qDebug("default scale value is %d", uiInfo->getUiState()->getScalePct());

    /* GUI */
    qDebug("start!");

    mainwindow = new MainWindow(uiInfo, qt5IsOnscreen);
    mainwindow->setCaptureRequestHandler(captureRequestListener, captureRequestHandler);

    /* position */
    int xx = 0;
    int yy = 0;

    const char *winPosOpt = get_variable("window_position");
    if (winPosOpt != NULL) {
        qDebug("window_position option was found");

        char *endptr = NULL;
        xx = (int)g_ascii_strtoll(winPosOpt, &endptr, 10);
        yy = (int)g_ascii_strtoll(++endptr, &endptr, 10);
    } else {
        const int defaultPos = 80;

        if (mruInfo.contains(SKIN_PROPERTY_WINDOW_X) == true &&
            mruInfo.contains(SKIN_PROPERTY_WINDOW_Y) == true) {
            xx = mruInfo.value(SKIN_PROPERTY_WINDOW_X, defaultPos).toInt();
            yy = mruInfo.value(SKIN_PROPERTY_WINDOW_Y, defaultPos).toInt();
        } else {
            /* differential position for each VM */
            xx = yy = defaultPos + (uiInfo->getBasePort() % 100);
        }
    }

    mainwindow->calibratedMove(xx, yy);

    /* z-order */
    bool onTop = mruInfo.value(SKIN_PROPERTY_WINDOW_TOPMOST).toBool();
    if (onTop == true) {
        mainwindow->setTopMost(true);
    }

    /* controller */
    const int defaultDockPos = Qt::AlignRight | Qt::AlignCenter;
    mainwindow->getUiState()->getConState()->setRecentlyDockPos(defaultDockPos);

    int conIndex = mruInfo.value(SKIN_PROPERTY_CONTROLLER_INDEX).toInt();
    if (conIndex >= 0 && conIndex < uiInfo->getConFormList().count()) {
        int conDockPos = mruInfo.value(SKIN_PROPERTY_CONTROLLER_DOCK).toInt();
        if (conDockPos <= 0) {
            conDockPos = defaultDockPos;
        }

        mainwindow->openController(conIndex, conDockPos);
    }

    mainwindow->show();

#ifdef CONFIG_WIN32
    /* W/A: Sometimes, QGrahpicsItem's update() does not work with QGLWidget
     * on Windows Aero theme. We need to indirectly repaint the items
     * through these lines. */
    const QSize viewSize = uiInfo->getUiSize();
    mainwindow->getMainView()->resize(viewSize / 2);
    mainwindow->getMainView()->resize(viewSize);
#endif
}

void qt5_destroy()
{
    qDebug("qt5 destroy");

    /* write most recently used data information */
    QString mruPath(
        uiInfo->getVmDataPath() + QDir::separator() + GUI_PROPERTIES_FILE);
    qDebug() << "save MRU data:" << mruPath;

    QSettings mruInfo(mruPath, QSettings::IniFormat);
    mruInfo.setValue(SKIN_PROPERTY_WINDOW_X, mainwindow->pos().x());
    mruInfo.setValue(SKIN_PROPERTY_WINDOW_Y, mainwindow->pos().y());
    mruInfo.setValue(SKIN_PROPERTY_WINDOW_SCALE,
        uiInfo->getUiState()->getScalePct());
    mruInfo.setValue(SKIN_PROPERTY_WINDOW_TOPMOST,
        uiInfo->getUiState()->isOnTop());
    mruInfo.setValue(SKIN_PROPERTY_CONTROLLER_INDEX,
        uiInfo->getUiState()->getConState()->getConFormIndex());

    DockingController *con = uiInfo->getUiState()->getConState()->getDockingCon();
    if (con != NULL) {
        mruInfo.setValue(SKIN_PROPERTY_CONTROLLER_DOCK, con->getDockPos());
    } else {
        mruInfo.setValue(SKIN_PROPERTY_CONTROLLER_DOCK, 0);
    }

    mruInfo.sync();

    /* clean up */
#ifdef CONFIG_WIN32
    delete eventFilter;
#endif
    qt5App->flush();

    mainwindow->closeController();

    qt5App->processEvents(QEventLoop::ExcludeUserInputEvents);
    qt5App->quit();

    delete mainwindow; /* All child widgets will be deleted automatically
    in accordance with parent-child chain. */
    mainwindow = NULL;
    delete qt5App;
    qt5App = NULL;
    delete uiInfo;
    uiInfo = NULL;
}

void qt5_set_force_legacy(bool isLegacy)
{
    isForceLegacy = isLegacy;
}

void qt5_early_prepare(bool isOnscreen)
{
    qt5IsOnscreen = isOnscreen;

    Q_INIT_RESOURCE(resource);

#ifdef CONFIG_LINUX
    /* QGLWidget threading: Note that under X11 it is necessary to set the
     * Qt::AA_X11InitThreads application attribute to make the X11 library
     * and GLX calls thread safe, otherwise the above scenarios will fail. */

    /* Calls XInitThreads() as part of the QApplication construction in order
     * to make Xlib calls thread-safe. This attribute must be set before
     * QApplication is constructed. */
    QCoreApplication::setAttribute(Qt::AA_X11InitThreads);
#endif
    if (qt5IsOnscreen) {
        QCoreApplication::setAttribute(Qt::AA_UseDesktopOpenGL);
        QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);

        QSurfaceFormat sfcFormat;
        sfcFormat.setRedBufferSize(8);
        sfcFormat.setGreenBufferSize(8);
        sfcFormat.setBlueBufferSize(8);
        sfcFormat.setAlphaBufferSize(8);
        sfcFormat.setDepthBufferSize(24);
        sfcFormat.setStencilBufferSize(8);
#ifdef CONFIG_DARWIN
        // The default OpenGL version for QSurfaceFormat is 2.0.
        if (!isForceLegacy) {
            sfcFormat.setMajorVersion(3);
            sfcFormat.setMinorVersion(2);
            sfcFormat.setProfile(QSurfaceFormat::CoreProfile);
        }
#else
        sfcFormat.setMajorVersion(3);
        sfcFormat.setMinorVersion(1);
#endif
        QSurfaceFormat::setDefaultFormat(sfcFormat);
    }

    qt5App = new QApplication(argc, argv);

    /* add the path in the application's main() function, right after the
     * QApplication object is created */
    qt5App->addLibraryPath(QDir::currentPath()); //TODO: consider a symbolic link

    qInstallMessageHandler(qMessageOutput);

    qDebug() << "* Qt plugin library path:" << QCoreApplication::libraryPaths();

#ifdef CONFIG_WIN32
    eventFilter = new EventFilter();
    qt5App->installNativeEventFilter(eventFilter);
#endif
    if (qt5IsOnscreen) {
        qt5GLContext = QOpenGLContext::globalShareContext();
    }
}

void qt5_prepare(void)
{
    qt5_gui_init();
}

void qt5_update_internal(void *data, int width, int height)
{
    QImage image((uchar *)data, width, height, QImage::Format_RGB32);

    mainwindow->getScreenWidget()->setPixmap(
        QPixmap::fromImage(image.transformed(
            mainwindow->getDisplayMatrix(), Qt::SmoothTransformation)));
}

void qt5_switch_internal(void)
{
    /* do nothing */
}

void qt5_refresh_internal(void)
{
    qt5App->processEvents();

    DisplayBase *display = mainwindow->getDisplay();
    if (display && display->isOffGuideReady() == true) {
        if (is_display_off() == true) {
            /* show guide image for display off
               only if Move function is not active */
            if (display->isOffGuideShown() == false) {
                if (dpy_blank_cnt > MAX_DPY_BLANK_FRAME_CNT) {
                    if (display->isMovingMode() == false) {
                        display->showOffGuideImg();
                    }
                    dpy_blank_cnt = 0;
                } else {
                    dpy_blank_cnt++;
                }
            }
        } else {
            if (display->isOffGuideShown() == true) {
                display->hideOffGuideImg();
            }

            dpy_blank_cnt = 0;
        }
    }
}

void qt5_register_capture_request_listener(void *listener, void (*handler)(void *))
{
    if (mainwindow) {
        mainwindow->setCaptureRequestHandler(listener, handler);
    }

    captureRequestListener = listener;
    captureRequestHandler = handler;
}

void qt5_unregister_capture_request_listener(void *listener)
{
    if (mainwindow) {
        mainwindow->unsetCaptureRequestHandler(listener);
    }

    captureRequestListener = NULL;
    captureRequestHandler = NULL;
}

void qt5_process_captured(bool captured, void *pixels, int width, int height)
{
    if (mainwindow) {
        mainwindow->processCaptured(captured, pixels, width, height);
    }
}

void qt5_update_texture(unsigned int tex_id)
{
    if (mainwindow) {
        mainwindow->updateTexture(tex_id);
    }
}

void qMessageOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    QByteArray localMsg = msg.toLocal8Bit();
    QByteArray dateMsg = QDateTime::currentDateTime().toString("hh:mm:ss.zzz").toLocal8Bit();

    QString path = context.file;
    QByteArray fname = NULL;
    int posFname = path.lastIndexOf('/') + 1;
    int posDot = path.lastIndexOf('.');

    if (( posFname != 0 ) && ( posDot != -1)) {
        int fnameLen = path.length() - posFname;
        path = path.right(fnameLen);
        fnameLen = posDot - posFname;
        path.truncate(fnameLen);
    }
    fname = path.toLocal8Bit();

    switch (type) {
    case QtDebugMsg:
        fprintf(stdout, "%s|%5d|I|%10.10s|%4u|%s\n", dateMsg.constData(),
                qemu_get_thread_id(), fname.trimmed().constData(), context.line,
                localMsg.trimmed().constData());
        break;
    case QtWarningMsg:
        fprintf(stdout, "%s|%5d|W|%10.10s|%4u|%s\n", dateMsg.constData(),
                qemu_get_thread_id(), fname.trimmed().constData(), context.line,
                localMsg.trimmed().constData());
        break;
    case QtCriticalMsg:
        fprintf(stderr, "%s|%5d|S|%10.10s|%4u|%s\n", dateMsg.constData(),
                qemu_get_thread_id(), fname.trimmed().constData(), context.line,
                localMsg.trimmed().constData());
        break;
    case QtFatalMsg:
        fprintf(stderr, "%s|%5d|S|%10.10s|%4u|%s\n", dateMsg.constData(),
                qemu_get_thread_id(), fname.trimmed().constData(), context.line,
                localMsg.trimmed().constData());
        {
            QString err;
            QMessageBox::critical(0, EMULATOR_TITLE,
                                  QString(MSG_INTERNAL_ERR) +
                                  err.sprintf("%s", (localMsg.trimmed()).constData()) +
                                  MSG_EMULATOR_EXIT);
        }

        abort();
    default:
        qFatal("invalid message type");
        break;
    }
}

void loadMainFormFromXML(QString xmlPath, UiInformation *uiInfo/* out */)
{
    QFile file(xmlPath);

    if (file.exists() == false ||
        file.open(QIODevice::ReadOnly | QIODevice::Text) == false) {
        qFatal("Failed to load the emulator skin. %s%s", MSG_CHECK_PATH,
            qPrintable(xmlPath));
        return;
    }

    qDebug("main form is loaded from %s", qPrintable(file.fileName()));

    /* read xml */
    QXmlStreamReader xml(&file);

    /* parse xml */
    QFileInfo fileInfo(xmlPath);
    XmlLayoutParser parser(fileInfo.absolutePath(), uiInfo);
    QString version = parser.parseEmulatorUI(xml);
    qDebug() << "* main layout version:" << version;

    const bool hasError = xml.hasError();
    xml.clear();
    file.close();

    if (hasError == true) {
        qFatal("%s %s%s", MSG_INVALID_XML_FORMAT, MSG_CHECK_PATH,
            qPrintable(xmlPath));
        return;
    }
}

void loadConFormFromXML(QFile *file, UiInformation *uiInfo/* out */)
{
    if (file->exists() == false ||
        file->open(QIODevice::ReadOnly | QIODevice::Text) == false) {
        qWarning() << "Failed to load the controller skin:" <<
            file->fileName();
        return;
    }

    qDebug("controller form is loaded from %s", qPrintable(file->fileName()));

    /* read xml */
    QXmlStreamReader xml(file);

    /* parse xml */
    QFileInfo fileInfo(*file);
    XmlLayoutParser parser(fileInfo.absolutePath(), uiInfo);
    QString version = parser.parseControllerUI(xml);
    qDebug() << "* con layout version:" << version;

    const bool hasError = xml.hasError();
    xml.clear();
    file->close();

    if (hasError == true) {
        qFatal("%s %s%s", MSG_INVALID_XML_FORMAT, MSG_CHECK_PATH,
            qPrintable(fileInfo.absoluteFilePath()));
        return;
    }
}
