#ifndef __ECS_H__
#define __ECS_H__

#include "ecs_internal.h"

#define COMMANDS_TYPE           "type"
#define COMMANDS_DATA           "data"

#define COMMAND_TYPE_INJECTOR   "injector"
#define COMMAND_TYPE_CONTROL    "control"
#define COMMAND_TYPE_MONITOR    "monitor"
#define COMMAND_TYPE_DEVICE     "device"
#define COMMAND_TYPE_TETHERING  "eventcast"

#define MSG_TYPE_SENSOR         "sensor"
#define MSG_TYPE_LOCATION       "location"
#define MSG_TYPE_NFC            "nfc"
#define MSG_TYPE_SIMUL_NFC      "simul_nfc"
#define MSG_TYPE_SDCARD         "sdcard"
#define MSG_TYPE_GUEST          "guest"
#define MSG_TYPE_GUESTIP        "guest_ip"
#define MSG_TYPE_HDS            "hds"
#define MSG_TYPE_PACKAGE        "package"
#define MSG_TYPE_SYSTEM         "system"
#define MSG_TYPE_CAP            "cap"

#define MSG_GROUP_STATUS        15

#define NFC_MAX_BUF_SIZE  4096

typedef struct nfc_msg_info {
    unsigned char client_id;
    unsigned char client_type;
    uint32_t use;
    unsigned char buf[NFC_MAX_BUF_SIZE];
} nfc_msg_info;

int start_ecs(void);
bool is_ecs_running(void);

bool send_msg_to_guest(const char *cmd, int group, int action,
                       char *data, int data_len);

/* System request */
enum ecs_system_action {
    ECS_SYSTEM_ACTION_FORCE_CLOSE,
    ECS_SYSTEM_ACTION_REBOOT
};

void send_shutdown_request(int action);

void make_send_device_ntf(char *cmd, int group, int action, char *data);

bool send_injector_ntf(const char *data, const int len);
bool send_monitor_ntf(const char *data, const int len);
bool send_device_ntf(const char *data, const int len);
bool send_nfc_ntf(struct nfc_msg_info *msg);

/* Suspend-resume */
#define SUSPEND_LOCK   1
#define SUSPEND_UNLOCK 0
int ecs_get_suspend_state(void);
void ecs_set_suspend_state(int state);
void ecs_suspend_lock_state(int state);

/* Device capabilities check */
const char* ecs_get_device_capabilities(void);
void ecs_set_device_capabilities(const char* cap);

int net_slirp_redir(char *data);

#endif /* __ECS_H__ */
