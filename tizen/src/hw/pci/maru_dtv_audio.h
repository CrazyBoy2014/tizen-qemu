/*
 * Maru virtual DTV audio device
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Byeongki Shin <bk0121.shin@samsung.com>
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
 */

#ifndef _MARU_DTV_AUDIO_H_
#define _MARU_DTV_AUDIO_H_

#include "hw/hw.h"
#include "hw/pci/pci.h"
#include "hw/audio/soundhw.h"
#include "audio/audio.h"

#include "maru_tuner_decoder.h"

typedef struct BD {
    uint32_t addr;
    uint32_t ctl_len;
} BD;

typedef struct AC97BusMasterRegs {
    uint32_t bdbar;             /* rw 0 */
    uint8_t civ;                /* ro 0 */
    uint8_t lvi;                /* rw 0 */
    uint16_t sr;                /* rw 1 */
    uint16_t picb;              /* ro 0 */
    uint8_t piv;                /* ro 0 */
    uint8_t cr;                 /* rw 0 */
    unsigned int bd_valid;
    BD bd;
} AC97BusMasterRegs;

typedef struct MaruDtvAudioState {
    PCIDevice           dev;
    QEMUSoundCard       card;

    uint32_t            use_broken_id;
    uint32_t            glob_sta;
    uint32_t            glob_cnt;
    SWVoiceOut          *voice_po;
    SWVoiceIn           *voice_pi;
    SWVoiceIn           *voice_mc;
    bool                active;

    int                 po_written;
    AudioFrameEntry     *remainder;
    int                 rem_pos;
    int                 rem_left;

    MemoryRegion        io_nam;
    MemoryRegion        io_nabm;

    AC97BusMasterRegs   bm_regs[3];
    uint32_t            cas;
    uint8_t             mixer_data[256];
    int                 invalid_freq[3];
    uint32_t            last_samp;
    int                 bup_flag;
    uint8_t             silence[128];
} MaruDtvAudioState;

/* audio device API for decoder */
/**
 * make dtv audio setup with given parameters
 *
 * return : success 0, fail -1
 * note : our audio device supports only for 2-channel, S16, and little-endian
 *        This is same to AC97 setup.
 */
int maru_dtv_audio_setup(int freq, int nchannels, int fmt, int endians);
void maru_dtv_audio_close(void);
void maru_dtv_audio_set_active(bool on);

#endif  /* _MARU_DTV_AUDIO_H_ */
