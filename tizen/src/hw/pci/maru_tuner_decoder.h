/*
 * Virtual Tuner Decoder device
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
#ifndef _MARU_TUNER_DECODER_H_
#define _MARU_TUNER_DECODER_H_
/**
 @file maru_tuner_decoder.h
 @brief Virtual Tuner Decoder Device file.
*/

/// @cond
#include <stdio.h>
#include <sys/types.h>

#include "hw/hw.h"
#include "sysemu/kvm.h"
#include "hw/pci/pci.h"
#include "hw/pci/pci_ids.h"
#include "qemu/thread.h"

#include "hw/pci/maru_brillcodec_plugin.h"
#include "hw/pci/maru_brillcodec.h"
#include "util/new_debug_ch.h"
#include "hw/maru_device_ids.h"
#include "libavformat/avformat.h"
#include "libavutil/mathematics.h"
#include "libavutil/opt.h"
#include "libavutil/pixdesc.h"
#include "libswscale/swscale.h"
#include "libavresample/avresample.h"

#include <pixman.h>

/* Tuner Image */
extern uint8_t tuner_video_power;
extern uint8_t tuner_video_image_valid;
extern uint16_t tuner_video_left;
extern uint16_t tuner_video_top;
extern uint16_t tuner_video_width;
extern uint16_t tuner_video_height;
extern uint16_t tuner_video_width_back;
extern uint16_t tuner_video_height_back;
extern pixman_image_t *tuner_video_image;
extern pixman_image_t *tuner_video_image_back;
extern QemuMutex tuner_dec_video_frame_mutex;
extern char *g_stillimg_dir;
extern char *g_wsi_name;

#define TUNER_DECODER_DEVICE_NAME   "maru-tuner-decoder"

#define TUNER_CAPTION_CONFIG    0

#define TUNER_MAIN_DECODER_ID   0
#define TUNER_SUB_DECODER_ID    1

enum MaruTunerDecType {
    MARUDEC_TYPE_AUDIO,
    MARUDEC_TYPE_VIDEO,
};

typedef struct AudioVideoState {
    /* audio state */
    int sample_rate;
    int channels;
    int sample_fmt;
    int64_t pop_size;
    int64_t audio_start_pts;

    /* video state */
    int64_t video_time;
    int64_t video_last_pts;
    int64_t video_start_pts;
    int is_first;

    int64_t av_diff_pts;

    QemuMutex av_mutex;
} AudioVideoState;

typedef struct VideoEvent {
    int vlock;
    int vinfo;
    int unmute;
    int first_avsync;

    QemuMutex ve_mutex;
} VideoEvent;


typedef struct VideoFrameEntry {
    QTAILQ_ENTRY(VideoFrameEntry) node;

    AVFrame *frame;
    int time_base_num;
    int time_base_den;
    int width;
    int height;
    bool is_stillimage;
} VideoFrameEntry;

typedef struct AudioFrameEntry {
    QTAILQ_ENTRY(AudioFrameEntry) node;

    uint8_t *samples;
    int size;
} AudioFrameEntry;

typedef union TunerDecQueue {
    QTAILQ_HEAD(TunerDecAudioQueue, AudioFrameEntry) aq;
    QTAILQ_HEAD(TunerDecVideoQueue, VideoFrameEntry) vq;
} TunerDecQueue;

typedef struct TunerDecQueueInfo {
    TunerDecQueue queue_head;

    int elem_cnt;
    QemuMutex queue_mutex;
    QemuSemaphore queue_sem_p;
} TunerDecQueueInfo;

typedef struct TunerDecCCQueueInfo {
    int front_idx;
    int rear_idx;
    int elem_cnt;
    QemuMutex queue_mutex;
} TunerDecCCQueueInfo;

enum dtv_decoder_isr_reason {
    TUNER_DECODER_ISR_EVENT     = 0x01,
    TUNER_DECODER_ISR_CCDATA    = 0x02,
};

enum dtv_decoder_event_type {
    TUNER_DECODER_VLOCK_EVENT   = 0x01,
    TUNER_DECODER_VINFO_EVENT   = 0x02,
    TUNER_DECODER_UNMUTE_EVENT  = 0x04,
};

/*
 *  Tuner Decoder Device Structures
 */
typedef struct MaruTunerDecoderState {
    PCIDevice           dev;

    uint8_t             *vaddr;
    MemoryRegion        vram;
    MemoryRegion        mmio;

    QemuMutex           state_mutex;
    QEMUBH              *bh;
    uint32_t            isr;
    uint32_t            irq_raised;
    uint32_t            event_count;
    uint32_t            device_id;

    TunerDecQueueInfo   dec_q[2]; /* audio,video queue */
#if TUNER_CAPTION_CONFIG
    TunerDecCCQueueInfo cc_q; /* cc queue */
#endif

    AudioVideoState     av_state;
    VideoEvent          video_event;

    QemuSemaphore       stillimage_sem;
    bool                stillimage_on;
    char                *stillimg;

    CodecPlugin         *hwaccel_plugin;

    CodecContext        context;
} MaruTunerDecoderState;

/*
 *  Maru Tuner Device Functions
 */
int pci_marutuner_decoder_init(PCIBus *bus);
/// @endcond

/**
  @defgroup Dtv-Dec-Dev_mmio IDtvDecMmio0
  @ingroup DTV
  @brief  DTV decoder device MMIO interface to communicate with DTV decoder driver.
  @{
*/
/**
 @brief DTV decoder device MMIO command list to communicate with DTV decoder driver.
 */
enum dtv_decoder_io_cmd {
    TUNER_DECODER_CMD_GET_VERSION         = 0x00, ///< Get DTV decoder device version.
    TUNER_DECODER_CMD_SET_AUDIO_CODEC     = 0x04, ///< Set Audio codec type used to initialize the audio decoder context.
    TUNER_DECODER_CMD_SET_VIDEO_CODEC     = 0x08, ///< Set Video codec type used to initialize the video decoder context.
    TUNER_DECODER_CMD_AUDIO_PLAY          = 0x0C, ///< Asks the decoder device to start playing the audio stream.
    TUNER_DECODER_CMD_AUDIO_STOP          = 0x10, ///< Asks the decoder device to stop playing the audio stream.
    TUNER_DECODER_CMD_VIDEO_PLAY          = 0x14, ///< Asks the decoder device to start playing the video stream.
    TUNER_DECODER_CMD_VIDEO_STOP          = 0x18, ///< Asks the decoder device to stop playing the video stream.
    TUNER_DECODER_CMD_GET_VIDMEM_ADDR     = 0x1C, ///< Get Video memory address that contain the raw video frame.
    TUNER_DECODER_CMD_GET_AUDIO_CLOCK     = 0x20, ///< Get Audio clock to AV-sync.
    TUNER_DECODER_CMD_ISR                 = 0x24, ///< Get the interrupt state of DTV decoder device.
    TUNER_DECODER_CMD_VIDEO_SET_OUTPUT_Y  = 0x28, ///< Set Video output surface.
    TUNER_DECODER_CMD_VIDEO_SET_OUTPUT_U  = 0x2C, ///< Set Video output surface.
    TUNER_DECODER_CMD_VIDEO_SET_OUTPUT_V  = 0x30, ///< Set Video output surface.
    TUNER_DECODER_CMD_CC_INDEX            = 0x34, ///< Get Closed Caption data index.
    TUNER_DECODER_CMD_CC_COMPLETE         = 0x38, ///< Complete to read Closed Caption data.
    TUNER_DECODER_CMD_GET_DEVICE_ID       = 0x3C, ///< Get DTV decoder device ID.
    TUNER_DECODER_CMD_GET_VIDEO_EVENT_STATE = 0x40, ///< Get Video event state.
};
/** @} */

/**
  @defgroup Dtv-dec-dev_stream IDtvDecDev1
  @ingroup DTV
  @brief  DTV decoder device interface to decode TS stream.
  @{
*/
/**
@brief Initialize decoder context.
@param stream contains the audio/video stream infomation.
@return 0 on success, and a different value on error.
@remark stream(AVStream structure) must be obtained through the libavformat.
*/
int maru_tuner_dec_init_ctx(MaruTunerDecoderState* state, AVStream* stream);

/**
@brief Decode the packet(AVPacket) and Save the decoded data to play the stream.
@param stream contain the audio/video stream infomation.
@param pkt contain the audio/video stream that is encoded data.
@return 0 on success, and a different value on error.
@remark stream(AVStream structure), pkt(AVPacket structure) must be obtained through the libavformat.
*/
int maru_tuner_dec_decode_pkt(MaruTunerDecoderState* state, AVStream *stream, AVPacket *pkt);

/**
@brief Deinitialize decoder context.
@param stream contains the audio/video stream infomation.
@return 0 on success, and a different value on error.
@remark stream(AVStream structure) must be obtained through the libavformat.
*/
int maru_tuner_dec_deinit_ctx(MaruTunerDecoderState* state, AVStream* stream);

/**
@brief Check the deocder queue.
@return true on decoder is full.
*/
bool maru_tuner_dec_queue_is_full(MaruTunerDecoderState* state);

void* maru_tuner_decoder_pop_queue(MaruTunerDecoderState* state, enum MaruTunerDecType type);

int maru_tuner_dec_set_stillimage(MaruTunerDecoderState* s, bool on);
/** @} */
#endif /* _MARU_TUNER_DECODER_H_ */
