#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#define CONFIG_BT_NIMBLE_ENABLED 1
#define CONFIG_BT_NIMBLE_SECURITY_ENABLE 1
#define CONFIG_BT_NIMBLE_SM_SC 1
#define CONFIG_BT_NIMBLE_SM_SC_ONLY 1
#define CONFIG_BT_NIMBLE_SM_SC_DEBUG_KEYS 0
#define CONFIG_BT_NIMBLE_STATIC_PASSKEY 0
#define CONFIG_BT_NIMBLE_SM_LEGACY 0
#define CONFIG_BT_NIMBLE_NVS_PERSIST 0
#define ESP_OK 0
#define pdPASS 1
#define pdMS_TO_TICKS(n) (n)
#define BLE_HS_CONN_HANDLE_NONE UINT16_MAX
#define BLE_ERR_REM_USER_CONN_TERM 19
#define BLE_GATT_SVC_TYPE_PRIMARY 1
#define BLE_GATT_CHR_F_WRITE 0x8
#define BLE_GATT_CHR_F_WRITE_NO_RSP 0x4
#define BLE_GATT_CHR_F_NOTIFY 0x10
#define BLE_GATT_CHR_F_WRITE_ENC 0x1000
#define BLE_GATT_CHR_F_WRITE_AUTHEN 0x2000
#define BLE_GATT_CHR_F_NOTIFY_INDICATE_ENC 0x8000
#define BLE_GATT_CHR_F_NOTIFY_INDICATE_AUTHEN 0x10000
#define BLE_GATT_ACCESS_OP_WRITE_CHR 1
#define BLE_ATT_ERR_INSUFFICIENT_AUTHEN 5
#define BLE_ATT_ERR_INSUFFICIENT_AUTHOR 8
#define BLE_ATT_ERR_INSUFFICIENT_RES 17
#define BLE_ATT_ERR_READ_NOT_PERMITTED 2
#define BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN 13
#define BLE_ATT_ERR_UNLIKELY 14
#define BLE_HS_ADV_F_DISC_GEN 2
#define BLE_HS_ADV_F_BREDR_UNSUP 4
#define BLE_GAP_CONN_MODE_UND 2
#define BLE_GAP_DISC_MODE_GEN 2
#define BLE_HS_FOREVER INT32_MAX
#define BLE_GAP_EVENT_CONNECT 1
#define BLE_GAP_EVENT_DISCONNECT 2
#define BLE_GAP_EVENT_ADV_COMPLETE 3
#define BLE_GAP_EVENT_PASSKEY_ACTION 4
#define BLE_GAP_EVENT_ENC_CHANGE 5
#define BLE_GAP_EVENT_SUBSCRIBE 6
#define BLE_SM_IOACT_DISP 3
#define BLE_SM_IO_CAP_DISP_ONLY 0
#define BLE_HS_ENOMEM 6
#define BLE_HS_EBUSY 15
#define BLE_HS_EAGAIN 1
#define BLE_UUID128_INIT(...)                                                                      \
    {                                                                                              \
        .u = {128}, .value = { __VA_ARGS__ }                                                       \
    }

typedef struct
{
    uint8_t type;
} ble_uuid_t;

typedef struct
{
    ble_uuid_t u;
    uint8_t value[16];
} ble_uuid128_t;

struct os_mbuf
{
    uint16_t length;
    uint8_t bytes[244];
};

#define OS_MBUF_PKTLEN(m) ((m)->length)

struct ble_gatt_access_ctxt
{
    uint8_t op;
    struct os_mbuf *om;
};

typedef int (*ble_gatt_access_fn)(uint16_t, uint16_t, struct ble_gatt_access_ctxt *, void *);

struct ble_gatt_chr_def
{
    const ble_uuid_t *uuid;
    ble_gatt_access_fn access_cb;
    uint32_t flags;
    uint16_t *val_handle;
};

struct ble_gatt_svc_def
{
    uint8_t type;
    const ble_uuid_t *uuid;
    struct ble_gatt_chr_def *characteristics;
};

struct ble_gap_sec_state
{
    uint8_t encrypted;
    uint8_t authenticated;
    uint8_t key_size;
};

struct ble_gap_conn_desc
{
    uint16_t conn_handle;
    struct ble_gap_sec_state sec_state;
};

struct ble_gap_event
{
    int type;

    union
    {
        struct
        {
            int status;
            uint16_t conn_handle;
        } connect;

        struct
        {
            struct ble_gap_conn_desc conn;
        } disconnect;

        struct
        {
            uint16_t conn_handle;

            struct
            {
                int action;
            } params;
        } passkey;

        struct
        {
            int status;
            uint16_t conn_handle;
        } enc_change;

        struct
        {
            uint16_t conn_handle;
            uint16_t attr_handle;
            uint8_t cur_notify;
        } subscribe;
    };
};

typedef int (*ble_gap_event_fn)(struct ble_gap_event *, void *);

struct ble_gap_adv_params
{
    uint8_t conn_mode;
    uint8_t disc_mode;
};

struct ble_hs_adv_fields
{
    uint8_t flags;
    ble_uuid128_t *uuids128;
    uint8_t num_uuids128;
    uint8_t uuids128_is_complete;
    const uint8_t *name;
    uint8_t name_len;
    uint8_t name_is_complete;
};

struct ble_sm_io
{
    uint8_t action;
    uint32_t passkey;
};

struct bleHsCfgMock
{
    void (*reset_cb)(int);
    void (*sync_cb)(void);
    uint8_t sm_io_cap;
    uint8_t sm_mitm;
    uint8_t sm_sc;
    uint8_t sm_sc_only;
    uint8_t sm_bonding;
    uint8_t sm_our_key_dist;
    uint8_t sm_their_key_dist;
};
extern struct bleHsCfgMock ble_hs_cfg;

struct ble_npl_event
{
    void *arg;
};

struct ble_npl_eventq
{
    int unused;
};

typedef void ble_npl_event_fn(struct ble_npl_event *);

struct ble_npl_callout
{
    ble_npl_event_fn *callback;
    void *arg;
    uint8_t initialized;
    uint8_t scheduled;
};

typedef void (*TaskFunction_t)(void *);
int xTaskCreatePinnedToCore(TaskFunction_t, const char *, uint32_t, void *, unsigned, void *, int);
void vTaskDelete(void *);
void vTaskDelay(unsigned);
int nimble_port_init(void);
int nimble_port_stop(void);
int nimble_port_deinit(void);
void nimble_port_run(void);
struct ble_npl_eventq *nimble_port_get_dflt_eventq(void);
int ble_npl_callout_init(struct ble_npl_callout *, struct ble_npl_eventq *, ble_npl_event_fn *,
                         void *);
int ble_npl_callout_reset(struct ble_npl_callout *, unsigned);
void ble_npl_callout_stop(struct ble_npl_callout *);
void ble_npl_callout_deinit(struct ble_npl_callout *);
int64_t esp_timer_get_time(void);
void esp_fill_random(void *, size_t);
int nvs_flash_init(void);
int ble_gap_conn_find(uint16_t, struct ble_gap_conn_desc *);
int ble_gap_terminate(uint16_t, uint8_t);
int ble_gap_set_event_cb(uint16_t, ble_gap_event_fn, void *);
int ble_gap_security_initiate(uint16_t);
int ble_gap_adv_set_fields(const struct ble_hs_adv_fields *);
int ble_gap_adv_rsp_set_fields(const struct ble_hs_adv_fields *);
int ble_gap_adv_start(uint8_t, const void *, int32_t, const struct ble_gap_adv_params *,
                      ble_gap_event_fn, void *);
int ble_gap_adv_stop(void);
int ble_sm_inject_io(uint16_t, struct ble_sm_io *);
uint16_t ble_att_mtu(uint16_t);
int ble_att_set_preferred_mtu(uint16_t);
int ble_hs_mbuf_to_flat(const struct os_mbuf *, void *, uint16_t, uint16_t *);
struct os_mbuf *ble_hs_mbuf_from_flat(const void *, uint16_t);
int ble_gatts_notify_custom(uint16_t, uint16_t, struct os_mbuf *);
int ble_gatts_count_cfg(const struct ble_gatt_svc_def *);
int ble_gatts_add_svcs(const struct ble_gatt_svc_def *);
int ble_hs_util_ensure_addr(int);
int ble_hs_id_infer_auto(int, uint8_t *);
void ble_svc_gap_init(void);
void ble_svc_gatt_init(void);
int ble_svc_gap_device_name_set(const char *);
