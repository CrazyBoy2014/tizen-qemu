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

#include <memory>
#include <vector>

#include <QApplication>
#include <QOpenGLContext>

#include "qt5_supplement.h"
#include "displayglwidget.h"
#include "propertykeyword.h"
#include "mainwindow.h"
#include "layout/hardwarekey.h"
#include "xmllayoutparser.h"
#include "uiutil.h"
#include "resource/ui_strings.h"
#include "displaybase.h"

// TODO: Figure out the compilation
extern int display_opengl;

#include "util/new_debug_ch.h"
// XXX: all modules in ui/* are controlled by channel name "qt5_ui"
DECLARE_DEBUG_CHANNEL(qt5_ui);

extern "C" {
#include "emul_state.h"
#include "emulator_options.h"

int qemu_get_thread_id(void);
bool is_display_off(void);
}

//using namespace std;
maru_display_type display_type;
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

static void loadMainFormFromXML(QString xmlPath, UiInformation *uiInfo/* out */)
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

static void loadConFormFromXML(QFile *file, UiInformation *uiInfo/* out */)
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

static void qMessageOutput(QtMsgType type, const QMessageLogContext &context,
        const QString &msg)
{
    char typeChar = '\0';

    switch (type) {
    case QtDebugMsg:
        if (!IS_TRACE_ON) {
            // if TRACE if off, we have nothing to do.
            return;
        }
        typeChar = 'T';
        break;
    case QtInfoMsg:
        typeChar = 'I';
        break;
    case QtWarningMsg:
        typeChar = 'W';
        break;
    case QtCriticalMsg:
    case QtFatalMsg:
        typeChar = 'S';
        break;
    default:
        qFatal("invalid message type");
        break;
    }

    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    QString path = QFileInfo(context.file).completeBaseName();
    path.truncate(10);

    // XXX: it is hard to use DEBUGCH for c++ modules, so we are printing
    // logs now.
    QTextStream out(stdout);
    out.setFieldAlignment(QTextStream::AlignRight);
    out << qSetFieldWidth(12) << timestamp;
    out << qSetFieldWidth(1) << "|";
    out << qSetFieldWidth(5) << qemu_get_thread_id();
    out << qSetFieldWidth(1) << "|";
    out << qSetFieldWidth(1) << typeChar;
    out << qSetFieldWidth(1) << "|";
    out << qSetFieldWidth(10) << path;
    out << qSetFieldWidth(1) << "|";
    out << qSetFieldWidth(4) << context.line;
    out << qSetFieldWidth(1) << "|";
    out << qSetFieldWidth(0) << msg;
    out << qSetFieldWidth(0) << endl;

    if (type == QtCriticalMsg || type == QtFatalMsg) {
        QMessageBox::critical(0, EMULATOR_TITLE,
                QString(MSG_INTERNAL_ERR) + msg +
                MSG_EMULATOR_EXIT);

        abort();
    }
}

const char *qt5_get_version(void)
{
    return qVersion();
}

static void qt5_gui_init(void)
{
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

    mainwindow = new MainWindow(uiInfo, display_type);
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
    const int defaultDockPos = Qt::AlignRight | Qt::AlignTop;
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

void qt5_early_prepare(enum maru_display_type _display_type)
{
    display_type = _display_type;
#ifdef CONFIG_OPENGL
    display_opengl = display_type == MARU_DISPLAY_TYPE_GL;
#endif

    Q_INIT_RESOURCE(resource);

#ifdef CONFIG_DARWIN
    if (display_type == MARU_DISPLAY_TYPE_ONSCREEN || display_type == MARU_DISPLAY_TYPE_GL) {
#else
    if (display_type == MARU_DISPLAY_TYPE_ONSCREEN) {
#endif
        QCoreApplication::setAttribute(Qt::AA_UseDesktopOpenGL);
        QCoreApplication::setAttribute(Qt::AA_ShareOpenGLContexts);

        QSurfaceFormat sfcFormat;
        sfcFormat.setRedBufferSize(8);
        sfcFormat.setGreenBufferSize(8);
        sfcFormat.setBlueBufferSize(8);
        sfcFormat.setAlphaBufferSize(8);
        sfcFormat.setDepthBufferSize(24);
        sfcFormat.setStencilBufferSize(8);

        if (isForceLegacy) {
            sfcFormat.setMajorVersion(2);
            sfcFormat.setMinorVersion(1);
        } else {
            sfcFormat.setMajorVersion(3);
            sfcFormat.setMinorVersion(2);
            sfcFormat.setProfile(QSurfaceFormat::CoreProfile);
        }
        QSurfaceFormat::setDefaultFormat(sfcFormat);
    }

    qt5App = new QApplication(argc, argv);

    // add the path in the application's main() function,
    // right after the QApplication object is created.
    // TODO: consider a symbolic link
    qt5App->addLibraryPath(QDir::currentPath());

    qInstallMessageHandler(qMessageOutput);
#ifdef CONFIG_WIN32
    eventFilter = new EventFilter();
    qt5App->installNativeEventFilter(eventFilter);
#endif
    if (display_type == MARU_DISPLAY_TYPE_ONSCREEN) {
        qt5GLContext = QOpenGLContext::globalShareContext();
        qDebug("* Qt global share context: OpenGL %d.%d(Profile:%d)",
               qt5GLContext->format().majorVersion(),
               qt5GLContext->format().minorVersion(),
               qt5GLContext->format().profile());

// There are 2 issues:
// With some Radeon GPU, the Qt5 library makes error with glCreateShader,
// compilation error like below in Qt5 internal implementations:
// Implicit version number 110 not supported by GL3 forward compatible context
// And the issue that happens with the force legacy.(gl_version=2).
// This code is W/A to experience,
// I do not know the exact cause and solution.(IMHO, it is a Qt's bug.)
// On Mac OS X(macOS), must explicitly usr the OpenGL version, exclude.
#ifdef CONFIG_WIN32
        if (!isForceLegacy) {
            QSurfaceFormat defFormat = QSurfaceFormat::defaultFormat();
            defFormat.setMajorVersion(2);
            defFormat.setMinorVersion(1);
            defFormat.setProfile(QSurfaceFormat::NoProfile);
            QSurfaceFormat::setDefaultFormat(defFormat);
        }
#endif
        qDebug("* Qt requested default format: OpenGL %d.%d(Profile:%d)",
               QSurfaceFormat::defaultFormat().majorVersion(),
               QSurfaceFormat::defaultFormat().minorVersion(),
               QSurfaceFormat::defaultFormat().profile());
    }
    QCoreApplication::setApplicationName(EMULATOR_TITLE);

    qInfo() << "* Qt version (compile time):" << QT_VERSION_STR;
    qInfo() << "* Qt version (runtime):" << qVersion();
    qInfo() << "* working path:" << QDir::currentPath();
    qInfo() << "* binary path:" << QCoreApplication::applicationDirPath();
    qInfo() << "* Qt plugin library path:" << QCoreApplication::libraryPaths();
}

void qt5_prepare(void)
{
    qt5_gui_init();
}

void qt5_update_internal(void *data, int width, int height)
{
    QImage image((uchar *)data, width, height, QImage::Format_ARGB32);

    mainwindow->getScreenWidget()->setPixmap(QPixmap::fromImage(
            image.convertToFormat(QImage::Format_RGB32).transformed(
            mainwindow->getDisplayTransform(), Qt::SmoothTransformation)));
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

void qt5_update_texture(void *dpy_item)
{
    if (mainwindow) {
        mainwindow->updateTexture(dpy_item);
    }
}

#ifdef CONFIG_OPENGL
#define DPY_ITEM_NO 5
static dpy_item dpy_item_pool[DPY_ITEM_NO];
static uint64_t dpy_item_gen[DPY_ITEM_NO];
static std::vector<QOpenGLContext *> context_pool;

void qt5_gl_init_items()
{
    for (int i = 0; i < DPY_ITEM_NO; ++i) {
        qemu_mutex_init(&dpy_item_pool[i].mutex);
        dpy_item_pool[i].available = true;
    }
}
// TODO: Is there a good place to put this?
/* void qt5_gl_destroy_items()
{
    for (int i = 0; i < DPY_ITEM_NO; ++i) {
        qemu_mutex_destroy(&dpy_item_pool[i].mutex);
    }
} */

uint32_t qt5_gl_refresh_internal(uint32_t tex, uint32_t width, uint32_t height, uint64_t gen, bool *should_free)
{
    uint32_t ret = tex;
    *should_free = false;

    if (mainwindow) {
        int item_id = 0;
        while (true)
        {
            auto item = &dpy_item_pool[item_id];
            qemu_mutex_lock(&item->mutex);
            bool ok = item->available;
            if (ok) {
                ret = item->tex;
                if (dpy_item_gen[item_id] != gen || /* HACK HACK HACK */ item->tex < 25) {
                    /* This tells the caller that the texture should not be used anymore.
                     * Preferably we could handle this right here, but the caller can do it
                     * conveniently and I couldn't get compilation to work. */
                    dpy_item_gen[item_id] = gen;
                    *should_free = true;
                }
                item->tex = tex;
                item->width = width;
                item->height = height;
                item->available = false;
            }
            qemu_mutex_unlock(&item->mutex);
            if (ok) {
                mainwindow->updateTexture(item);
                break;
            }
            item_id++;
            if (item_id == DPY_ITEM_NO) {
                break;
            }
        }

    }

    return ret;
}

void *qt5_gl_create_context_internal(int major, int minor)
{
#ifdef CONFIG_DARWIN
    /* It seems that there is a limit of GL contexts that can be created by a single application.
     * After exhausting it, the application segfaults even if the old contexts are deleted.
     * Therefore, we reuse contexts instead of destroying them. Note that all of the contexts
     * have the same GL version, see DisplayGLWidget::createSharedContext. */
    if (!context_pool.empty()) {
        auto ctx = context_pool.back();
        context_pool.pop_back();
        return ctx;
    }
#endif
    if (mainwindow) {
        return ((DisplayGLWidget *)mainwindow->getDisplay())->createSharedContext(major, minor);
    } else {
        return nullptr;
    }
}

void qt5_gl_destroy_context_internal(void *_ctx)
{
    auto ctx = (QOpenGLContext *)_ctx;
#ifdef CONFIG_DARWIN
    context_pool.push_back(ctx);
#else
    delete ctx;
#endif
}

int qt5_gl_make_context_current_internal(void *_ctx)
{
    auto ctx = (QOpenGLContext *)_ctx;
    if (mainwindow) {
        return ((DisplayGLWidget *)mainwindow->getDisplay())->activateSharedContext(ctx) ? 0 : -1;
    } else {
        return -1;
    }
}

void *qt5_gl_get_current_context_internal()
{
    return QOpenGLContext::currentContext();
}

void qt5_gl_display_force_redraw()
{
    if (mainwindow) {
        ((DisplayGLWidget *)mainwindow->getDisplay())->update();
    }
}
#endif
