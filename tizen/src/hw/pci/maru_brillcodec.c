/*
 * Virtual Codec Device
 *
 * Copyright (c) 2013 - 2014 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Kitae Kim <kt920.kim@samsung.com>
 *  SeokYeon Hwang <syeon.hwang@samsung.com>
 *  YeongKyoon Lee <yeongkyoon.lee@samsung.com>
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

#include "maru_brillcodec.h"

#include "libavresample/avresample.h"
#include "libavutil/mathematics.h"
#include "libavutil/opt.h"
#include "libavformat/avformat.h"
#include "libavutil/pixdesc.h"

#include "util/new_debug_ch.h"

/* define debug channel */
DECLARE_DEBUG_CHANNEL(brillcodec);

#ifdef DUMP_DECODE_FRAME
/* You can check whether decoded frames are valid or not via PYUV program  */
FILE *dump_file = NULL;
const char *dump_image = "dump_decode.raw";
#endif

// libav
#define GEN_MASK(x) ((1 << (x)) - 1)
#define ROUND_UP_X(v, x) (((v) + GEN_MASK(x)) & ~GEN_MASK(x))
#define ROUND_UP_2(x) ROUND_UP_X(x, 1)
#define ROUND_UP_4(x) ROUND_UP_X(x, 2)
#define ROUND_UP_8(x) ROUND_UP_X(x, 3)
#define DIV_ROUND_UP_X(v, x) (((v) + GEN_MASK(x)) >> (x))

#define DEFAULT_VIDEO_GOP_SIZE 15

// misc
#define OFFSET_PICTURE_BUFFER (0x100)

// for profile
#include <glib.h>

static GTimer* profile_decode_timer = NULL;
static GTimer* profile_copy_timer = NULL;
static gdouble elapsed_decode_time = 0;
static gdouble elapsed_copying_time = 0;
static int decoded_frame_cnt = 0;
static int last_frame_cnt = 0;
static QemuMutex profile_mutex;
static int profile_init = 0;

static gboolean
maru_profile_cb (gpointer user_data)
{
    int decoding_fps G_GNUC_UNUSED = 0; 
    gdouble decoding_time = 0;
    gdouble copying_time = 0;
    gdouble total_latency_time G_GNUC_UNUSED = 0; 

    qemu_mutex_lock(&profile_mutex);
    if (decoded_frame_cnt < 0) {
        decoded_frame_cnt = 0;
        last_frame_cnt = 0;
        elapsed_decode_time = 0;
        elapsed_copying_time = 0;
        qemu_mutex_unlock(&profile_mutex);
        return FALSE;
    }

    decoding_fps = decoded_frame_cnt - last_frame_cnt;
    last_frame_cnt = decoded_frame_cnt;

    decoding_time = elapsed_decode_time;
    copying_time = elapsed_copying_time;
    elapsed_decode_time = 0;
    elapsed_copying_time = 0;
    qemu_mutex_unlock(&profile_mutex);

    total_latency_time = decoding_time + copying_time;
    LOG_INFO("decoding fps=%d, latency=%f(decode=%f + get_picture=%f)\n",
        decoding_fps, total_latency_time/decoding_fps,
        decoding_time/decoding_fps, copying_time/decoding_fps);

    return TRUE;
}

static void init_codec_profile(void)
{
    if (!profile_init) {
        profile_init = 1;
        qemu_mutex_init(&profile_mutex);
        profile_decode_timer = g_timer_new();
        profile_copy_timer = g_timer_new();
    }
}

static void reset_codec_profile(void)
{
    qemu_mutex_lock(&profile_mutex);
    decoded_frame_cnt = -1;
    qemu_mutex_unlock(&profile_mutex);
}

static void begin_video_decode_profile(void)
{
    g_timer_start(profile_decode_timer);
}

static void begin_video_copy_profile(void)
{
    g_timer_start(profile_copy_timer);
}

static void end_video_decode_profile(void)
{
    g_timer_stop(profile_decode_timer);

    qemu_mutex_lock(&profile_mutex);
    if (decoded_frame_cnt == 0) {
        g_timeout_add_seconds(1, maru_profile_cb, NULL);
    }

    elapsed_decode_time += g_timer_elapsed(profile_decode_timer, NULL);
    decoded_frame_cnt++;
    qemu_mutex_unlock(&profile_mutex);
}

static void end_video_copy_profile(void)
{
    g_timer_stop(profile_copy_timer);

    qemu_mutex_lock(&profile_mutex);
    elapsed_copying_time += g_timer_elapsed(profile_copy_timer, NULL);
    qemu_mutex_unlock(&profile_mutex);
}

#define INIT_CODEC_PROFILE(s)   \
    if ((s)->profile) {         \
        init_codec_profile();   \
    }
#define RESET_CODEC_PROFILE()   \
    if (profile_init) {         \
        reset_codec_profile();  \
    }
#define BEGIN_VIDEO_DECODE_PROFILE()    \
    if (profile_init) {                 \
        begin_video_decode_profile();   \
    }
#define END_VIDEO_DECODE_PROFILE()  \
    if (profile_init) {             \
        end_video_decode_profile(); \
    }
#define BEGIN_VIDEO_COPY_PROFILE()  \
    if (profile_init) {             \
        begin_video_copy_profile(); \
    }
#define END_VIDEO_COPY_PROFILE()    \
    if (profile_init) {             \
        end_video_copy_profile();   \
    }


//
// COMMON
//

enum codec_type {
    CODEC_TYPE_UNKNOWN = -1,
    CODEC_TYPE_DECODE,
    CODEC_TYPE_ENCODE,
};

typedef struct DataContainer {
    // common
    bool is_got;
    int32_t len;
    AVCodecContext *avctx;
    AVFrame *frame;

    union {
        // for video decoder
        struct {
            size_t picture_buffer_offset;
        };

        // for video/audio encoder
        struct {
            AVPacket *avpkt;
        };

        // for audio decoder
        struct {
            bool resampled;
            int32_t out_sample_fmt;
        };
    };
} DataContainer;

DeviceMemEntry *entry[CODEC_CONTEXT_MAX];

// define a queue to manage ioparam, context data
typedef struct CodecDataStg {
    CodecParam *param_buf;
    DeviceMemEntry *data_buf;

    QTAILQ_ENTRY(CodecDataStg) node;
} CodecDataStg;

// define two queue to store input and output buffers.
codec_wq_t codec_wq = QTAILQ_HEAD_INITIALIZER(codec_wq);
static QTAILQ_HEAD(codec_rq, CodecDataStg) codec_rq =
   QTAILQ_HEAD_INITIALIZER(codec_rq);

// codec functions
static bool init(MaruBrillCodecState *, int, void *);
static bool deinit(MaruBrillCodecState *, int, void *);
static bool decode_video(MaruBrillCodecState *, int, void *);
static bool encode_video(MaruBrillCodecState *, int, void *);
static bool decode_audio(MaruBrillCodecState *, int, void *);
static bool encode_audio(MaruBrillCodecState *, int, void *);
static bool picture_copy(MaruBrillCodecState *, int, void *);
static bool flush_buffers(MaruBrillCodecState *, int, void *);
static bool decode_video_and_picture_copy(MaruBrillCodecState *, int, void *);

typedef bool (*CodecFuncEntry)(MaruBrillCodecState *, int, void *);
static CodecFuncEntry codec_func_handler[] = {
    init,
    decode_video,
    encode_video,
    decode_audio,
    encode_audio,
    picture_copy,
    deinit,
    flush_buffers,
    decode_video_and_picture_copy,
};

// default data handler
static void default_get_data(void *dst, void *src, size_t size)
{
    memcpy(dst, src, size);

    g_free(src);
}

// queue
static void *brillcodec_store_inbuf(MaruBrillCodecState *s,
                        uint8_t *mem_base, CodecParam *ioparam)
{
    DeviceMemEntry *elem = NULL;
    uint32_t readbuf_size = 0;
    size_t size = sizeof(uint32_t);
    uint8_t *readbuf = NULL;
    uint8_t *device_mem = mem_base + ioparam->mem_offset;

    elem = g_malloc0(sizeof(DeviceMemEntry));
    if (s->memory_monopolizing & (1 << ioparam->api_index)) {
        readbuf = device_mem + size;
    } else {
        memcpy(&readbuf_size, device_mem, sizeof(readbuf_size));

        LOG_TRACE("readbuf size: %d\n", readbuf_size);
        if (readbuf_size == 0) {
            LOG_TRACE("inbuf size is 0. api_id %d, ctx_id %d, mem_offset %x\n",
                    ioparam->api_index, ioparam->ctx_index, ioparam->mem_offset);
        } else {
            readbuf = g_malloc0(readbuf_size);
            LOG_TRACE("copy input buffer from guest. ctx_id: %d, mem_offset: %x\n",
                    ioparam->ctx_index, ioparam->mem_offset);
            memcpy(readbuf, device_mem + size, readbuf_size);
        }
    }

    elem->opaque = readbuf;
    elem->data_size = readbuf_size;
    elem->ctx_id = ioparam->ctx_index;

    return elem;
}

static void brillcodec_push_readqueue(MaruBrillCodecState *s,
                                            CodecParam *ioparam)
{
    CodecDataStg *elem = NULL;
    DeviceMemEntry *data_buf = NULL;

    elem = g_malloc0(sizeof(CodecDataStg));

    elem->param_buf = ioparam;

    switch(ioparam->api_index) {
    case INIT:
    case DECODE_VIDEO:
    case ENCODE_VIDEO:
    case DECODE_AUDIO:
    case ENCODE_AUDIO:
    case DECODE_VIDEO_AND_PICTURE_COPY:
        data_buf = brillcodec_store_inbuf(s, (uint8_t *)s->vaddr, ioparam);
        break;
    case PICTURE_COPY:
    case DEINIT:
    case FLUSH_BUFFERS:
    default:
        LOG_TRACE("no buffer from guest\n");
        break;
    }

    elem->data_buf = data_buf;

    qemu_mutex_lock(&s->ioparam_queue_mutex);
    QTAILQ_INSERT_TAIL(&codec_rq, elem, node);
    qemu_mutex_unlock(&s->ioparam_queue_mutex);
}

static CodecDataStg *brillcodec_pop_readqueue(MaruBrillCodecState *s)
{
    CodecDataStg *elem = NULL;

    qemu_mutex_lock(&s->ioparam_queue_mutex);
    elem = QTAILQ_FIRST(&codec_rq);
    if (elem) {
        QTAILQ_REMOVE(&codec_rq, elem, node);
    }
    qemu_mutex_unlock(&s->ioparam_queue_mutex);

    return elem;
}

static void brillcodec_push_writequeue(MaruBrillCodecState *s, void* opaque,
                                size_t data_size, int ctx_id,
                                void (*get_data)(void *, void *, size_t))
{
    DeviceMemEntry *elem = NULL;
    elem = g_malloc0(sizeof(DeviceMemEntry));

    elem->opaque = opaque;
    elem->data_size = data_size;
    elem->ctx_id = ctx_id;

    if (get_data) {
        elem->get_data = get_data;
    } else {
        elem->get_data = default_get_data;
    }

    qemu_mutex_lock(&s->context_queue_mutex);
    QTAILQ_INSERT_TAIL(&codec_wq, elem, node);
    qemu_mutex_unlock(&s->context_queue_mutex);
}

void brillcodec_pop_writequeue(MaruBrillCodecState *s, uint32_t ctx_idx)
{
    DeviceMemEntry *elem = NULL;
    uint32_t mem_offset = 0;

    LOG_TRACE("enter: %s\n", __func__);

    if (ctx_idx < 1 || ctx_idx > (CODEC_CONTEXT_MAX - 1)) {
        LOG_SEVERE("invalid buffer index. %d\n", ctx_idx);
        return;
    }

    LOG_TRACE("pop_writeqeue. context index: %d\n", ctx_idx);
    elem = entry[ctx_idx];
    if (elem) {
        mem_offset = s->ioparam.mem_offset;

        // check corrupted mem_offset
        if (mem_offset < CODEC_MEM_SIZE) {
            elem->get_data(s->vaddr + mem_offset, elem->opaque, elem->data_size);
        } else {
            LOG_TRACE("mem_offset is corrupted!!\n");
        }

        LOG_TRACE("pop_writequeue. release elem: %p\n", elem);
        g_free(elem);

        entry[ctx_idx] = NULL;
    } else {
        LOG_TRACE("there is no buffer to copy data to guest\n");
    }

    LOG_TRACE("leave: %s\n", __func__);
}

// threads
static void maru_brill_codec_thread_exit(MaruBrillCodecState *s)
{
    int index;

    LOG_TRACE("enter: %s\n", __func__);

    /* stop to run dedicated threads. */
    s->is_thread_running = false;

    for (index = 0; index < s->worker_thread_cnt; index++) {
        qemu_thread_join(&s->threadpool.threads[index]);
    }

    LOG_TRACE("destroy mutex and conditional.\n");
    qemu_mutex_destroy(&s->threadpool.mutex);
    qemu_cond_destroy(&s->threadpool.cond);

    if (s->threadpool.threads) {
        g_free(s->threadpool.threads);
        s->threadpool.threads = NULL;
    }

    LOG_TRACE("leave: %s\n", __func__);
}

void brillcodec_wakeup_threads(MaruBrillCodecState *s, int api_index)
{
    CodecParam *ioparam = NULL;

    ioparam = g_malloc0(sizeof(CodecParam));

    memcpy(ioparam, &s->ioparam, sizeof(CodecParam));

    LOG_TRACE("wakeup thread. ctx_id: %u, api_id: %u, mem_offset: 0x%x\n",
        ioparam->ctx_index, ioparam->api_index, ioparam->mem_offset);

    qemu_mutex_lock(&s->context_mutex);

    if (ioparam->api_index != INIT) {
        if (!CONTEXT(s, ioparam->ctx_index)->opened_context) {
            LOG_INFO("abandon api %d for context %d\n",
                    ioparam->api_index, ioparam->ctx_index);
            qemu_mutex_unlock(&s->context_mutex);
            return;
        }
    }

    qemu_mutex_unlock(&s->context_mutex);

    brillcodec_push_readqueue(s, ioparam);

    qemu_mutex_lock(&s->context_mutex);
    // W/A for threads starvation.
    while (s->idle_thread_cnt == 0) {
        qemu_mutex_unlock(&s->context_mutex);
        LOG_TRACE("Worker threads are exhausted\n");
        usleep(2000); // wait 2ms.
        qemu_mutex_lock(&s->context_mutex);
    }
    qemu_cond_signal(&s->threadpool.cond);
    qemu_mutex_unlock(&s->context_mutex);

    LOG_TRACE("after sending conditional signal\n");
}

void *brillcodec_threads(void *opaque)
{
    MaruBrillCodecState *s = (MaruBrillCodecState *)opaque;
    bool ret = false;

    LOG_TRACE("enter: %s\n", __func__);

    while (s->is_thread_running) {
        int ctx_id = 0, api_id = 0;
        CodecDataStg *elem = NULL;
        DeviceMemEntry *indata_buf = NULL;

        qemu_mutex_lock(&s->context_mutex);
        ++(s->idle_thread_cnt); // protected under mutex.
        qemu_cond_wait(&s->threadpool.cond, &s->context_mutex);
        --(s->idle_thread_cnt); // protected under mutex.
        qemu_mutex_unlock(&s->context_mutex);

        elem = brillcodec_pop_readqueue(s);
        if (!elem || !elem->param_buf) {
            continue;
        }

        api_id = elem->param_buf->api_index;
        ctx_id = elem->param_buf->ctx_index;

        indata_buf = elem->data_buf;

        LOG_TRACE("api_id: %d ctx_id: %d\n", api_id, ctx_id);

        qemu_mutex_lock(&s->context_mutex);
        CONTEXT(s, ctx_id)->occupied_thread = true;
        qemu_mutex_unlock(&s->context_mutex);

        ret = codec_func_handler[api_id](s, ctx_id, indata_buf);
        if (!ret) {
            LOG_SEVERE("fail api %d for context %d\n", api_id, ctx_id);
            g_free(elem->param_buf);
            continue;
        }

        LOG_TRACE("release a buffer of CodecParam\n");
        g_free(elem->param_buf);
        elem->param_buf = NULL;

        if (elem->data_buf) {
            if (elem->data_buf->opaque &&
                        !(s->memory_monopolizing & (1 << api_id))) {
                LOG_TRACE("release inbuf\n");
                g_free(elem->data_buf->opaque);
                elem->data_buf->opaque = NULL;
            }

            LOG_TRACE("release a buffer indata_buf\n");
            g_free(elem->data_buf);
            elem->data_buf = NULL;
        }

        LOG_TRACE("release an element of CodecDataStg\n");
        g_free(elem);

        qemu_mutex_lock(&s->context_mutex);
        if (CONTEXT(s, ctx_id)->requested_close) {
            LOG_INFO("make worker thread to handle deinit\n");
            // codec_deinit(s, ctx_id, NULL);
            brillcodec_release_context(s, ctx_id);
            CONTEXT(s, ctx_id)->requested_close = false;
        }
        qemu_mutex_unlock(&s->context_mutex);

        LOG_TRACE("switch context to raise interrupt.\n");
        qemu_bh_schedule(s->codec_bh);

        qemu_mutex_lock(&s->context_mutex);
        CONTEXT(s, ctx_id)->occupied_thread = false;
        qemu_mutex_unlock(&s->context_mutex);
    }

    maru_brill_codec_thread_exit(s);

    LOG_TRACE("leave: %s\n", __func__);
    return NULL;
}

//
// DEVICE FUNCTIONS
//

void brillcodec_release_context(MaruBrillCodecState *s, int32_t ctx_id)
{
    DeviceMemEntry *wq_elem = NULL, *wnext = NULL;
    CodecDataStg *rq_elem = NULL, *rnext = NULL;

    LOG_TRACE("enter: %s\n", __func__);

    LOG_TRACE("release %d of context\n", ctx_id);

    qemu_mutex_lock(&s->threadpool.mutex);
    if (CONTEXT(s, ctx_id)->opened_context) {
        // qemu_mutex_unlock(&s->threadpool.mutex);
        deinit(s, ctx_id, NULL);
        // qemu_mutex_lock(&s->threadpool.mutex);
    }
    CONTEXT(s, ctx_id)->occupied_context = false;
    qemu_mutex_unlock(&s->threadpool.mutex);

    // TODO: check if foreach statment needs lock or not.
    QTAILQ_FOREACH_SAFE(rq_elem, &codec_rq, node, rnext) {
        if (rq_elem && rq_elem->data_buf &&
            (rq_elem->data_buf->ctx_id == ctx_id)) {

            LOG_TRACE("remove unused node from codec_rq. ctx_id: %d\n", ctx_id);
            qemu_mutex_lock(&s->context_queue_mutex);
            QTAILQ_REMOVE(&codec_rq, rq_elem, node);
            qemu_mutex_unlock(&s->context_queue_mutex);
            if (rq_elem && rq_elem->data_buf) {
                LOG_TRACE("release rq_buffer: %p\n", rq_elem->data_buf);
                g_free(rq_elem->data_buf);
            }

            LOG_TRACE("release rq_elem: %p\n", rq_elem);
            g_free(rq_elem);
        } else {
            LOG_TRACE("no elem of %d context in the codec_rq.\n", ctx_id);
        }
    }

    QTAILQ_FOREACH_SAFE(wq_elem, &codec_wq, node, wnext) {
        if (wq_elem && wq_elem->ctx_id == ctx_id) {
            LOG_TRACE("remove unused node from codec_wq. ctx_id: %d\n", ctx_id);
            qemu_mutex_lock(&s->context_queue_mutex);
            QTAILQ_REMOVE(&codec_wq, wq_elem, node);
            qemu_mutex_unlock(&s->context_queue_mutex);

            if (wq_elem && wq_elem->opaque) {
                LOG_TRACE("release wq_buffer: %p\n", wq_elem->opaque);
                g_free(wq_elem->opaque);
                wq_elem->opaque = NULL;
            }

            LOG_TRACE("release wq_elem: %p\n", wq_elem);
            g_free(wq_elem);
        } else {
            LOG_TRACE("no elem of %d context in the codec_wq.\n", ctx_id);
        }
    }

    LOG_TRACE("leave: %s\n", __func__);
}

struct codec_element {
  int32_t codec_type;
  int32_t media_type;
  gchar name[32];
  gchar long_name[64];
  union {
    int32_t pix_fmts[4];
    int32_t sample_fmts[4];
  };
} __attribute__((packed));

int brillcodec_query_list (MaruBrillCodecState *s)
{
    AVCodec *codec = NULL;

    /* register avcodec */
    LOG_TRACE("register avcodec\n");
    av_register_all();

    codec = av_codec_next(NULL);
    if (!codec) {
        LOG_SEVERE("failed to get codec info.\n");
        return -1;
    }

    // a region to store the number of codecs.
    struct codec_element *element = (struct codec_element *)(s->vaddr + sizeof(uint32_t));
    while (codec) {
        int32_t codec_fmts[4], i;

        memset(codec_fmts, -1, sizeof(codec_fmts));
        if (codec->type == AVMEDIA_TYPE_VIDEO) {
            if (codec->pix_fmts) {
                for (i = 0; codec->pix_fmts[i] != -1 && i < 4; i++) {
                    codec_fmts[i] = codec->pix_fmts[i];
                }
            }
        } else if (codec->type == AVMEDIA_TYPE_AUDIO) {
            if (codec->sample_fmts) {
                for (i = 0; codec->sample_fmts[i] != -1 && i < 4; i++) {
                    codec_fmts[i] = codec->sample_fmts[i];
                }
            }
        } else {
            LOG_SEVERE("unknown media type: %d\n", codec->type);
        }

        memset(element, 0x00, sizeof(struct codec_element));
        element->codec_type = codec->decode ? CODEC_TYPE_DECODE : CODEC_TYPE_ENCODE;
        element->media_type = codec->type;
        g_strlcpy(element->name, codec->name, sizeof(element->name));
        g_strlcpy(element->long_name, codec->long_name, sizeof(element->long_name));
        memcpy(element->pix_fmts, codec_fmts, sizeof(codec_fmts));

        LOG_TRACE("register %s %s\n", codec->name, codec->decode ? "decoder" : "encoder");

        ++element;

        codec = av_codec_next(codec);
    }
    uint32_t size = (intptr_t)element - ((intptr_t)s->vaddr + sizeof(uint32_t));
    memcpy(s->vaddr, &size, sizeof(uint32_t));

    return 0;
}

int brillcodec_get_context_index(MaruBrillCodecState *s)
{
    int ctx_id;

    LOG_TRACE("enter: %s\n", __func__);

    // requires mutex_lock? its function is protected by critical section.
    qemu_mutex_lock(&s->threadpool.mutex);
    for (ctx_id = 1; ctx_id < CODEC_CONTEXT_MAX; ctx_id++) {
        if (CONTEXT(s, ctx_id)->occupied_context == false) {
            LOG_TRACE("get %d of codec context successfully.\n", ctx_id);
            CONTEXT(s, ctx_id)->occupied_context = true;
            break;
        }
    }
    qemu_mutex_unlock(&s->threadpool.mutex);

    if (ctx_id == CODEC_CONTEXT_MAX) {
        LOG_SEVERE("failed to get available codec context. ");
        LOG_SEVERE("try to run codec again.\n");
        ctx_id = -1;
    }

    LOG_TRACE("leave: %s\n", __func__);

    return ctx_id;
}

//
// CODEC FUNCTIONS
// FLUSH BUFFERS
//

static bool flush_buffers(MaruBrillCodecState *s, int ctx_id, void *data_buf)
{
    AVCodecContext *avctx = NULL;
    bool ret = true;

    LOG_TRACE("enter: %s\n", __func__);

    avctx = CONTEXT(s, ctx_id)->avctx;
    if (!avctx) {
        LOG_SEVERE("%d of AVCodecContext is NULL.\n", ctx_id);
        ret = false;
    } else if (!avctx->codec) {
        LOG_SEVERE("%d of AVCodec is NULL.\n", ctx_id);
        ret = false;
    } else {
        LOG_TRACE("flush %d context of buffers.\n", ctx_id);
        AVCodecParserContext *pctx = NULL;
        uint8_t *poutbuf = NULL;
        int poutbuf_size = 0;
        int res = 0; (void)res;

        uint8_t p_inbuf[FF_INPUT_BUFFER_PADDING_SIZE];
        int p_inbuf_size = FF_INPUT_BUFFER_PADDING_SIZE;

        memset(&p_inbuf, 0x00, p_inbuf_size);

        pctx = CONTEXT(s, ctx_id)->parser_ctx;
        if (pctx) {
            res = av_parser_parse2(pctx, avctx, &poutbuf, &poutbuf_size,
                    p_inbuf, p_inbuf_size, -1, -1, -1);
            LOG_INFO("before flush buffers, using parser. res: %d\n", res);
        }

        avcodec_flush_buffers(avctx);
    }

    brillcodec_push_writequeue(s, NULL, 0, ctx_id, NULL);

    LOG_TRACE("leave: %s\n", __func__);

    return ret;
}

//
// CODEC FUNCTIONS
// VIDEO DECODE / ENCODE
//

struct video_data {
    int32_t width;
    int32_t height;
    int32_t fps_n;
    int32_t fps_d;
    int32_t par_n;
    int32_t par_d;
    int32_t pix_fmt;
    int32_t bpp;
    int32_t ticks_per_frame;
} __attribute__((packed));

struct video_decode_input {
    int32_t inbuf_size;
    int32_t idx;
    int64_t in_offset;
    uint8_t inbuf;          // for pointing inbuf address
} __attribute__((packed));

struct video_decode_output {
    int32_t len;
    int32_t got_picture;
    uint8_t data;           // for pointing data address
} __attribute__((packed));

struct video_encode_input {
    int32_t inbuf_size;
    int64_t in_timestamp;
    uint8_t inbuf;          // for pointing inbuf address
} __attribute__((packed));

struct video_encode_output {
    int32_t len;
    int32_t coded_frame;
    int32_t key_frame;
    uint8_t data;           // for pointing data address
} __attribute__((packed));

static void fill_video_data(const AVCodecContext *avctx,
                                    struct video_data *video)
{
    memset(video, 0x00, sizeof(struct video_data));

    video->width = avctx->width;
    video->height = avctx->height;
    video->fps_n = avctx->time_base.num;
    video->fps_d = avctx->time_base.den;
    video->pix_fmt = avctx->pix_fmt;
    video->par_n = avctx->sample_aspect_ratio.num;
    video->par_d = avctx->sample_aspect_ratio.den;
    video->bpp = avctx->bits_per_coded_sample;
    video->ticks_per_frame = avctx->ticks_per_frame;
}

static void default_get_picture(void *dst, void *src, enum AVPixelFormat pix_fmt)
{
    AVFrame *frame = (AVFrame *)src;
    int pict_size = avpicture_get_size(pix_fmt, frame->width, frame->height);
    if (pict_size < 0) {
        // cannot enter here...
        LOG_SEVERE("Invalid picture size\n");
        return;
    }
    avpicture_layout((AVPicture *)frame, pix_fmt,
            frame->width, frame->height, dst, pict_size);

#ifdef DUMP_DECODE_FRAME
    if (dump_file) {
        LOG_TRACE("dump decoded frame. picture size %d\n", pict_size);
        fwrite(dst, 1, pict_size, dump_file);
    }
#endif
}

// video decode data handler
// FIXME: ignore "size" now...
static void copy_video_decode_data(void *dst, void *opaque, size_t dummy)
{
    DataContainer *dc = (DataContainer *)opaque;
    CodecContext *context = (CodecContext *)dc->avctx->opaque;
    CodecPlugin *plugin = context->state->hwaccel_plugin;

    if (dc->picture_buffer_offset) {
        // if output video data is exist...
        struct video_decode_output *decode_output =
                                    (struct video_decode_output *)dst;
        struct video_data *data = (struct video_data *)&decode_output->data;

        decode_output->len = dc->len;
        decode_output->got_picture = dc->is_got ? 1 : 0;
        fill_video_data(dc->avctx, data);

        if (context->is_hwaccel && data->pix_fmt == plugin->pix_fmt) {
            data->pix_fmt = plugin->output_pix_fmt;
        }
    }

    if (dc->frame) {
        // begin video copy profile
        BEGIN_VIDEO_COPY_PROFILE();

        // if picture is exist...
        if (context->is_hwaccel) {
            plugin->get_picture(dst + dc->picture_buffer_offset, dc->frame);
        } else {
            default_get_picture(dst + dc->picture_buffer_offset, dc->frame, dc->avctx->pix_fmt);
        }

        // end video copy profile
        END_VIDEO_COPY_PROFILE();
    }

    g_free(dc);
}

static void copy_video_encode_data(void *dst, void *opaque, size_t dummy)
{
    DataContainer *dc = (DataContainer *)opaque;
    struct video_encode_output *encode_output = (struct video_encode_output *)dst;

    encode_output->len = dc->avpkt->size;
    if (dc->avpkt->size && dc->is_got) {
        // inform gstreamer plugin about the status of encoded frames
        // A flag for output buffer in gstreamer is depending on the status.
        if (dc->avctx->coded_frame) {
            encode_output->coded_frame = 1;
            // if key_frame is 0, this frame cannot be decoded independently.
            // TODO: check whether this has dependency to dc->avctx->coded_frame
            if (dc->avctx->codec_id == AV_CODEC_ID_H264) {
                 encode_output->key_frame = dc->avpkt->flags;
             } else {
                 encode_output->key_frame = dc->avctx->coded_frame->key_frame;
             }

        }

        memcpy(&encode_output->data, dc->avpkt->data, dc->avpkt->size);
    }

    g_free(dc->avpkt->data);
    g_free(dc->avpkt);
    g_free(dc);
}

static uint32_t parse_and_decode_video(AVCodecContext *avctx, AVFrame *picture,
                                AVCodecParserContext *pctx, int ctx_id,
                                AVPacket *packet, uint32_t *got_picture,
                                int idx, int64_t in_offset)
{
    uint8_t *parser_outbuf = NULL;
    int parser_outbuf_size = 0;
    uint8_t *parser_buf = packet->data;
    int parser_buf_size = packet->size;
    int ret = 0, len = -1;
    int64_t pts = 0, dts = 0, pos = 0;

    pts = dts = idx;
    pos = in_offset;

    do {
        if (pctx) {
            ret = av_parser_parse2(pctx, avctx, &parser_outbuf,
                    &parser_outbuf_size, parser_buf, parser_buf_size,
                    pts, dts, pos);

            if (ret) {
                parser_buf_size -= ret;
                parser_buf += ret;
            }

            LOG_TRACE("after parsing ret: %d parser_outbuf_size %d parser_buf_size %d pts %" PRId64 "\n",
                    ret, parser_outbuf_size, parser_buf_size, pctx->pts);

            /* if there is no output, we must break and wait for more data.
             * also the timestamp in the context is not updated.
             */
            if (parser_outbuf_size == 0) {
                if (parser_buf_size > 0) {
                    LOG_TRACE("parsing data have been left\n");
                    continue;
                } else {
                    LOG_TRACE("finish parsing data\n");
                    break;
                }
            }

            packet->data = parser_outbuf;
            packet->size = parser_outbuf_size;
        } else {
            LOG_TRACE("not using parser %s\n", avctx->codec->name);
        }

        // begin video decode profile
        BEGIN_VIDEO_DECODE_PROFILE();

        len = avcodec_decode_video2(avctx, picture, (int *)got_picture, packet);
        LOG_TRACE("decode_video. len %d, got_picture %d\n", len, *got_picture);

        // end video decode profile
        END_VIDEO_DECODE_PROFILE();

        if (!pctx) {
            if (len == 0 && (*got_picture) == 0) {
                LOG_SEVERE("decoding video didn't return any data! ctx_id %d len %d\n", ctx_id, len);
                break;
            } else if (len < 0) {
                LOG_SEVERE("decoding video error! ctx_id %d len %d\n", ctx_id, len);
                break;
            }
            parser_buf_size -= len;
            parser_buf += len;
        } else {
            if (len == 0) {
                LOG_SEVERE("decoding video didn't return any data! ctx_id %d len %d\n", ctx_id, len);
                *got_picture = 0;
                break;
            } else if (len < 0) {
                LOG_SEVERE("decoding video error! trying next ctx_id %d len %d\n", ctx_id, len);
                break;
            }
        }
    } while (parser_buf_size > 0);

    return len;
}

static bool decode_video_common(MaruBrillCodecState *s, int ctx_id,
                                    void *data_buf, bool copy_picture)
{
    AVCodecContext *avctx = NULL;
    AVFrame *frame = NULL;
    AVCodecParserContext *pctx = NULL;
    AVPacket avpkt;

    DeviceMemEntry *elem = NULL;
    struct video_decode_input empty_input = { 0, };
    struct video_decode_input *decode_input = &empty_input;
    uint32_t got_picture = 0;
    int32_t len = -1;

    LOG_TRACE("enter: %s\n", __func__);

    elem = (DeviceMemEntry *)data_buf;
    if (!elem || !elem->opaque) {
        LOG_TRACE("decode_video. no input buffer\n");
    } else {
        decode_input = elem->opaque;
    }

    av_init_packet(&avpkt);
    avpkt.data = &decode_input->inbuf;
    avpkt.size = decode_input->inbuf_size;

    avctx = CONTEXT(s, ctx_id)->avctx;
    frame = CONTEXT(s, ctx_id)->frame;
    pctx = CONTEXT(s, ctx_id)->parser_ctx;

    if (!avctx || !avctx->codec || !frame) {
        LOG_SEVERE("critical error !!!\n");
        assert(0);
    }

    LOG_TRACE("decode_video. bitrate %d resolution(%dx%d)\n",
            avctx->bit_rate, avctx->width, avctx->height);

    len = parse_and_decode_video(avctx, frame, pctx, ctx_id,
            &avpkt, &got_picture, decode_input->idx, decode_input->in_offset);

    DataContainer *dc = g_malloc0(sizeof(DataContainer));
    dc->picture_buffer_offset = OFFSET_PICTURE_BUFFER;  // we have output video data
    dc->len = len;
    dc->is_got = got_picture;
    dc->avctx = avctx;
    if (got_picture && copy_picture) {                  // we have output picture
        dc->frame = frame;
    }

    brillcodec_push_writequeue(s, dc, 0, ctx_id, copy_video_decode_data);

    LOG_TRACE("leave: %s\n", __func__);

    return true;
}

static bool decode_video(MaruBrillCodecState *s, int ctx_id, void *data_buf)
{
    return decode_video_common(s, ctx_id, data_buf, false);
}

static bool decode_video_and_picture_copy(MaruBrillCodecState *s, int ctx_id, void *data_buf)
{
    return decode_video_common(s, ctx_id, data_buf, true);
}

static bool picture_copy(MaruBrillCodecState *s, int ctx_id, void *elem)
{
    DataContainer *dc = g_malloc0(sizeof(DataContainer));

    LOG_TRACE("enter: %s\n", __func__);

    LOG_TRACE("copy decoded image of %d context.\n", ctx_id);

    dc->avctx = CONTEXT(s, ctx_id)->avctx;
    dc->frame = CONTEXT(s, ctx_id)->frame;

    brillcodec_push_writequeue(s, dc, 0, ctx_id, copy_video_decode_data);

    LOG_TRACE("leave: %s\n", __func__);

    return true;
}

static bool encode_video(MaruBrillCodecState *s, int ctx_id, void *data_buf)
{
    AVCodecContext *avctx = NULL;
    AVFrame *pict = NULL;
    AVPacket *avpkt = g_malloc0(sizeof(AVPacket));
    uint8_t *outbuf = NULL;
    int outbuf_size = 0;
    int got_frame = 0, ret = 0;

    DeviceMemEntry *elem = NULL;
    struct video_encode_input empty_input = { 0, };
    struct video_encode_input *encode_input = &empty_input;

    LOG_TRACE("enter: %s\n", __func__);

    elem = (DeviceMemEntry *)data_buf;
    if (!elem || !elem->opaque) {
        LOG_TRACE("encode_video. no input buffer\n");
    } else {
        encode_input = elem->opaque;
    }

    // initialize AVPacket
    av_init_packet(avpkt);

    avctx = CONTEXT(s, ctx_id)->avctx;
    pict = CONTEXT(s, ctx_id)->frame;

    if(!avctx || !avctx->codec) {
        LOG_SEVERE("critical error !!!\n");
        assert(0);
    }

    LOG_TRACE("pixel format: %d inbuf: %p, picture data: %p\n",
            avctx->pix_fmt, &encode_input->inbuf, pict->data[0]);

    ret = avpicture_fill((AVPicture *)pict, &encode_input->inbuf, avctx->pix_fmt,
            avctx->width, avctx->height);
    if (ret < 0) {
        LOG_SEVERE("after avpicture_fill, ret:%d\n", ret);
    } else {
        if (avctx->time_base.num == 0) {
            pict->pts = AV_NOPTS_VALUE;
        } else {
            AVRational bq =
            {1, (G_USEC_PER_SEC * G_GINT64_CONSTANT(1000))};
            pict->pts = av_rescale_q(encode_input->in_timestamp, bq, avctx->time_base);
        }
        LOG_TRACE("encode video. ticks_per_frame:%d, pts:%" PRId64 "\n",
                avctx->ticks_per_frame, pict->pts);

        outbuf_size =
            (avctx->width * avctx->height * 6) + FF_MIN_BUFFER_SIZE;

        outbuf = g_malloc0(outbuf_size);

        avpkt->data = outbuf;
        avpkt->size = outbuf_size;

        ret = avcodec_encode_video2(avctx, avpkt, pict, &got_frame);

        LOG_TRACE("encode video. ret %d got_frame %d outbuf_size %d\n", ret, got_frame, avpkt->size);
        if (avctx->coded_frame) {
            LOG_TRACE("encode video. keyframe %d\n", avctx->coded_frame->key_frame);
        }
    }

    // write encoded video data
    DataContainer *dc = g_malloc0(sizeof(DataContainer));
    dc->is_got = got_frame;
    dc->avctx = avctx;
    dc->avpkt = avpkt;

    brillcodec_push_writequeue(s, dc, 0, ctx_id, copy_video_encode_data);

    LOG_TRACE("leave: %s\n", __func__);
    return true;
}

//
// CODEC FUNCTIONS
// AUDIO DECODE / ENCODE
//

struct audio_data {
    int32_t channels;
    int32_t sample_rate;
    int32_t block_align;
    int32_t depth;
    int32_t sample_fmt;
    int32_t frame_size;
    int32_t bits_per_smp_fmt;
    int32_t reserved;
    int64_t channel_layout;
} __attribute__((packed));

struct audio_decode_input {
    int32_t inbuf_size;
    uint8_t inbuf;          // for pointing inbuf address
} __attribute__((packed));

struct audio_decode_output {
    int32_t len;
    int32_t got_frame;
    uint8_t data;           // for pointing data address
} __attribute__((packed));

struct audio_encode_input {
    int32_t inbuf_size;
    uint8_t inbuf;          // for pointing inbuf address
} __attribute__((packed));

struct audio_encode_output {
    int32_t len;
    uint8_t data;           // for pointing data address
} __attribute__((packed));

static int convert_audio_sample_fmt(const AVCodec *codec, int codec_type, bool encode)
{
    int audio_sample_fmt = AV_SAMPLE_FMT_NONE;

    if (!codec) {
        return audio_sample_fmt;
    }

    if (codec_type != AVMEDIA_TYPE_AUDIO) {
        LOG_SEVERE("this codec_type is invalid %d\n", codec_type);
        return audio_sample_fmt;
    }

    if (!strcmp(codec->name, "aac")) {
        // FLOAT format
        if (encode) {
            audio_sample_fmt = AV_SAMPLE_FMT_FLTP;
        } else {
            audio_sample_fmt = AV_SAMPLE_FMT_FLT;
        }
    } else if (!strcmp(codec->name, "mp3") || !strcmp(codec->name, "mp3adu")) {
        // S16 format
        if (encode) {
            audio_sample_fmt = AV_SAMPLE_FMT_S16P;
        } else {
            audio_sample_fmt = AV_SAMPLE_FMT_S16;
        }
    } else if (!strcmp(codec->name, "wmav1") || !strcmp(codec->name, "wmav2")) {
        if (encode) {
            audio_sample_fmt = AV_SAMPLE_FMT_FLTP;
        } else {
            audio_sample_fmt = AV_SAMPLE_FMT_FLT;
        }
    } else {
        LOG_INFO("cannot handle %s codec\n", codec->name);
    }

    LOG_TRACE("convert audio sample_fmt %d\n", audio_sample_fmt);
    return audio_sample_fmt;
}

static int fill_audio_into_frame(AVCodecContext *avctx, AVFrame *frame,
                                uint8_t *samples, int samples_size,
                                int nb_samples, int audio_sample_fmt)
{
    int result = 0;

    if (!avctx) {
        LOG_SEVERE("fill_audio. AVCodecContext is NULL!!\n");
        return -1;
    }

    if (!frame) {
        LOG_SEVERE("fill_audio. AVFrame is NULL!!\n");
        return -1;
    }

    frame->nb_samples = nb_samples;
    frame->format = audio_sample_fmt;
    frame->channel_layout = avctx->channel_layout;

    result =
        avcodec_fill_audio_frame(frame, avctx->channels, audio_sample_fmt, (const uint8_t *)samples, samples_size, 0);
    LOG_TRACE("fill audio in_frame. ret: %d in_frame->ch_layout %" PRIu64 "\n", result, frame->channel_layout);

    return result;
}

static AVFrame *resample_audio(AVCodecContext *avctx, AVFrame *sample_frame,
                            int sample_buffer_size, int in_sample_fmt,
                            AVFrame *resample_frame, int *resample_buffer_size,
                            int resample_sample_fmt)
{
    AVAudioResampleContext *avr = NULL;
    uint8_t *resample_buffer = NULL;
    int buffer_size = 0; (void)buffer_size;
    int resample_nb_samples = sample_frame->nb_samples;

    avr = avresample_alloc_context();
    if (!avr) {
        LOG_SEVERE("failed to allocate avresample context\n");
        return NULL;
    }

    LOG_TRACE("channel_layout %" PRIu64 " sample_rate %d in_sample_fmt %d resample_sample_fmt %d\n",
        avctx->channel_layout, avctx->sample_rate, avctx->sample_fmt, resample_sample_fmt);

    av_opt_set_int(avr, "in_channel_layout", avctx->channel_layout, 0);
    av_opt_set_int(avr, "in_sample_fmt", in_sample_fmt, 0);
    av_opt_set_int(avr, "in_sample_rate", avctx->sample_rate, 0);

    av_opt_set_int(avr, "out_channel_layout", avctx->channel_layout, 0);
    av_opt_set_int(avr, "out_sample_fmt", resample_sample_fmt, 0);
    av_opt_set_int(avr, "out_sample_rate", avctx->sample_rate, 0);

    LOG_TRACE("open avresample context\n");
    if (avresample_open(avr) < 0) {
        LOG_SEVERE("failed to open avresample context\n");
        avresample_free(&avr);
        return NULL;
    }

#if LIBAVUTIL_VERSION_CHECK
    resample_frame = avcodec_alloc_frame();
#else
    resample_frame = av_frame_alloc();
#endif
    LOG_TRACE("resample audio. nb_samples %d sample_fmt %d\n", resample_nb_samples, resample_sample_fmt);

    *resample_buffer_size = av_samples_get_buffer_size(NULL, avctx->channels, resample_nb_samples, resample_sample_fmt, 0);
    if (*resample_buffer_size < 0) {
        LOG_SEVERE("failed to get size of resample buffer %d\n", *resample_buffer_size);
        avresample_close(avr);
        avresample_free(&avr);
        return NULL;
    }

    resample_buffer = av_mallocz(*resample_buffer_size);
    if (!resample_buffer) {
        LOG_SEVERE("failed to allocate resample buffer\n");
        avresample_close(avr);
        avresample_free(&avr);
        return NULL;
    }

    fill_audio_into_frame(avctx, resample_frame, resample_buffer,
                        *resample_buffer_size, resample_nb_samples, resample_sample_fmt);

    buffer_size = avresample_convert(avr, resample_frame->data,
                                    *resample_buffer_size, resample_nb_samples,
                                    sample_frame->data, sample_buffer_size,
                                    sample_frame->nb_samples);

    LOG_TRACE("resample_audio buffer_size %d\n", buffer_size);

    avresample_close(avr);
    avresample_free(&avr);

    return resample_frame;
}

// FIXME: ignore "size" now...
static void copy_audio_decode_data(void *dst, void *opaque, size_t dummy)
{
    DataContainer *dc = (DataContainer *)opaque;
    struct audio_decode_output *decode_output =
        (struct audio_decode_output *)dst;

    decode_output->len = dc->frame->linesize[0];
    decode_output->got_frame = dc->is_got ? 1 : 0;

    if (dc->is_got) {
        struct audio_data *data = (struct audio_data *)&decode_output->data;
        data->sample_fmt = dc->resampled ? dc->out_sample_fmt : dc->avctx->sample_fmt;
        data->sample_rate = dc->avctx->sample_rate;
        data->channels = dc->avctx->channels;
        data->channel_layout = dc->avctx->channel_layout;

        memcpy(dst + OFFSET_PICTURE_BUFFER, dc->frame->data[0], decode_output->len);

        if (dc->resampled) {
            av_free(dc->frame->data[0]);
            av_free(dc->frame);
        }
    }

    g_free(dc);
}

static void copy_audio_encode_data(void *dst, void *opaque, size_t dummy)
{
    DataContainer *dc = (DataContainer *)opaque;
    struct audio_encode_output *encode_output = (struct audio_encode_output *)dst;

    encode_output->len = dc->avpkt->size;
    if (dc->avpkt->size && dc->is_got) {
        memcpy(&encode_output->data, dc->avpkt->data, dc->avpkt->size);
    }

    g_free(dc->avpkt->data);
    g_free(dc->avpkt);
    g_free(dc);
}

/*
 * dc->resampled = resample_frame ? true : false;
 * decode_audio >> raw audio_buffer >> resample
 *
 * audios sink cannot handle planar format, so it is required
 * to resample audio buffer into linear format.
 */
static bool decode_audio(MaruBrillCodecState *s, int ctx_id, void *data_buf)
{
    AVCodecContext *avctx;
    AVPacket avpkt;
    AVFrame *frame = NULL;

    DeviceMemEntry *elem = NULL;
    struct audio_decode_input empty_input = { 0, };
    struct audio_decode_input *decode_input = &empty_input;
    int len = -1, got_frame = 0;

    LOG_TRACE("enter: %s\n", __func__);

    elem = (DeviceMemEntry *)data_buf;
    if (!elem || !elem->opaque) {
        LOG_TRACE("decode_audio. no input buffer\n");
    } else {
        decode_input = elem->opaque;
    }

    av_init_packet(&avpkt);
    avpkt.data = &decode_input->inbuf;
    avpkt.size = decode_input->inbuf_size;

    avctx = CONTEXT(s, ctx_id)->avctx;
    frame = CONTEXT(s, ctx_id)->frame;

    if(!avctx || !avctx->codec || !frame) {
        LOG_SEVERE("critical error !!!\n");
        assert(0);
    }

    len = avcodec_decode_audio4(avctx, frame, &got_frame, &avpkt);
    LOG_TRACE("decode_audio. len %d, channel_layout %" PRIu64 ", got_frame %d\n",
            len, avctx->channel_layout, got_frame);

    AVFrame *resample_frame = NULL;
    int resample_buf_size = 0;
    uint32_t out_sample_fmt = -1;

    if (got_frame) {
        if (av_sample_fmt_is_planar(avctx->sample_fmt)) {
            out_sample_fmt = convert_audio_sample_fmt(avctx->codec, avctx->codec_type, 0);

            if (avctx->channel_layout == 0) {
                avctx->channel_layout = av_get_default_channel_layout(avctx->channels);
                LOG_TRACE("decode_audio. channel_layout %" PRIu64 " channels %d\n",
                        avctx->channel_layout, avctx->channels);
            }
            resample_frame = resample_audio(avctx, frame, frame->linesize[0],
                    avctx->sample_fmt, NULL, &resample_buf_size,
                    out_sample_fmt);
            if (!resample_frame) {
                LOG_SEVERE("failed to resample decoded audio buffer\n");
                len = -1;
                got_frame = 0;
            }
        }
    }

    DataContainer *dc = g_malloc0(sizeof(DataContainer));
    dc->len = len;
    dc->is_got = got_frame;
    dc->avctx = avctx;
    dc->resampled = resample_frame ? true : false;
    dc->out_sample_fmt = out_sample_fmt;
    dc->frame = resample_frame ? resample_frame : frame;

    brillcodec_push_writequeue(s, dc, 0, ctx_id, &copy_audio_decode_data);

    LOG_TRACE("leave: %s\n", __func__);
    return true;
}

static bool encode_audio(MaruBrillCodecState *s, int ctx_id, void *data_buf)
{
    AVCodecContext *avctx = NULL;
    AVPacket *avpkt = g_malloc0(sizeof(AVPacket));
    int len = 0, got_frame = 0; (void)len;

    DeviceMemEntry *elem = NULL;
    AVFrame *in_frame = NULL;
    AVFrame *resample_frame = NULL;

    struct audio_encode_input empty_input = { 0, };
    struct audio_encode_input *encode_input = &empty_input;

    LOG_TRACE("enter: %s\n", __func__);

    /*
     *  copy raw audio data from gstreamer encoder plugin
     *  audio_in_size: size of raw audio data
     *  audio_in : raw audio data
     */
    elem = (DeviceMemEntry *)data_buf;
    if (!elem || !elem->opaque) {
        LOG_TRACE("encode_audio. no input buffer\n");
    } else {
        encode_input = elem->opaque;
    }

    av_init_packet(avpkt);

    avctx = CONTEXT(s, ctx_id)->avctx;
    in_frame = CONTEXT(s, ctx_id)->frame;

    if (!avctx || !avctx->codec || !in_frame) {
        LOG_SEVERE("critical error !!!\n");
        assert(0);
    }

    int bytes_per_sample = 0;
    int nb_samples = 0;
    int audio_in_sample_fmt = AV_SAMPLE_FMT_S16;
    // audio input src can generate a buffer as an int format.

    int resample_buf_size = 0;
    int resample_sample_fmt = 0;
    int ret = 0;

    bytes_per_sample = av_get_bytes_per_sample(audio_in_sample_fmt);
    LOG_TRACE("bytes per sample %d, sample format %d\n", bytes_per_sample, audio_in_sample_fmt);

    nb_samples = encode_input->inbuf_size / (bytes_per_sample * avctx->channels);
    LOG_TRACE("nb_samples %d\n", nb_samples);

    ret = fill_audio_into_frame(avctx, in_frame,
            &encode_input->inbuf, encode_input->inbuf_size,
            nb_samples, audio_in_sample_fmt);
    if (ret < 0) {
        LOG_SEVERE("failed to fill audio into frame\n");
    } else {
        resample_sample_fmt =
            convert_audio_sample_fmt(avctx->codec, avctx->codec_type, 1);

        resample_frame =
            resample_audio(avctx, in_frame, encode_input->inbuf_size,
                    audio_in_sample_fmt, NULL, &resample_buf_size,
                    resample_sample_fmt);

        if (resample_frame) {
            len = avcodec_encode_audio2(avctx, avpkt, (const AVFrame *)resample_frame, &got_frame);
            LOG_TRACE("encode audio. len %d got_frame %d avpkt->size %d frame_number %d\n",
                    len, got_frame, avpkt->size, avctx->frame_number);
        }
    }

    DataContainer *dc = g_malloc0(sizeof(DataContainer));
    dc->is_got = got_frame;
    dc->avctx = avctx;
    dc->avpkt = avpkt;

    brillcodec_push_writequeue(s, dc, 0, ctx_id, &copy_audio_encode_data);

    LOG_TRACE("[%s] leave:\n", __func__);

    return true;
}

//
// CODEC FUNCTIONS
// CODEC INIT / DEINIT
//

static void serialize_video_data(const struct video_data *video,
                                AVCodecContext *avctx)
{
    if (video->width) {
        avctx->width = video->width;
    }
    if (video->height) {
        avctx->height = video->height;
    }
    if (video->fps_n) {
        avctx->time_base.num = video->fps_n;
    }
    if (video->fps_d) {
        avctx->time_base.den = video->fps_d;
    }
    if (video->pix_fmt > PIX_FMT_NONE) {
        avctx->pix_fmt = video->pix_fmt;
    }
    if (video->par_n) {
        avctx->sample_aspect_ratio.num = video->par_n;
    }
    if (video->par_d) {
        avctx->sample_aspect_ratio.den = video->par_d;
    }
    if (video->bpp) {
        avctx->bits_per_coded_sample = video->bpp;
    }
    if (video->ticks_per_frame) {
        avctx->ticks_per_frame = video->ticks_per_frame;
    }

    LOG_INFO("codec_init. video, resolution: %dx%d, framerate: %d/%d "
        "pixel_fmt: %d sample_aspect_ratio: %d/%d bpp %d\n",
        avctx->width, avctx->height, avctx->time_base.num,
        avctx->time_base.den, avctx->pix_fmt, avctx->sample_aspect_ratio.num,
        avctx->sample_aspect_ratio.den, avctx->bits_per_coded_sample);
}

static void serialize_audio_data(const struct audio_data *audio,
                                  AVCodecContext *avctx)
{
    if (audio->channels) {
        avctx->channels = audio->channels;
    }
    if (audio->sample_rate) {
        avctx->sample_rate = audio->sample_rate;
    }
    if (audio->block_align) {
        avctx->block_align = audio->block_align;
    }

    if (audio->sample_fmt > AV_SAMPLE_FMT_NONE) {
        avctx->sample_fmt = audio->sample_fmt;
    }

    LOG_INFO("codec_init. audio, channel %d sample_rate %d sample_fmt %d ch_layout %" PRIu64 "\n",
        avctx->channels, avctx->sample_rate, avctx->sample_fmt, avctx->channel_layout);
}

static enum PixelFormat get_format(AVCodecContext *avctx,
                                          const enum PixelFormat *pi_fmt) {
    bool can_hwaccel = false;
    int i;

    CodecContext *context = (CodecContext *)avctx->opaque;
    MaruBrillCodecState *s = context->state;

    if (!s->hwaccel_plugin ||
        !check_av_hw_accel(avctx->codec_id)) {
        goto end;
    }

    for (i = 0; pi_fmt[i] != PIX_FMT_NONE; ++i) {
        const AVPixFmtDescriptor *dsc = av_pix_fmt_desc_get(pi_fmt[i]);
        if (dsc == NULL) {
            continue;
        }
        if ((dsc->flags & PIX_FMT_HWACCEL) != 0) {
            can_hwaccel = true;
        }
    }

    if (!can_hwaccel) {
        goto end;
    }

    void *plugin_context = s->hwaccel_plugin->setup(avctx, avctx->width, avctx->height);
    if (!plugin_context) {
        goto end;
    }
    set_plugin_context(avctx, plugin_context);

    for (i = 0; pi_fmt[i] != PIX_FMT_NONE; ++i) {
        if (pi_fmt[i] == s->hwaccel_plugin->pix_fmt) {
            break;
        }
    }

    if (pi_fmt[i] == PIX_FMT_NONE) {
        goto end;
    }

    LOG_INFO("HW_ACCEL is enabled with pix_fmt [%s]\n", av_get_pix_fmt_name(pi_fmt[i]));
    context->is_hwaccel = true;
    return pi_fmt[i];

end:
    LOG_INFO("HW_ACCEL is disabled\n");
    context->is_hwaccel = false;
    return avcodec_default_get_format(avctx, pi_fmt);
}

#if LIBAVCODEC_VERSION_CHECK
static int get_buffer(struct AVCodecContext *avctx, AVFrame *frame)
#else
static int get_buffer(struct AVCodecContext *avctx, AVFrame *frame, int flags)
#endif
{
    CodecContext *context = (CodecContext *)avctx->opaque;

    if (context->is_hwaccel) {
        return context->state->hwaccel_plugin->get_buffer(avctx, frame);
    }

#if LIBAVCODEC_VERSION_CHECK
    return avcodec_default_get_buffer(avctx, frame);
#else
    return avcodec_default_get_buffer2(avctx, frame, flags);
#endif
}

#if LIBAVCODEC_VERSION_CHECK
static void release_buffer(struct AVCodecContext *avctx, AVFrame *frame)
{
    CodecContext *context = (CodecContext *)avctx->opaque;

    if (context->is_hwaccel) {
        return context->state->hwaccel_plugin->release_buffer(avctx, frame);
    }

    return avcodec_default_release_buffer(avctx, frame);
}
#endif

// allocate avcontext and avframe struct.
static AVCodecContext *maru_brill_codec_alloc_context(MaruBrillCodecState *s, int ctx_id)
{
    LOG_TRACE("enter: %s\n", __func__);

    LOG_TRACE("allocate %d of context and frame.\n", ctx_id);

    CONTEXT(s, ctx_id)->avctx = avcodec_alloc_context3(NULL);

    AVCodecContext *avctx = CONTEXT(s, ctx_id)->avctx;
    avctx->get_format = get_format;
#if LIBAVCODEC_VERSION_CHECK
    avctx->get_buffer = get_buffer;
    avctx->reget_buffer = avcodec_default_reget_buffer;
    avctx->release_buffer = release_buffer;
#else
    avctx->get_buffer2 = get_buffer;
#endif

#if LIBAVUTIL_VERSION_CHECK
    CONTEXT(s, ctx_id)->frame = avcodec_alloc_frame();
#else
    CONTEXT(s, ctx_id)->frame = av_frame_alloc();
#endif
    avctx->opaque = CONTEXT(s, ctx_id);

    CONTEXT(s, ctx_id)->opened_context = false;
    CONTEXT(s, ctx_id)->state = s;

    LOG_TRACE("leave: %s\n", __func__);

    return avctx;
}

static AVCodec *maru_brill_codec_find_avcodec(uint8_t *mem_buf)
{
    AVCodec *codec = NULL;
    int32_t encode, size = 0;
    char codec_name[32] = {0, };

    memcpy(&encode, mem_buf, sizeof(encode));
    size = sizeof(encode);
    memcpy(codec_name, mem_buf + size, sizeof(codec_name));
    size += sizeof(codec_name);

    LOG_TRACE("type: %d, name: %s\n", encode, codec_name);

    if (encode) {
        codec = avcodec_find_encoder_by_name (codec_name);
    } else {
        codec = avcodec_find_decoder_by_name (codec_name);
    }
    LOG_INFO("%s!! find %s %s\n", codec ? "success" : "failure",
        codec_name, encode ? "encoder" : "decoder");

    return codec;
}

static void read_codec_init_data(AVCodecContext *avctx, uint8_t *mem_buf)
{
    struct video_data video = { 0, };
    struct audio_data audio = { 0, };
    int bitrate = 0, size = 0;

    memcpy(&video, mem_buf + size, sizeof(video));
    size = sizeof(video);
    serialize_video_data(&video, avctx);

    memcpy(&audio, mem_buf + size, sizeof(audio));
    size += sizeof(audio);
    serialize_audio_data(&audio, avctx);

    memcpy(&bitrate, mem_buf + size, sizeof(bitrate));
    size += sizeof(bitrate);
    if (bitrate) {
        avctx->bit_rate = bitrate;
    }

    memcpy(&avctx->codec_tag, mem_buf + size, sizeof(avctx->codec_tag));
    size += sizeof(avctx->codec_tag);
    memcpy(&avctx->extradata_size,
            mem_buf + size, sizeof(avctx->extradata_size));
    size += sizeof(avctx->extradata_size);
    LOG_INFO("extradata size: %d.\n", avctx->extradata_size);

    if (avctx->extradata_size > 0) {
        avctx->extradata =
            av_mallocz(ROUND_UP_X(avctx->extradata_size +
                        FF_INPUT_BUFFER_PADDING_SIZE, 4));
        if (avctx->extradata) {
            memcpy(avctx->extradata, mem_buf + size, avctx->extradata_size);
        }
    } else {
        LOG_TRACE("no extra data.\n");
        avctx->extradata =
            av_mallocz(ROUND_UP_X(FF_INPUT_BUFFER_PADDING_SIZE, 4));
    }
}

// write the result of codec_init
static int write_codec_init_data(AVCodecContext *avctx, uint8_t *mem_buf)
{
    int size = 0;

    if (avctx->codec->type == AVMEDIA_TYPE_AUDIO) {
        int osize = av_get_bytes_per_sample(avctx->sample_fmt);

        LOG_INFO("avcodec_open. sample_fmt %d, bytes_per_sample %d\n", avctx->sample_fmt, osize);

        if ((avctx->codec_id == AV_CODEC_ID_AAC) && avctx->codec->encode2) {
            osize = av_get_bytes_per_sample(AV_SAMPLE_FMT_S16);
        }
        memcpy(mem_buf, &avctx->sample_fmt, sizeof(avctx->sample_fmt));
        size = sizeof(avctx->sample_fmt);

        // frame_size: samples per packet, initialized when calling 'init'
        memcpy(mem_buf + size, &avctx->frame_size, sizeof(avctx->frame_size));
        size += sizeof(avctx->frame_size);

        memcpy(mem_buf + size, &osize, sizeof(osize));
        size += sizeof(osize);
    }

    return size;
}

static AVCodecParserContext *maru_brill_codec_parser_init(AVCodecContext *avctx)
{
    AVCodecParserContext *parser = NULL;

    if (!avctx) {
        LOG_SEVERE("context is NULL\n");
        return NULL;
    }

    switch (avctx->codec_id) {
    case AV_CODEC_ID_MPEG4:
    case AV_CODEC_ID_VC1:
        LOG_TRACE("not using parser\n");
        break;
    case AV_CODEC_ID_H264:
        if (avctx->extradata_size == 0) {
            LOG_TRACE("H.264 with no extradata, creating parser.\n");
            parser = av_parser_init (avctx->codec_id);
        }
        break;
    default:
        parser = av_parser_init(avctx->codec_id);
        if (parser) {
            LOG_INFO("using parser: %s\n", avctx->codec->name);
        }
        break;
    }

    return parser;
}

static bool init(MaruBrillCodecState *s, int ctx_id, void *data_buf)
{
    AVCodecContext *avctx = NULL;
    AVCodec *codec = NULL;
    int size = 0, ret = -1;
    DeviceMemEntry *elem = NULL;
    uint8_t *tempbuf = NULL;
    int tempbuf_size = 0;

    LOG_TRACE("enter: %s\n", __func__);

    elem = (DeviceMemEntry *)data_buf;

    // initialize profile resource
    INIT_CODEC_PROFILE(s);

    // allocate AVCodecContext
    avctx = maru_brill_codec_alloc_context(s, ctx_id);
    if (!avctx) {
        LOG_SEVERE("[%d] failed to allocate context.\n", __LINE__);
        ret = -1;
    } else {
        codec = maru_brill_codec_find_avcodec(elem->opaque);
        if (codec) {
            size = sizeof(int32_t) + 32; // buffer size of codec_name
            read_codec_init_data(avctx, elem->opaque + size);

            AVDictionary *opts = NULL;

            if (codec->encode2) {
                avctx->gop_size = DEFAULT_VIDEO_GOP_SIZE;

                // We should set configures for some special codecs.
                switch (codec->id) {
                    case AV_CODEC_ID_AAC: // in case of aac encoder, sample format is float
                        avctx->sample_fmt = AV_SAMPLE_FMT_FLTP;
                        avctx->strict_std_compliance = FF_COMPLIANCE_EXPERIMENTAL;
                        avctx->channel_layout = av_get_default_channel_layout(avctx->channels);

                        LOG_INFO("aac encoder!! channels %d channel_layout %" PRIu64 "\n", avctx->channels, avctx->channel_layout);
                        avctx->channel_layout = av_get_default_channel_layout(avctx->channels);
                        break;
                    case AV_CODEC_ID_H264:
                        avctx->flags = 0;
                        /* if you set this, you can encode AVC format
                        avctx->flags |= CODEC_FLAG_GLOBAL_HEADER;
                        */
                        avctx->flags |= CODEC_FLAG_CLOSED_GOP;
                        avctx->flags |= CODEC_FLAG_LOOP_FILTER;

                        avctx->bit_rate = 0;
                        avctx->qmin = 1;
                        avctx->qmax = 45;
                        avctx->qcompress = 0.49;
                        av_dict_set(&opts, "aud", "1" , 0);
                        break;
                    default:
                        break;
                }
            }
            LOG_TRACE("audio sample format %d\n", avctx->sample_fmt);
            LOG_TRACE("strict_std_compliance %d\n", avctx->strict_std_compliance);

            ret = avcodec_open2(avctx, codec, &opts);
            LOG_INFO("avcodec_open. ret 0x%x ctx_id %d\n", ret, ctx_id);
            LOG_INFO("channels %d sample_rate %d sample_fmt %d "
                "channel_layout %" PRIu64 " frame_size %d\n",
                avctx->channels, avctx->sample_rate, avctx->sample_fmt,
                avctx->channel_layout, avctx->frame_size);

            tempbuf_size = (sizeof(avctx->sample_fmt) + sizeof(avctx->frame_size)
                           + sizeof(avctx->extradata_size) + avctx->extradata_size)
                           + sizeof(int);

            CONTEXT(s, ctx_id)->opened_context = true;
            CONTEXT(s, ctx_id)->parser_ctx = maru_brill_codec_parser_init(avctx);
#ifdef DUMP_DECODE_FRAME
            if (avctx->codec_type == AVMEDIA_TYPE_VIDEO) {
                dump_file = fopen(dump_image, "wb");
                if (!dump_file) {
                    LOG_INFO("failed to open a file\n");
                }
            }
#endif
        } else {
            LOG_SEVERE("failed to find codec. ctx_id: %d\n", ctx_id);
            ret = -1;
        }
    }

    tempbuf_size += sizeof(ret);

    tempbuf = g_malloc(tempbuf_size);
    if (!tempbuf) {
        LOG_SEVERE("failed to allocate a buffer\n");
        tempbuf_size = 0;
    } else {
        memcpy(tempbuf, &ret, sizeof(ret));
        size = sizeof(ret);
        if (ret < 0) {
            LOG_SEVERE("failed to open codec contex.\n");
        } else {
            size += write_codec_init_data(avctx, tempbuf + size);
            LOG_TRACE("codec_init. copyback!! size %d\n", size);
            {
                memcpy(tempbuf + size, &avctx->extradata_size, sizeof(avctx->extradata_size));
                size += sizeof(avctx->extradata_size);

                LOG_INFO("codec_init. extradata_size: %d\n", avctx->extradata_size);
                if (avctx->extradata) {
                    memcpy(tempbuf + size, avctx->extradata, avctx->extradata_size);
                    size += avctx->extradata_size;
                }
            }
        }
    }

    brillcodec_push_writequeue(s, tempbuf, tempbuf_size, ctx_id, NULL);

    LOG_TRACE("leave: %s\n", __func__);

    return true;
}

static bool deinit(MaruBrillCodecState *s, int ctx_id, void *data_buf)
{
    AVCodecContext *avctx = NULL;
    AVFrame *frame = NULL;
    AVCodecParserContext *parserctx = NULL;

    LOG_TRACE("enter: %s\n", __func__);

    avctx = CONTEXT(s, ctx_id)->avctx;
    frame = CONTEXT(s, ctx_id)->frame;
    parserctx = CONTEXT(s, ctx_id)->parser_ctx;
    if (!avctx || !frame) {
        LOG_TRACE("%d of AVCodecContext or AVFrame is NULL. "
            " Those resources have been released before.\n", ctx_id);
        return false;
    }

    LOG_INFO("close avcontext of %d\n", ctx_id);
#ifdef DUMP_DECODE_FRAME
    if (avctx->codec_type == AVMEDIA_TYPE_VIDEO) {
        if (dump_file) {
            fclose(dump_file);
            dump_file = NULL;
        }
    }
#endif

    avcodec_close(avctx);

    if (CONTEXT(s, ctx_id)->is_hwaccel) {
        CodecPlugin *plugin = CONTEXT(s, ctx_id)->state->hwaccel_plugin;
        plugin->cleanup(get_plugin_context(avctx));
    }

    if (avctx->extradata) {
        LOG_TRACE("free context extradata\n");
        av_free(avctx->extradata);
    }

    if (frame) {
        LOG_TRACE("free frame\n");
#if LIBAVUTIL_VERSION_CHECK
        avcodec_free_frame(&frame);
#else
        av_frame_free(&frame);
#endif
    }

    if (avctx) {
        LOG_TRACE("free codec context\n");
        av_free(avctx);
    }

    if (parserctx) {
        LOG_INFO("close parser context\n");
        av_parser_close(parserctx);
    }

    memset(CONTEXT(s, ctx_id), 0x00, sizeof(CodecContext));

    brillcodec_push_writequeue(s, NULL, 0, ctx_id, NULL);

    // reset profile resource
    RESET_CODEC_PROFILE();

    LOG_TRACE("leave: %s\n", __func__);

    return true;
}

inline void set_plugin_context(AVCodecContext *avctx, void *plugin_context)
{
    ((CodecContext *)avctx->opaque)->plugin_context = plugin_context;
}

inline void *get_plugin_context(AVCodecContext *avctx)
{
    return ((CodecContext *)avctx->opaque)->plugin_context;
}
