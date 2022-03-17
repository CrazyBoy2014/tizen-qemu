/* * Maru virtual tuner device
 *
 * Copyright (C) 2011 - 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Byeongki Shin <bk0121.shin@samsung.com>
 * Sangho Park <sangho.p@samsung.com>
 * Ningjia Fan <ningjia.fan@samsung.com>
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

#include <stdio.h>
#include <stddef.h>
#include <pthread.h>

#include "qemu/osdep.h"
#include "qemu/thread.h"

#include "exec/memory.h"
#include "exec/memory-internal.h"
#include "tizen/src/emulator.h"
#include "qemu/config-file.h"
#include "qemu/main-loop.h"
#include "qemu-common.h"
#include "qapi/qmp/qdict.h"
#include "hw/maru_device_ids.h"
#include "hw/qdev-properties.h"
#include "maru_tuner.h"
#include "ecs/ecs.h"
#include "util/new_debug_ch.h"

DECLARE_DEBUG_CHANNEL(tuner);

#define MARUTUNER_DEV_NAME      "maru-virtual-tuner"
#define MARUTUNER_TS_PACKETS    1024
//#define MARUTUNER_MEM_SIZE    (188 * MARUTUNER_TS_PACKETS)    /* size of a TS packet is 188 byte */
#define MARUTUNER_MEM_SIZE      0x2000
#define MARUTUNER_REG_SIZE      256


#define REPLAY_ON_EOF   0

#define print_tuner_state(s) LOG_INFO("(%s:%d) tsfile:[%s] freq:%ld, mod:%x\n", \
                                  __func__, __LINE__, s->fe.ts_filename?s->fe.ts_filename:"null", s->fe.frequency, s->fe.modulation);

#ifdef QTEST_TIZEN
#include <libgen.h>

static int qtest_tuner_initfn(PCIDevice *dev);
static void qtest_tuner_02(MaruTunerState *s);
static void qtest_tuner_03(MaruTunerState *s);
static void qtest_tuner_04(MaruTunerState *s);
#endif

static int g_tuners_num = 0;

//TODO global tune info should be N-tuner based
static char ts_mapping_table_path[MAX_PATH_LEN] = {0};
//static char still_img_path[MAX_PATH_LEN] = {0};
static struct tune_info g_current_tune = {0, 0, MAX_MODULATION, -1, -1};

static pthread_mutex_t g_tuners_lck = PTHREAD_MUTEX_INITIALIZER;
static QSIMPLEQ_HEAD(, MaruTunerState) g_tuners = QSIMPLEQ_HEAD_INITIALIZER(g_tuners);

/* MaruTunerState handling utilities
 * add_tuner_device, del_tuner_device , find_tuner_device
 */
static void add_tuner_device(MaruTunerState* s)
{
    pthread_mutex_lock(&g_tuners_lck);
    QSIMPLEQ_INSERT_TAIL(&g_tuners, s, list);
    pthread_mutex_unlock(&g_tuners_lck);
}

static void del_tuner_device(MaruTunerState* s)
{
    pthread_mutex_lock(&g_tuners_lck);
    QSIMPLEQ_REMOVE(&g_tuners, s, MaruTunerState, list);
    pthread_mutex_unlock(&g_tuners_lck);
}

static MaruTunerState* find_tuner_device(int dev_num)
{
    // g_tuners_lck should be held before enter
    LOG_TRACE("(%s) %d\n", __func__, dev_num);
    MaruTunerState* s = NULL;
    if (QSIMPLEQ_EMPTY(&g_tuners))
        return NULL;
    QSIMPLEQ_FOREACH(s, &g_tuners, list) {
        if (s->id == dev_num)
            return s;
    }
    return NULL;
}


/* Should be called after acquiring tsdemux mutex */
static void dump_filter_list(MaruTunerState *s)
{
    struct pid_filter *filter;
    LOG_TRACE("(%s) :\n", __func__);
    QLIST_FOREACH(filter, &s->filters_head, entries) {
        LOG_TRACE("    pid = %d(0x%x), stream_idx = %d, enabled = %d\n",
                filter->pid, filter->pid, filter->stream_idx, filter->enabled);
    }

    if (QLIST_EMPTY(&s->filters_head)) {
        LOG_TRACE("    filter list is empty\n", __func__);
    }
}


struct param_setting {
    const char *name;
    unsigned int value;
};

#define MAX_ONAIR_LEN      10
#define MAX_MODULATION_LEN 10
#define MAX_CARRIER_LEN 128
static struct param_setting atsc_modulation_list[] = {
    { "QPSK",    QPSK   },
    { "PSK8",    PSK_8  },
    { "QAM32",   QAM_32 },
    { "QAM16",   QAM_16 },
    { "QAM128",  QAM_128},
    { "8VSB",    VSB_8  },
    { "16VSB",   VSB_16 },
    { "QAM64",   QAM_64 },
    { "QAM256",  QAM_256},
    { NULL,      -1 }
};

static struct param_setting config_system_list[] = {
    { "ATSC", MARUTUNER_CONFIG_SYSTEM_ATSC },
    { "DVB",  MARUTUNER_CONFIG_SYSTEM_DVB  },
    { NULL, -1}
};

static struct param_setting config_country_list[] = {
    { "KOR", MARUTUNER_CONFIG_COUNTRY_KOR },
    { "USA", MARUTUNER_CONFIG_COUNTRY_USA },
    { NULL, -1}
};

static struct param_setting config_playmode_list[] = {
    { "ts", MARUTUNER_CONFIG_PLAYMODE_TS },
    { "still", MARUTUNER_CONFIG_PLAYMODE_STILL },
    { NULL, -1}
};

static int get_config_value(struct param_setting *list, const char *str)
{
    while (list->name) {
        if (strcmp(list->name, str) == 0) {
            break;
        }
        list++;
    }
    return list->value;
}


#define CONFIG_TABLE_NR_COLUMN 7
#define CONFIG_TABLE_NR_COLUMN_DVB 12
static inline int get_table_entry_params_atsc(char *buf, unsigned int *streaming, char* carrier,
                                         unsigned int *freq, char *mod,
                                         char *path)
{
    int cnt;
    unsigned int ptc = 0;
    char onair[MAX_ONAIR_LEN] = {0};
    assert(buf);
    cnt = sscanf(buf, "%u %s %s %s %u %u %[^\n]", streaming, onair, carrier, mod, &ptc, freq, path);
    return cnt;
}

static inline int get_table_entry_params_dvb(char *buf, unsigned int *streaming, char* carrier,
                                         unsigned int *freq, char *mod,
                                         char *path)
{
    int cnt;
    unsigned int sym_rate = 0;
    unsigned int cell_id = 0;
    unsigned int bit_error = 0;
    unsigned int sig_strength = 0;
    unsigned int sig_quality = 0;
    unsigned int ptc = 0;
    char onair[MAX_ONAIR_LEN] = {0};
    assert(buf);
    // The DVB specific params, which are from sym_rate to sig_quality, have no real operation now
    // Reserved for future use
    cnt = sscanf(buf, "%u %s %s %s %u %u %u %u %u %u %u %[^\n]", streaming, onair, carrier, mod, &ptc, freq,
                &sym_rate, &cell_id, &bit_error, &sig_strength, &sig_quality, path);
    return cnt;
}

/*
 * Table spec :
 * <Antena> <OnAir> <PTC> <Frequency> <Modulation> <TS-file>
 *
 * returned argument :
 * antena, frequency, modulation, file path
 * none used : ptc, onair
 */
//<Antena> <OnAir> <Carrier> <Modulation> <PTC> <Frequency> <TS-file>
static inline int get_table_entry_params(MaruTunerState *s, char *buf, unsigned int *streaming, char* carrier,
                                         unsigned int *freq, char *mod,
                                         char *path)
{
    int ret = 0;
    if (s->cfg.system == MARUTUNER_CONFIG_SYSTEM_ATSC) {
        ret = (CONFIG_TABLE_NR_COLUMN == get_table_entry_params_atsc(buf, streaming, carrier, freq, mod, path));
    } else if (s->cfg.system == MARUTUNER_CONFIG_SYSTEM_DVB) {
        ret = (CONFIG_TABLE_NR_COLUMN_DVB == get_table_entry_params_dvb(buf, streaming, carrier, freq, mod, path));
    } else {
        ret = 0;
    }
    return ret;
}

// This marutuner_tune_atv function checks whether the number of columns is (CONFIG_TABLE_NR_COLUMN - 1),
// because the condition of ATV is existence of every parameters without only tsfile column.
// To sum up, in case of DTV must have CONFIG_TABLE_NR_COLUMN, and in case of ATV must have (CONFIG_TABLE_NR_COLUMN-1).
static inline int get_table_entry_params_atv(MaruTunerState *s, char *buf, unsigned int *streaming, char* carrier,
                                         unsigned int *freq, char *mod,
                                         char *path)
{
    int ret = 0;
    if (s->cfg.system == MARUTUNER_CONFIG_SYSTEM_ATSC) {
        ret = ((CONFIG_TABLE_NR_COLUMN - 1) == get_table_entry_params_atsc(buf, streaming, carrier, freq, mod, path));
    } else if (s->cfg.system == MARUTUNER_CONFIG_SYSTEM_DVB) {
        ret = ((CONFIG_TABLE_NR_COLUMN_DVB - 1) == get_table_entry_params_dvb(buf, streaming, carrier, freq, mod, path));
    } else {
        ret = 0;
    }
    return ret;
}

/*
 * simple table searching for atv
 */
static void marutuner_tune_atv(MaruTunerState *s, unsigned int freq)
{
    char line_buf[MAX_PATH_LEN];       // is this enough?
    char tpath[MAX_PATH_LEN];
    char tmod_str[MAX_MODULATION_LEN];
    char carrier[MAX_CARRIER_LEN];
    size_t line_size = MAX_PATH_LEN;

    s->fe.frequency = freq;
    s->fe_status = MARUTUNER_FE_TUNE_FAILED;

    s->table = fopen(ts_mapping_table_path, "rb");
    if (!s->table) {
        LOG_SEVERE("(%s) table file open failed(%d)\n", __func__, errno);
        return;
    }

    /* for win32 compatibility, we can't use getline */
    while ((fgets(line_buf, line_size, s->table)) != NULL) {
        unsigned int is_streaming = 0;
        unsigned int tfreq = 0;
        memset(tpath, 0x0, MAX_PATH_LEN);
        memset(tmod_str, 0x0, MAX_MODULATION_LEN);
        memset(carrier, 0x0, MAX_CARRIER_LEN);

        if (!get_table_entry_params_atv(s, line_buf, &is_streaming, carrier, &tfreq, tmod_str, tpath)) {
            LOG_TRACE("(%s) invalid entry(%s). go to next entry.\n", __func__, line_buf);
            continue;
        }

        /*
         * check frequency existence and no file
         * don't care modulation
         */
        if (s->fe.frequency == tfreq) {
            if (tpath[0] == '\0') {
                LOG_TRACE("(%s) frequency(%u) matched, atv channel\n", __func__, tfreq);
                s->fe_status = MARUTUNER_FE_HAS_ONLY_PARAM;
                break;
            } else {
                LOG_TRACE("(%s) frequency(%u) matched, but dtv channel\n", __func__, tfreq);
                break;
            }
        }
    }

    if (s->table) {
        fclose(s->table);
        s->table = NULL;
    }
}

/*
 * TS mapping table parser
 *
 * return tuned status.
 *        0 : failed. no entry or error
 *        1 : failed. has only frequency and modulation, but no ts file
 *        2 : success
 */
static int get_mapped_ts_file(MaruTunerState *s, FILE *table, struct fe_param *fe)
{
    char line_buf[MAX_PATH_LEN];       // is this enough?
    char tmod_str[MAX_MODULATION_LEN];
    char tpath[MAX_PATH_LEN];
    char carrier[MAX_CARRIER_LEN];


    size_t line_size = MAX_PATH_LEN;
    int ret = MARUTUNER_FE_TUNE_FAILED;

    /* for win32 compatibility, we can't use getline */
    while ((fgets(line_buf, line_size, table)) != NULL) {
        unsigned int is_streaming = 0;
        unsigned int tfreq = 0;
        fe_modulation_t tmod;
        memset(tpath, 0x0, MAX_PATH_LEN);
        memset(tmod_str, 0x0, MAX_MODULATION_LEN);
        memset(carrier, 0x0, MAX_CARRIER_LEN);

        struct param_setting *mod_list = atsc_modulation_list;
        if (!get_table_entry_params(s, line_buf, &is_streaming, carrier, &tfreq, tmod_str, tpath)) {
            //LOG_TRACE("(%s) missing params(entry: %s). go to next entry.\n", __func__, line_buf);
            continue;
        }
        //LOG_TRACE("(%s) parsing success(freq=%u, mod=%s, path=%s)\n", __func__, tfreq, tmod_str, tpath);

        /* get matched modulation value */
        while (mod_list->name) {
            if (strcmp(tmod_str, mod_list->name) == 0) {
                tmod = mod_list->value;
                goto modulation_converted;
            }
            mod_list++;
        }
        LOG_INFO("(%s) unsupported modulation. go to next entry\n", __func__);
        continue;

modulation_converted:
        /* compare parameters */
        if ((fe->frequency == tfreq) && (fe->modulation == tmod)) {
            fe->ts_filename = strdup(tpath);
            if (!fe->ts_filename) {
                LOG_SEVERE("(%s) strdup error\n", __func__);
                goto out;
            }

            LOG_INFO("(%s) frequency(%u) and modulation(%s) file(%s) matched\n",
                    __func__, tfreq, tmod_str, fe->ts_filename);
            /*
             * the 'b' mode of fopen is required by non-unix system
             */
            fe->tsfile = fopen(fe->ts_filename, "rb");
            if (!fe->tsfile) {
                LOG_SEVERE("(%s) ts file open failed\n", __func__);
                ret = MARUTUNER_FE_HAS_ONLY_PARAM;
                goto out;
            }
            fe->is_streaming = is_streaming;
            ret = MARUTUNER_FE_HAS_TS;
            goto out;
        }
    }
    LOG_TRACE("(%s) there is no matched list.\n", __func__);

out:
    return ret;
}

static int get_stream_idx_from_pid(MaruTunerState *s, int pid)
{
    AVStream *st;
    int i;

    for (i = 0; i < s->fmt_ctx->nb_streams; i++) {
        st = s->fmt_ctx->streams[i];
        if (st->id == pid)
            return i;
    }

    return -1;
}

/* Should be called after acquiring tsdemux mutex */
static int add_pid_filter(MaruTunerState *s, int pid)
{
    struct pid_filter *filter;

    LOG_TRACE("(%s)\n", __func__);

    /* check that a filter already has this pid */
    QLIST_FOREACH(filter, &s->filters_head, entries) {
        if (filter->pid == pid) {
            LOG_TRACE("(%s) filter(pid = %d) already exists\n", __func__, pid);
            return 0;
        }
    }

    /* new one */
    filter = calloc(1, sizeof(struct pid_filter));
    if (!filter) {
        LOG_SEVERE("(%s) not enough memory\n", __func__);
        return -1;
    }

    filter->pid = pid;
    filter->stream_idx = -1; //stream_idx could be 0
    QLIST_INSERT_HEAD(&s->filters_head, filter, entries);

    return 0;
}

/* Should be called after acquiring tsdemux mutex
 * return value:
 *  -1 , if any error
 *  otherwise, # of enabled filters
 */
static int enable_filters_and_decoder(MaruTunerState *s)
{
    struct pid_filter *filter;
#ifndef QTEST_TIZEN
    AVStream *st;
#endif
    int idx;
    int ret = 0;

    LOG_TRACE("(%s)\n", __func__);

    QLIST_FOREACH(filter, &s->filters_head, entries) {
        if (filter->enabled == 0) {
            idx = get_stream_idx_from_pid(s, filter->pid);
            if (idx < 0) {
                LOG_TRACE("(%s) failed to get the matched stream idx(pid:%d)\n", __func__, filter->pid);
                continue;
            }

#ifndef QTEST_TIZEN
            st = s->fmt_ctx->streams[idx];
            if (maru_tuner_dec_init_ctx(s->decoder_state, st) < 0) {
                /* TODO : unsupported format handling */
                LOG_SEVERE("(%s) Failed to initialize decoder context. pid(%d), stream idx(%d)\n",
                        __func__, filter->pid, filter->stream_idx);
                ret = -1;
                break;
            }
#endif

            filter->stream_idx = idx;
            filter->enabled = 1;
            ret++;
            LOG_TRACE("(%s) pid(%d) matched stream idx = %d\n",
                    __func__, filter->pid, filter->stream_idx);
        }
    }

    return ret;
}

/* Should be called after acquiring tsdemux mutex */
static int init_avstream(MaruTunerState *s)
{
    /* open input file, and allocate format context */
    if (avformat_open_input(&s->fmt_ctx, s->fe.ts_filename, NULL, NULL) < 0) {
        LOG_SEVERE("(%s) avformat_open_input couldn't open ts file %s\n", __func__, s->fe.ts_filename);
        return -1;
    }
    LOG_INFO("init avstream :fmt_ctx: %p\n", s->fmt_ctx);

    /* retrieve stream information */
    if (avformat_find_stream_info(s->fmt_ctx, NULL) < 0) {
        LOG_SEVERE("(%s) av_find_stream_info couldn't find stream information\n", __func__);
        goto error;
    }

    LOG_TRACE("(%s) nb_programs = %d, nb_streams = %d\n",
            __func__, s->fmt_ctx->nb_programs, s->fmt_ctx->nb_streams);

    return 0;

error:
    avformat_close_input(&s->fmt_ctx);
    LOG_SEVERE("(%s) init failed. avstream closed\n", __func__);
    return -1;
}

static void disable_filters_and_decoder(MaruTunerState *s)
{
    AVStream *st;
    struct pid_filter *filter, *next;

    if (!s->fmt_ctx)
        return;

    QLIST_FOREACH_SAFE(filter, &s->filters_head, entries, next) {
        if (filter->stream_idx == -1) {
            LOG_TRACE("(%s) filter(%p): pid(%d) is not enabled, enabled=%d\n",
                    __func__, filter, filter->pid, filter->enabled);
            continue;
        }

        st = s->fmt_ctx->streams[filter->stream_idx];
        maru_tuner_dec_deinit_ctx(s->decoder_state, st);
        filter->enabled = 0;
        filter->stream_idx = -1;
        LOG_TRACE("(%s) disabled filter(%p): pid(%d), enabled(%d), stream_idx(%d)\n",
                __func__, filter, filter->pid, filter->enabled, filter->stream_idx);
    }
}

/* Should be called after acquiring tsdemux mutex */
static void free_avstream(MaruTunerState *s, bool isfree)
{
    if (!s->fmt_ctx)
        return;

    disable_filters_and_decoder(s);

    LOG_TRACE("(%s) fmt_ctx: %p\n", __func__, s->fmt_ctx);
    avformat_close_input(&s->fmt_ctx);
    s->fe.is_streaming = false;
    /* don't need to assign null to fmt_ctx */
    //LOG_TRACE("(%s) after avformat close() :fmt_ctx: %p\n", __func__, s->fmt_ctx);
}

static int switch_avstream(MaruTunerState *s)
{
    int ret;

    free_avstream(s, false);

    s->table = fopen(ts_mapping_table_path, "rb");
    if (!s->table) {
        LOG_SEVERE("(%s) table file open failed\n", __func__);
        return MARUTUNER_FE_TUNE_FAILED;
    }
    //TODO  mem leak here , before call get_mapped_ts_file
    // tsfile_name, tsfile (FILE*) should be closed.
    // at the same time, couldn't do that, because of section mutex
    ret = get_mapped_ts_file(s, s->table, &s->fe);

    if (ret != MARUTUNER_FE_HAS_TS)
        goto close;

    if (init_avstream(s) < 0) {
        LOG_SEVERE("(%s) failed to switch avstream\n", __func__);
        ret = MARUTUNER_FE_TUNE_FAILED;
        goto close;
    }

    ret = enable_filters_and_decoder(s);
    if (ret < 0) {
        LOG_SEVERE("(%s) failed to enable fileter and decoder\n", __func__);
        ret = MARUTUNER_FE_TUNE_FAILED;
        free_avstream(s, false);
        goto close;
    } else if (ret == 0) {
        s->doing_filtering = 0;
    }

close:
    if (s->table) {
        fclose (s->table);
        s->table = NULL;
    }
    return ret;
}

#if 1
static void cleanup_filters(MaruTunerState *s)
{
    struct pid_filter *filter, *next;
    AVStream *st;

    LOG_TRACE("(%s)\n", __func__);

    qemu_mutex_lock(&s->tsdemux_mutex);
    QLIST_FOREACH_SAFE(filter, &s->filters_head, entries, next) {
        st = s->fmt_ctx->streams[filter->stream_idx];
        maru_tuner_dec_deinit_ctx(s->decoder_state, st);
        QLIST_REMOVE(filter, entries);
        free(filter);
    }
    qemu_mutex_unlock(&s->tsdemux_mutex);
}
#endif

/* Should be called after acquires section mutex */
static void marutuner_raise_intr(MaruTunerState *s, uint32_t irq)
{
    s->irq = irq;
    qemu_bh_schedule(s->qemu_bh);
}

/* thread for section */
static void *marutuner_section_th(void *thread_param)
{
    MaruTunerState *s = (MaruTunerState *)thread_param;
#ifdef CONFIG_LINUX
    QemuThread thread;
#endif

    qemu_mutex_lock(&s->section_mutex);
    LOG_INFO("section thread starting...\n");
#ifdef CONFIG_LINUX
    qemu_thread_get_self(&thread);
    LOG_TRACE("(%s) thread id : %x\n", __func__, thread.thread);
#endif

    while (1) {
        //LOG_TRACE("(%s) waiting...\n", __func__);
        qemu_cond_wait(&s->section_th_cond, &s->section_mutex);
        //LOG_TRACE("(%s) woke up\n", __func__);

        if (s->destroying == true) {
            LOG_TRACE("(%s) destroying...\n", __func__);
            s->hw_ptr_offset = 0;
#ifndef QTEST_TIZEN
            memset(s->vaddr, 0, MARUTUNER_MEM_SIZE);
#endif
            break;
        }

        /* stop dma after the interrupt thread of kernel wakes up section thread */
        if (s->fe.is_streaming == false || s->doing_dma == 0) {
            s->hw_ptr_offset = 0;
            memset(s->vaddr, 0, MARUTUNER_MEM_SIZE);
            LOG_INFO("(%s) thread stopped\n", __func__);
            continue;
        }

        /*
         * XXX : re-starting workaround
         * When gstreamer demux plugin works with frontend plugin independently or faster,
         * second time play already has previous frontend status like MARUTUNER_FE_HAS_TS.
         * So, this is processed as error, but it is no problem as demux send start cmd again.
         * Of course, we can handle to do not close ts file, this is not our goal.
         */
        if (s->doing_dma && !(s->fe.tsfile)) {
            LOG_TRACE("(%s) there is no opened ts file\n", __func__);
            marutuner_raise_intr(s, MARUTUNER_ERR_INT);
            continue;
        }

        int read_cnt = 0;
        int total_cnt = 0;
        int todo = MARUTUNER_MEM_SIZE;
        while (todo > 0) {
            read_cnt = fread(s->vaddr + read_cnt, 1, todo, s->fe.tsfile);
            if (read_cnt < todo) {
                if (feof(s->fe.tsfile)) {
                    LOG_TRACE("(%s) End of TS file\n", __func__);
                    if (fseek(s->fe.tsfile, 0, SEEK_SET) < 0) {
                        LOG_TRACE("(%s) Failed to fseek\n", __func__);
                    }
                }
            }
            todo -= read_cnt;
            total_cnt += read_cnt;
            //LOG_TRACE("(%s) total_cnt = %d, todo = %d\n", __func__, total_cnt, todo);
        }

        s->hw_ptr_offset = total_cnt;
        qemu_mutex_unlock(&s->section_mutex);
        usleep(5000); // temporary time
        qemu_mutex_lock(&s->section_mutex);
        marutuner_raise_intr(s, MARUTUNER_DMA_COMPLETE_INT);
    }
    qemu_mutex_unlock(&s->section_mutex);

    LOG_TRACE("(%s) finished\n", __func__);
    return NULL;
}

static void *marutuner_tsdemux_th(void *thread_param)
{
    MaruTunerState *s = (MaruTunerState *)thread_param;
    struct pid_filter *filter;
    AVStream *st;
    AVPacket pkt;
    int ret;

    qemu_mutex_lock(&s->tsdemux_mutex);

    LOG_INFO("tsdemux thread starting...\n");
    av_init_packet(&pkt);
    pkt.data = NULL;
    pkt.size = 0;

    while (1) {
        LOG_TRACE("(%s) waiting...\n", __func__);
        qemu_cond_wait(&s->tsdemux_th_cond, &s->tsdemux_mutex);
        qemu_mutex_unlock(&s->tsdemux_mutex);
        LOG_TRACE("(%s) woke up\n", __func__);

        if (s->destroying == true) {
            LOG_TRACE("(%s) destroying...\n", __func__);
            break;
        }

        while (1) {
            if (maru_tuner_dec_queue_is_full(s->decoder_state)) {
                /* we should find optimized sleep time */
                usleep(10000);
                continue;
            }

            qemu_mutex_lock(&s->tsdemux_mutex);
            if (s->fe.is_streaming  == false || s->doing_filtering == 0) {
                LOG_TRACE("(%s) filtering stop\n", __func__);
                break;
            }


            ret = av_read_frame(s->fmt_ctx, &pkt);
            if (ret< 0) {
                if (ret == AVERROR(EAGAIN)) {
                    LOG_SEVERE("(%s) av_read_frame EAGAIN error\n", __func__);
                    break;
                }

                if (ret == AVERROR_EOF) {
                    LOG_INFO("(%s) End of TS file\n", __func__);
#if REPLAY_ON_EOF
                    ret = avformat_seek_file(s->fmt_ctx, -1, INT64_MIN, 0, INT64_MAX, 0);
                    if (ret < 0) {
                        //FIXME: infinite loop??
                        LOG_SEVERE("(%s) failted to seek to start position\n");
                        break;
                    }
                    qemu_mutex_unlock(&s->tsdemux_mutex);
                    continue;
#endif
                }
                s->doing_filtering = 0;
                break;
            }

            /*
             * filtering packet for PID
             */
            QLIST_FOREACH(filter, &s->filters_head, entries) {
                //LOG_TRACE("(%s:%d) start decode for filter->pid:%d filter->sid = %d pkt.streamidx:%d\n", __func__, __LINE__, filter->pid, filter->stream_idx, pkt.stream_index);
                if (filter->enabled == 1 && filter->stream_idx == pkt.stream_index) {
                    //LOG_TRACE("(%s:%d) start decode for filter->pid:%d\n", __func__, __LINE__, filter->pid);
                    st = s->fmt_ctx->streams[filter->stream_idx];
                    maru_tuner_dec_decode_pkt(s->decoder_state, st, &pkt);
                }
            }

            qemu_mutex_unlock(&s->tsdemux_mutex);
        }
#if 0
        /* flush cached frames */
        pkt.data = NULL;
        pkt.size = 0;
        do {
            maru_tuner_dec_decode_pkt(&got_frame);
        } while (got_frame);
#endif
    }

    LOG_INFO("(%s) finished\n", __func__);

    return NULL;
}

static void marutuner_threads_init(MaruTunerState *s)
{
    s->destroying = false;
    qemu_thread_create(&s->section_th, "marutuner_section_th", marutuner_section_th, (void *)s,
            QEMU_THREAD_JOINABLE);
    qemu_thread_create(&s->tsdemux_th, "marutuner_tsdemux_th", marutuner_tsdemux_th, (void *)s,
            QEMU_THREAD_JOINABLE);
}

int marutuner_get_tuned_info(struct tune_info *info)
{
    assert(info != NULL);
    // TODO have to lock with some lock
    // otherwise, gettor will get imperfect data

    info->is_tuned = g_current_tune.is_tuned;
    info->frequency = g_current_tune.frequency;
    info->modulation = g_current_tune.modulation;
    info->is_streaming = g_current_tune.is_streaming;
    info->system = g_current_tune.system;
    info->country = g_current_tune.country;
    info->playmode = g_current_tune.playmode;
    strncpy(info->map_table_path, ts_mapping_table_path, sizeof(info->map_table_path));

    return info->is_tuned? 0 : -1;
}

static int marutuner_set_tuned_info(MaruTunerState *s, bool is_tuned)
{
    // TODO have to lock with some lock
    if (s->id != 0)
        return 0;

    g_current_tune.is_tuned = is_tuned;
    g_current_tune.is_streaming= s->fe.is_streaming;
    g_current_tune.frequency = s->fe.frequency;
    g_current_tune.modulation = s->fe.modulation;
    g_current_tune.system = s->cfg.system;
    g_current_tune.country = s->cfg.country;
    g_current_tune.playmode = s->cfg.playmode;

    qemu_bh_schedule(s->set_tune_info_bh);
    LOG_TRACE("(%s) set g_current_tune info freq:%lld, mod:%lld\n",
            __func__, g_current_tune.frequency, g_current_tune.modulation);
    return 0;
}

int marutuner_toggle_stream(int devnum, struct tune_info *info, bool on)
{
    MaruTunerState *s = NULL;
    assert(info != NULL);
    assert(info->modulation < MAX_MODULATION);
    //TODO devnum should be get as parameters
    assert(devnum == 0);
    LOG_INFO("(%s) toggle : %s on current[stream on?:%s freq:%lld mod:%d]\n"
         , __func__, on? "on":"off"
         , info->is_streaming ? "on": "off"
         , info->frequency, info->modulation);

    pthread_mutex_lock(&g_tuners_lck);
    s = find_tuner_device(devnum);
    if (s == NULL || s->destroying == true)
        goto out;

    qemu_mutex_lock(&s->tsdemux_mutex);
    if (s->fe.frequency == info->frequency &&
            s->fe.modulation == info->modulation) {
        s->fe.is_streaming = on;
        marutuner_set_tuned_info(s, true);
    }
    if (s->doing_filtering == 1)
        qemu_cond_signal(&s->tsdemux_th_cond);
    qemu_mutex_unlock(&s->tsdemux_mutex);

    qemu_mutex_lock(&s->section_mutex);
    if (s->doing_dma == 1)
        qemu_cond_signal(&s->section_th_cond);
    qemu_mutex_unlock(&s->section_mutex);

out:
    pthread_mutex_unlock(&g_tuners_lck);
    return 0;
}

int marutuner_switch_ts(int devnum, struct tune_info *info)
{
    MaruTunerState *s = NULL;
    LOG_TRACE("(%s) reload avstream \n",__func__);

    assert(info != NULL);
    assert(info->modulation < MAX_MODULATION);
    //TODO devnum should be get as parameters
    assert(devnum == 0);

    pthread_mutex_lock(&g_tuners_lck);
    s = find_tuner_device(devnum);
    if (s == NULL ||s->destroying == true)
        goto out;

    //section thread , demux thread have to be stopped at some point
    qemu_mutex_lock(&s->tsdemux_mutex);
    if (s->fe.frequency == info->frequency &&
            s->fe.modulation == info->modulation) {
        switch_avstream(s);
        marutuner_set_tuned_info(s, true);
    }

    if (s->doing_filtering)
        qemu_cond_signal(&s->tsdemux_th_cond);
    qemu_mutex_unlock(&s->tsdemux_mutex);

    //TODO  here any new command can come through mmio , will that be any probs??

    qemu_mutex_lock(&s->section_mutex);
    qemu_cond_signal(&s->section_th_cond);
    qemu_mutex_unlock(&s->section_mutex);

out:
    pthread_mutex_unlock(&g_tuners_lck);
    return 0;
}

static int playmode_set_to_ts(MaruTunerState *s)
{
    int ret;

    assert(!s->fmt_ctx);
    //print_tuner_state(s);
    LOG_TRACE("(%s) fe_status:%d, is_tuned:%d\n", __func__, s->fe_status, g_current_tune.is_tuned);

    /* XXX : 'is_tuned' and 'fe_status' is the same thing? */
    if (s->fe_status != MARUTUNER_FE_HAS_TS) {
        return 0;
    }

    if ((ret = init_avstream(s)) < 0) {
        LOG_SEVERE("(%s) failed to init_avstream\n", __func__);
        goto out;
    }

    ret = enable_filters_and_decoder(s);
    if (ret < 0) {
        LOG_SEVERE("(%s) failed to enable fileter and decoder\n", __func__);
        free_avstream(s, false);
    } else if (ret > 0) {
        s->doing_filtering = 1;
        qemu_cond_signal(&s->tsdemux_th_cond);
    } // don't care ret == 0

out:
    return ret;
}

static int playmode_set_to_stillimg(MaruTunerState *s)
{
    //print_tuner_state(s);

    free_avstream(s, false);
    s->fe.is_streaming = true; //section thread should not stop
    s->doing_filtering = 0; //tsdemux thread should stop

    return 0;
}

int marutuner_switch_playmode(int devnum, int playmode)
{
    MaruTunerState *s = NULL;
    int ret = 0;

    pthread_mutex_lock(&g_tuners_lck);
    s = find_tuner_device(devnum);
    if (s == NULL ||s->destroying == true) {
        qemu_mutex_unlock(&s->tsdemux_mutex);
        return -1;
    }

    assert(playmode == MARUTUNER_CONFIG_PLAYMODE_TS ||
           playmode == MARUTUNER_CONFIG_PLAYMODE_STILL);
    LOG_INFO("switching play mode %s -> %s\n",
         config_playmode_list[s->cfg.playmode].name,
         config_playmode_list[playmode].name);

    /* if not changed, just ignore */
    if (s->cfg.playmode == playmode) {
        goto out;
    }

    qemu_mutex_lock(&s->tsdemux_mutex);
    if (playmode == MARUTUNER_CONFIG_PLAYMODE_TS) {
        ret = playmode_set_to_ts(s);
    } else {
        ret = playmode_set_to_stillimg(s);
    }
    if (ret < 0) {
        LOG_INFO("playmode switching failed\n");
        qemu_mutex_unlock(&s->tsdemux_mutex);
        goto out;
    }

    s->cfg.playmode = playmode;
    marutuner_set_tuned_info(s, g_current_tune.is_tuned);
    maru_tuner_dec_set_stillimage(s->decoder_state, playmode);
    qemu_mutex_unlock(&s->tsdemux_mutex);

out:
    pthread_mutex_unlock(&g_tuners_lck);
    return ret;
}

int marutuner_set_table_file(const char* path)
{//FIXME SAFE?
    strncpy(ts_mapping_table_path, path, MAX_PATH_LEN);
    LOG_TRACE("(%s) ts_mapping_table_path : %s\n", __func__, ts_mapping_table_path);
    return 0;
}

static uint64_t marutuner_reg_read(void *opaque,
        hwaddr addr,
        unsigned size)
{
    uint32_t ret = 0;
    MaruTunerState *s = (MaruTunerState *)opaque;

    switch (addr & 0xFF) {
    case MARUTUNER_FE_STATUS:
        //LOG_TRACE("(%s) MARUTUNER_FE_STATUS\n", __func__);
        ret = s->fe_status;
        break;

    case MARUTUNER_FE_FREQ:
        LOG_TRACE("(%s) MARUTUNER_FE_FREQ\n", __func__);
        ret = s->fe.frequency;
        break;

    case MARUTUNER_FE_MOD:
        LOG_TRACE("(%s) MARUTUNER_FE_MOD\n", __func__);
        ret = s->fe.modulation;
        break;

    case MARUTUNER_FE_GET_SYSTEM:
        LOG_TRACE("(%s) MARUTUNER_FE_GET_SYSTEM\n", __func__);
        ret = s->cfg.system;
        break;

    case MARUTUNER_FE_GET_ID:
        LOG_TRACE("(%s) MARUTUNER_FE_GET_ID\n", __func__);
        ret = s->id;
        break;

    case MARUTUNER_START:
        //LOG_TRACE("(%s) MARUTUNER_START\n", __func__);
        ret = s->doing_dma;
        break;

    case MARUTUNER_INT:
        //LOG_TRACE("(%s) MARUTUNER_INT\n");
        qemu_mutex_lock(&s->section_mutex);
        ret = s->irq;
        if (ret) {
            pci_set_irq(&s->dev, 0);
            s->irq = 0;
        }
        qemu_mutex_unlock(&s->section_mutex);
        break;

    case MARUTUNER_HWPTR:
        ret = s->hw_ptr_offset;
        //LOG_TRACE("(%s) MARUTUNER_HWPTR, hw_ptr_offset = %d\n", __func__, s->hw_ptr_offset);
        break;

    case MARUTUNER_ATV_GET_STATUS:
        //LOG_TRACE("(%s) MARUTUNER_ATV_GET_STATUS\n", __func__);
        ret = s->fe_status;
        break;

    case MARUTUNER_FE_RESET:
    case MARUTUNER_FE_TUNE:
    case MARUTUNER_SETDMA:
        break;

    default:
        LOG_SEVERE("(%s) invalid cmd. register addr = %d\n", __func__, (int)addr);
        break;
    }

    return ret;
}

static void marutuner_fe_reset(MaruTunerState *s)
{
    qemu_mutex_lock(&s->section_mutex);
    s->fe.frequency = 0;
    s->fe.modulation = MAX_MODULATION;
    s->fe_status = MARUTUNER_FE_TUNE_FAILED;
    if (s->fe.tsfile) {
        fclose(s->fe.tsfile);
        s->fe.tsfile = NULL;
    }
    s->doing_dma = 0;
    qemu_mutex_unlock(&s->section_mutex);

    qemu_mutex_lock(&s->tsdemux_mutex);
    //free_avstream(s, true);
    free_avstream(s, false);
    if (QLIST_EMPTY(&s->filters_head)) {
        s->doing_filtering = 0;
    }
    if (s->fe.ts_filename) {
        free(s->fe.ts_filename);
        s->fe.ts_filename = NULL;
    }
    dump_filter_list(s);
    marutuner_set_tuned_info(s, false);
    qemu_mutex_unlock(&s->tsdemux_mutex);
}

static void marutuner_fe_freq(MaruTunerState *s, uint64_t val)
{
    s->fe.frequency = val;
}

static void marutuner_fe_mod(MaruTunerState *s, uint64_t val)
{
    s->fe.modulation = val;
}

static void marutuner_fe_tune(MaruTunerState *s)
{
    int ret;

    /* because marutuner opens the table for each time, don't need sync with ECP */
    s->table = fopen(ts_mapping_table_path, "rb");
    if (!s->table) {
        s->fe_status = MARUTUNER_FE_TUNE_FAILED;
        LOG_TRACE("(%s) table file open failed\n", __func__);
        return;
    }

    qemu_mutex_lock(&s->section_mutex);
    if (s->fe.tsfile) {
        fclose(s->fe.tsfile);
        s->fe.tsfile = NULL;
    }
    qemu_mutex_unlock(&s->section_mutex);

    qemu_mutex_lock(&s->tsdemux_mutex);
    s->doing_filtering = 0;
    free_avstream(s, false);

    s->fe_status = get_mapped_ts_file(s, s->table, &s->fe);
    if (s->fe_status != MARUTUNER_FE_HAS_TS) {
        qemu_mutex_unlock(&s->tsdemux_mutex);
        goto out;
    }

    /* libav and decoder init for each playmode */
    if (s->cfg.playmode == MARUTUNER_CONFIG_PLAYMODE_TS) {
        if (maru_tuner_dec_set_stillimage(s->decoder_state, false) < 0) {
            LOG_SEVERE("(%s) stillimage setting failed(playmode:%s)\n",
                    __func__,
                    s->cfg.playmode == MARUTUNER_CONFIG_PLAYMODE_TS ? "TS" : "STILL");
            qemu_mutex_unlock(&s->tsdemux_mutex);
            goto out;
        }

        if (init_avstream(s) < 0) {
            LOG_SEVERE("(%s) failed to init avstream\n", __func__);
            s->fe_status = MARUTUNER_FE_TUNE_FAILED;
            qemu_mutex_unlock(&s->tsdemux_mutex);
            goto out;
        }

        if ((ret = enable_filters_and_decoder(s)) < 0) {
            LOG_SEVERE("(%s) failed to enable fileter and decoder\n", __func__);
            s->fe_status = MARUTUNER_FE_TUNE_FAILED;
            free_avstream(s, false);
            qemu_mutex_unlock(&s->tsdemux_mutex);
            goto out;
        }
        if (ret > 0) {
            LOG_TRACE("(%s) wakeup tsdemux thread\n", __func__);
            s->doing_filtering = 1;
            qemu_cond_signal(&s->tsdemux_th_cond);
        }
    } else if (s->cfg.playmode == MARUTUNER_CONFIG_PLAYMODE_STILL) {
        if (maru_tuner_dec_set_stillimage(s->decoder_state, true) < 0) {
            LOG_SEVERE("(%s) stillimage setting failed(playmode:%s)\n",
                    __func__,
                    s->cfg.playmode == MARUTUNER_CONFIG_PLAYMODE_TS ? "TS" : "STILL");
            qemu_mutex_unlock(&s->tsdemux_mutex);
            goto out;
        }
    } else { //undefined playmode
        LOG_SEVERE("(%s) undefined playmode\n", __func__);
        qemu_mutex_unlock(&s->tsdemux_mutex);
        goto out;
    }

    marutuner_set_tuned_info(s, true);
    qemu_mutex_unlock(&s->tsdemux_mutex);

    /* if demux already started, threads should wakeup */
    qemu_mutex_lock(&s->section_mutex);
    if (s->doing_dma == 1) {
        LOG_TRACE("(%s) wakeup section thread\n", __func__);
        qemu_cond_signal(&s->section_th_cond);
    }
    qemu_mutex_unlock(&s->section_mutex);

out:
    fclose(s->table);
    s->table = NULL;
}

static void marutuner_setdma(MaruTunerState *s, uint64_t val)
{
    // XXX : is 'val' ok? should init memory_region_init?
    s->vaddr = qemu_map_ram_ptr(NULL, (ram_addr_t)val);
    memset(s->vaddr, 0, MARUTUNER_MEM_SIZE);
}

static int marutuner_start_section(MaruTunerState *s, uint64_t val)
{
    int ret = -1;

    qemu_mutex_lock(&s->section_mutex);
    if (val != s->doing_dma) {
        LOG_TRACE("(%s) section %s\n", __func__, (val == 1 ? "START" : "STOP"));
    }
    s->doing_dma = val;
    if (s->doing_dma) {
        if (s->fe_status == MARUTUNER_FE_HAS_TS) {
            //LOG_TRACE("(%s) wakeup section thread\n", __func__);
#ifndef QTEST_TIZEN
            qemu_cond_signal(&s->section_th_cond);
#endif
            ret = 0;
        } else {
            LOG_TRACE("(%s) thread will be woken up when frontend locked\n", __func__);
        }
    }
    qemu_mutex_unlock(&s->section_mutex);

    return ret;
}

static int marutuner_start_pid_filter(MaruTunerState *s, uint64_t val)
{
    int ret = 0;

    qemu_mutex_lock(&s->tsdemux_mutex);
    if (add_pid_filter(s, val) < 0) {
        qemu_mutex_unlock(&s->tsdemux_mutex);
        return -1;
    }

    /* if the frontend is already tuned */
    if (s->fe_status == MARUTUNER_FE_HAS_TS) {
        LOG_TRACE("(%s) frontend already tuned. playmode:%s\n",
                __func__,
                s->cfg.playmode == MARUTUNER_CONFIG_PLAYMODE_TS ? "TS" : "STILL");
        if (s->cfg.playmode == MARUTUNER_CONFIG_PLAYMODE_TS) {
            /* decoder playmode is already set */
            if ((ret = enable_filters_and_decoder(s)) < 0) {
                qemu_mutex_unlock(&s->tsdemux_mutex);
                return ret;
            }
            if (ret > 0) {
                s->doing_filtering = 1;
                LOG_TRACE("(%s) wakeup ts demux thread\n", __func__);
#ifndef QTEST_TIZEN
                qemu_cond_signal(&s->tsdemux_th_cond);
#endif
            } else {
                LOG_TRACE("(%s) start filtering with pid:%d but there is no valid stream\n", __func__, val);
            }
        } else if (s->cfg.playmode == MARUTUNER_CONFIG_PLAYMODE_STILL) {
            /* A new pid filtering adding don't need to wakeup tsdemux thread,
             * therefore, we ignore this filtering request.
             *
             * And because the playmode is already set when it is tuned,
             * don't need anything to do here.
             */
            ;
        } else { //undefined playmode
            LOG_SEVERE("(%s) undefined playmode\n", __func__);
            ret = -1;
        }
    } else {
        /*
         * If frontend is not tuned yet, we can't get any stream info
         * In this case, we only add a filter for the pid
         */
        LOG_TRACE("(%s) erontend does not tuned yet\n", __func__);
        ret = -1;

        dump_filter_list(s);
    }
    qemu_mutex_unlock(&s->tsdemux_mutex);

    return ret;
}

static void marutuner_stop_pid_filter(MaruTunerState *s, uint64_t val)
{
    struct pid_filter *filter, *next;
    AVStream *st;

    qemu_mutex_lock(&s->tsdemux_mutex);
    QLIST_FOREACH_SAFE(filter, &s->filters_head, entries, next) {
        if (filter->pid == val) {
            LOG_TRACE("(%s) MARUTUNER_STOP_PID_FILTER: find matched filter(pid=%d, stream_idx=%d)\n",
                    __func__, filter->pid, filter->stream_idx);
            if (s->cfg.playmode == MARUTUNER_CONFIG_PLAYMODE_TS) {
                if (s->fmt_ctx && filter->stream_idx != -1) {
                    st = s->fmt_ctx->streams[filter->stream_idx];
                    maru_tuner_dec_deinit_ctx(s->decoder_state, st);
                }
            }
            QLIST_REMOVE(filter, entries);
            free(filter);
        }
    }

    /*
     * we just stop the tsdemux thread here.
     * fmt_ctx is freed on frontend reset.
     */
    if (QLIST_EMPTY(&s->filters_head)) {
        s->doing_filtering = 0;
    }
    dump_filter_list(s);
    qemu_mutex_unlock(&s->tsdemux_mutex);
}

static void marutuner_reg_write(void *opaque,
                            hwaddr addr,
                            uint64_t val,
                            unsigned size)
{
    MaruTunerState *s = (MaruTunerState *)opaque;

    switch (addr & 0xFF) {
    case MARUTUNER_FE_RESET:
        LOG_TRACE("(%s) MARUTUNER_FE_RESET: val = %lld\n", __func__, val);
        marutuner_fe_reset(s);
        break;

    case MARUTUNER_FE_FREQ:
        LOG_TRACE("(%s) MARUTUNER_FE_FREQ: val = %lld\n", __func__, val);
        marutuner_fe_freq(s, val);
        break;

    case MARUTUNER_FE_MOD:
        LOG_TRACE("(%s) MARUTUNER_FE_MOD: val = %lld\n", __func__, val);
        marutuner_fe_mod(s, val);
        break;

    case MARUTUNER_FE_TUNE:
        LOG_TRACE("(%s) MARUTUNER_FE_TUNE: val = %lld\n", __func__, val);
        marutuner_fe_tune(s);
        break;

    case MARUTUNER_SETDMA:
        LOG_TRACE("(%s) MARUTUNER_SETDMA: val = %lld\n", __func__, val);
        marutuner_setdma(s, val);
        break;

    case MARUTUNER_START:
        marutuner_start_section(s, val);
        break;

    case MARUTUNER_START_PID_FILTER:
        LOG_TRACE("(%s) MARUTUNER_START_PID_FILTER: val = %lld\n", __func__, val);
        marutuner_start_pid_filter(s, val);
        break;

    case MARUTUNER_STOP_PID_FILTER:
        LOG_TRACE("(%s) MARUTUNER_STOP_PID_FILTER: val = %lld\n", __func__, val);
        marutuner_stop_pid_filter(s, val);
        break;

    case MARUTUNER_ATV_SET_TUNE:
        LOG_TRACE("(%s) MARUTUNER_ATV_SET_TUNE: val = %lld\n", __func__, val);
        marutuner_tune_atv(s, (unsigned int)val);
        break;

    case MARUTUNER_FE_STATUS:
    case MARUTUNER_INT:
    case MARUTUNER_HWPTR:
    case MARUTUNER_FE_GET_SYSTEM:
        LOG_TRACE("(%s) ETC(0x%02llx): val = %lld\n", __func__, addr, val);
        break;

    default:
        LOG_SEVERE("(%s) invalid cmd. register addr = %d\n", __func__, (int)addr);
        break;
    }
}

static int set_tuner_info(MaruTunerState* s)
{
    if (!s->prop_table) {
        LOG_SEVERE("No table file path\n");
        return -1;
    }

    strncpy(ts_mapping_table_path, s->prop_table, MAX_PATH_LEN);

    if (s->prop_system)
        s->cfg.system = get_config_value(config_system_list, s->prop_system);
    else //default system
        s->cfg.system = MARUTUNER_CONFIG_SYSTEM_ATSC;

    if (s->cfg.system == MARUTUNER_CONFIG_SYSTEM_ATSC) {
        if (s->prop_country == NULL) {
            LOG_SEVERE("invalid tuner configure: country has not specified even system is ATSC\n", __func__);
            return -1;
        }
        s->cfg.country = get_config_value(config_country_list, s->prop_country);
    } else {
        s->cfg.country = -1;
    }

    if (s->prop_playmode)
        s->cfg.system = get_config_value(config_playmode_list, s->prop_playmode);
    else //default playmode
        s->cfg.playmode = MARUTUNER_CONFIG_PLAYMODE_STILL;

    marutuner_set_tuned_info(s, false);

    LOG_INFO("tuner configurations: sys:%s country:%s playmode:%s table:%s\n",
         config_system_list[s->cfg.system].name,
         (s->cfg.country != -1) ? config_country_list[s->cfg.country].name : "-",
         config_playmode_list[s->cfg.playmode].name,
         ts_mapping_table_path);

    return 0;
}

static const MemoryRegionOps marutuner_mmio_ops = {
    .read = marutuner_reg_read,
    .write = marutuner_reg_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
};

/*  for sake of no lock , copy to local variable.
 *
 * XXX : need not check initial status
 * When the frontend is reset, the parameters initialized.
 * And, finally, marutuner_get_tuned_info check this initialized modulation
 */
#define TUNER_DATA_SIZE 4125
static void marutuner_deliver_tuned_info(void *opaque)
{
    char data[TUNER_DATA_SIZE];
    char cmd[10] = {0};

    strncpy(cmd, "TUNER_DTV", sizeof(cmd));

    if (strlen(g_current_tune.map_table_path) < MAX_PATH_LEN) {
        snprintf(data, sizeof(data), "%d:%d:%d:%d:%d:%d:%s",
                g_current_tune.is_streaming, g_current_tune.frequency,
                g_current_tune.modulation, g_current_tune.system,
                g_current_tune.country, g_current_tune. playmode,
                g_current_tune.map_table_path);
    }

    make_send_device_ntf(cmd, MSG_GROUP_STATUS, 221, data);
}

static void marutuner_irq(void *opaque)
{
        MaruTunerState *s = (MaruTunerState *)opaque;

        qemu_mutex_lock(&s->section_mutex);
        if (s->irq) {
                pci_set_irq(&s->dev, 1);
        }
        qemu_mutex_unlock(&s->section_mutex);
}

static void pci_create_marutuner_decoder(PCIBus *bus, MaruTunerState *s)
{
    PCIDevice *dev = NULL;
    MaruTunerDecoderState *decoder_state = NULL;

    g_stillimg_dir = s->prop_stillimg;
    g_wsi_name = s->prop_wsi;
    dev = pci_create_simple(bus, -1, TUNER_DECODER_DEVICE_NAME);
    decoder_state = DO_UPCAST(MaruTunerDecoderState, dev, dev);
    s->decoder_state = decoder_state;
}

static void marutuner_initfn(PCIDevice *dev, Error **errp)
{
    PCIBus *bus = pci_get_bus(dev);
    MaruTunerState *s = DO_UPCAST(MaruTunerState, dev, dev);
    uint8_t *pci_conf = s->dev.config;

    LOG_INFO("device initializing...\n");

    pci_create_marutuner_decoder(bus, s);

    pci_config_set_interrupt_pin(pci_conf, 2);

    memory_region_init_io(&s->mmio, OBJECT(s), &marutuner_mmio_ops, s,
                            "marutuner-mmio", MARUTUNER_REG_SIZE);

    //pci_register_bar(&s->dev, 0, PCI_BASE_ADDRESS_MEM_PREFETCH, &s->vram);
    pci_register_bar(&s->dev, 0, PCI_BASE_ADDRESS_SPACE_MEMORY, &s->mmio);

    QLIST_INIT(&s->filters_head);

    qemu_mutex_init(&s->section_mutex);
    qemu_cond_init(&s->section_th_cond);

    qemu_mutex_init(&s->tsdemux_mutex);
    qemu_cond_init(&s->tsdemux_th_cond);

    marutuner_threads_init(s);

    s->destroying = false;
    s->qemu_bh = qemu_bh_new(marutuner_irq, s);
    s->set_tune_info_bh = qemu_bh_new(marutuner_deliver_tuned_info, s);

    s->id = g_tuners_num++;
    /* register all libav formats and codecs */
    av_register_all();

    if (set_tuner_info(s) < 0)
        goto error;

    add_tuner_device(s);
    LOG_INFO("device initialized successfully\n");

    return;

error:
    qemu_bh_delete(s->qemu_bh);
    qemu_bh_delete(s->set_tune_info_bh);
    s->destroying = true;

    qemu_mutex_lock(&s->section_mutex);
    qemu_cond_signal(&s->section_th_cond);
    qemu_mutex_unlock(&s->section_mutex);
    qemu_thread_join(&s->section_th);
    qemu_cond_destroy(&s->section_th_cond);
    qemu_mutex_destroy(&s->section_mutex);

    qemu_mutex_lock(&s->tsdemux_mutex);
    qemu_cond_signal(&s->tsdemux_th_cond);
    qemu_mutex_unlock(&s->tsdemux_mutex);
    qemu_thread_join(&s->tsdemux_th);
    qemu_cond_destroy(&s->tsdemux_th_cond);
    qemu_mutex_destroy(&s->tsdemux_mutex);

    LOG_INFO("device initialization failed\n");

    return;
}

static void marutuner_exitfn(PCIDevice *dev)
{
    MaruTunerState *s = DO_UPCAST(MaruTunerState, dev, dev);

    cleanup_filters(s);
    qemu_bh_delete(s->qemu_bh);
    qemu_bh_delete(s->set_tune_info_bh);
    s->destroying = true;

    qemu_mutex_lock(&s->section_mutex);
    qemu_cond_signal(&s->section_th_cond);
    qemu_mutex_unlock(&s->section_mutex);
    qemu_thread_join(&s->section_th);
    qemu_cond_destroy(&s->section_th_cond);
    qemu_mutex_destroy(&s->section_mutex);

    qemu_mutex_lock(&s->tsdemux_mutex);
    qemu_cond_signal(&s->tsdemux_th_cond);
    qemu_mutex_unlock(&s->tsdemux_mutex);
    qemu_thread_join(&s->tsdemux_th);
    qemu_cond_destroy(&s->tsdemux_th_cond);
    qemu_mutex_destroy(&s->tsdemux_mutex);

    del_tuner_device(s);

    LOG_INFO("tuner device was released.\n");
}

static Property maru_tuner_props[] = {
    DEFINE_PROP_STRING("system", MaruTunerState, prop_system),
    DEFINE_PROP_STRING("country", MaruTunerState, prop_country),
    DEFINE_PROP_STRING("playmode", MaruTunerState, prop_playmode),
    DEFINE_PROP_STRING("stillimg", MaruTunerState, prop_stillimg),
    DEFINE_PROP_STRING("table", MaruTunerState, prop_table),
    DEFINE_PROP_STRING("wsi", MaruTunerState, prop_wsi),
    DEFINE_PROP_END_OF_LIST(),
};

static void marutuner_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    PCIDeviceClass *k = PCI_DEVICE_CLASS(klass);

#ifdef QTEST_TIZEN
    k->init = qtest_tuner_initfn;
#else
    k->realize = marutuner_initfn;
#endif
    k->exit = marutuner_exitfn;
    k->vendor_id = PCI_VENDOR_ID_TIZEN;
    k->device_id = PCI_DEVICE_ID_VIRTUAL_TUNER;
    k->class_id = PCI_CLASS_OTHERS;
    device_class_set_props(dc,maru_tuner_props);
    dc->desc = "MARU virtual tuner device for Tizen emulator";
}

static TypeInfo marutuner_info = {
    .name = MARUTUNER_DEV_NAME,
    .parent = TYPE_PCI_DEVICE,
    .instance_size = sizeof(MaruTunerState),
    .class_init = marutuner_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { INTERFACE_CONVENTIONAL_PCI_DEVICE },
        { }
    },

};

static void tuner_register_types(void)
{
    type_register_static(&marutuner_info);
}

type_init(tuner_register_types);



/******************************************************************************
  functions for only unit test
******************************************************************************/
#ifdef QTEST_TIZEN
#define QTEST_DTV_FREQ1 57000000
#define QTEST_DTV_FREQ2 63000000
#define QTEST_DTV_FREQ3 69000000
#define QTEST_ATV_FREQ 79000000
#define QTEST_MOD VSB_8

#define QTEST_DTV_VPID 0x11
#define QTEST_DTV_APID 0x14

/**
 * @test  UTC_TUNER_TEST02
 * @sut   UTC_TUNER
 * @brief Check frequency and modulation setting
 * @flow  #02-01 set frequency and read the value by mmio command
 *        #02-02 set modulation and read the value by mmio command
 * @type  Right
 * @input tuner context structure, frequency, modulation
 */
static void qtest_tuner_02(MaruTunerState *s)
{
    /* flow #02-01 */
    marutuner_reg_write(s, MARUTUNER_FE_FREQ, QTEST_DTV_FREQ1, 4);
    LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST02] #02-01 : %s\n",
            marutuner_reg_read(s, MARUTUNER_FE_FREQ, 4) == QTEST_DTV_FREQ1 ? "SUCCESS" : "FAIL");

    /* flow #02-02 */
    marutuner_reg_write(s, MARUTUNER_FE_MOD, QTEST_MOD, 4);
    LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST02] #02-02 : %s\n",
            marutuner_reg_read(s, MARUTUNER_FE_MOD, 4) == QTEST_MOD ? "SUCCESS" : "FAIL");
}

/**
 * @test  UTC_TUNER_TEST03
 * @sut   UTC_TUNER
 * @brief Check frequency and modulation setting
 * @flow  #03-01 call get_mapped_ts_file with proper freq, mod and ts file
 *        #03-02 call get_mapped_ts_file with proper freq and mod but nonexistant file
 *        #03-03 call get_mapped_ts_file with improper freq and mod
 *        #03-04 call marutuner_tune_atv with proper freq
 * @type  Right
 * @input tuner context structure
 */
static void qtest_tuner_03(MaruTunerState *s)
{
    int ret;

    /* flow #03-01 */
    s->table = fopen(ts_mapping_table_path, "rb");
    if (!s->table) {
        LOG_SEVERE("[QTEST][UTC_TUNER:%s] test error! tizen_tuner-test.cfg is required. test will be stopped\n", __func__);
        return;
    }
    s->fe.frequency = QTEST_DTV_FREQ1;
    s->fe.modulation = QTEST_MOD;

    ret = get_mapped_ts_file(s, s->table, &s->fe);
    if (ret == MARUTUNER_FE_HAS_TS) {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST03] #03-01 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST03] #03-01 : FAIL\n");
    }
    fclose(s->table);

    /* flow #03-02 */
    s->table = fopen(ts_mapping_table_path, "rb");
    if (!s->table) {
        LOG_SEVERE("[QTEST][UTC_TUNER:%s] test error! tizen_tuner-test.cfg is required. test will be stopped\n", __func__);
        return;
    }
    s->fe.frequency = QTEST_DTV_FREQ2;
    s->fe.modulation = QTEST_MOD;

    ret = get_mapped_ts_file(s, s->table, &s->fe);
    if (ret == MARUTUNER_FE_HAS_ONLY_PARAM) {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST03] #03-02 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST03] #03-02 : FAIL\n");
    }
    fclose(s->table);

    /* flow #03-03 */
    s->table = fopen(ts_mapping_table_path, "rb");
    if (!s->table) {
        LOG_SEVERE("[QTEST][UTC_TUNER:%s] test error! tizen_tuner-test.cfg is required. test will be stopped\n", __func__);
        return;
    }
    s->fe.frequency = QTEST_DTV_FREQ3;
    s->fe.modulation = QTEST_MOD;

    ret = get_mapped_ts_file(s, s->table, &s->fe);
    if (ret == MARUTUNER_FE_TUNE_FAILED) {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST03] #03-03 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST03] #03-03 : FAIL\n");
    }
    fclose(s->table);

    /* flow #03-04 */
    s->fe.frequency = QTEST_ATV_FREQ;
    marutuner_tune_atv(s, QTEST_ATV_FREQ);
    if (s->fe_status == MARUTUNER_FE_HAS_ONLY_PARAM) {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST03] #03-04 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST03] #03-04 : FAIL\n");
    }
}

/**
 * @test  UTC_TUNER_TEST04
 * @sut   UTC_TUNER
 * @brief Test start section after a channel is tuned
 * @flow  #04-01 call marutuner_start_section
 * @type  Right
 * @input tuner context structure
 */
static void qtest_tuner_04(MaruTunerState *s)
{
    int ret;

    s->fe_status = MARUTUNER_FE_HAS_TS;

    ret = marutuner_start_section(s, 1);
    if (ret < 0) {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST04] #04-01 : FAIL\n", __func__);
    } else {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST04] #04-01 : SUCCESS\n", __func__);
    }
}

/**
 * @test  UTC_TUNER_TEST05
 * @sut   UTC_TUNER
 * @brief Test start pid filtering for each playmode after a channel is tuned
 * @flow  #05-01 call marutuner_start_pid_filter with STILL mode
 *        #05-02 call marutuner_start_pid_filter with TS mode
 * @type  Right
 * @input tuner context structure
 */
static void qtest_tuner_05(MaruTunerState *s)
{
    char tsfile_path[4096] = {0};
    char *cpath, *tpath, *bname;
    int ret = 0;

    cpath = getenv("PWD");
    tpath = strdup(cpath);
    bname = basename(tpath);
    if (strcmp(bname, "qemu") != 0) {
        LOG_SEVERE("[QTEST][UTC_TUNER:%s] test error! test must be executed in the qemu directory\n", __func__);
    }

    sprintf(tsfile_path, "%s/%s/tizen_tuner-test-ts.ts", cpath, "tests");
    //LOG_INFO("[QTEST][UTC_TUNER:%s] tsfile : %s\n", __func__, tsfile_path);

    s->fe.ts_filename = strdup(tsfile_path);
    if (init_avstream(s) < 0) {
        LOG_SEVERE("[QTEST][UTC_TUNER:%s] test error! failed libav\n", __func__);
        return;
    }

    s->fe_status = MARUTUNER_FE_HAS_TS;
    s->cfg.playmode = MARUTUNER_CONFIG_PLAYMODE_STILL;
    ret = marutuner_start_pid_filter(s, QTEST_DTV_VPID);
    if (ret < 0) {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST05] #05-01 : FAIL\n", __func__);
    } else {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST05] #05-01 : SUCCESS\n", __func__);
    }

    s->cfg.playmode = MARUTUNER_CONFIG_PLAYMODE_TS;
    marutuner_start_pid_filter(s, QTEST_DTV_VPID);
    if (ret < 0) {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST05] #05-02 : FAIL\n", __func__);
    } else {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST05] #05-02 : SUCCESS\n", __func__);
    }

    free(s->fe.ts_filename);
    free(tpath);
}

static int qtest_tuner_initfn(PCIDevice *dev)
{
    MaruTunerState *s = NULL;

    /* INIT TEST */
    LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST01] tuner initializing...\n");
    if (marutuner_initfn(dev) < 0) {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST01] failed to initialize tuner device.\n");
        return 0;
    } else {
        LOG_INFO("[QTEST][UTC_TUNER][UTC_TUNER_TEST01] tuner initialized\n");
    }

    s = DO_UPCAST(MaruTunerState, dev, dev);

    /* FUNCTION TESTS */
    qtest_tuner_02(s);
    qtest_tuner_03(s);
    qtest_tuner_04(s);
    qtest_tuner_05(s);

    return 0;
}
#endif


/*#####################################################
#######################################################
#######DEBUGGING AND TESTING FUNCTIONS#################
######SHOULD BE REPLACE WITH ECS/ECP###################
#####################################################*/

#include "monitor/monitor.h"
void tuner_info(Monitor *mon, const QDict *qdict)
{
    struct tune_info info;

    marutuner_get_tuned_info(&info);
    monitor_printf(mon, "tuned:%d freq: %ld mod:%d is_stream:%s system:%d country:%d table:%s\n",
                   info.is_tuned, (long int)info.frequency, info.modulation, info.is_streaming?"on":"off", info.system, info.country, info.map_table_path);
}


void tuner_switch(Monitor *mon, const QDict *qdict)
{
    int ret = 0 ;
    struct tune_info info;
    const char *tsfile = qdict_get_try_str(qdict, "file");

    marutuner_get_tuned_info(&info);

    if (info.is_tuned != 1) {
        monitor_printf(mon, "not tuned yet\n");
        return ;
    }
    monitor_printf(mon, "current tune: freq: %ld mod:%d is_stream:%s\n",
                   (long int)info.frequency, info.modulation, info.is_streaming?"on":"off");
    if (tsfile)
    {
        monitor_printf (mon, "switch ts file to [%s]\n", tsfile);
        ret = marutuner_switch_ts(0, &info);
    } else {
        monitor_printf (mon, "toggle is_stream: %s -> %s\n"
                        , info.is_streaming?"on": "off"
                        , !info.is_streaming?"on": "off");

        ret = marutuner_toggle_stream(0, &info, !info.is_streaming);
    }

    monitor_printf (mon, "returned : %d\n", ret);
}

