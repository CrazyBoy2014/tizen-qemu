/* * Common header of MARU Virtual Tuner device.
 *
 * Copyright (c) 2011 - 2014 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 * Byeongki Shin <bk0121.shin@samsung.com>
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

#ifndef _MARU_TUNER_H_
#define _MARU_TUNER_H_

#include <stdio.h>
#include "hw/pci/pci.h"
#include "qemu/thread.h"
#include "libavformat/avformat.h"
#include "maru_tuner_decoder.h"

#define MAX_PATH_LEN            4096
/* frontend modulation */
typedef enum fe_modulation {
    QPSK,
    QAM_16,
    QAM_32,
    QAM_64,
    QAM_128,
    QAM_256,
    QAM_AUTO,
    VSB_8,
    VSB_16,
    PSK_8,
    APSK_16,
    APSK_32,
    DQPSK,
    MAX_MODULATION,
} fe_modulation_t;


/* tuner information struct used when communicating with ecp */

typedef struct tune_info {
    bool                is_tuned;
    bool                is_streaming;
    uint32_t            frequency;
    fe_modulation_t     modulation;
    int                 system;
    int                 country;
    int                 playmode;
    char                map_table_path[MAX_PATH_LEN];
}tune_info;

/*
 * PCI register definition
 * kernel and qemu must be synchronized.
 */
enum marutuner_cmd_reg {
    MARUTUNER_FE_RESET          = 0x00,
    MARUTUNER_FE_STATUS         = 0x04,
    MARUTUNER_FE_FREQ           = 0x08,
    MARUTUNER_FE_MOD            = 0x0c,
    MARUTUNER_FE_TUNE           = 0x10,
    MARUTUNER_FE_GET_SYSTEM     = 0x14,
    MARUTUNER_FE_GET_ID         = 0x18,

    MARUTUNER_SETDMA            = 0x20,
    MARUTUNER_START             = 0x24,
    MARUTUNER_INT               = 0x28,
    MARUTUNER_HWPTR             = 0x2c,
    MARUTUNER_START_PID_FILTER  = 0x30,
    MARUTUNER_STOP_PID_FILTER   = 0x34,

    MARUTUNER_ATV_SET_TUNE      = 0x38,
    MARUTUNER_ATV_GET_STATUS    = 0x3c,
};

/* frontend status */
#define MARUTUNER_FE_TUNE_FAILED    0x00
#define MARUTUNER_FE_HAS_ONLY_PARAM 0x01
#define MARUTUNER_FE_HAS_TS         0x02

/* demux interrupt */
#define MARUTUNER_DMA_COMPLETE_INT  0x01
#define MARUTUNER_ERR_INT           0x08

struct config {
#define MARUTUNER_CONFIG_SYSTEM_ATSC 0
#define MARUTUNER_CONFIG_SYSTEM_DVB  1
    int system;
#define MARUTUNER_CONFIG_COUNTRY_KOR 0
#define MARUTUNER_CONFIG_COUNTRY_USA 1
    int country;
#define MARUTUNER_CONFIG_PLAYMODE_TS 0
#define MARUTUNER_CONFIG_PLAYMODE_STILL 1
    int playmode;
};

struct fe_param {
    bool                is_streaming;
    uint32_t            frequency;
    fe_modulation_t     modulation;
    FILE                *tsfile;
    char                *ts_filename;   /* tuned ts file */
};

struct pid_filter {
    int pid;
    int stream_idx; // init value is '-1'
    int enabled;
    QLIST_ENTRY(pid_filter) entries;
};

typedef struct MaruTunerState {
    PCIDevice           dev;

    char                *prop_system;
    char                *prop_country;
    char                *prop_playmode;
    char                *prop_stillimg;
    char                *prop_table;
    char                *prop_wsi;
    FILE                *table;
    struct config       cfg;
    struct fe_param     fe;

    /* libav info */
    AVFormatContext     *fmt_ctx;
    QLIST_HEAD(, pid_filter) filters_head;  /* filter list */

    QemuThread          section_th;
    QemuMutex           section_mutex;
    QemuCond            section_th_cond;
    QEMUBH              *qemu_bh;           /* for irq raise */
    QEMUBH              *set_tune_info_bh;  /* for set tuner info for ecs*/
    QemuThread          tsdemux_th;
    QemuMutex           tsdemux_mutex;      /* tsdemux and pid list mutex */
    QemuCond            tsdemux_th_cond;

    uint32_t            id;
    uint32_t            fe_status;
    uint32_t            doing_dma;
    uint32_t            doing_filtering;
    uint32_t            irq;
    uint32_t            hw_ptr_offset;
    bool                destroying;
    void                *vaddr;         /* vram ptr */

    //MemoryRegion        vram;
    MemoryRegion        mmio;
    QSIMPLEQ_ENTRY(MaruTunerState) list;

    MaruTunerDecoderState *decoder_state;
}MaruTunerState;

/* ------------------------------------------------------------------------- */
/* Fucntion prototype                                                        */
/* ------------------------------------------------------------------------- */
void marutuner_thread_init(MaruTunerState *s);
void pci_marutuner_init(PCIBus *bus);


int marutuner_get_tuned_info(struct tune_info *info);
int marutuner_toggle_stream(int devnum, struct tune_info *info, bool onoff);
int marutuner_switch_ts(int devnum, struct tune_info *info);
int marutuner_switch_playmode(int devnum, int playmode);
int marutuner_set_table_file(const char* path);




//for debugging & testing, qemu monitor command functions
void tuner_info(Monitor *mon, const QDict *qdict);
void tuner_switch(Monitor *mon, const QDict *qdict);



#endif  /* _MARU_TUNER_H_ */
