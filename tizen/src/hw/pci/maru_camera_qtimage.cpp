/*
 * Qt5 module for the virtual camera
 *
 * Copyright (c) 2015 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 * Jinhyung Jo <jinhyung.jo@samsung.com>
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
 * MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 * with Qt5 QImage class
 */

#include <QFileInfo>
#include <QDirIterator>
#include <QImageReader>
#include "maru_camera_image.h"
#include "ui/qemu-pixman.h"

// Internal classes
// TODO: Add debug info and logs

// video test colors
enum pim_color {
    COLOR_WHITE = 0,
    COLOR_YELLOW,
    COLOR_CYAN,
    COLOR_GREEN,
    COLOR_MAGENTA,
    COLOR_RED,
    COLOR_BLUE,
    COLOR_BLACK,
    COLOR_GRAY19,
    COLOR_GRAY7,
    COLOR_MAX
};

static const pixman_color_t colors[] = {
    // WHITE
    { .red = 0xFF << 8,
      .green = 0xFF << 8,
      .blue = 0xFF << 8,
      .alpha = 0 },
    // YELLOW
    { .red = 0xFF << 8,
      .green = 0xFF << 8,
      .blue = 0,
      .alpha = 0 },
    // CYAN
    { .red = 0,
      .green = 0xFF << 8,
      .blue = 0xFF << 8,
      .alpha = 0 },
    // GREEN
    { .red = 0,
      .green = 0xFF << 8,
      .blue = 0,
      .alpha = 0 },
    // MAGENTA
    { .red = 0xFF << 8,
      .green = 0,
      .blue = 0xFF << 8,
      .alpha = 0 },
    // RED
    { .red = 0xFF << 8,
      .green = 0,
      .blue = 0,
      .alpha = 0 },
    // BLUE
    { .red = 0,
      .green = 0,
      .blue = 0xFF << 8,
      .alpha = 0 },
    // BLACK
    { .red = 0,
      .green = 0,
      .blue = 0,
      .alpha = 0 },
    // GRAY (#202020)
    { .red = 0x20 << 8,
      .green = 0x20 << 8,
      .blue = 0x20 << 8,
      .alpha = 0 },
    // GREY (#505050)
    { .red = 0x50 << 8,
      .green = 0x50 << 8,
      .blue = 0x50 << 8,
      .alpha = 0 },
};

class PixmanImageManager
{
public:
    explicit PixmanImageManager();
    ~PixmanImageManager();

    void makeImages(int w, int h);
    void *getImageData();

private:
    int width;
    int height;
    int idx;
    static const int MAX_DST_IMAGES = 3;
    pixman_image_t *dstImages[MAX_DST_IMAGES];
    pixman_image_t *srcImages[COLOR_MAX];
};

PixmanImageManager::PixmanImageManager()
{
    this->width = 0;
    this->height = 0;
    this->idx = 0;

    for (int i = 0; i < COLOR_MAX; i++) {
        srcImages[i] = pixman_image_create_solid_fill(&colors[i]);
    }
    for (int i = 0; i < MAX_DST_IMAGES; i++) {
        dstImages[i] = NULL;
    }
}

PixmanImageManager::~PixmanImageManager()
{
    for (int i = 0; i < COLOR_MAX; i++) {
        pixman_image_unref(srcImages[i]);
        srcImages[i] = NULL;
    }
    for (int i = 0; i < MAX_DST_IMAGES; i++) {
        pixman_image_unref(dstImages[i]);
        dstImages[i] = NULL;
    }
}

void PixmanImageManager::makeImages(int w, int h)
{
    if (w == this->width && h == this->height) {
        return;
    } else {
        this->width = w;
        this->height = h;
    }

    for (int i = 0; i < MAX_DST_IMAGES; i++) {
        if (this->dstImages[i]) {
            pixman_image_unref(this->dstImages[i]);
        }
        this->dstImages[i] = pixman_image_create_bits(PIXMAN_r8g8b8,
                                                      w, h, NULL, w * 3);
        int h1 = 3 * h / 4;
        for (int j = 0; j < COLOR_MAX; j++) {
            int x1 = j * w / 7;
            int x2 = (j + 1) * w / 7;
            pixman_image_composite(PIXMAN_OP_SRC,
                                   this->srcImages[j],
                                   NULL, this->dstImages[i],
                                   0, 0, 0, 0, x1, 0, (x2 - x1), h1);
        }
        for (int j = 0; j < COLOR_MAX - COLOR_BLACK; j++) {
            int x1 = j * w / 3;
            int x2 = (j + 1) * w / 3;
            int k = (i + j) % 3;
            pixman_image_composite(PIXMAN_OP_SRC,
                                   this->srcImages[COLOR_BLACK + k],
                                   NULL, this->dstImages[i],
                                   0, 0, 0, 0, x1, h1, (x2 - x1), (h - h1));
        }
    }
}

void *PixmanImageManager::getImageData()
{
    void *buf = pixman_image_get_data(this->dstImages[this->idx++]);
    if (this->idx == MAX_DST_IMAGES) {
        this->idx = 0;
    }

    return buf;
}

class VCImageManager
{
public:
    explicit VCImageManager(void *parent);
    ~VCImageManager();

    int init(const char *inPath);
    void loadImages();
    int findAnimatedImage();
    void loadAnimatedImage(int idx);
    void makeConvertedData(int w, int h);
    void *getImageData();
    bool isAvail();

private:
    void *parent;

    int width;
    int height;
    int idxOfCurData;

    bool isInit;
    bool usePixman;
    bool loadDone;

    QList<QString> *fileList;
    QList<QImage> *imageList;
    QList<QByteArray *> *dataList;

    void createPixmanImageManager();
    PixmanImageManager *pim;
};

VCImageManager::VCImageManager(void *parent)
{
    this->parent = parent;
    this->width = 0;
    this->height = 0;
    this->idxOfCurData = 0;

    this->isInit = false;
    this->usePixman = false;
    this->loadDone = false;

    this->fileList = new QList<QString>;
    this->imageList = new QList<QImage>;
    this->dataList = new QList<QByteArray *>;
    this->pim = NULL;
}

VCImageManager::~VCImageManager()
{
    if (this->imageList) {
        this->imageList->clear();
        delete this->imageList;
        this->imageList = NULL;
    }
    if (this->fileList) {
        this->fileList->clear();
        delete this->fileList;
        this->fileList = NULL;
    }
    if (this->dataList) {
        for (int i = 0; i < this->dataList->count(); i++) {
            delete this->dataList->at(i);
        }
        this->dataList->clear();
        delete this->dataList;
        this->dataList = NULL;
    }
}

int VCImageManager::init(const char *inPath)
{
    if (inPath) {
        // If the inPath is enclosed with double quotes, remove them.
        QFileInfo fi(QString(inPath).remove(QChar('\"')));
        QString canonFilePath = fi.canonicalFilePath();
        // single image file
        if (fi.exists() && fi.isFile()) {
            QImageReader ir(canonFilePath);
            if (ir.canRead() && ir.imageCount() > 1) {
                this->fileList->append(QDir::cleanPath(canonFilePath));
            } else { // not animated, use generator
                createPixmanImageManager();
            }
        // directory
        } else if (fi.exists() && fi.isDir()) {
            QDirIterator it(QDir::cleanPath(canonFilePath), QDir::Files);
            if (!it.hasNext()) { // there is no file
                createPixmanImageManager();
            } else {
                do {
                    it.next();
                    if (!it.fileName().isEmpty()) {
                        QByteArray format =
                                    QImageReader::imageFormat(it.filePath());
                        // QImageReader wrong recognizing the file format
                        // some file what is compressed by the gzip
                        // so ignore it
                        if (!format.isEmpty() && !format.startsWith("svgz")) {
                            this->fileList->append(it.filePath());
                        }
                    }
                } while (it.hasNext());
                if (this->fileList->isEmpty()) {
                    // there is no image file
                    // use generator
                    createPixmanImageManager();
                }
            }
        } else {
            createPixmanImageManager();
        }
    } else {
        createPixmanImageManager();
    }

    this->isInit = true;

    return 1;
}

int VCImageManager::findAnimatedImage()
{
    if (this->usePixman) {
        return -1;
    }

    for (int i = 0; i < this->fileList->count(); i++) {
        QImageReader ir(this->fileList->at(i));
        if (ir.canRead() && ir.imageCount() > 1) {
            return i;
        }
    }
    return -1;
}

void VCImageManager::loadAnimatedImage(int idx)
{
    if (this->loadDone || this->usePixman) {
        return;
    }

    QImageReader ir(this->fileList->at(idx));
    while (ir.canRead()) {
        this->imageList->append(ir.read());
    }
    this->loadDone = true;
}

void VCImageManager::loadImages()
{
    if (this->loadDone) {
        return;
    }

    if (this->usePixman) {
        this->loadDone = true;
        return;
    }

    for (int i = 0; i < this->fileList->count(); i++) {
        QImage loadedImage = QImage(this->fileList->at(i));
        if (!loadedImage.isNull()) {
            this->imageList->append(loadedImage);
        }
    }
    this->loadDone = true;
}

void VCImageManager::makeConvertedData(int w, int h)
{
    if (!isAvail()) {
        return;
    }

    if (w == this->width && h == this->height) {
        return;
    } else {
        this->width = w;
        this->height = h;
    }
    if (this->usePixman) {
        this->pim->makeImages(w, h);
    } else {
        bool dstListIsEmpty = this->dataList->empty();
        for (int i = 0; i < this->imageList->count(); i++) {
            QImage img = this->imageList->at(i).rgbSwapped();
            img = img.scaled(this->width,
                             this->height,
                             Qt::IgnoreAspectRatio,
                             Qt::SmoothTransformation);
            img = img.convertToFormat(QImage::Format_RGB888);

            if (dstListIsEmpty) {
                this->dataList->append(new QByteArray((char *)img.bits(),
                                       img.byteCount()));
            } else {
                delete this->dataList->at(i);
                this->dataList->replace(i, new QByteArray((char *)img.bits(),
                                        img.byteCount()));
            }
        }
    }
}

void *VCImageManager::getImageData()
{
    if (!isAvail()) {
        return NULL;
    }
    if (usePixman) {
        return this->pim->getImageData();
    } else {
        QByteArray *ba = this->dataList->at(this->idxOfCurData++);
        if (this->idxOfCurData == this->dataList->count()) {
            this->idxOfCurData = 0;
        }
        return reinterpret_cast<void *>(ba->data());
    }
}

bool VCImageManager::isAvail()
{
    return this->isInit;
}

void VCImageManager::createPixmanImageManager()
{
    if (this->pim) {
        return;
    }
    pim = new PixmanImageManager();
    this->usePixman = true;
}

// Extern Functions
void *imagemgr_create(void *parent)
{
    VCImageManager *mgr = new VCImageManager(parent);

    return static_cast<void *>(mgr);
}

int imagemgr_init(void *mgr, const char *inPath)
{
    VCImageManager *imagemgr = static_cast<VCImageManager *>(mgr);

    return imagemgr->init(inPath);
}

void imagemgr_reset(void *mgr)
{
}

void imagemgr_release(void *mgr)
{
    VCImageManager *imagemgr = static_cast<VCImageManager *>(mgr);

    delete imagemgr;
}

void imagemgr_prepare(void *mgr)
{

    VCImageManager *imagemgr = static_cast<VCImageManager *>(mgr);

    if (!imagemgr->isAvail()) {
        return;
    }

    int aniIdx = imagemgr->findAnimatedImage();
    if (aniIdx < 0) {
        imagemgr->loadImages();
    } else {
        imagemgr->loadAnimatedImage(aniIdx);
    }
}

bool imagemgr_is_init(void *mgr)
{
    VCImageManager *imagemgr = static_cast<VCImageManager *>(mgr);

    return imagemgr->isAvail();
}

void imagemgr_set_resolution(void *mgr, int w, int h)
{
    VCImageManager *imagemgr = static_cast<VCImageManager *>(mgr);
    imagemgr->makeConvertedData(w, h);
}

void *imagemgr_get_data(void *mgr)
{
    VCImageManager *imagemgr = static_cast<VCImageManager *>(mgr);

    return imagemgr->getImageData();
}

void imagemgr_adjust_ctrl(void *mgr,
                          unsigned int ctrl_id,
                          int ctrl_value)
{
}
