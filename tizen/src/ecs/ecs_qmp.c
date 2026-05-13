#include "qemu/osdep.h"
#include "monitor/monitor-internal.h"
#include "qapi/error.h"
#include "ecs_qmp.h"

static void ecs_monitor_data_init(Monitor *mon, bool is_qmp, bool skip_flush)
{
    qemu_mutex_init(&mon->mon_lock);
    mon->is_qmp = is_qmp;
    mon->outbuf = g_string_new(NULL);
    mon->skip_flush = skip_flush;
    mon->use_io_thread = false;
}


MonitorQMP *ecs_monitor_init_qmp(void)
{
    MonitorQMP *mon = g_new0(MonitorQMP, 1);

    if (!qemu_chr_fe_init(&mon->common.chr, NULL, &error_abort)) {
        g_free(mon);
        return NULL;
    }

    ecs_monitor_data_init(&mon->common, true, false);

    mon->pretty = true;

    qemu_mutex_init(&mon->qmp_queue_lock);
    mon->qmp_requests = g_queue_new();
    return mon;
}