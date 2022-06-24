/*
 * Virtual Tuner Decoder Device
 *
 * Copyright (c) 2014 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  GunSoo Kim <gunsoo83.kim@samsung.com>
 *  SangHo Park <sangho1206.park@samsung.com>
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

#include "qemu/osdep.h"
#include "qemu-common.h"
#include "qemu/main-loop.h"
#include "qemu/thread.h"
#include "qemu/error-report.h"

//#include "maru_overlay.h"
#include "maru_tuner_decoder.h"
#include "hw/vigs/winsys.h"
#include "hw/vigs/work_queue.h"

#include "maru_dtv_audio.h"

#include <limits.h>

/* define debug channel */
DECLARE_DEBUG_CHANNEL(tuner_dec);

// device
#define TUNER_DECODER_VERSION       1

#define CC_PKT_SIZE             (128)
#define MAX_CC_ENTRY            (128)

#define TUNER_DECODER_MEM_SIZE         (CC_PKT_SIZE * MAX_CC_ENTRY)
#define TUNER_DECODER_REG_SIZE          (256)

#define SEND_VIDEOFRAME_TO_KERNEL   0
#define MAX_AUDIO_ENTRY             5
#define MAX_VIDEO_ENTRY             20

// for debugging
#define TUNER_DECODER_FILE_DUMP     0 // dump file path : ~/tuner_test.xxx
#define TUNER_COMPOSITE_TO_SDLFB    0
#define TUNER_COMPOSITE_TO_WSI      1
#define TUNER_PROFILE_FPS           0

#define AV_SYNC_TOLERANCE          1000 // 1000 micro seconds
#define TUNER_DEC_MAX_USLEEP       1000000

#if SEND_VIDEOFRAME_TO_KERNEL
typedef struct VideoDeviceMemEntry {
    uint8_t *buf;
    uint32_t buf_size;
    uint32_t buf_id;

    QTAILQ_ENTRY(VideoDeviceMemEntry) node;
} VideoDeviceMemEntry;
#endif

#if SEND_VIDEOFRAME_TO_KERNEL
#define TUNER_DECODER_VIDEO_ENTRY_MAX           1024
static VideoDeviceMemEntry *video_mem_entry[TUNER_DECODER_VIDEO_ENTRY_MAX];
#endif

static void *maru_tuner_video_transfer_threads(void *opaque);
static QemuThread video_transfer_thread;

static int audio_decode_packet(MaruTunerDecoderState* state, AVStream *stream, AVPacket *pkt);
static int video_decode_packet(MaruTunerDecoderState* state, AVStream *stream, AVPacket *pkt);
typedef int (*TunerDecodeFunc)(MaruTunerDecoderState* ,AVStream *, AVPacket *);
static TunerDecodeFunc decode_func[] = {
    audio_decode_packet,
    video_decode_packet,
};

MaruTunerDecoderState *g_main_decoder_state = NULL;

#if TUNER_DECODER_FILE_DUMP
#include <inttypes.h>
//static const char *pcm_filename = "tuner_test.pcm";
static const char *pgm_filename = "tuner_test.pgm";
static const char *ppm_filename = "tuner_test.ppm";
static const char *yuv_filename = "tuner_test.yuv";
#if TUNER_CAPTION_CONFIG
static const char *cc_filename = "tuner_test.cc";
#endif

static FILE *audio_outfile = NULL;
static int audio_dump_size = 0;

static FILE *yuv_outfile = NULL;
static int dump_frame_count = 0;
#endif

uint8_t tuner_video_power = 0;
uint8_t tuner_video_image_valid = 0;
uint16_t tuner_video_left = 0;
uint16_t tuner_video_top = 0;
uint16_t tuner_video_width = 0;
uint16_t tuner_video_height = 0;
uint16_t tuner_video_width_back = 0;
uint16_t tuner_video_height_back = 0;
pixman_image_t *tuner_video_image = NULL;
AVFrame *tuner_video_image_f = NULL;
pixman_image_t *tuner_video_image_back = NULL;
AVFrame *tuner_video_image_back_f = NULL;
QemuMutex tuner_dec_video_frame_mutex;

static qemu_timeval g_tuner_dec_first_tv;

char *g_stillimg_dir;
static AVFrame *stillimage = NULL;

static struct work_queue *g_render_queue = NULL;

/*
 * Must only be accessed from 'g_render_queue'.
 */
char *g_wsi_name;
static struct winsys_interface *g_wsi = NULL;

#if TUNER_COMPOSITE_TO_WSI
/*
 * Must only be accessed from 'g_render_queue'.
 */
static struct winsys_surface *g_ws_surface_y = NULL;
static struct winsys_surface *g_ws_surface_u = NULL;
static struct winsys_surface *g_ws_surface_v = NULL;

struct maru_tuner_decoder_set_output_work_item
{
    struct work_queue_item base;

    int sfc_index;
    uint32_t sfc_id;
};

struct maru_tuner_decoder_render_work_item
{
    struct work_queue_item base;

    AVFrame *frame;
    int width;
    int height;
    bool free_frame;
};

static void maru_tuner_decoder_set_output_work(struct work_queue_item *wq_item)
{
    struct maru_tuner_decoder_set_output_work_item *item = (struct maru_tuner_decoder_set_output_work_item*)wq_item;
    struct winsys_surface **ws_surface;

    switch (item->sfc_index) {
    case 0:
        ws_surface = &g_ws_surface_y;
        break;
    case 1:
        ws_surface = &g_ws_surface_u;
        break;
    case 2:
        ws_surface = &g_ws_surface_v;
        break;
    default:
        assert(0);
        ws_surface = &g_ws_surface_y;
        break;
    }

    if (*ws_surface) {
        (*ws_surface)->release(*ws_surface);
        *ws_surface = NULL;
    }

    if (item->sfc_id) {
        *ws_surface = g_wsi->acquire_surface(g_wsi, item->sfc_id);
    }

    g_free(item);
}

static void maru_tuner_decoder_render_work(struct work_queue_item *wq_item)
{
    struct maru_tuner_decoder_render_work_item *item = (struct maru_tuner_decoder_render_work_item*)wq_item;

    if (g_ws_surface_y && g_ws_surface_u && g_ws_surface_v) {
        g_ws_surface_y->draw_pixels_scaled(g_ws_surface_y,
                                           item->frame->data[0],
                                           item->width / 4,
                                           item->height);
        g_ws_surface_u->draw_pixels_scaled(g_ws_surface_u,
                                           item->frame->data[1],
                                           item->width / 4,
                                           item->height / 4);
        g_ws_surface_v->draw_pixels_scaled(g_ws_surface_v,
                                           item->frame->data[2],
                                           item->width / 4,
                                           item->height / 4);
    }

    if (item->free_frame) {
        av_free(item->frame->data[0]);
        av_free(item->frame);
    }
    g_free(item);
}

static void set_tuner_output(int sfc_index, uint32_t sfc_id)
{
    struct maru_tuner_decoder_set_output_work_item *item;

    item = g_malloc0(sizeof(*item));

    work_queue_item_init(&item->base, &maru_tuner_decoder_set_output_work);

    item->sfc_index = sfc_index;
    item->sfc_id = sfc_id;

    work_queue_add_item(g_render_queue, &item->base);
}

static void write_tuner_image(AVFrame* frame, int width, int height, bool free_frame)
{
    struct maru_tuner_decoder_render_work_item *item;

    item = g_malloc0(sizeof(*item));

    work_queue_item_init(&item->base, &maru_tuner_decoder_render_work);

    item->frame = frame;
    item->width = width;
    item->height = height;
    item->free_frame = free_frame;

    work_queue_add_item(g_render_queue, &item->base);
}
#endif

static void maru_tuner_decoder_push_videoqueue(MaruTunerDecoderState* s, AVStream* stream, AVFrame *frame, int width, int height);
static void maru_tuner_decoder_push_audioqueue(MaruTunerDecoderState* s, uint8_t *samples, int size);
static void maru_tuner_decoder_flush_queue(MaruTunerDecoderState* s, enum AVMediaType media_type);
#if TUNER_CAPTION_CONFIG
static void maru_tuner_decoder_push_ccqueue(MaruTunerDecoderState* s, AVStream *stream, AVFrameSideData *sd, int64_t pts_64);
#endif

static void maru_tuner_dec_irq_raise(MaruTunerDecoderState *s, uint32_t reason)
{
    qemu_mutex_lock(&s->state_mutex);
    s->isr |= reason;

    if (s->irq_raised == 0) {
        qemu_bh_schedule(s->bh);
        s->irq_raised = 1;
    }
    qemu_mutex_unlock(&s->state_mutex);
}

static void gen_decoder_event(MaruTunerDecoderState *s, int event_type)
{
    uint32_t reason = 0;

    LOG_TRACE("enter: %s\n", __func__);
    LOG_TRACE("event type: 0x%x\n", event_type);

    reason |= event_type << 4;
    reason |= TUNER_DECODER_ISR_EVENT;
    maru_tuner_dec_irq_raise(s, reason);

    LOG_TRACE("leave: %s\n", __func__);
}

static void maru_tuner_transfer_threads_create(MaruTunerDecoderState *s)
{
    LOG_TRACE("enter: %s\n", __func__);

    qemu_thread_create(&video_transfer_thread, "maru_tuner_video_transfer_threads",
        maru_tuner_video_transfer_threads, (void *)s, QEMU_THREAD_JOINABLE);

    LOG_TRACE("leave: %s\n", __func__);
}

static void maru_tuner_init_queue(MaruTunerDecoderState *s)
{
    LOG_TRACE("enter: %s\n", __func__);
/*
    s->dec_q[MARUDEC_TYPE_AUDIO].queue_head.aq.tqh_first = NULL;
    s->dec_q[MARUDEC_TYPE_AUDIO].queue_head.aq.tqh_last =
        &s->dec_q[MARUDEC_TYPE_AUDIO].queue_head.aq.tqh_first;

    s->dec_q[MARUDEC_TYPE_VIDEO].queue_head.vq.tqh_first = NULL;
    s->dec_q[MARUDEC_TYPE_VIDEO].queue_head.vq.tqh_last =
        &s->dec_q[MARUDEC_TYPE_VIDEO].queue_head.vq.tqh_first;
*/
//TIZEN_VERIFY
    s->dec_q[MARUDEC_TYPE_AUDIO].queue_head.aq.tqh_first = NULL;
    s->dec_q[MARUDEC_TYPE_AUDIO].queue_head.aq.tqh_circ.tql_prev = 
        &s->dec_q[MARUDEC_TYPE_AUDIO].queue_head.aq.tqh_circ;

    s->dec_q[MARUDEC_TYPE_VIDEO].queue_head.vq.tqh_first = NULL;
    s->dec_q[MARUDEC_TYPE_VIDEO].queue_head.vq.tqh_circ.tql_prev =
        &s->dec_q[MARUDEC_TYPE_VIDEO].queue_head.vq.tqh_circ;

    s->dec_q[MARUDEC_TYPE_AUDIO].elem_cnt = 0;
    s->dec_q[MARUDEC_TYPE_VIDEO].elem_cnt = 0;

#if TUNER_CAPTION_CONFIG
    s->cc_q.front_idx = 0;
    s->cc_q.rear_idx = 0;
    qemu_mutex_init(&s->cc_q.queue_mutex);
#endif

    qemu_mutex_init(&s->dec_q[MARUDEC_TYPE_VIDEO].queue_mutex);
    qemu_mutex_init(&s->dec_q[MARUDEC_TYPE_AUDIO].queue_mutex);

    qemu_sem_init(&s->dec_q[MARUDEC_TYPE_VIDEO].queue_sem_p, 0);

    LOG_TRACE("leave: %s\n", __func__);
}

static int convert_sample_fmt(enum AVSampleFormat sample_fmt)
{
    int ret_fmt = -1;

    switch (sample_fmt) {
    case AV_SAMPLE_FMT_U8:
        ret_fmt = AUDIO_FORMAT_U8;
        break;
    case AV_SAMPLE_FMT_S16:
        ret_fmt = AUDIO_FORMAT_S16;
        break;
    case AV_SAMPLE_FMT_S32:
        ret_fmt = AUDIO_FORMAT_S32;
        break;
    default:
        ret_fmt = -1;
        LOG_SEVERE("not supported sample format=%d\n", sample_fmt);
    }

    return ret_fmt;
}

static enum PixelFormat maru_tuner_dec_get_format( AVCodecContext *dec_ctx,
                                          const enum PixelFormat *pi_fmt)
{
    CodecContext *context = (CodecContext *)dec_ctx->opaque;
    MaruTunerDecoderState *s = (MaruTunerDecoderState *)context->state;
    const AVPixFmtDescriptor *dsc = NULL;
    bool can_hwaccel = false;
    int i = 0;
    uint8_t flag_hwaccel = 0;

    if (!s->hwaccel_plugin ||
        !check_av_hw_accel(dec_ctx->codec_id)) {
        goto end;
    }

    /* Enumerate available formats */
    for(i = 0; pi_fmt[i] != PIX_FMT_NONE; i++)
    {
        dsc = av_pix_fmt_desc_get(pi_fmt[i]);
        if (dsc == NULL) {
            continue;
        }

        flag_hwaccel = (dsc->flags & PIX_FMT_HWACCEL) != 0;
        if (flag_hwaccel) {
            can_hwaccel = true;
        }
        LOG_TRACE("available decoder output format %d (%s)\n", pi_fmt[i], dsc->name);
    }

    if (!can_hwaccel) {
        goto end;
    }

    void *plugin_context = s->hwaccel_plugin->setup(dec_ctx, dec_ctx->width, dec_ctx->height);
    if (!plugin_context) {
        LOG_SEVERE("Failed to setup DXVA module\n");
        goto end;
    }
    set_plugin_context(dec_ctx, plugin_context);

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
    /* Fallback to default behaviour */
    return avcodec_default_get_format(dec_ctx, pi_fmt);
}

static int maru_tuner_dec_get_buffer(struct AVCodecContext *dec_ctx, AVFrame *frame) {
    CodecContext *context = (CodecContext *)dec_ctx->opaque;
    MaruTunerDecoderState *s = (MaruTunerDecoderState *)context->state;

    if (context->is_hwaccel) {
        return s->hwaccel_plugin->get_buffer(dec_ctx, frame);
    }

    return avcodec_default_get_buffer(dec_ctx, frame);
}

static void maru_tuner_dec_release_buffer(struct AVCodecContext *dec_ctx, AVFrame *frame) {
    CodecContext *context = (CodecContext *)dec_ctx->opaque;
    MaruTunerDecoderState *s = (MaruTunerDecoderState *)context->state;

    if (context->is_hwaccel) {
        return s->hwaccel_plugin->release_buffer(dec_ctx, frame);
    }

    return avcodec_default_release_buffer(dec_ctx, frame);
}

int maru_tuner_dec_init_ctx(MaruTunerDecoderState* s, AVStream* stream)
{
    AVCodecContext *dec_ctx = NULL;
    AVCodec *dec = NULL;
    int ret = 0;

    LOG_TRACE("enter: %s\n", __func__);

    if (s == NULL || stream == NULL) {
        LOG_SEVERE("Invalid parameter.\n");
        return -1;
    }

    dec_ctx = stream->codec;
    if (dec_ctx->codec_type == AVMEDIA_TYPE_VIDEO) {
        dec_ctx->get_format = maru_tuner_dec_get_format;
        dec_ctx->get_buffer = maru_tuner_dec_get_buffer;
        dec_ctx->reget_buffer = avcodec_default_reget_buffer;
        dec_ctx->release_buffer = maru_tuner_dec_release_buffer;


        /* FIXME:
        remove the brillcodec dependency in CodecContext. */
        s->context.state = (MaruBrillCodecState *)s;
        s->context.frame = avcodec_alloc_frame();
        dec_ctx->opaque = (void *)&s->context;

#if TUNER_COMPOSITE_TO_SDLFB
        tuner_video_power = 1;
#endif
        LOG_TRACE("MPEG video pix_fmt=%d\n", dec_ctx->pix_fmt);

        /* init video state */
        qemu_mutex_lock(&s->av_state.av_mutex);
        s->av_state.video_time = 0;
        s->av_state.video_last_pts = AV_NOPTS_VALUE;
        s->av_state.video_start_pts = AV_NOPTS_VALUE;
        s->av_state.av_diff_pts = AV_NOPTS_VALUE;
        s->av_state.is_first = 1;
        qemu_mutex_unlock(&s->av_state.av_mutex);

        /* for decoder event state */
        qemu_mutex_lock(&s->video_event.ve_mutex);
        s->video_event.vlock = 0;
        s->video_event.vinfo = 0;
        s->video_event.unmute = 0;
        s->video_event.first_avsync = 0;
        qemu_mutex_unlock(&s->video_event.ve_mutex);
    }

    if (dec_ctx->codec_type == AVMEDIA_TYPE_AUDIO) {
        /* init audio state */
        qemu_mutex_lock(&s->av_state.av_mutex);
        s->av_state.sample_rate = dec_ctx->sample_rate;
        s->av_state.channels = dec_ctx->channels;
        s->av_state.pop_size = 0;
        s->av_state.audio_start_pts = AV_NOPTS_VALUE;
        s->av_state.sample_fmt = convert_sample_fmt(dec_ctx->sample_fmt);
        qemu_mutex_unlock(&s->av_state.av_mutex);

#ifndef QTEST_TIZEN
        maru_dtv_audio_setup(s->av_state.sample_rate, s->av_state.channels, s->av_state.sample_fmt, 0);
        maru_dtv_audio_set_active(1);
#endif
    }

    /* find decoder for the stream */
    LOG_TRACE ("codec id is %d\n", dec_ctx->codec_id);
    if (dec_ctx->codec_id == AV_CODEC_ID_MPEG1VIDEO) {
        LOG_INFO ("Change AV_CODEC_ID_MPEG1VIDEO to AV_CODEC_ID_MPEG2VIDEO\n");
        dec_ctx->codec_id = AV_CODEC_ID_MPEG2VIDEO;
    } else if (dec_ctx->codec_id == AV_CODEC_ID_MP3) {
        LOG_INFO ("Change AV_CODEC_ID_MP3 to AV_CODEC_ID_MP2\n");
        dec_ctx->codec_id = AV_CODEC_ID_MP2;
    }
    dec = avcodec_find_decoder(dec_ctx->codec_id);
    if (!dec) {
        LOG_SEVERE("Failed to find decoder(%d)\n", dec_ctx->codec_id);
        return -1;
    }
    LOG_TRACE("decoder name : %s\n", dec->long_name);

    if (check_av_hw_accel(dec_ctx->codec_id)) {
        dec_ctx->thread_type &= ~FF_THREAD_SLICE;
    }

    /* init the decoder */
    ret = avcodec_open2(dec_ctx, dec, NULL);
    if (ret < 0) {
        LOG_SEVERE("Failed to open decoder(%s)\n", dec->name);
        return -1;
    }
    LOG_TRACE("avcodec_open() success!\n");

    LOG_TRACE("leave: %s\n", __func__);

    return ret;
}

#if TUNER_DECODER_FILE_DUMP
#if 0
static void pcm_save(int16_t *samples, int size)
{
    char *home_path = NULL;
    char pcm_file_path[PATH_MAX] = {0,};

    home_path = getenv("HOME");
    sprintf(pcm_file_path, "%s/%s", home_path, pcm_filename);
    LOG_TRACE("pcm_file_path: %s\n", pcm_file_path);

    LOG_TRACE("pcm_save : size=%d\n", size);

    if (audio_outfile == NULL) {
        audio_outfile = fopen(pcm_file_path,"w");
        if (audio_outfile == NULL) {
            LOG_SEVERE("file open fail, %s: %s\n", pcm_file_path, strerror(errno));
            return;
        }
    }

    fwrite(samples, 1, size, audio_outfile);
}
#endif
#endif

static uint8_t *resample_audio(AVCodecContext * avctx, AVFrame *samples, int *out_size)
{
    AVAudioResampleContext *avr = NULL;
    uint8_t *resample_audio = NULL;
    int buffer_size = 0, out_linesize = 0;
    int nb_samples = samples->nb_samples;
    int out_sample_fmt = AV_SAMPLE_FMT_S16;

#if 0
    LOG_TRACE("channel_layout=%d\n", avctx->channel_layout);
    LOG_TRACE("sample_fmt=%d\n", avctx->sample_fmt);
    LOG_TRACE("channels=%d\n", avctx->channels);
    LOG_TRACE("sample_rate=%d\n", avctx->sample_rate);
#endif

    avr = avresample_alloc_context();
    if (!avr) {
        LOG_SEVERE("failed to allocate avresample context\n");
        return NULL;
    }

    av_opt_set_int(avr, "in_channel_layout", avctx->channel_layout, 0);
    av_opt_set_int(avr, "in_sample_fmt", avctx->sample_fmt, 0);
    av_opt_set_int(avr, "in_sample_rate", avctx->sample_rate, 0);
    av_opt_set_int(avr, "out_channel_layout", avctx->channel_layout, 0);
    av_opt_set_int(avr, "out_sample_fmt", out_sample_fmt, 0);
    av_opt_set_int(avr, "out_sample_rate", avctx->sample_rate, 0);

    LOG_TRACE("open avresample context\n");
    if (avresample_open(avr) < 0) {
        LOG_SEVERE("failed to open avresample context\n");
        avresample_free(&avr);
        return NULL;
    }

    *out_size =
        av_samples_get_buffer_size(&out_linesize, avctx->channels,
                                    nb_samples, out_sample_fmt, 0);

    resample_audio = av_mallocz(*out_size);
    if (!resample_audio) {
        LOG_SEVERE("failed to allocate resample buffer\n");
        avresample_close(avr);
        avresample_free(&avr);
        return NULL;
    }

    buffer_size = avresample_convert(avr, &resample_audio,
        out_linesize, nb_samples,
        samples->data, samples->linesize[0],
        samples->nb_samples);

    LOG_TRACE("resample_audio out_size %d buffer_size %d\n", *out_size, buffer_size);

    avresample_close(avr);
    avresample_free(&avr);

    return resample_audio;
}

static int audio_decode_packet(MaruTunerDecoderState* s, AVStream *stream, AVPacket *pkt)
{
    AVCodecContext *dec_ctx = NULL;
    int ret = 0;
    AVFrame *decoded_frame = NULL;
    int got_frame = 0;

    LOG_TRACE("enter: %s\n", __func__);

    dec_ctx = stream->codec;

    decoded_frame = avcodec_alloc_frame();

    /* decode audio frame */
    if (!decoded_frame) {
        LOG_SEVERE("failed to allocate an outbuf of audio.\n");
        return -1;
    } else {
        ret = avcodec_decode_audio4(dec_ctx, decoded_frame, &got_frame, pkt);
        if (ret < 0) {
            LOG_SEVERE("Error decoding audio frame\n");
            av_freep(&decoded_frame);
            return -1;
        }
        ret = FFMIN(ret, pkt->size);
        LOG_TRACE("decoding audio. ret %d, out_size %d\n", ret, decoded_frame->linesize[0]);

        if (got_frame && (decoded_frame->linesize[0] > 0)) {
            uint8_t *dup_samples = NULL;
            int buffer_size = 0;

            qemu_mutex_lock(&s->av_state.av_mutex);
            if (s->av_state.audio_start_pts == AV_NOPTS_VALUE) {
                s->av_state.audio_start_pts = pkt->pts;
                LOG_TRACE("audio_start pts=%"PRIu64"\n", s->av_state.audio_start_pts);
            }
            qemu_mutex_unlock(&s->av_state.av_mutex);

            dup_samples = resample_audio(dec_ctx, decoded_frame, &buffer_size);
            if (dup_samples == NULL) {
                LOG_SEVERE("decode_audio. failed to allocate memory\n");
                av_freep(&decoded_frame);
                return -1;
            }

            maru_tuner_decoder_push_audioqueue(s, dup_samples, buffer_size);
        }
    }

    av_freep(&decoded_frame);

    LOG_TRACE("leave: %s\n", __func__);

    return ret;
}

#if TUNER_DECODER_FILE_DUMP
static void pgm_save(AVPicture *frame, int xsize, int ysize)
{
    FILE *f;
    int i;
    char *home_path = NULL;
    char pgm_file_path[PATH_MAX] = {0,};

    home_path = getenv("HOME");
    sprintf(pgm_file_path, "%s/%s", home_path, pgm_filename);
    LOG_TRACE("pgm_file_path: %s\n", pgm_file_path);

    LOG_TRACE("pgm_save : linesize=%d, xsize=%d, ysize=%d\n", frame->linesize[0], xsize, ysize);

    f = fopen(pgm_file_path,"w");
    if (f == NULL) {
        LOG_SEVERE("file open fail, %s: %s\n", pgm_file_path, strerror(errno));
        return;
    }

    fprintf(f,"P5\n%d %d\n%d\n",xsize,ysize,255);
    for(i=0;i<ysize;i++)
        fwrite(frame->data[0] + i * frame->linesize[0],1,xsize,f);

    fclose(f);
}

static void ppm_save(AVPicture* RGB_frame, int width, int height)
{
    FILE *f;
    int i, j;
    int linesize;
    char *home_path = NULL;
    char ppm_file_path[PATH_MAX] = {0,};

    home_path = getenv("HOME");
    sprintf(ppm_file_path, "%s/%s", home_path, ppm_filename);
    LOG_TRACE("ppm_file_path: %s\n", ppm_file_path);

    linesize = RGB_frame->linesize[0];
    LOG_TRACE("ppm_save : linesize=%d, width=%d, height=%d\n", linesize, width, height);

    f = fopen(ppm_file_path,"w");
    if (f == NULL) {
        LOG_SEVERE("file open fail, %s: %s\n", ppm_file_path, strerror(errno));
        return;
    }

    fprintf(f,"%c%c\n%d %d\n%d\n",'P','6',width,height,255);
    for(i=0; i<height; i++) {
        for(j=0; j<linesize; j+=4) {
            fwrite(RGB_frame->data[0]+ i*linesize+ j+2, 1, 1, f);
            fwrite(RGB_frame->data[0]+ i*linesize+ j+1, 1, 1, f);
            fwrite(RGB_frame->data[0]+ i*linesize+ j, 1, 1, f);
        }
    }

    fclose(f);
}

static void yuv_save(AVPicture* frame, int width, int height)
{
    int pic_size;
    uint8_t * out_buf = NULL;
    char *home_path = NULL;
    char yuv_file_path[PATH_MAX] = {0,};

    home_path = getenv("HOME");
    sprintf(yuv_file_path, "%s/%s", home_path, yuv_filename);
    LOG_TRACE("yuv_file_path: %s\n", yuv_file_path);

    pic_size = avpicture_get_size(PIX_FMT_YUV420P, width, height);

    LOG_TRACE("yuv_save : pic_size=%d, width=%d, height=%d\n", pic_size, width, height);
    out_buf = av_mallocz(pic_size);

    if (yuv_outfile == NULL) {
        yuv_outfile = fopen(yuv_file_path,"w");
        if (yuv_outfile == NULL) {
            LOG_SEVERE("file open fail, %s: %s\n", yuv_file_path, strerror(errno));
            return;
        }
    }

    avpicture_layout(frame, PIX_FMT_YUV420P, width, height, out_buf, pic_size);
    fwrite(out_buf, pic_size, 1, yuv_outfile);

    av_free(out_buf);
}

#if TUNER_CAPTION_CONFIG
static void cc_save(AVFrameSideData *sd)
{
    char *home_path = NULL;
    char cc_file_path[PATH_MAX] = {0,};
    static FILE *cc_outfile = NULL;

    home_path = getenv("HOME");
    sprintf(cc_file_path, "%s/%s", home_path, cc_filename);
    LOG_TRACE("cc_file_path: %s\n", cc_file_path);

    if (cc_outfile == NULL) {
        cc_outfile = fopen(cc_file_path,"w");
        if (cc_outfile == NULL) {
            LOG_SEVERE("file open fail, %s: %s\n", cc_file_path, strerror(errno));
            return;
        }
    }

    fwrite(sd->data, sd->size, 1, cc_outfile);
}
#endif /* TUNER_CAPTION_CONFIG */
#endif

#if TUNER_COMPOSITE_TO_SDLFB
#if 1
static void tuner_do_pixman_scale(void *src_data, int src_w, int src_h,
        void *dst_data, int dst_w, int dst_h)
{
    pixman_image_t *src = NULL;
    pixman_image_t *dst = NULL;
    double sx = 0;
    double sy = 0;
    pixman_transform_t matrix;
    struct pixman_f_transform matrix_f;

    src = pixman_image_create_bits(PIXMAN_a8r8g8b8,
            src_w, src_h, src_data, src_w * 4);
    dst = pixman_image_create_bits(PIXMAN_a8r8g8b8,
            dst_w, dst_h, dst_data, dst_w * 4);

    sx = (double)src_w / (double)dst_w;
    sy = (double)src_h / (double)dst_h;
    pixman_f_transform_init_identity(&matrix_f);
    pixman_f_transform_scale(&matrix_f, NULL, sx, sy);
    pixman_transform_from_pixman_f_transform(&matrix, &matrix_f);
    pixman_image_set_transform(src, &matrix);
    pixman_image_set_filter(src, PIXMAN_FILTER_BILINEAR, NULL, 0);
    pixman_image_composite(PIXMAN_OP_SRC, src, NULL, dst,
            0, 0, 0, 0, 0, 0,
            dst_w, dst_h);

    pixman_image_unref(src);
    pixman_image_unref(dst);

    return;
}

static void write_tuner_image(AVFrame* frame, int width, int height, bool free_frame)
{
    /* scale & composite to overlay */
    qemu_mutex_lock(&tuner_dec_video_frame_mutex);
    if (overlay0_power) {
        tuner_do_pixman_scale((void *)frame->data[0],
                width, height,
                overlay_ptr,
                overlay0_width, overlay0_height);
    }
    if (overlay1_power) {
        tuner_do_pixman_scale((void *)frame->data[0],
                width, height,
                overlay_ptr + OVERLAY1_REG_OFFSET,
                overlay1_width, overlay1_height);
    }
    qemu_mutex_unlock(&tuner_dec_video_frame_mutex);

    /* free */
    if (free_frame) {
        av_free(frame->data[0]);
        av_free(frame);
    }
}
#else
static void write_tuner_image(AVFrame* frame, int width, int height)
{
    qemu_mutex_lock(&tuner_dec_video_frame_mutex);
    if (tuner_video_image_back != NULL) {
        pixman_image_unref(tuner_video_image_back);
        tuner_video_image_back = NULL;
        av_free(tuner_video_image_back_f->data[0]);
        av_free(tuner_video_image_back_f);
        LOG_TRACE("release the pixman image for tuner video stream.\n");
    }

    if (tuner_video_image != NULL) {
        tuner_video_image_back = tuner_video_image;
        tuner_video_image_back_f = tuner_video_image_f;
        tuner_video_image_valid = 0;
        tuner_video_image = NULL;
        tuner_video_width_back = tuner_video_width;
        tuner_video_height_back = tuner_video_height;
    }
    qemu_mutex_unlock(&tuner_dec_video_frame_mutex);

    tuner_video_width = width;
    tuner_video_height = height;
    tuner_video_image = pixman_image_create_bits(PIXMAN_x8r8g8b8,
                    width, height,(uint32_t *)frame->data[0], frame->linesize[0]);

    LOG_TRACE("create the pixman image for tuner video stream.\n");
    tuner_video_image_valid = 1;
    tuner_video_image_f = frame;
    tuner_video_image_f->data[0] = frame->data[0];
}
#endif
#endif

static int video_decode_packet(MaruTunerDecoderState* s, AVStream *stream, AVPacket *pkt)
{
    AVCodecContext *dec_ctx = NULL;
    AVFrame *frame = NULL;
#if TUNER_CAPTION_CONFIG
    AVFrameSideData *sd = NULL;
#endif

    int ret = 0;
    int got_frame = 0;


    LOG_TRACE("enter: %s\n", __func__);

    /* generate vlock decoder event */
    /* MUST check the lock order.
        video event mutex lock
        -> device state lock */
    qemu_mutex_lock(&s->video_event.ve_mutex);
    if (!s->video_event.vlock) {
        s->video_event.vlock = 1;
        gen_decoder_event(s, TUNER_DECODER_VLOCK_EVENT);
    }
    qemu_mutex_unlock(&s->video_event.ve_mutex);

    dec_ctx = stream->codec;
    frame = s->context.frame;
    avcodec_get_frame_defaults(frame);
    got_frame = 0;

    /* decode video frame */
    ret = avcodec_decode_video2(dec_ctx, frame, &got_frame, pkt);
    if (ret < 0) {
        LOG_SEVERE("Error decoding video frame\n");
    }

    if (got_frame) {
        AVFrame *copied_frame = NULL;
        int width = frame->width;
        int height = frame->height;
        uint32_t i;

        LOG_TRACE("got frame.\n");

        /* generate video info decoder event */
        /* MUST check the lock order.
            video event mutex lock
            -> device state lock */
        qemu_mutex_lock(&s->video_event.ve_mutex);
        if (!s->video_event.vinfo) {
            s->video_event.vinfo = 1;
            gen_decoder_event(s, TUNER_DECODER_VINFO_EVENT);
        }
        qemu_mutex_unlock(&s->video_event.ve_mutex);

        qemu_mutex_lock(&s->av_state.av_mutex);
        if (s->av_state.video_start_pts == AV_NOPTS_VALUE) {
            s->av_state.video_start_pts = pkt->pts;
            LOG_TRACE("video_start pts=%"PRIu64"\n", s->av_state.video_start_pts);
        }
        qemu_mutex_unlock(&s->av_state.av_mutex);

#if TUNER_DECODER_FILE_DUMP
        dump_frame_count++;
        if (dump_frame_count == 10) {
            pgm_save((AVPicture *)frame, dec_ctx->width, dec_ctx->height);
        }
        if (dump_frame_count >= 50 && dump_frame_count <= 100) {
            yuv_save((AVPicture *)frame, dec_ctx->width, dec_ctx->height);
        }
#endif
        copied_frame = avcodec_alloc_frame();

        copied_frame->data[0] = av_malloc(width * height + (width * height / 2));
        copied_frame->data[1] = copied_frame->data[0] + width * height;
        copied_frame->data[2] = copied_frame->data[1] + width * height / 4;

        if (s->context.is_hwaccel) {
            s->hwaccel_plugin->get_picture(copied_frame->data[0], frame);
        } else {
            for (i = 0; i < height; ++i) {
                memcpy(copied_frame->data[0] + width * i,
                        frame->data[0] + frame->linesize[0] * i,
                        width);
            }

            for (i = 0; i < height / 2; ++i) {
                memcpy(copied_frame->data[1] + (width / 2) * i,
                        frame->data[1] + frame->linesize[1] * i,
                        (width / 2));
                memcpy(copied_frame->data[2] + (width / 2) * i,
                        frame->data[2] + frame->linesize[2] * i,
                        (width / 2));
            }
        }

        copied_frame->pkt_pts = frame->pkt_pts;
        copied_frame->repeat_pict = frame->repeat_pict;

        maru_tuner_decoder_push_videoqueue(s, stream, copied_frame, width, height);

#if TUNER_CAPTION_CONFIG
        /* get AVFrameSideData for CC(closed caption) data. */
        sd = av_frame_get_side_data(frame, AV_FRAME_DATA_A53_CC);
        if (sd != NULL) {
#if TUNER_DECODER_FILE_DUMP
            cc_save(sd);
#endif
            /* push cc data to queue */
            maru_tuner_decoder_push_ccqueue(s, stream, sd, RGB_frame->pkt_pts);
        }
#endif
    }

    LOG_TRACE("leave: %s\n", __func__);

    return ret;
}

int maru_tuner_dec_decode_pkt(MaruTunerDecoderState* s, AVStream *stream, AVPacket *pkt)
{
    AVPacket orig_pkt;
    int media_type = 0;
    int decode_type = 0;
    int ret = 0;
    int decoded_size = 0;

    LOG_TRACE("enter: %s\n", __func__);

    if (s == NULL || stream == NULL || pkt == NULL) {
        LOG_SEVERE("Invalid parameter.\n");
        if (pkt != NULL) {
            av_free_packet(pkt);
        }
        return -1;
    }

    media_type = stream->codec->codec_type;
    if (media_type == AVMEDIA_TYPE_AUDIO) {
        decode_type = MARUDEC_TYPE_AUDIO;
    } else if (media_type == AVMEDIA_TYPE_VIDEO) {
        decode_type = MARUDEC_TYPE_VIDEO;
    } else {
        LOG_SEVERE("Unknown media type(%d)\n", media_type);
        return -1;
    }

    orig_pkt = *pkt;

    do {
        decoded_size = decode_func[decode_type](s, stream, pkt);
        LOG_TRACE("decode packet: AVPacket->size=%d, decoded_size=%d\n", pkt->size, decoded_size);
        if (decoded_size < 0) {
            ret = -1;
            break;
        }
        pkt->data += decoded_size;
        pkt->size -= decoded_size;
    } while(pkt->size > 0);

    av_free_packet(&orig_pkt);

    LOG_TRACE("leave: %s\n", __func__);

    return ret;
}

int maru_tuner_dec_deinit_ctx(MaruTunerDecoderState* s, AVStream* stream)
{
    int ret = 0;
    AVCodecContext *dec_ctx = NULL;

    LOG_TRACE("enter: %s\n", __func__);

    if (s == NULL || stream == NULL) {
        LOG_SEVERE("Invalid parameter.\n");
        return -1;
    }

    dec_ctx = stream->codec;

    /* flush queue */
    maru_tuner_decoder_flush_queue(s, dec_ctx->codec_type);

    /* free avframe struct. */
    if (dec_ctx->codec_type == AVMEDIA_TYPE_VIDEO) {
        qemu_mutex_lock(&s->av_state.av_mutex);
        s->av_state.video_time = 0;
        s->av_state.video_last_pts = AV_NOPTS_VALUE;
        s->av_state.video_start_pts = AV_NOPTS_VALUE;
        s->av_state.av_diff_pts = AV_NOPTS_VALUE;
        s->av_state.is_first = 0;
        qemu_mutex_unlock(&s->av_state.av_mutex);

        /* for decoder event state */
        qemu_mutex_lock(&s->video_event.ve_mutex);
        s->video_event.vlock = 0;
        s->video_event.vinfo = 0;
        qemu_mutex_unlock(&s->video_event.ve_mutex);

        if (s->context.is_hwaccel) {
            s->hwaccel_plugin->cleanup(get_plugin_context(dec_ctx));
        }

        av_free(s->context.frame);
        memset(&s->context, 0x00, sizeof(CodecContext));

#if TUNER_COMPOSITE_TO_SDLFB
        /* free pixman image */
        qemu_mutex_lock(&tuner_dec_video_frame_mutex);
        tuner_video_power = 0;
        if (tuner_video_image_back != NULL) {
            pixman_image_unref(tuner_video_image_back);
            tuner_video_image_back = NULL;
        }
        if (tuner_video_image != NULL) {
            pixman_image_unref(tuner_video_image);
            tuner_video_image = NULL;
        }
        qemu_mutex_unlock(&tuner_dec_video_frame_mutex);
#endif

#if TUNER_DECODER_FILE_DUMP
        /* release video dump file */
        if (yuv_outfile != NULL) {
            fclose(yuv_outfile);
            yuv_outfile = NULL;
        }
        dump_frame_count = 0;
#endif
    }

    if (dec_ctx->codec_type == AVMEDIA_TYPE_AUDIO) {
        qemu_mutex_lock(&s->av_state.av_mutex);
        s->av_state.sample_rate = 0;
        s->av_state.channels = 0;
        s->av_state.sample_fmt = 0;
        s->av_state.pop_size = 0;
        s->av_state.audio_start_pts = AV_NOPTS_VALUE;
        qemu_mutex_unlock(&s->av_state.av_mutex);
#ifndef QTEST_TIZEN
        maru_dtv_audio_set_active(0);
        maru_dtv_audio_close();
#endif

#if TUNER_DECODER_FILE_DUMP
        /* release audio dump file */
        if (audio_outfile != NULL) {
            fclose(audio_outfile);
            audio_outfile = NULL;
            audio_dump_size = 0;
        }
        dump_frame_count = 0;
#endif
    }

    /* close decoder context */
    avcodec_close(dec_ctx);

    LOG_TRACE("leave: %s\n", __func__);

    return ret;
}

static inline bool _is_videoq_full(MaruTunerDecoderState* s)
{
    if (s->dec_q[MARUDEC_TYPE_VIDEO].elem_cnt >= MAX_VIDEO_ENTRY) {
        LOG_TRACE("video queue is FULL\n");
        return true;
    }
    return false;
}

static inline bool _is_audioq_full(MaruTunerDecoderState* s)
{
    if (s->dec_q[MARUDEC_TYPE_AUDIO].elem_cnt >= MAX_AUDIO_ENTRY) {
        LOG_TRACE("audio queue is FULL\n");
        return true;
    }
    return false;
}

bool maru_tuner_dec_queue_is_full(MaruTunerDecoderState* s)
{
    /* If no audio, the criterion is video queue.
     * If there are both of audio and video, the criterion is audio queue.
     */
    if (s->av_state.audio_start_pts == AV_NOPTS_VALUE) {
        return _is_videoq_full(s);
    }

    return _is_audioq_full(s);
}

static void load_still_image(void)
{
    int width = 1920;
    int height = 1080;
    int fd = 0;
    int nread = 0;
    int offset = 0;
    int ret = 0;
    char image_path[PATH_MAX] = {0,};

    if (g_stillimg_dir == NULL) {
        LOG_SEVERE("Failed to dtv image path\n");
        return;
    }

    stillimage = avcodec_alloc_frame();
    ret = avpicture_alloc((AVPicture *)stillimage, AV_PIX_FMT_YUV420P, width, height);
    if (ret < 0) {
        LOG_SEVERE("Error allocate AVPicture for still image\n");
        av_free(stillimage);
        stillimage = NULL;
        return;
    }

    stillimage->width = width;
    stillimage->height = height;

    snprintf(image_path, sizeof(image_path), "%s/DTV_%dx%d.yuv420p", g_stillimg_dir, width, height);

    LOG_INFO("load %s file\n", image_path);
    if ((fd = open(image_path, O_RDONLY | O_BINARY)) == -1)
    {
        LOG_SEVERE("Failed to open dtv still image file. errstr(%s)\n", strerror(errno));
        av_free(stillimage->data[0]);
        av_free(stillimage);
        stillimage = NULL;
        return;
    }

    do {
        offset += nread;
        nread = read(fd, stillimage->data[0]+offset, 128);
    } while(nread > 0);
}

int maru_tuner_dec_set_stillimage(MaruTunerDecoderState* s, bool on)
{
    int ret = 0;

    if (s == NULL) {
        LOG_SEVERE("Error : Invalid decoder state\n");
        ret = -1;
        return ret;
    }

    s->stillimage_on = on;

    if (!on) {
        LOG_TRACE("turn off still image\n");

        /* for decoder event state */
        qemu_mutex_lock(&s->video_event.ve_mutex);
        s->video_event.vlock = 0;
        s->video_event.vinfo = 0;
        qemu_mutex_unlock(&s->video_event.ve_mutex);
        return ret;
    }

    LOG_TRACE("turn on still image\n");

    /* for decoder event state */
    qemu_mutex_lock(&s->video_event.ve_mutex);
    s->video_event.vlock = 1;
    s->video_event.vinfo = 1;
    s->video_event.unmute = 1;
    qemu_mutex_unlock(&s->video_event.ve_mutex);

    gen_decoder_event(s, TUNER_DECODER_VLOCK_EVENT
                        |TUNER_DECODER_VINFO_EVENT
                        |TUNER_DECODER_UNMUTE_EVENT);


    if (stillimage != NULL) {
        maru_tuner_decoder_push_videoqueue(s, NULL, stillimage,
                                        stillimage->width, stillimage->height);
    }

    return ret;
}

static int64_t update_video_time(MaruTunerDecoderState *s, AVFrame *frame, int time_base_num, int time_base_den)
{
    AVRational time_base;
    int64_t play_pts = 0;
    int64_t diff_pts;
    int64_t play_time = 0;
    int64_t video_time = AV_NOPTS_VALUE;

    time_base.num = time_base_num;
    time_base.den = time_base_den;

    qemu_mutex_lock(&s->av_state.av_mutex);

    if ((s->av_state.av_diff_pts == AV_NOPTS_VALUE || s->av_state.av_diff_pts == 0)
        && s->av_state.video_start_pts != AV_NOPTS_VALUE) {
        if (s->av_state.audio_start_pts == AV_NOPTS_VALUE)
            diff_pts = 0;
        else
            diff_pts = s->av_state.video_start_pts - s->av_state.audio_start_pts;

        s->av_state.av_diff_pts = diff_pts;
    }

    if (s->av_state.av_diff_pts != AV_NOPTS_VALUE) {
        s->av_state.video_last_pts = frame->pkt_pts;

        play_pts = s->av_state.video_last_pts - s->av_state.video_start_pts + s->av_state.av_diff_pts;
        play_time = av_rescale_q(play_pts, time_base, AV_TIME_BASE_Q);
        LOG_TRACE("avsync last=%"PRIu64", start=%"PRIu64", av_diff=%"PRIu64"\n",
                s->av_state.video_last_pts, s->av_state.video_start_pts, s->av_state.av_diff_pts);
        LOG_TRACE("avsync play_pts=%"PRIu64", play_time=%"PRIu64"\n", play_pts, play_time);

        s->av_state.video_time = play_time;

        video_time = s->av_state.video_time;
    }
    qemu_mutex_unlock(&s->av_state.av_mutex);

#if 0
    /* for MPEG2, the frame can be repeated, so we update the
       clock accordingly */
    LOG_TRACE("repeat_pict=%d\n", frame->repeat_pict);
    s->av_state.video_time += frame->repeat_pict * (int64_t)(fps* 0.5);
#endif

    return video_time;
}

static int64_t get_audio_write_buf_size(MaruTunerDecoderState *s)
{
    TunerDecQueueInfo* q = NULL;
    int64_t audio_pop_size = 0;

    q = &s->dec_q[MARUDEC_TYPE_AUDIO];

    qemu_mutex_lock(&q->queue_mutex);
    audio_pop_size = s->av_state.pop_size;
    qemu_mutex_unlock(&q->queue_mutex);

    return audio_pop_size;
}

static int64_t get_audio_time(MaruTunerDecoderState *s)
{
    int64_t write_buf_size = 0;
    int64_t ret = 0;
    double audio_time = 0;

    write_buf_size = get_audio_write_buf_size(s);
    LOG_TRACE("audio write_buf_size=%d\n", write_buf_size);

    if (write_buf_size > 0 && s->av_state.sample_rate != 0 && s->av_state.channels != 0) {
        qemu_mutex_lock(&s->av_state.av_mutex);
        audio_time = ((double)write_buf_size) / ((double)(s->av_state.sample_rate * s->av_state.channels * 2));
        qemu_mutex_unlock(&s->av_state.av_mutex);

        ret = (int64_t)(audio_time*1000000);
    }

    return ret;
}


static int maru_tuner_dec_set_delay(MaruTunerDecoderState *s,
                                    int64_t video_time, int64_t ref, uint32_t *delay)
{
    int64_t delay_64 = 0;

    if (video_time < ref) {
        LOG_TRACE("avsync This frame will be dropped\n");
        return -1;
    }

    delay_64 = video_time - ref;
    if (delay_64 > UINT_MAX) {
        *delay = UINT_MAX;
    } else {
        *delay = delay_64;
    }
    LOG_TRACE("avsync delay=%u micro sec\n", *delay);

    qemu_mutex_lock(&s->video_event.ve_mutex);
    if (!s->video_event.unmute) {
        s->video_event.first_avsync = 1;
    }
    qemu_mutex_unlock(&s->video_event.ve_mutex);

    return 0;
}

static int maru_tuner_dec_av_sync(MaruTunerDecoderState *s, AVFrame *frame,
                            int time_base_num, int time_base_den, uint32_t *pdelay)
{
    int64_t audio_time = 0;
    int64_t video_time = 0;
    int64_t ref_time= 0;
    qemu_timeval curr_tv;
    qemu_timeval delta_tv;
    int ret = 0;
#if TUNER_PROFILE_FPS
    static int total_frame = 0;
    static int drop_frame = 0;
#endif

    if (s->av_state.is_first) {
        if (qemu_gettimeofday(&g_tuner_dec_first_tv) < 0) {
            LOG_WARNING("(%s) avsync gettimeofday error. errno=%d\n", __func__, errno);
        }
        s->av_state.is_first = 0;
        LOG_TRACE("(%s) avsync tv_sec=%d, tv_usec=%d\n",
                    __func__, g_tuner_dec_first_tv.tv_sec, g_tuner_dec_first_tv.tv_usec);
    }

    qemu_mutex_lock(&s->av_state.av_mutex);
    LOG_TRACE("avsync video_last_pts=%"PRIu64", pkt_pts=%"PRIu64", video_start_pts=%"PRIu64"\n",
               s->av_state.video_last_pts, frame->pkt_pts, s->av_state.video_start_pts);
    if (s->av_state.video_last_pts == AV_NOPTS_VALUE || s->av_state.video_last_pts > frame->pkt_pts) {
        s->av_state.video_last_pts = frame->pkt_pts;
        s->av_state.video_start_pts = s->av_state.video_last_pts;
        qemu_mutex_unlock(&s->av_state.av_mutex);
        *pdelay = 0;
        return ret;
    }
    qemu_mutex_unlock(&s->av_state.av_mutex);

    video_time = update_video_time(s, frame, time_base_num, time_base_den);
    audio_time = get_audio_time(s);

    LOG_TRACE("avsync video_time=%"PRIu64", audio_time=%"PRIu64"\n", video_time, audio_time);

    if (audio_time == 0) {
        if (qemu_gettimeofday(&curr_tv) < 0) {
            LOG_WARNING("(%s) avsync gettimeofday error. errno=%d\n", __func__, errno);
        }
        delta_tv.tv_sec = curr_tv.tv_sec - g_tuner_dec_first_tv.tv_sec;
        delta_tv.tv_usec = curr_tv.tv_usec - g_tuner_dec_first_tv.tv_usec;
        ref_time = delta_tv.tv_sec * TUNER_DEC_MAX_USLEEP + delta_tv.tv_usec;
    } else {
        ref_time = audio_time;
    }
    LOG_TRACE("(%s) avsync audio_time = %d, ref_time = %d\n", __func__, audio_time, ref_time);

    ret = maru_tuner_dec_set_delay(s, video_time, ref_time, pdelay);
    if (ret < 0) {
#if TUNER_PROFILE_FPS
        drop_frame++;
#endif
    }

#if TUNER_PROFILE_FPS
    total_frame++;
    if (total_frame%100 == 0) {
        LOG_INFO("drop rate : %d/%d\n", drop_frame, total_frame);
    }
#endif

    return ret;
}

static void *maru_tuner_video_transfer_threads(void *opaque)
{
    MaruTunerDecoderState *s = (MaruTunerDecoderState *)opaque;
    VideoFrameEntry *elem = NULL;
    AVFrame *frame = NULL;
    int width = 0;
    int height = 0;
    uint32_t delay = 0;
    int ret = 0;

    LOG_TRACE("enter: %s\n", __func__);

    while (1) {
        elem = (VideoFrameEntry *)maru_tuner_decoder_pop_queue(s, MARUDEC_TYPE_VIDEO);
        if (elem == NULL) {
            LOG_WARNING("video queue is empty.\n");
            continue;
        }

        frame = elem->frame;
        width = elem->width;
        height = elem->height;

        LOG_TRACE("VideoFrameEntry. width=%d, height=%d\n", width, height);

        /* stillimage frame */
        if (elem->is_stillimage) {
            write_tuner_image(frame, width, height, false);
            g_free(elem);
            continue;
        }

        /* TS frame */
        ret = maru_tuner_dec_av_sync(s, frame, elem->time_base_num, elem->time_base_den, &delay);
        if (ret < 0) {
            av_free(frame->data[0]);
            av_free(frame);
        } else {
            if (delay > AV_SYNC_TOLERANCE) {
                if (delay > TUNER_DEC_MAX_USLEEP) {
                    delay = TUNER_DEC_MAX_USLEEP;
                }
                usleep(delay);
            }

            /* first audio/video sync */
            /* MUST check the lock order.
                video event mutex lock
                -> device state lock */
            qemu_mutex_lock(&s->video_event.ve_mutex);
            if (s->video_event.first_avsync) {
                /* generate unmute decoder event */
                s->video_event.unmute = 1;
                s->video_event.first_avsync = 0;
                gen_decoder_event(s, TUNER_DECODER_UNMUTE_EVENT);
            }
            qemu_mutex_unlock(&s->video_event.ve_mutex);

            write_tuner_image(frame, width, height, true);
        }
        g_free(elem);
    }

    LOG_TRACE("leave: %s\n", __func__);
    return NULL;
}

#if TUNER_CAPTION_CONFIG
static void maru_tuner_decoder_push_ccqueue(MaruTunerDecoderState* s, AVStream* stream, AVFrameSideData *sd, int64_t pts_64)
{
    int64_t pts_ms = 0;
    uint32_t pts = 0;

    LOG_TRACE("enter: %s\n", __func__);

    if (s == NULL) {
        LOG_WARNING("Decoder devices is not initialized.\n");
        return;
    }

    qemu_mutex_lock(&s->cc_q.queue_mutex);

    if (s->cc_q.elem_cnt < MAX_CC_ENTRY) {
        uint32_t offset = 0;
        int cc_idx = 0;

        /* get memory index */
        cc_idx = s->cc_q.front_idx;
        s->cc_q.front_idx++;
        if(s->cc_q.front_idx == MAX_CC_ENTRY) {
            s->cc_q.front_idx = 0;
        }

        pts_ms = av_rescale_q(pts_64, stream->time_base, AV_TIME_BASE_Q);
        pts = ((pts_ms * 45) / 1000)& 0xFFFFFFFF;

        LOG_TRACE("cc data memory index=%d\n", cc_idx);
        LOG_TRACE("cc data pts=%u, size=%d\n", pts, sd->size);

        /* push ccdata item */
        offset = cc_idx * CC_PKT_SIZE;
        memcpy(s->vaddr + offset, &pts, sizeof(pts));
        offset += sizeof(pts);
        memcpy(s->vaddr + offset, &sd->size, sizeof(sd->size));
        offset += sizeof(sd->size);
        memcpy(s->vaddr + offset, sd->data, sd->size);

        /* MUST check the lock order.
            cc queue lock
            -> device state lock */
        maru_tuner_dec_irq_raise(s, TUNER_DECODER_ISR_CCDATA);

        s->cc_q.elem_cnt++;
    } else {
        LOG_WARNING("cc queue entry is FULL\n");
    }

    LOG_TRACE("(cc)push: cc entry count=%d\n", s->cc_q.elem_cnt);
    qemu_mutex_unlock(&s->cc_q.queue_mutex);
}
#endif

static void maru_tuner_decoder_push_videoqueue(MaruTunerDecoderState* s, AVStream *stream, AVFrame *frame, int width, int height)
{
    VideoFrameEntry *elem = NULL;
    TunerDecQueueInfo* q = NULL;

    q = &s->dec_q[MARUDEC_TYPE_VIDEO];

    qemu_mutex_lock(&q->queue_mutex);

    if (q->elem_cnt < MAX_VIDEO_ENTRY) {
        elem = g_malloc0(sizeof(VideoFrameEntry));

        elem->frame = frame;
        elem->width = width;
        elem->height = height;
        if (stream != NULL) {
            /* TS frame */
            elem->time_base_num = stream->time_base.num;
            elem->time_base_den = stream->time_base.den;
            elem->is_stillimage = false;
        } else {
            /* stillimage frame */
            elem->is_stillimage = true;
        }

        QTAILQ_INSERT_TAIL(&q->queue_head.vq, elem, node);
        qemu_sem_post(&q->queue_sem_p);
        q->elem_cnt++;
    } else {
        LOG_WARNING("video queue entry is FULL\n");
#if TUNER_COMPOSITE_TO_SDLFB
        update_video_time(frame, stream->time_base.num, stream->time_base.den);
#endif
        if (stream != NULL) {
            /* TS frame */
            av_free(frame->data[0]);
            av_free(frame);
        }
    }

    LOG_TRACE("(video)push: video entry count=%d\n", q->elem_cnt);
    qemu_mutex_unlock(&q->queue_mutex);
}

static void maru_tuner_decoder_push_audioqueue(MaruTunerDecoderState* s, uint8_t *samples, int size)
{
    AudioFrameEntry *elem = NULL;
    TunerDecQueueInfo* q = NULL;

    q = &s->dec_q[MARUDEC_TYPE_AUDIO];

    qemu_mutex_lock(&q->queue_mutex);

    if (q->elem_cnt < MAX_AUDIO_ENTRY) {
        elem = g_malloc0(sizeof(AudioFrameEntry));

        elem->samples = samples;
        elem->size = size;

        QTAILQ_INSERT_TAIL(&q->queue_head.aq, elem, node);
        q->elem_cnt++;
    } else {
        LOG_WARNING("audio queue entry is FULL\n");
        av_free(samples);
    }

    LOG_TRACE("(audio)push: audio entry count=%d, frame\n", q->elem_cnt);
    qemu_mutex_unlock(&q->queue_mutex);
}

static void* pop_decode_queue(MaruTunerDecoderState* s, TunerDecQueueInfo* q, enum MaruTunerDecType type)
{
    void *ret_elem = NULL;
    AudioFrameEntry *audio_elem = NULL;
    VideoFrameEntry *video_elem = NULL;

    if (type == MARUDEC_TYPE_AUDIO) {
        audio_elem = QTAILQ_FIRST(&q->queue_head.aq);
        if (audio_elem) {
            QTAILQ_REMOVE(&q->queue_head.aq, audio_elem, node);
            ret_elem = (void *)audio_elem;
            s->av_state.pop_size += audio_elem->size;
        }
    } else if (type == MARUDEC_TYPE_VIDEO) {
        video_elem = QTAILQ_FIRST(&q->queue_head.vq);
        if (video_elem) {
            QTAILQ_REMOVE(&q->queue_head.vq, video_elem, node);
            ret_elem = (void *)video_elem;
        }
    } else {
        LOG_SEVERE("Unknown MaruTunerDecType(%d)\n", type);
        return NULL;
    }

    return ret_elem;
}

void* maru_tuner_decoder_pop_queue(MaruTunerDecoderState* s, enum MaruTunerDecType type)
{
    void *ret_elem = NULL;
    TunerDecQueueInfo* q = NULL;


    if (type == MARUDEC_TYPE_AUDIO || type == MARUDEC_TYPE_VIDEO) {
        //LOG_TRACE("pop queue : MaruTunerDecType(%d)\n", type);
    } else {
        LOG_SEVERE("pop queue : Unknown MaruTunerDecType(%d)\n", type);
        return NULL;
    }

    if(s == NULL) {
        /* for dtv audio device */
        s = g_main_decoder_state;
    }

    q = &s->dec_q[type];

    /* wait until data entry is provided */
    if (type == MARUDEC_TYPE_VIDEO) {
        qemu_sem_wait(&q->queue_sem_p);
    }

    qemu_mutex_lock(&q->queue_mutex);
    ret_elem = pop_decode_queue(s, q, type);
    if (ret_elem == NULL) {
        //LOG_TRACE("pop: queue entry is empty.\n");
        qemu_mutex_unlock(&q->queue_mutex);
        return NULL;
    }

    q->elem_cnt--;
    LOG_TRACE("pop: MaruTunerDecType(%d), entry count=%d\n", type, q->elem_cnt);
    qemu_mutex_unlock(&q->queue_mutex);

    return ret_elem;
}

static void maru_tuner_decoder_flush_queue(MaruTunerDecoderState* s, enum AVMediaType media_type)
{
    AudioFrameEntry *audio_elem = NULL;
    AudioFrameEntry *audio_elem_next = NULL;
    VideoFrameEntry *video_elem = NULL;
    VideoFrameEntry *video_elem_next = NULL;
    enum MaruTunerDecType type;
    TunerDecQueueInfo* q = NULL;

    LOG_TRACE("enter: %s\n", __func__);

    if (media_type == AVMEDIA_TYPE_AUDIO) {
        type = MARUDEC_TYPE_AUDIO;
    } else if (media_type == AVMEDIA_TYPE_VIDEO) {
        type = MARUDEC_TYPE_VIDEO;
    } else {
        LOG_SEVERE("Unknown AVMediaType(%d)\n", media_type);
        return;
    }

    q = &s->dec_q[type];

    switch (type) {
    case MARUDEC_TYPE_AUDIO:
        qemu_mutex_lock(&q->queue_mutex);
        QTAILQ_FOREACH_SAFE(audio_elem, &q->queue_head.aq, node, audio_elem_next) {
            QTAILQ_REMOVE(&q->queue_head.aq, audio_elem, node);
            q->elem_cnt--;

            av_free(audio_elem->samples);
            g_free(audio_elem);
        }
        qemu_mutex_unlock(&q->queue_mutex);
        break;
    case MARUDEC_TYPE_VIDEO:
        qemu_mutex_lock(&q->queue_mutex);
        QTAILQ_FOREACH_SAFE(video_elem, &q->queue_head.vq, node, video_elem_next) {
            QTAILQ_REMOVE(&q->queue_head.vq, video_elem, node);
            q->elem_cnt--;
            if (qemu_sem_timedwait(&q->queue_sem_p, 0) < 0) {
                LOG_WARNING("flush: video queue entry LOG_SEVEREOR!\n");
            }

            av_free(video_elem->frame->data[0]);
            av_free(video_elem->frame);
            g_free(video_elem);
        }
        qemu_mutex_unlock(&q->queue_mutex);

#if TUNER_CAPTION_CONFIG
        /* flush cc data queue */
        qemu_mutex_lock(&s->cc_q.queue_mutex);
        s->cc_q.front_idx = 0;
        s->cc_q.rear_idx = 0;
        s->cc_q.elem_cnt = 0;
        qemu_mutex_unlock(&s->cc_q.queue_mutex);
#endif
        break;
    default:
        LOG_SEVERE("flush queue : Unknown media type. %d\n", media_type);
    }

    LOG_TRACE("leave: %s\n", __func__);
}

//
static void maru_tuner_decoder_bh_callback(void *opaque)
{
    MaruTunerDecoderState *s = (MaruTunerDecoderState *)opaque;

    qemu_mutex_lock(&s->state_mutex);

    if (s->isr){
        LOG_TRACE("raise irq for shared task.(%p:%d)\n", s, s->isr);
        pci_set_irq(&s->dev, 1);
    }

    qemu_mutex_unlock(&s->state_mutex);
}

/*
 *  Codec Device APIs
 */
static uint64_t maru_tuner_decoder_read(void *opaque,
                                        hwaddr addr,
                                        unsigned size)
{
    MaruTunerDecoderState *s = (MaruTunerDecoderState *)opaque;
    uint64_t ret = 0;

    switch (addr) {
    case TUNER_DECODER_CMD_GET_VERSION:
        ret = TUNER_DECODER_VERSION;
        LOG_TRACE("tuner decoder version: %d\n", ret);
        break;

    case TUNER_DECODER_CMD_GET_VIDMEM_ADDR:
        LOG_TRACE("video memory address: %d\n", ret);
        break;

    case TUNER_DECODER_CMD_GET_AUDIO_CLOCK:
        LOG_TRACE("video memory address: %d\n", ret);
        break;

    case TUNER_DECODER_CMD_ISR:
        qemu_mutex_lock(&s->state_mutex);
        ret = s->isr;
        if (s->irq_raised) {
#if TUNER_CAPTION_CONFIG
            ret |= (s->cc_q.elem_cnt & 0xFFF) << 20;
#endif

            LOG_TRACE("lower irq.(%d)\n", s->isr);
            pci_set_irq(&s->dev, 0);
            s->isr = 0;
            s->irq_raised = 0;
        }
        qemu_mutex_unlock(&s->state_mutex);
        break;

    case TUNER_DECODER_CMD_CC_INDEX:
#if TUNER_CAPTION_CONFIG
        qemu_mutex_lock(&s->cc_q.queue_mutex);
        if (s->cc_q.elem_cnt == 0) {
            /* cc data queue is empty. */
            ret = MAX_CC_ENTRY;
        } else {
            ret = s->cc_q.rear_idx;
        }
        qemu_mutex_unlock(&s->cc_q.queue_mutex);
#endif
        LOG_TRACE("closed caption idx: %d\n", ret);
        break;

    case TUNER_DECODER_CMD_CC_COMPLETE:
#if TUNER_CAPTION_CONFIG
        qemu_mutex_lock(&s->cc_q.queue_mutex);
        s->cc_q.rear_idx++;
        if(s->cc_q.rear_idx == MAX_CC_ENTRY) {
            s->cc_q.rear_idx = 0;
        }

        if (s->cc_q.elem_cnt > 0) {
            s->cc_q.elem_cnt--;
        }
        ret = s->cc_q.elem_cnt;
        qemu_mutex_unlock(&s->cc_q.queue_mutex);
#endif
        LOG_TRACE("closed caption count: %d\n", ret);
        break;

    case TUNER_DECODER_CMD_GET_DEVICE_ID:
        qemu_mutex_lock(&s->state_mutex);
        ret = s->device_id;
        qemu_mutex_unlock(&s->state_mutex);
        LOG_TRACE("tuner decoder device id: %d\n", ret);
        break;

    case TUNER_DECODER_CMD_GET_VIDEO_EVENT_STATE:
        /* for decoder event state */
        qemu_mutex_lock(&s->video_event.ve_mutex);
        if (s->video_event.vlock) {
            ret |= TUNER_DECODER_VLOCK_EVENT;
        }
        if (s->video_event.vinfo) {
            ret |= TUNER_DECODER_VINFO_EVENT;
        }
        if (s->video_event.unmute
            && s->video_event.vlock
            && s->video_event.vinfo) {
            ret |= TUNER_DECODER_UNMUTE_EVENT;
        }
        qemu_mutex_unlock(&s->video_event.ve_mutex);
        break;

    default:
        LOG_SEVERE("no available command for read. %x\n", addr);
    }

    return ret;
}

static void maru_tuner_decoder_write(void *opaque, hwaddr addr,
                                    uint64_t value, unsigned size)
{
    MaruTunerDecoderState *s = (MaruTunerDecoderState *)opaque;

    switch (addr) {
    case TUNER_DECODER_CMD_SET_AUDIO_CODEC:
        LOG_TRACE("set audio codec type: %d\n", value);
        break;

    case TUNER_DECODER_CMD_SET_VIDEO_CODEC:
        LOG_TRACE("set video codec type: %d\n", value);
        break;

    case TUNER_DECODER_CMD_AUDIO_PLAY:
        LOG_TRACE("play audio stream: %d\n", value);
        break;

    case TUNER_DECODER_CMD_AUDIO_STOP:
        LOG_TRACE("stop audio stream: %d\n", value);
        break;

    case TUNER_DECODER_CMD_VIDEO_PLAY:
        LOG_TRACE("play video stream: %d\n", value);
        break;

    case TUNER_DECODER_CMD_VIDEO_STOP:
        LOG_TRACE("stop video stream: %d\n", value);
        break;

    case TUNER_DECODER_CMD_VIDEO_SET_OUTPUT_Y:
        LOG_TRACE("set video output y: %u\n", value);
#if TUNER_COMPOSITE_TO_WSI
        set_tuner_output(0, value);
#endif
        break;

    case TUNER_DECODER_CMD_VIDEO_SET_OUTPUT_U:
        LOG_TRACE("set video output u: %u\n", value);
#if TUNER_COMPOSITE_TO_WSI
        set_tuner_output(1, value);
#endif
        break;

    case TUNER_DECODER_CMD_VIDEO_SET_OUTPUT_V:
        LOG_TRACE("set video output v: %u\n", value);
#if TUNER_COMPOSITE_TO_WSI
        set_tuner_output(2, value);
#endif
        if (value && s->stillimage_on && stillimage != NULL) {
            maru_tuner_decoder_push_videoqueue(s, NULL, stillimage,
                                             stillimage->width, stillimage->height);
        }
        break;

    default:
        LOG_SEVERE("no available command for write. %d\n", addr);
    }
}

static const MemoryRegionOps maru_tuner_decoder_mmio_ops = {
    .read = maru_tuner_decoder_read,
    .write = maru_tuner_decoder_write,
    .valid = {
        .min_access_size = 4,
        .max_access_size = 4,
        .unaligned = false
    },
    .endianness = DEVICE_LITTLE_ENDIAN,
};

static void maru_tuner_decoder_initfn(PCIDevice *dev, Error **errp)
{
    WorkQueueObject *wqobj;
    WSIObject *wsiobj;
    bool ambiguous;
    MaruTunerDecoderState *s = DO_UPCAST(MaruTunerDecoderState, dev, dev);
    uint8_t *pci_conf = s->dev.config;
    static int device_id = 0;

    LOG_INFO("device initialization.\n");
    LOG_INFO("still image directory : %s\n", g_stillimg_dir);

    wqobj = workqueueobject_create(&ambiguous);

    if (ambiguous) {
        LOG_SEVERE("ambiguous work queue, set 'render_queue' property");
        return;
    }

    if (!wqobj) {
        LOG_SEVERE("unable to create work queue");
        return;
    }

    wsiobj = wsiobject_find(g_wsi_name);

    if (!wsiobj) {
        LOG_SEVERE("winsys interface '%s' not found", g_wsi_name);
        return;
    }

    g_render_queue = wqobj->wq;
    g_wsi = wsiobj->wsi;

    s->device_id = device_id;
    device_id++;

    maru_tuner_init_queue(s);

    qemu_mutex_init(&s->state_mutex);
    qemu_mutex_init(&s->av_state.av_mutex);
    qemu_mutex_init(&s->video_event.ve_mutex);

    /* Initialize A/V sync information */
    s->av_state.video_time = 0;
    s->av_state.video_last_pts = AV_NOPTS_VALUE;
    s->av_state.video_start_pts = AV_NOPTS_VALUE;
    s->av_state.audio_start_pts = AV_NOPTS_VALUE;
    s->av_state.av_diff_pts = AV_NOPTS_VALUE;

    s->video_event.vlock = 0;
    s->video_event.vinfo = 0;
    s->video_event.unmute = 0;
    s->video_event.first_avsync = 0;

    //LOG_WARNING("## WARNING ## decoder sets stillimage_on = true even if it is not tuned-up.\n");
    //s->stillimage_on = true;

    maru_tuner_transfer_threads_create(s);

    /* load still image file */
    if(stillimage == NULL) {
        load_still_image();
    }

    /* register a function to qemu bottom-halves to switch context. */
    s->bh = qemu_bh_new(maru_tuner_decoder_bh_callback, s);

    pci_config_set_interrupt_pin(pci_conf, 1);

    memory_region_init_ram(&s->vram, OBJECT(s), "maru_tuner_decoder.vram", TUNER_DECODER_MEM_SIZE, &error_abort);
    s->vaddr = (uint8_t *)memory_region_get_ram_ptr(&s->vram);

    memory_region_init_io(&s->mmio, OBJECT(s), &maru_tuner_decoder_mmio_ops, s,
                        "maru_tuner_decoder.mmio", TUNER_DECODER_REG_SIZE);

    pci_register_bar(&s->dev, 0, PCI_BASE_ADDRESS_MEM_PREFETCH, &s->vram);
    pci_register_bar(&s->dev, 1, PCI_BASE_ADDRESS_SPACE_MEMORY, &s->mmio);

    if (s->device_id == TUNER_MAIN_DECODER_ID) {
        g_main_decoder_state = s;

#if TUNER_COMPOSITE_TO_SDLFB
        qemu_mutex_init(&tuner_dec_video_frame_mutex);
#endif
        // register plugins
        if ((s->hwaccel_plugin = probe_plugin())) {
            LOG_INFO("%s extension is enabled.\n", s->hwaccel_plugin->name);
        }
    }

    return;
}

static void maru_tuner_decoder_exitfn(PCIDevice *dev)
{
    MaruTunerDecoderState *s = DO_UPCAST(MaruTunerDecoderState, dev, dev);
    LOG_INFO("device exit\n");

    qemu_mutex_destroy(&s->state_mutex);

    qemu_mutex_destroy(&s->dec_q[MARUDEC_TYPE_VIDEO].queue_mutex);
    qemu_mutex_destroy(&s->dec_q[MARUDEC_TYPE_AUDIO].queue_mutex);
    qemu_mutex_destroy(&s->av_state.av_mutex);
    qemu_mutex_destroy(&s->video_event.ve_mutex);
#if TUNER_CAPTION_CONFIG
    qemu_mutex_destroy(&s->cc_q.queue_mutex);
#endif

#if TUNER_COMPOSITE_TO_SDLFB
    if (s->device_id == TUNER_MAIN_DECODER_ID) {
        qemu_mutex_destroy(&tuner_dec_video_frame_mutex);
    }
#endif

    qemu_sem_destroy(&s->dec_q[MARUDEC_TYPE_VIDEO].queue_sem_p);

    qemu_bh_delete(s->bh);
}

#ifdef QTEST_TIZEN
/**
 * @test  UTC_TUNERDECODER_TEST02
 * @sut   TUNERDECODER
 * @brief Check invalid parameter for maru_tuner_dec_init_ctx
 * @flow  #02-01 call maru_tuner_dec_init_ctx with MaruTunerDecoderState=NULL paramerter
 *        #02-02 call maru_tuner_dec_init_ctx with AVStream=NULL paramerter
 * @type  Error Condition
 * @input #02-01 MaruTunerDecoderState=NULL
 *        #02-02 AVStream=NULL
 */
static void qtest_tunerdecoder_02(MaruTunerDecoderState *s, AVStream *stream)
{
    int ret = 0;

    /* flow #02-01 */
    ret = maru_tuner_dec_init_ctx(NULL, stream);
    if (ret < 0) {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST02] #02-01 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST02] #02-01 : FAIL\n");
    }

    /* flow #02-02 */
    ret = maru_tuner_dec_init_ctx(s, NULL);
    if (ret < 0) {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST02] #02-02 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST02] #02-02 : FAIL\n");
    }
}

/**
 * @test  UTC_TUNERDECODER_TEST03
 * @sut   TUNERDECODER
 * @brief Initialize the decoder context.
 * @flow  #03-01 call maru_tuner_dec_init_ctx to initialize audio context.
 *        #03-02 call maru_tuner_dec_init_ctx to initialize video context.
 * @type  Right
 * @input #03-01 AVStream structure for audio
 *        #03-02 AVStream structure for video
 */
static void qtest_tunerdecoder_03(MaruTunerDecoderState *s, AVStream *as, AVStream *vs)
{
    int ret = 0;

    /* flow #03-01 */
    ret = maru_tuner_dec_init_ctx(s, as);
    if (ret < 0) {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST03] #03-01 : FAIL\n");
    } else {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST03] #03-01 : SUCCESS\n");
    }

    /* flow #03-02 */
    ret = maru_tuner_dec_init_ctx(s, vs);
    if (ret < 0) {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST03] #03-02 : FAIL\n");
    } else {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST03] #03-02 : SUCCESS\n");
    }
}

/**
 * @test  UTC_TUNERDECODER_TEST04
 * @sut   TUNERDECODER
 * @brief Check invalid parameter for maru_tuner_dec_decode_pkt
 * @flow  #04-01 call maru_tuner_dec_decode_pkt with MaruTunerDecoderState=NULL paramerter
 *        #04-02 call maru_tuner_dec_decode_pkt with AVStream=NULL paramerter
 *        #04-03 call maru_tuner_dec_decode_pkt with AVPacket=NULL paramerter
 * @type  Error Condition
 * @input #04-01 MaruTunerDecoderState=NULL
 *        #04-02 AVStream=NULL
 *        #04-03 AVPacket=NULL
 */
static void qtest_tunerdecoder_04(MaruTunerDecoderState *s, AVStream *stream, AVFormatContext *fmt_ctx)
{
    int ret = 0;
    AVPacket pkt;

    ret = av_read_frame(fmt_ctx, &pkt);
    if (ret < 0) {
        LOG_SEVERE("incorrect qtest environment for tuner decoder\n");
        return;
    }

    /* flow #04-01 */
    ret = maru_tuner_dec_decode_pkt(NULL, stream, &pkt);
    if (ret < 0) {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST04] #04-01 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST04] #04-01 : FAIL\n");
    }

    /* flow #04-02 */
    ret = maru_tuner_dec_decode_pkt(s, NULL, &pkt);
    if (ret < 0) {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST04] #04-02 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST04] #04-02 : FAIL\n");
    }

    /* flow #04-03 */
    ret = maru_tuner_dec_decode_pkt(s, stream, NULL);
    if (ret < 0) {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST04] #04-03 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST04] #04-03 : FAIL\n");
    }
}

/**
 * @test  UTC_TUNERDECODER_TEST05
 * @sut   TUNERDECODER
 * @brief Decode audio/video packet.
 * @flow  #05-01 call maru_tuner_dec_init_ctx to decode audio packet.
 *        #05-02 call maru_tuner_dec_init_ctx to decode video packet.
 * @type  Right
 * @input #05-01 AVStream structure for audio, AVPacket including audio data.
 *        #05-02 AVStream structure for video, AVPacket including video data.
 */
static void qtest_tunerdecoder_05(MaruTunerDecoderState *s, AVStream *as, AVStream *vs,
                            AVFormatContext *fmt_ctx, int as_idx, int vs_idx)
{
    int ret = 0;
    int try_count = 0;
    AVPacket pkt;

    /* flow #05-01 */
    while (1) {
        ret = av_read_frame(fmt_ctx, &pkt);
        if (ret < 0) {
            LOG_SEVERE("incorrect qtest environment for tuner decoder\n");
            return;
        }
        if (pkt.stream_index == as_idx) {
            break;
       }
    }
    ret = maru_tuner_dec_decode_pkt(s, as, &pkt);
    if (ret < 0) {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST05] #05-01 : FAIL\n");
    } else {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST05] #05-01 : SUCCESS\n");
    }

    /* flow #05-02 */
    while (1) {
        ret = av_read_frame(fmt_ctx, &pkt);
        if (ret < 0) {
            LOG_SEVERE("incorrect qtest environment for tuner decoder\n");
            return;
        }
        if (pkt.stream_index == vs_idx) {
            try_count++;
            ret = maru_tuner_dec_decode_pkt(s, vs, &pkt);
            if (ret == 0 || try_count > 10) {
                break;
            }
       }
    }
    if (ret < 0) {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST05] #05-02 : FAIL\n");
    } else {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST05] #05-02 : SUCCESS\n");
    }
}

/**
 * @test  UTC_TUNERDECODER_TEST06
 * @sut   TUNERDECODER
 * @brief Check invalid parameter for maru_tuner_dec_deinit_ctx
 * @flow  #06-01 call maru_tuner_dec_deinit_ctx with MaruTunerDecoderState=NULL paramerter
 *        #06-02 call maru_tuner_dec_deinit_ctx with AVStream=NULL paramerter
 * @type  Error Condition
 * @input #06-01 MaruTunerDecoderState=NULL
 *        #06-02 AVStream=NULL
 */
static void qtest_tunerdecoder_06(MaruTunerDecoderState *s, AVStream *stream)
{
    int ret = 0;

    /* flow #06-01 */
    ret = maru_tuner_dec_deinit_ctx(NULL, stream);
    if (ret < 0) {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST06] #06-01 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST06] #06-01 : FAIL\n");
    }

    /* flow #06-02 */
    ret = maru_tuner_dec_deinit_ctx(s, NULL);
    if (ret < 0) {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST06] #06-02 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST06] #06-02 : FAIL\n");
    }
}

/**
 * @test  UTC_TUNERDECODER_TEST07
 * @sut   TUNERDECODER
 * @brief Deinitialize the decoder context.
 * @flow  #07-01 call maru_tuner_dec_deinit_ctx to deinitialize audio context.
 *        #07-02 call maru_tuner_dec_deinit_ctx to deinitialize video context.
 * @type  Right
 * @input #07-01 AVStream structure for audio
 *        #07-02 AVStream structure for video
 */
static void qtest_tunerdecoder_07(MaruTunerDecoderState *s, AVStream *as, AVStream *vs)
{
    int ret = 0;

    /* flow #07-01 */
    ret = maru_tuner_dec_deinit_ctx(s, as);
    if (ret < 0) {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST07] #07-01 : FAIL\n");
    } else {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST07] #07-01 : SUCCESS\n");
    }

    /* flow #07-02 */
    ret = maru_tuner_dec_deinit_ctx(s, vs);
    if (ret < 0) {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST07] #07-02 : FAIL\n");
    } else {
        LOG_INFO("[QTEST][TUNERDECODER][UTC_TUNERDECODER_TEST07] #07-02 : SUCCESS\n");
    }
}

static int prepare_qtest_tunerdecoder(AVFormatContext **p_fmt_ctx, int *p_as_idx, int *p_vs_idx)
{
    char *home_path = NULL;
    char ts_file_path[PATH_MAX] = {0,};
    int ret = 0;

    home_path = getenv("HOME");
    sprintf(ts_file_path, "%s/tuner_test.trp", home_path);
    LOG_TRACE("ts_file_path: %s\n", ts_file_path);

    /* register all formats and codecs */
    av_register_all();
    LOG_TRACE("av_register_all() success!\n");

    /* open input file, and allocate format context */
    ret = avformat_open_input(p_fmt_ctx, ts_file_path, NULL, NULL);
    if (ret < 0) {
        LOG_SEVERE("[QTEST] Could not open TS file(%s), errno=%d\n", ts_file_path, ret);
        return ret;
    }
    LOG_TRACE("avformat_open_input() success!\n");

    /* retrieve stream information */
    ret = avformat_find_stream_info(*p_fmt_ctx, NULL);
    if (ret < 0) {
        LOG_SEVERE("Could not find stream information\n");
        return ret;
    }
    LOG_TRACE("av_find_stream_info() success!, nb_streams=%d, %p, %p\n", (*p_fmt_ctx)->nb_streams, p_fmt_ctx, *p_fmt_ctx);

    /* find best audio/video stream */
    ret = av_find_best_stream(*p_fmt_ctx, AVMEDIA_TYPE_AUDIO, -1, -1, NULL, 0);
    if (ret < 0) {
        LOG_SEVERE("Could not find audio stream in TS file(%s)\n", ts_file_path);
        return ret;
    }
    *p_as_idx = ret;

    ret = av_find_best_stream(*p_fmt_ctx, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
    if (ret < 0) {
        LOG_SEVERE("Could not find video stream in TS file(%s)\n", ts_file_path);
        return ret;
    }
    *p_vs_idx = ret;

    return 0;
}

static int maru_tuner_decoder_qtest_initfn(PCIDevice *dev)
{
    MaruTunerDecoderState *s = NULL;
    AVFormatContext *fmt_ctx = NULL;
    AVStream *as = NULL;
    AVStream *vs = NULL;
    int ret = 0;
    int as_idx = -1;
    int vs_idx = -1;

    LOG_INFO("initialize tuner decoder device for qtest \n");
    ret = maru_tuner_decoder_initfn(dev);
    if (ret < 0) {
        LOG_SEVERE("failed to initialize tuner decoder device.\n");
        return ret;
    }
    s = DO_UPCAST(MaruTunerDecoderState, dev, dev);

    ret = prepare_qtest_tunerdecoder(&fmt_ctx, &as_idx, &vs_idx);
    if (ret < 0) {
        LOG_SEVERE("incorrect qtest environment for tuner decoder\n");
        return ret;
    }

    LOG_TRACE("fmt_ctx=%p, as_idx=%d, vs_idx=%d\n", fmt_ctx, as_idx, vs_idx);

    as = fmt_ctx->streams[as_idx];
    LOG_TRACE("audio stream idx=%d, pid=%d\n", as_idx, as->id);
    vs = fmt_ctx->streams[vs_idx];
    LOG_TRACE("video stream idx=%d, pid=%d\n", vs_idx, vs->id);

    /* maru_tuner_dec_init_ctx() */
    qtest_tunerdecoder_02(s, as);
    qtest_tunerdecoder_03(s, as, vs);

    /* maru_tuner_dec_decode_pkt() */
    qtest_tunerdecoder_04(s, as, fmt_ctx);
    qtest_tunerdecoder_05(s, as, vs, fmt_ctx, as_idx, vs_idx);

    /* maru_tuner_dec_deinit_ctx() */
    qtest_tunerdecoder_06(s, as);
    qtest_tunerdecoder_07(s, as, vs);

    return ret;
}
#endif

static void maru_tuner_decoder_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    PCIDeviceClass *k = PCI_DEVICE_CLASS(klass);

#ifdef QTEST_TIZEN
    k->realize = maru_tuner_decoder_qtest_initfn;
#else
    k->realize = maru_tuner_decoder_initfn;
#endif
    k->exit = maru_tuner_decoder_exitfn;
    k->vendor_id = PCI_VENDOR_ID_TIZEN;
    k->device_id = PCI_DEVICE_ID_VIRTUAL_TUNER_DECODER;
    k->class_id = PCI_CLASS_OTHERS;
    dc->desc = "Virtual Tuner Decoder device for Tizen emulator";
}

static TypeInfo tuner_decoder_device_info = {
    .name          = TUNER_DECODER_DEVICE_NAME,
    .parent        = TYPE_PCI_DEVICE,
    .instance_size = sizeof(MaruTunerDecoderState),
    .class_init    = maru_tuner_decoder_class_init,
    .interfaces = (InterfaceInfo[]) {
          { INTERFACE_CONVENTIONAL_PCI_DEVICE },
          { },
    },
};

static void tuner_decoder_register_types(void)
{
    type_register_static(&tuner_decoder_device_info);
}

type_init(tuner_decoder_register_types)
