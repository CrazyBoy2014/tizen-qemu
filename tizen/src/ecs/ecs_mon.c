/*
 * Emulator Control Server
 *
 * Copyright (c) 2013 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Chulho Song     <ch81.song@samsung.com>
 *  Jinhyung Choi   <jinhyung2.choi@samsung.com>
 *  MunKyu Im       <munkyu.im@samsung.com>
 *  Daiyoung Kim    <daiyoung777.kim@samsung.com>
 *  YeongKyoon Lee  <yeongkyoon.lee@samsung.com>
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */


#include "qemu/osdep.h"
#include "qemu-common.h"
#include "qemu/queue.h"
#include "qemu/sockets.h"
#include "qemu/option.h"

#include "monitor/monitor-internal.h"
#include "monitor/monitor.h"
#include "monitor/trace.h"
#include "block/qdict.h"
#include "qapi/error.h"
#include "qapi/qmp/qjson.h"
#include "qapi/qmp/qstring.h"
#include "qapi/qmp/json-parser.h"
#include "qapi/qmp/dispatch.h"

#include "ecs.h"
#include "ecs_internal.h"
#include "hw/virtio/maru_virtio_evdi.h"
#include "hw/virtio/maru_virtio_sensor.h"
#include "hw/virtio/maru_virtio_nfc.h"
#include "trace-root.h"

#include "debug_ch.h"
MULTI_DEBUG_CHANNEL(qemu, ecs);



typedef struct mon_cmd_t {
    const char *name;
    const char *args_type;
    const char *params;
    const char *help;
    void (*cmd)(EcsMonitor *mon, const QDict *qdict);
    /* @sub_table is a list of 2nd level of commands. If it do not exist,
     * mhandler should be used. If it exist, sub_table[?].mhandler should be
     * used, and mhandler of 1st level plays the role of help function.
     */
    struct mon_cmd_t *sub_table;
    void (*command_completion)(ReadLineState *rs, int nb_args, const char *str);
} mon_cmd_t;

#define QMP_ACCEPT_UNKNOWNS 1

bool send_monitor_ntf(const char *data, int size)
{
    ECS__Master master = ECS__MASTER__INIT;
    ECS__MonitorNtf ntf = ECS__MONITOR_NTF__INIT;

    TRACE("data size : %d, data : %s\n", size, data);

    ntf.command = (char *) g_malloc(size + 1);
    memcpy(ntf.command, data, size);

    master.type = ECS__MASTER__TYPE__MONITOR_NTF;
    master.monitor_ntf = &ntf;

    pb_to_all_clients(&master);

    g_free(ntf.command);

    return true;
}
#if 0
static void ecs_monitor_flush(ECS_Client *clii, EcsMonitor *mon)
{
    int ret;

    if (clii && 0 < clii->client_fd && mon && mon->outbuf_index != 0) {
#if 0
        ret = ecs_write(clii->client_fd, mon->outbuf, mon->outbuf_index);
#endif
        ret = send_monitor_ntf((char *)mon->outbuf, mon->outbuf_index);
        memset(mon->outbuf, 0, sizeof(mon->outbuf));
        mon->outbuf_index = 0;
        TRACE("ecs_monitor_flush return value of send_monitor_ntf : %d, \n", ret);
    }
}

static void ecs_monitor_puts(ECS_Client *clii, EcsMonitor *mon, const char *str)
{
    char c;

    if (!clii || !mon) {
        return;
    }

    for (;;) {
        c = *str++;
        if (c == '\0') {
            break;
        }
#ifndef _WIN32
        if (c == '\n') {
            mon->outbuf[mon->outbuf_index++] = '\r';
        }
#endif
        mon->outbuf[mon->outbuf_index++] = c;
        if (mon->outbuf_index >= (sizeof(mon->outbuf) - 2) || c == '\n') {
            mon->outbuf[mon->outbuf_index++] = 0;
            ecs_monitor_flush(clii, mon);
        }
    }
}

static QDict *build_qmp_error_dict(Error *err)
{
    //TIZEN_VERIFY
    QDict *rsp;

    rsp = qdict_from_jsonf_nofail("{ 'error': { 'class': %s, 'desc': %s } }",
                                  QapiErrorClass_str(error_get_class(err)),
                                  error_get_pretty(err));
    error_free(err);
    return rsp;
}

static void ecs_json_emitter(ECS_Client *clii, const QObject *data)
{
    QString *json;

    json = qobject_to_json(data);

    assert(json != NULL);

    qstring_append_chr(json, '\n');
    ecs_monitor_puts(clii, clii->cs->mon, qstring_get_str(json));

    qobject_unref(json);
}

static void ecs_protocol_emitter(ECS_Client *clii, const char *type,
        QObject *data, Error *err)
{
    QDict *qmp;
    QObject *obj;

    TRACE("ecs_protocol_emitter called.\n");
#if 0
    trace_monitor_protocol_emitter(clii->cs->mon);
#endif

    if (!err) {
        /* success response */
        if (data) {
            qobject_ref(data);
            qmp = qobject_to(QDict, data);
        } else {
            /* return an empty QDict by default */
            qmp = qdict_new();
            qdict_put(qmp, "return", qdict_new());
        }

        if (type == NULL) {
            obj = qobject_from_jsonf_nofail("%s", "unknown");
        } else {
            obj = qobject_from_jsonf_nofail("%s", type);
        }
        qdict_put_obj(qmp, "type", obj);

    } else {
        /* error response */
        qmp = build_qmp_error_dict(err);
    }

    ecs_json_emitter(clii, QOBJECT(qmp));
    qobject_unref(qmp);
}

static QDict *qmp_check_input_obj(QObject *input_obj, Error **errp)
{
    const QDictEntry *ent;
    int has_exec_key = 0;
    QDict *input_dict;

    if (qobject_type(input_obj) != QTYPE_QDICT) {
        error_setg(errp, QERR_QMP_BAD_INPUT_OBJECT, "object");
        return NULL;
    }

    input_dict =  qobject_to(QDict, input_obj);   

    for (ent = qdict_first(input_dict); ent;
            ent = qdict_next(input_dict, ent)) {
        const char *arg_name = qdict_entry_key(ent);
        const QObject *arg_obj = qdict_entry_value(ent);

        if (!strcmp(arg_name, "execute")) {
            if (qobject_type(arg_obj) != QTYPE_QSTRING) {
                error_setg(errp, QERR_QMP_BAD_INPUT_OBJECT_MEMBER,
                        "execute", "string");
                return NULL;
            }
            has_exec_key = 1;
        } else if (!strcmp(arg_name, "arguments")) {
            if (qobject_type(arg_obj) != QTYPE_QDICT) {
                error_setg(errp, QERR_QMP_BAD_INPUT_OBJECT_MEMBER,
                           "arguments", "object");
                return NULL;
            }
        } else if (!strcmp(arg_name, "id")) {
            /* Any string is acceptable as "id", so nothing to check */
        } else if (!strcmp(arg_name, "type")) {
        } else {
            error_setg(errp, QERR_QMP_EXTRA_MEMBER, arg_name);
            return NULL;
        }
    }

    if (!has_exec_key) {
        error_setg(errp, QERR_QMP_BAD_INPUT_OBJECT, "execute");
        return NULL;
    }

    return input_dict;
}
#endif

//TIZEN_VERIFY
#if 0
/*
 * Emit QMP response @rsp to @mon.
 * Null @rsp can only happen for commands with QCO_NO_SUCCESS_RESP.
 * Nothing is emitted then.
 */
static void ecs_monitor_qmp_respond(MonitorQMP *mon, QDict *rsp)
{
    if (rsp) {
        qmp_send_response(mon, rsp);
    }
}
#endif

static void ecs_monitor_qmp_dispatch(MonitorQMP *mon, QObject *req)
{
    //TIZEN_VERIFY. FIXME: Uncomment
    #if 0
    EcsMonitor *old_mon;
    QDict *rsp;
    QDict *error;

    old_mon = cur_mon;
    cur_mon = &mon->common;

    rsp = qmp_dispatch(mon->commands, req, qmp_oob_enabled(mon));

    cur_mon = old_mon;

    if (mon->commands == &qmp_cap_negotiation_commands) {
        error = qdict_get_qdict(rsp, "error");
        if (error
            && !g_strcmp0(qdict_get_try_str(error, "class"),
                    QapiErrorClass_str(ERROR_CLASS_COMMAND_NOT_FOUND))) {
            /* Provide a more useful error message */
            qdict_del(error, "desc");
            qdict_put_str(error, "desc", "Expecting capabilities negotiation"
                          " with 'qmp_capabilities'");
        }
    }

    ecs_monitor_qmp_respond(mon, rsp);
    qobject_unref(rsp);
    #endif
}

static bool ecs_qmp_oob_enabled(MonitorQMP *mon)
{
    return mon->capab[QMP_CAPABILITY_OOB];
}

void ecs_handle_qmp_command(void *opaque, QObject *req, Error *err)
{
    MonitorQMP *mon = opaque;
    QObject *id = NULL;
    QDict *qdict;
    QMPRequest *req_obj;

    assert(!req != !err);

    qdict = qobject_to(QDict, req);
    if (qdict) {
        id = qdict_get(qdict, "id");
    } /* else will fail qmp_dispatch() */

    if (req && trace_event_get_state_backends(TRACE_HANDLE_QMP_COMMAND)) {
        QString *req_json = qobject_to_json(req);
        trace_handle_qmp_command(mon, qstring_get_str(req_json));
        qobject_unref(req_json);
    }

    if (qdict && qmp_is_oob(qdict)) {
        /* OOB commands are executed immediately */
        trace_monitor_qmp_cmd_out_of_band(qobject_get_try_str(id) ?: "");
        ecs_monitor_qmp_dispatch(mon, req);
        qobject_unref(req);
        return;
    }

    req_obj = g_new0(QMPRequest, 1);
    req_obj->mon = mon;
    req_obj->req = req;
    req_obj->err = err;

    /* Protect qmp_requests and fetching its length. */
    qemu_mutex_lock(&mon->qmp_queue_lock);

    /*
     * Suspend the monitor when we can't queue more requests after
     * this one.  Dequeuing in monitor_qmp_bh_dispatcher() or
     * monitor_qmp_cleanup_queue_and_resume() will resume it.
     * Note that when OOB is disabled, we queue at most one command,
     * for backward compatibility.
     */
    if (!ecs_qmp_oob_enabled(mon) ||
        mon->qmp_requests->length == QMP_REQ_QUEUE_LEN_MAX - 1) {
        monitor_suspend(&mon->common);
    }

    /*
     * Put the request to the end of queue so that requests will be
     * handled in time order.  Ownership for req_obj, req,
     * etc. will be delivered to the handler side.
     */
    assert(mon->qmp_requests->length < QMP_REQ_QUEUE_LEN_MAX);
    g_queue_push_tail(mon->qmp_requests, req_obj);
    qemu_mutex_unlock(&mon->qmp_queue_lock);

    /* Kick the dispatcher routine */
    qemu_bh_schedule(qmp_dispatcher_bh);
    /*
    QObject *req, *rsp = NULL, *id = NULL;
    QDict *qdict = NULL;
    ECS_Client *clii = opaque;
    Error *err = NULL;
    char* type = NULL;

    req = json_parser_parse(tokens, NULL, &err);
    if (err || !req || qobject_type(req) != QTYPE_QDICT) {
        if (!err) {
            error_setg(&err, QERR_JSON_PARSING);
        }
        goto err_out;
    }

    qdict = qmp_check_input_obj(req, &err);
    if (!qdict) {
        goto err_out;
    }

    id = qdict_get(qdict, "id");
    qobject_ref(id);
    qdict_del(qdict, "id");

    if (qdict_haskey(qdict, "type")) {
        type = g_strdup(qdict_get_str(qdict, "type"));
        qdict_del(qdict, "type");
    }

    req = QOBJECT(qdict);

    rsp = qmp_dispatch(req);

    ecs_protocol_emitter(clii, (const char*)type, rsp, err);

    g_free(type);
err_out:
    if (err) {
        //TIZEN_VERIFY
        rsp = qmp_error_response(err);
    }

    if (rsp) {
        if (id) {
            qdict_put_obj(qobject_to(QDict, rsp), "id", id);
            id = NULL;
        }
    }

    qobject_unref(id);
    qobject_unref(rsp);
    qobject_unref(req);*/
}

bool msgproc_monitor_req(ECS_Client *ccli, ECS__MonitorReq *msg)
{
    TRACE(">> monitor req: data = %s\n", msg->command);
    ecs_json_message_parser_feed(&(ccli->parser), (const char *) msg->command, strlen(msg->command));
    return true;
}

