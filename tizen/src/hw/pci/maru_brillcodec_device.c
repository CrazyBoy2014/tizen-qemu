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

//FIXME
//#define CONFIG_VAAPI
//#define CONFIG_DXVA2

#define SUPPORT_MEMORY_MONOPOLIZING
//#define ENCODE_VIDEO_USE_MEMORY_MONOPOLIZING

#ifdef CONFIG_VAAPI
#include "dlfcn.h"
#endif

#include "qemu/main-loop.h"
#include "hw/pci/pci.h"

#include "hw/maru_device_ids.h"
#include "util/osutil.h"
#include "maru_brillcodec.h"
#include "debug_ch.h"

/* define debug channel */
MULTI_DEBUG_CHANNEL(qemu, brillcodec);

#define CODEC_DEVICE_NAME   "codec-pci"
#define CODEC_DEVICE_THREAD "codec-workthread"

#define CODEC_MAJOR_VERSION         3
#define CODEC_MINOR_VERSION         0

#define CODEC_REG_SIZE              (256)
#define DEFAULT_WORKER_THREAD_CNT   8

#ifdef CONFIG_DXVA2
extern CodecPlugin dxva_plugin;
#endif

enum device_cmd {
    DEVICE_CMD_API_INDEX             = 0,
    DEVICE_CMD_CONTEXT_INDEX,
    DEVICE_CMD_DEVICE_MEM_OFFSET,
    DEVICE_CMD_GET_THREAD_STATE,
    DEVICE_CMD_GET_CTX_FROM_QUEUE,
    DEVICE_CMD_GET_DATA_FROM_QUEUE,
    DEVICE_CMD_RELEASE_CONTEXT,
    DEVICE_CMD_GET_ELEMENT,
    DEVICE_CMD_GET_CONTEXT_INDEX,
    DEVICE_CMD_GET_DEVICE_INFO,
};

enum thread_state {
    CODEC_TASK_START    = 0,
    CODEC_TASK_END      = 0x1f,
};

static void brillcodec_threads_create(MaruBrillCodecState *s)
{
    int index;
    QemuThread *pthread = NULL;

    TRACE("enter: %s\n", __func__);

    pthread = g_malloc(sizeof(QemuThread) * s->worker_thread_cnt);
    if (!pthread) {
        ERR("failed to allocate threadpool memory.\n");
        return;
    }

    qemu_cond_init(&s->threadpool.cond);
    qemu_mutex_init(&s->threadpool.mutex);

    s->is_thread_running = true;

    qemu_mutex_lock(&s->context_mutex);
    s->idle_thread_cnt = 0;
    qemu_mutex_unlock(&s->context_mutex);

    for (index = 0; index < s->worker_thread_cnt; index++) {
        qemu_thread_create(&pthread[index], CODEC_DEVICE_THREAD,
            brillcodec_threads, (void *)s, QEMU_THREAD_JOINABLE);
    }

    s->threadpool.threads = pthread;

    TRACE("leave: %s\n", __func__);
}

static void brillcodec_get_cpu_cores(MaruBrillCodecState *s)
{
    s->worker_thread_cnt = get_number_of_processors();
    if (s->worker_thread_cnt < DEFAULT_WORKER_THREAD_CNT) {
        s->worker_thread_cnt = DEFAULT_WORKER_THREAD_CNT;
    }

    TRACE("number of threads: %d\n", s->worker_thread_cnt);
}

static void brillcodec_bh_callback(void *opaque)
{
    MaruBrillCodecState *s = (MaruBrillCodecState *)opaque;

    TRACE("enter: %s\n", __func__);

    qemu_mutex_lock(&s->context_queue_mutex);
    if (!QTAILQ_EMPTY(&codec_wq)) {
        qemu_mutex_unlock(&s->context_queue_mutex);

        TRACE("raise irq\n");
        pci_set_irq(&s->dev, 1);
        s->irq_raised = 1;
    } else {
        qemu_mutex_unlock(&s->context_queue_mutex);
        TRACE("codec_wq is empty!!\n");
    }

    TRACE("leave: %s\n", __func__);
}

static uint64_t brillcodec_read(void *opaque,
                                        hwaddr addr,
                                        unsigned size)
{
    MaruBrillCodecState *s = (MaruBrillCodecState *)opaque;
    uint64_t ret = 0;

    switch (addr >> 2) {
    case DEVICE_CMD_GET_THREAD_STATE:
        qemu_mutex_lock(&s->context_queue_mutex);
        if (s->irq_raised) {
            ret = CODEC_TASK_END;
            pci_set_irq(&s->dev, 0);
            s->irq_raised = 0;
        }
        qemu_mutex_unlock(&s->context_queue_mutex);

        TRACE("get thread_state. ret: %d\n", ret);
        break;

    case DEVICE_CMD_GET_CTX_FROM_QUEUE:
    {
        DeviceMemEntry *head = NULL;

        qemu_mutex_lock(&s->context_queue_mutex);
        head = QTAILQ_FIRST(&codec_wq);
        if (head) {
            ret = head->ctx_id;
            QTAILQ_REMOVE(&codec_wq, head, node);
            entry[ret] = head;
            TRACE("get a elem from codec_wq. 0x%x\n", head);
        } else {
            ret = 0;
        }
        qemu_mutex_unlock(&s->context_queue_mutex);

        TRACE("get a head from a writequeue. head: %x\n", ret);
    }
        break;

    case DEVICE_CMD_GET_DEVICE_INFO:
        ret |= CODEC_MAJOR_VERSION << 8;
        ret |= CODEC_MINOR_VERSION;
        TRACE("codec version: %d.%d.%d\n", CODEC_MAJOR_VERSION, CODEC_MINOR_VERSION, 0);

        ret |= s->memory_monopolizing << 16;
        break;

    case DEVICE_CMD_GET_ELEMENT:
        ret = brillcodec_query_list(s);
        break;

    case DEVICE_CMD_GET_CONTEXT_INDEX:
        ret = brillcodec_get_context_index(s);
        TRACE("get context index: %d\n", ret);
        break;

    default:
        ERR("no avaiable command for read. %d\n", addr);
    }

    return ret;
}

static void brillcodec_write(void *opaque, hwaddr addr,
                                    uint64_t value, unsigned size)
{
    MaruBrillCodecState *s = (MaruBrillCodecState *)opaque;

    switch (addr >> 2) {
    case DEVICE_CMD_API_INDEX:
        TRACE("set codec_cmd value: %d\n", value);
        s->ioparam.api_index = value;
        brillcodec_wakeup_threads(s, value);
        break;

    case DEVICE_CMD_CONTEXT_INDEX:
        TRACE("set context_index value: %d\n", value);
        s->ioparam.ctx_index = value;
        break;

    case DEVICE_CMD_DEVICE_MEM_OFFSET:
        TRACE("set mem_offset value: 0x%x\n", value);
        s->ioparam.mem_offset = value;
        break;

    case DEVICE_CMD_RELEASE_CONTEXT:
    {
        int ctx_id = (int32_t)value;

        if (CONTEXT(s, ctx_id)->occupied_thread) {
            CONTEXT(s, ctx_id)->requested_close = true;
            INFO("make running thread to handle deinit\n");
        } else {
            brillcodec_release_context(s, ctx_id);
        }
    }
        break;

    case DEVICE_CMD_GET_DATA_FROM_QUEUE:
        brillcodec_pop_writequeue(s, (uint32_t)value);
        break;

    default:
        ERR("no available command for write. %d\n", addr);
    }
}

static const MemoryRegionOps brillcodec_mmio_ops = {
    .read = brillcodec_read,
    .write = brillcodec_write,
    .valid = {
        .min_access_size = 4,
        .max_access_size = 4,
        .unaligned = false
    },
    .endianness = DEVICE_LITTLE_ENDIAN,
};

#define NUM_PLUGINS     2
static CodecPlugin *probe_plugin(void) {
    CodecPlugin *plugins[NUM_PLUGINS] = { NULL, };
    int i = 0;

#if defined(CONFIG_VAAPI)
    {
        void *handle;

        handle = dlopen("brillcodec-vaapi.so", RTLD_NOW);
        if (!handle) {
            INFO("plugin load failed : %s\n", dlerror());
            return NULL;
        }

        plugins[i++] = dlsym(handle, "vaapi_plugin");

    }
#elif defined(CONFIG_DXVA2)
    {
        plugins[i++] = &dxva_plugin;
    }
#endif

    for (i = 0; i < NUM_PLUGINS; ++i) {
        if (plugins[i] && plugins[i]->probe && plugins[i]->probe()) {
            return plugins[i];
        }
    }

    return NULL;
}

static int brillcodec_initfn(PCIDevice *dev)
{
    MaruBrillCodecState *s = DO_UPCAST(MaruBrillCodecState, dev, dev);
    uint8_t *pci_conf = s->dev.config;

    INFO("device initialization.\n");
    INFO("version: %d.%d.%d\n", CODEC_MAJOR_VERSION, CODEC_MINOR_VERSION, 0);

    pci_config_set_interrupt_pin(pci_conf, 1);

    memory_region_init_ram(&s->vram, OBJECT(s), "maru_brill_codec.vram", CODEC_MEM_SIZE);
    s->vaddr = (uint8_t *)memory_region_get_ram_ptr(&s->vram);

    memory_region_init_io(&s->mmio, OBJECT(s), &brillcodec_mmio_ops, s,
                        "maru_brill_codec.mmio", CODEC_REG_SIZE);

    pci_register_bar(&s->dev, 0, PCI_BASE_ADDRESS_MEM_PREFETCH, &s->vram);
    pci_register_bar(&s->dev, 1, PCI_BASE_ADDRESS_SPACE_MEMORY, &s->mmio);

    qemu_mutex_init(&s->context_mutex);
    qemu_mutex_init(&s->context_queue_mutex);
    qemu_mutex_init(&s->ioparam_queue_mutex);

    brillcodec_get_cpu_cores(s);
    brillcodec_threads_create(s);

    // register a function to qemu bottom-halves to switch context.
    s->codec_bh = qemu_bh_new(brillcodec_bh_callback, s);

    // register plugins
    if ((s->hwaccel_plugin = probe_plugin())) {
        INFO("VA-API extension is enabled.\n");
    }

    // configurations
    s->memory_monopolizing = 0;
#ifdef SUPPORT_MEMORY_MONOPOLIZING
# ifdef ENCODE_VIDEO_USE_MEMORY_MONOPOLIZING
    s->memory_monopolizing |= 1 << ENCODE_VIDEO;
    INFO("API [%d] use memory monopolizing.\n", ENCODE_VIDEO);
# endif
#endif

    return 0;
}

static void brillcodec_exitfn(PCIDevice *dev)
{
    MaruBrillCodecState *s = DO_UPCAST(MaruBrillCodecState, dev, dev);
    INFO("device exit\n");

    qemu_mutex_destroy(&s->context_mutex);
    qemu_mutex_destroy(&s->context_queue_mutex);
    qemu_mutex_destroy(&s->ioparam_queue_mutex);

    qemu_bh_delete(s->codec_bh);

    memory_region_destroy(&s->vram);
    memory_region_destroy(&s->mmio);
}

static void brillcodec_reset(DeviceState *d)
{
    MaruBrillCodecState *s = (MaruBrillCodecState *)d;
    INFO("device reset\n");

    s->irq_raised = 0;

    memset(&s->context, 0, sizeof(CodecContext) * CODEC_CONTEXT_MAX);
    memset(&s->ioparam, 0, sizeof(CodecParam));
}

static void brillcodec_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    PCIDeviceClass *k = PCI_DEVICE_CLASS(klass);

    k->init = brillcodec_initfn;
    k->exit = brillcodec_exitfn;
    k->vendor_id = PCI_VENDOR_ID_TIZEN;
    k->device_id = PCI_DEVICE_ID_VIRTUAL_BRILL_CODEC;
    k->class_id = PCI_CLASS_OTHERS;
    dc->reset = brillcodec_reset;
    dc->desc = "Virtual new codec device for Tizen emulator";
}

static TypeInfo codec_device_info = {
    .name          = CODEC_DEVICE_NAME,
    .parent        = TYPE_PCI_DEVICE,
    .instance_size = sizeof(MaruBrillCodecState),
    .class_init    = brillcodec_class_init,
};

static void codec_register_types(void)
{
    type_register_static(&codec_device_info);
}

type_init(codec_register_types)
