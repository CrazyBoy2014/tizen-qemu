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
    QLIST_ENTRY(mon_fd_t)
    next;
};

typedef struct mon_cmd_t {
    const char *name;
    const char *args_type;
    const char *params;
    const char *help;
    union {
        void (*cmd)(Monitor *mon, const QDict *qdict);
        void (*cmd_new)(QDict *params, QObject **ret_data, Error **errp);
    } mhandler;
    /* @sub_table is a list of 2nd level of commands. If it do not exist,
     * mhandler should be used. If it exist, sub_table[?].mhandler should be
     * used, and mhandler of 1st level plays the role of help function.
     */
    struct mon_cmd_t *sub_table;
    void (*command_completion)(ReadLineState *rs, int nb_args, const char *str);
} mon_cmd_t;

/*
void send_to_client(int fd, const char *data, const int len)
{
    char c;
    uint8_t outbuf[OUT_BUF_SIZE];
    int outbuf_index = 0;

    for (;;) {
        c = *data++;
        if (outbuf_index >= OUT_BUF_SIZE - 1) {
            INFO("string is too long: overflow buffer.");
            return;
        }
#ifndef _WIN32
        if (c == '\n') {
            outbuf[outbuf_index++] = '\r';
        }
#endif
        outbuf[outbuf_index++] = c;
        if (c == '\0') {
            break;
        }
    }
    ecs_write(fd, outbuf, outbuf_index);
}
*/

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
        if (ret < -1) {
            ecs_client_close(clii);
        }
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
        qmp = qdict_new();
        if (data) {
            qobject_incref(data);
            qdict_put_obj(qmp, "return", data);
        } else {
            /* return an empty QDict by default */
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

static void ecs_qmp_call_cmd(ECS_Client *clii, Monitor *mon, const char *type,
        const mon_cmd_t *cmd, QDict *params)
{
    QObject *data = NULL;
    Error *local_err = NULL;

    cmd->mhandler.cmd_new(params, &data, &local_err);
    ecs_protocol_emitter(clii, type, data, local_err);
    qobject_decref(data);
}

static void qmp_device_add(QDict *qdict, QObject **ret_data, Error **errp)
{
}

static void qmp_capabilities(QDict *params, QObject **ret_data, Error **errp)
{
}

static void qmp_query_qmp_schema(QDict *qdict, QObject **ret_data,
                                 Error **errp)
{
    *ret_data = qobject_from_json(qmp_schema_json);
}

static const mon_cmd_t qmp_cmds[] = {
#include "qmp-commands-old.h"
        { /* NULL */}, };

static void check_mandatory_args(const QDict *cmd_args, const QDict *client_args,
        int *flags, Error **errp)
{
    const QDictEntry *ent;

    for (ent = qdict_first(cmd_args); ent; ent = qdict_next(cmd_args, ent)) {
        const char *cmd_arg_name = qdict_entry_key(ent);
        QString *type = qobject_to_qstring(qdict_entry_value(ent));
        assert(type != NULL);

        if (qstring_get_str(type)[0] == 'O') {
            assert((*flags & QMP_ACCEPT_UNKNOWNS) == 0);
            *flags |= QMP_ACCEPT_UNKNOWNS;
        } else if (qstring_get_str(type)[0] != '-'
                && qstring_get_str(type)[1] != '?'
                && !qdict_haskey(client_args, cmd_arg_name)) {
            error_setg(errp, QERR_MISSING_PARAMETER, cmd_arg_name);
            return;
        }
    }
}

static void check_client_args_type(const QDict *client_args,
        const QDict *cmd_args, int flags, Error **errp)
{
    const QDictEntry *ent;

    for (ent = qdict_first(client_args); ent;
            ent = qdict_next(client_args, ent)) {
        QObject *obj;
        QString *arg_type;
        const QObject *client_arg = qdict_entry_value(ent);
        const char *client_arg_name = qdict_entry_key(ent);

        obj = qdict_get(cmd_args, client_arg_name);
        if (!obj) {
            if (flags & QMP_ACCEPT_UNKNOWNS) {
                continue;
            }
            error_setg(errp, QERR_INVALID_PARAMETER, client_arg_name);
            return;
        }

        arg_type = qobject_to_qstring(obj);
        assert(arg_type != NULL);

        switch (qstring_get_str(arg_type)[0]) {
        case 'F':
        case 'B':
        case 's':
            if (qobject_type(client_arg) != QTYPE_QSTRING) {
                error_setg(errp, QERR_INVALID_PARAMETER_TYPE,
                        client_arg_name, "string");
                return;
            }
            break;
        case 'i':
        case 'l':
        case 'M':
        case 'o':
            if (qobject_type(client_arg) != QTYPE_QINT) {
                error_setg(errp, QERR_INVALID_PARAMETER_TYPE,
                        client_arg_name, "int");
                return;
            }
            break;
        case 'T':
            if (qobject_type(client_arg) != QTYPE_QINT
                    && qobject_type(client_arg) != QTYPE_QFLOAT) {
                error_setg(errp, QERR_INVALID_PARAMETER_TYPE,
                        client_arg_name, "number");
                return;
            }
            break;
        case 'b':
        case '-':
            if (qobject_type(client_arg) != QTYPE_QBOOL) {
                error_setg(errp, QERR_INVALID_PARAMETER_TYPE,
                        client_arg_name, "bool");
                return;
            }
            break;
        case 'O':
            assert(flags & QMP_ACCEPT_UNKNOWNS);
            break;
        case 'q':
            break;
        case '/':
        case '.':
        default:
            abort();
        }
    }
}

static QDict *qdict_from_args_type(const char *args_type)
{
    int i;
    QDict *qdict;
    QString *key, *type, *cur_qs;

    assert(args_type != NULL);

    qdict = qdict_new();

    if (args_type == NULL || args_type[0] == '\0') {
        goto out;
    }

    key = qstring_new();
    type = qstring_new();

    cur_qs = key;

    for (i = 0;; i++) {
        switch (args_type[i]) {
        case ',':
        case '\0':
            qdict_put(qdict, qstring_get_str(key), type);
            QDECREF(key);
            if (args_type[i] == '\0') {
                goto out;
            }
            type = qstring_new();
            cur_qs = key = qstring_new();
            break;
        case ':':
            cur_qs = type;
            break;
        default:
            qstring_append_chr(cur_qs, args_type[i]);
            break;
        }
    }

    out: return qdict;
}

static void qmp_check_client_args(const mon_cmd_t *cmd, QDict *client_args, Error **errp)
{
    Error *err = NULL;
    int flags;
    QDict *cmd_args;

    cmd_args = qdict_from_args_type(cmd->args_type);

    flags = 0;
    check_mandatory_args(cmd_args, client_args, &flags, &err);
    if (err) {
        goto out;
    }

    check_client_args_type(client_args, cmd_args, flags, &err);

out:
    error_propagate(errp, err);
    QDECREF(cmd_args);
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

static int compare_cmd(const char *name, const char *list)
{
    const char *p, *pstart;
    int len;
    len = strlen(name);
    p = list;
    for (;;) {
        pstart = p;
        p = strchr(p, '|');
        if (!p) {
            p = pstart + strlen(pstart);
        }
        if ((p - pstart) == len && !memcmp(pstart, name, len)) {
            return 1;
        }
        if (*p == '\0') {
            break;
        }
        p++;
    }
    return 0;
}

static const mon_cmd_t *search_dispatch_table(const mon_cmd_t *disp_table,
        const char *cmdname)
{
    const mon_cmd_t *cmd;

    for (cmd = disp_table; cmd->name != NULL; cmd++) {
        if (compare_cmd(cmdname, cmd->name)) {
            return cmd;
        }
    }

    return NULL;
}

static const mon_cmd_t *qmp_find_cmd(const char *cmdname)
{
    return search_dispatch_table(qmp_cmds, cmdname);
}

void handle_qmp_command(JSONMessageParser *parser, GQueue *tokens,
        void *opaque)
{
    Error *local_err = NULL;
    QObject *obj;
    QDict *input, *args;
    const mon_cmd_t *cmd;
    const char *cmd_name;
    const char *type_name;
    Monitor *mon = cur_mon;
    ECS_Client *clii = opaque;

    args = input = NULL;

    obj = json_parser_parse(tokens, NULL);
    if (!obj) {
        /* FIXME: should be triggered in json_parser_parse() */
        error_setg(&local_err, QERR_JSON_PARSING);
        goto err_out;
    }

    input = qmp_check_input_obj(obj, &local_err);
    if (!input) {
        qobject_decref(obj);
        goto err_out;
    }

    cmd_name = qdict_get_str(input, "execute");
#if 0
    trace_handle_qmp_command(mon, cmd_name);
#endif

    cmd = qmp_find_cmd(cmd_name);
    if (!cmd) {
        error_set(&local_err, ERROR_CLASS_COMMAND_NOT_FOUND,
            "The command %s has not been found", cmd_name);
        goto err_out;
    }

    type_name = qdict_get_str(qobject_to_qdict(obj), COMMANDS_TYPE);

    obj = qdict_get(input, "arguments");
    if (!obj) {
        args = qdict_new();
    } else {
        args = qobject_to_qdict(obj);
        QINCREF(args);
    }

    qmp_check_client_args(cmd, args, &local_err);
    if (local_err) {
        goto err_out;
    }

    ecs_qmp_call_cmd(clii, mon, type_name, cmd, args);

    goto out;

err_out:
    ecs_protocol_emitter(clii, NULL, NULL, local_err);
out:
    error_free(local_err);
    QDECREF(input);
    QDECREF(args);
}

bool msgproc_monitor_req(ECS_Client *ccli, ECS__MonitorReq *msg)
{
    TRACE(">> monitor req: data = %s\n", msg->command);
    ecs_json_message_parser_feed(&(ccli->parser), (const char *) msg->command, strlen(msg->command));
    return true;
}
