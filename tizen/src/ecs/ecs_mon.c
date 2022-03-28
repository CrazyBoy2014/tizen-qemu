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

#include "emulator_common.h"
#include "qemu/queue.h"
#include "qemu/sockets.h"
#include "qemu/option.h"

#include "monitor/monitor-internal.h"
#include "monitor/monitor.h"
#include "monitor/trace.h"
#include "block/qdict.h"
#include "qapi/error.h"
#include "qapi/qmp/qjson.h"
#include "qapi/qmp/qerror.h"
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

static void ecs_monitor_flush(Monitor *mon)
{
    if (mon && mon->outbuf != NULL) {
        bool ret = send_monitor_ntf(qstring_get_str(mon->outbuf), qstring_get_length(mon->outbuf));
        qstring_free(mon->outbuf, false);
        mon->outbuf = NULL;
        TRACE("ecs_monitor_flush return value of send_monitor_ntf : %d, \n", ret);
    }
}

/* flush at every end of line */
static void ecs_monitor_puts(Monitor *mon, const char *str)
{
    int i;
    char c;

    if (str == NULL) {
        str = "\n";
    }

    LOG_INFO("ecs_monitor_puts  - data: %s", str);

    for (i = 0; str[i]; i++) {
        c = str[i];
        if (c == '\n') {
#ifdef _WIN32
            qstring_append_chr(mon->outbuf, '\r');
#endif  // _WIN32     
        }
        qstring_append_chr(mon->outbuf, c);
        if (c == '\n') {
            ecs_monitor_flush(mon);
        }
    }
}

static QDict *build_qmp_error_dict(Error *err)
{
    QDict *rsp = qdict_from_jsonf_nofail("{ 'error': { 'class': %s, 'desc': %s } }",
                                  QapiErrorClass_str(error_get_class(err)),
                                  error_get_pretty(err));
    return rsp;
}

#if 0
static void ecs_json_emitter(Monitor *mon, const QObject *data)
{
    QString *json;

    json = qobject_to_json(data);

    assert(json != NULL);

    qstring_append_chr(json, '\n');
    ecs_monitor_puts(mon, qstring_get_str(json));

    qobject_unref(json);
}

static void ecs_protocol_emitter(Monitor *mon, const char *type,
        QObject *data, Error *err)
{
    QDict *qmp = NULL;
    QObject *obj;

    TRACE("ecs_protocol_emitter called.\n");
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

    ecs_json_emitter(mon, QOBJECT(qmp));
    qobject_unref(qmp);
}
#endif //0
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

static void ecs_monitor_qmp_respond(MonitorQMP *mon, QDict *rsp)
{
    const QObject *data = QOBJECT(rsp);
    QString *json;

    //Add type in response
    if (mon->common.outbuf) {
        qdict_put(rsp, "type", mon->common.outbuf);
        qstring_free(mon->common.outbuf , false);
        mon->common.outbuf = NULL;
    } else {
        qdict_put_str(rsp, "type", "unknown");
    }

    json = mon->pretty ? qobject_to_json_pretty(data) : qobject_to_json(data);
    assert(json != NULL);

    qstring_append_chr(json, '\n');
    ecs_monitor_puts(&mon->common, qstring_get_str(json));

    qobject_unref(json);
}

static bool ecs_qmp_oob_enabled(MonitorQMP *mon)
{
    return mon->capab[QMP_CAPABILITY_OOB];
}

static void ecs_monitor_qmp_dispatch(MonitorQMP *mon, QObject *req)
{
    Monitor *old_mon;
    QDict *rsp;
    QDict *error;

    old_mon = cur_mon;
    cur_mon = &mon->common;

    rsp = qmp_dispatch(mon->commands, req, ecs_qmp_oob_enabled(mon));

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
}

void ecs_handle_qmp_command(void *opaque, QObject *req, Error *err)
{
    ECS_Client* ccli = opaque;
    MonitorQMP *mon = ccli->cs->mon;
    QObject *id = NULL;
    QDict *qdict;
    Error *local_err = NULL;
    
    assert(!req != !err);

    if (err) {
        local_err = err;
        goto out_err;
    }

    qdict = qmp_check_input_obj(req, &local_err);

    if (local_err) {
        goto out_err;
    }
    if (qdict) {
        id = qdict_get(qdict, "id");
        if (qdict_haskey(qdict, "type")) {
            //store type in outbuf to return in response
            mon->common.outbuf = qobject_to(QString, qdict_get(qdict, "type"));
            qdict_del(qdict, "type");
        }
    } /* else will fail qmp_dispatch() */

    if (req && trace_event_get_state_backends(TRACE_HANDLE_QMP_COMMAND)) {
        QString *req_json = qobject_to_json(req);
        trace_handle_qmp_command(mon, qstring_get_str(req_json));
        qobject_unref(req_json);
    }

    if (qdict) {
        /* Consider all commands OOB, OOB commands are executed immediately */
        trace_monitor_qmp_cmd_out_of_band(qobject_get_try_str(id) ?: "");
        ecs_monitor_qmp_dispatch(mon, req);
        qobject_unref(req);
        return;
    }
out_err:

    //emit error response
    if (local_err) {
        qdict = build_qmp_error_dict(local_err);
        ecs_monitor_qmp_respond(mon, qdict);
        error_free(local_err);
    }
}

bool msgproc_monitor_req(ECS_Client *ccli, ECS__MonitorReq *msg)
{
    LOG_INFO(">> monitor req: data = %s\n", msg->command);
    json_message_parser_feed(&(ccli->parser), (const char *) msg->command, strlen(msg->command));
    return true;
}

