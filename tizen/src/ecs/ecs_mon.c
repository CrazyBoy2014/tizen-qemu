#include "qemu/osdep.h"
// #include "qemu-common.h"
#include "qemu/queue.h"
#include "qemu/sockets.h"
#include "qemu/option.h"

#include "monitor/monitor.h"
#include "monitor/monitor-internal.h"
#include "qapi/error.h"
// #include "qmp-commands.h"
#include "qapi/qmp/qjson.h"
#include "qapi/qmp/json-parser.h"
// #include "qmp-introspect.h"
#include "qapi/qmp/dispatch.h"
#include "qapi/qmp/qobject.h"
#include "qapi/qmp/qdict.h"
#include "qapi/qapi-init-commands.h"

#include "ecs.h"
#include "hw/virtio/maru_virtio_evdi.h"
#include "hw/virtio/maru_virtio_sensor.h"
#include "hw/virtio/maru_virtio_nfc.h"
#include "ecs_qmp.h"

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
    void (*cmd)(ECS_Monitor *mon, const QDict *qdict);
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

static void ecs_monitor_flush(ECS_Client *clii, ECS_Monitor *mon)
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

static void ecs_monitor_puts(ECS_Client *clii, ECS_Monitor *mon, const char *str)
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
    QObject *obj = qobject_from_jsonf_nofail(
            "{ 'error': { 'class': %s, 'desc': %s } }",
            qapi_enum_lookup(&QapiErrorClass_lookup, error_get_class(err)), error_get_pretty(err));

    return qobject_to(QDict, obj);
}

static void ecs_json_emitter(ECS_Client *clii, const QObject *data)
{
    GString *json;

    json = qobject_to_json(data);

    assert(json != NULL);

    // qstring_append_chr(json, '\n');
    gchar n = '\n';
    json = g_string_append(json, &n);

    ecs_monitor_puts(clii, clii->cs->mon, json->str);
    g_string_free(json, true);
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
        error_setg(errp, "Expected '%s' in QMP input", "object");
        return NULL;
    }

    input_dict = qobject_to(QDict, input_obj);

    for (ent = qdict_first(input_dict); ent;
            ent = qdict_next(input_dict, ent)) {
        const char *arg_name = qdict_entry_key(ent);
        const QObject *arg_obj = qdict_entry_value(ent);

        if (!strcmp(arg_name, "execute")) {
            if (qobject_type(arg_obj) != QTYPE_QSTRING) {
                error_setg(errp, "QMP input object member '%s' expects '%s'",
                        "execute", "string");
                return NULL;
            }
            has_exec_key = 1;
        } else if (!strcmp(arg_name, "arguments")) {
            if (qobject_type(arg_obj) != QTYPE_QDICT) {
                error_setg(errp, "QMP input object member '%s' expects '%s'",
                           "arguments", "object");
                return NULL;
            }
        } else if (!strcmp(arg_name, "id")) {
            /* Any string is acceptable as "id", so nothing to check */
        } else if (!strcmp(arg_name, "type")) {
        } else {
            error_setg(errp, "QMP input object member '%s' is unexpected", arg_name);
            return NULL;
        }
    }

    if (!has_exec_key) {
        error_setg(errp, "Expected '%s' in QMP input", "execute");
        return NULL;
    }

    return input_dict;
}

void handle_qmp_command(void *opaque, QObject *req, Error *err)
{
    QObject *rsp = NULL, *id = NULL, *req_obj = NULL;
    QDict *qdict = NULL;
    QDict *rsp_dict = NULL;
    ECS_Client *clii = opaque;
    MonitorQMP *mon = ecs_monitor_init_qmp();
    char* type = NULL;

    assert(!req != !err);

    qdict = qmp_check_input_obj(req, &err);
    if (!qdict) {
        goto err_out;
    }

    if (qdict_haskey(qdict, "type")) {
        type = g_strdup(qdict_get_str(qdict, "type"));
        qdict_del(qdict, "type");
    }

    req_obj = QOBJECT(qdict);

    qmp_init_marshal(&qmp_commands);

    rsp_dict = qmp_dispatch(&qmp_commands, req_obj, false, &mon->common);

    rsp = QOBJECT(rsp_dict);

    ecs_protocol_emitter(clii, (const char*)type, rsp, err);

    g_free(type);
err_out:
    if (err) {
        assert(!rsp_dict);
        rsp_dict = qmp_error_response(err);
        rsp = QOBJECT(rsp);
    }

    if (rsp) {
        if (id) {
            qdict_put_obj(qobject_to(QDict, rsp), "id", id);
            id = NULL;
        }
    }

    qobject_unref(id);
    qobject_unref(rsp);
    qobject_unref(req_obj);
}

bool msgproc_monitor_req(ECS_Client *ccli, ECS__MonitorReq *msg)
{
    LOG_TRACE(">> monitor req: data = %s\n", msg->command);
    ecs_json_message_parser_feed(&(ccli->parser), (const char *) msg->command, strlen(msg->command));
    return true;
}

