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

#include "monitor/monitor.h"
#include "qapi/error.h"
#include "qmp-commands.h"
#include "qapi/qmp/qjson.h"
#include "qapi/qmp/json-parser.h"
#include "qmp-introspect.h"
#include "qapi/qmp/dispatch.h"

#include "ecs.h"
#include "hw/virtio/maru_virtio_evdi.h"
#include "hw/virtio/maru_virtio_sensor.h"
#include "hw/virtio/maru_virtio_nfc.h"

#include "debug_ch.h"
MULTI_DEBUG_CHANNEL(qemu, ecs);

typedef struct mon_fd_t mon_fd_t;
struct mon_fd_t {
    char *name;
    int fd;
    QLIST_ENTRY(mon_fd_t) next;
};

typedef struct mon_cmd_t {
    const char *name;
    const char *args_type;
    const char *params;
    const char *help;
    void (*cmd)(Monitor *mon, const QDict *qdict);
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

static void ecs_monitor_flush(ECS_Client *clii, Monitor *mon)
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

static void ecs_monitor_puts(ECS_Client *clii, Monitor *mon, const char *str)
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
    QObject *obj = qobject_from_jsonf(
            "{ 'error': { 'class': %s, 'desc': %s } }",
            QapiErrorClass_lookup[error_get_class(err)], error_get_pretty(err));

    return qobject_to_qdict(obj);
}

static void ecs_json_emitter(ECS_Client *clii, const QObject *data)
{
    QString *json;

    json = qobject_to_json(data);

    assert(json != NULL);

    qstring_append_chr(json, '\n');
    ecs_monitor_puts(clii, clii->cs->mon, qstring_get_str(json));

    QDECREF(json);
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
            qobject_incref(data);
            qmp = qobject_to_qdict(data);
        } else {
            /* return an empty QDict by default */
            qmp = qdict_new();
            qdict_put(qmp, "return", qdict_new());
        }

        if (type == NULL) {
            obj = qobject_from_jsonf("%s", "unknown");
        } else {
            obj = qobject_from_jsonf("%s", type);
        }
        qdict_put_obj(qmp, "type", obj);

    } else {
        /* error response */
        qmp = build_qmp_error_dict(err);
    }

    ecs_json_emitter(clii, QOBJECT(qmp));
    QDECREF(qmp);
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

    input_dict = qobject_to_qdict(input_obj);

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

void handle_qmp_command(JSONMessageParser *parser, GQueue *tokens,
        void *opaque)
{
    QObject *req, *rsp = NULL, *id = NULL;
    QDict *qdict = NULL;
    ECS_Client *clii = opaque;
    Error *err = NULL;
    char* type = NULL;

    req = json_parser_parse_err(tokens, NULL, &err);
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
    qobject_incref(id);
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
        qdict = qdict_new();
        qdict_put_obj(qdict, "error", qmp_build_error_object(err));
        error_free(err);
        rsp = QOBJECT(qdict);
    }

    if (rsp) {
        if (id) {
            qdict_put_obj(qobject_to_qdict(rsp), "id", id);
            id = NULL;
        }
    }

    qobject_decref(id);
    qobject_decref(rsp);
    qobject_decref(req);
}

bool msgproc_monitor_req(ECS_Client *ccli, ECS__MonitorReq *msg)
{
    TRACE(">> monitor req: data = %s\n", msg->command);
    ecs_json_message_parser_feed(&(ccli->parser), (const char *) msg->command, strlen(msg->command));
    return true;
}

