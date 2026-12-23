/** RAD-03: genuine NimBLE GATT stream. SDK host callbacks own connection,
 * encryption/subscription and fragments. Comm owns Core/credential admission;
 * a low-priority worker alone initializes/stops/deinitializes the SDK.
 * No Flow/protobuf, flash credential reads or SAR entropy in callbacks.
 */
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "esp_random.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_npl.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "host/ble_sm.h"
#include "host/ble_uuid.h"
#include "host/ble_hs_mbuf.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include "radio_ble.h"
#include "radio_ble_profile.h"
#include "radio_core.h"
#include "radio_entropy.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "hmac_sha256.h"
#include "error_codes.h"
#if !CONFIG_BT_NIMBLE_ENABLED || !CONFIG_BT_NIMBLE_SECURITY_ENABLE || !CONFIG_BT_NIMBLE_SM_SC || CONFIG_BT_NIMBLE_SM_LEGACY || CONFIG_BT_NIMBLE_NVS_PERSIST
#error "Flow BLE requires Secure Connections only and nonpersistent SMP keys"
#endif
#if CONFIG_BT_NIMBLE_SM_SC_ONLY != 1 || CONFIG_BT_NIMBLE_SM_SC_DEBUG_KEYS || CONFIG_BT_NIMBLE_STATIC_PASSKEY
#error "Flow BLE forbids legacy fallback, debug keys and static SDK passkeys"
#endif
/* Never a hardcoded/default passkey: valid is separate even when derived PIN0. */
static _Atomic uint32_t credential_sequence,credential_pin;
static atomic_uchar credential_valid;
typedef struct {
    _Atomic uint32_t wanted,active,entropy_operation;
    atomic_uchar running,fatal;
    uint32_t host_operation,connection_serial,connection_token,key_sequence,pin,generation;
    uint16_t connection,tx_handle;
    uint8_t initialized,timer_ready,synced,advertising,subscribed,key_valid,own_address;
    uint64_t security_deadline;
    struct ble_npl_callout tick;
    char name[24];
} BleBackend;
_Static_assert(sizeof(BleBackend)<=HAL_RADIO_BACKEND_PSRAM_MAX,"BLE HAL state must remain bounded");
static _Atomic(BleBackend *) backend;
static int gap_event(struct ble_gap_event *event,void *arg);
static void timer_event(struct ble_npl_event *event);
#if defined(SBB_DIAG_RADIO_START_REASON) && SBB_DIAG_RADIO_START_REASON
#include "esp_heap_caps.h"
static struct {
    volatile uint32_t step,dma_before,dma_largest,dma_minimum,attempts;
    volatile int32_t result,hal_error,reset_reason,sync_error;
    volatile uint32_t sync_step;
} sbb_ble_start_diag;
_Static_assert(sizeof(sbb_ble_start_diag)<=80,"BLE private bench metadata budget");
static inline int ble_diag_result(uint32_t step,int result)
{sbb_ble_start_diag.step=step;sbb_ble_start_diag.result=result;return result;}
static inline int ble_diag_sync(uint32_t step,int result)
{sbb_ble_start_diag.sync_step=step;sbb_ble_start_diag.sync_error=result;return result;}
#define BLE_RESULT(n,expression) ble_diag_result(n,(expression))
#define BLE_SYNC_RESULT(n,expression) ble_diag_sync(n,(expression))
#define BLE_START_IMPL ble_start_observed
#define BLE_RESET_REASON(reason) (sbb_ble_start_diag.reset_reason=(reason))
#else
#define BLE_RESULT(n,expression) (expression)
#define BLE_SYNC_RESULT(n,expression) (expression)
#define BLE_START_IMPL start_backend
#define BLE_RESET_REASON(reason) ((void)0)
#endif
static int access_value(uint16_t connection,uint16_t attribute,struct ble_gatt_access_ctxt *context,void *arg);
#define UUID_BYTES(first) 0x45,0x4c,0x42,0x42,0x50,0x53,0x43,0x9e,0x4a,0x4f,0xd3,0x52,first,0x00,0x6e,0x8f
static const ble_uuid128_t service_uuid=BLE_UUID128_INIT(UUID_BYTES(0x01));
static const ble_uuid128_t rx_uuid=BLE_UUID128_INIT(UUID_BYTES(0x02));
static const ble_uuid128_t tx_uuid=BLE_UUID128_INIT(UUID_BYTES(0x03));
static struct ble_gatt_chr_def characteristics[]={
    {.uuid=&rx_uuid.u,.access_cb=access_value,
     .flags=BLE_GATT_CHR_F_WRITE|BLE_GATT_CHR_F_WRITE_ENC|BLE_GATT_CHR_F_WRITE_AUTHEN},
    {.uuid=&tx_uuid.u,.access_cb=access_value,
     .flags=BLE_GATT_CHR_F_NOTIFY|BLE_GATT_CHR_F_NOTIFY_INDICATE_ENC|BLE_GATT_CHR_F_NOTIFY_INDICATE_AUTHEN},
    {0}
};
static const struct ble_gatt_svc_def services[]={
    {.type=BLE_GATT_SVC_TYPE_PRIMARY,.uuid=&service_uuid.u,.characteristics=characteristics},{0}
};
static uint8_t live(BleBackend *b)
{return b&&b->host_operation&&atomic_load(&b->active)==b->host_operation&&atomic_load(&b->wanted)==b->host_operation;}
static uint8_t same_key(BleBackend *b)
{uint32_t sequence=atomic_load(&credential_sequence);return b->key_valid&&atomic_load(&credential_valid)&&!(sequence&1)&&sequence==b->key_sequence;}
static uint8_t secure(BleBackend *b)
{
    struct ble_gap_conn_desc description;
    return b->connection!=BLE_HS_CONN_HANDLE_NONE&&ble_gap_conn_find(b->connection,&description)==0&&
        description.sec_state.encrypted&&description.sec_state.authenticated&&description.sec_state.key_size==16;
}
static void detach(BleBackend *b)
{
    if(b->generation)(void)radio_core_detach(RADIO_BLE,b->host_operation,b->generation);
    b->generation=0;b->subscribed=0;
}
static void terminate(BleBackend *b)
{
    detach(b);
    if(b->connection!=BLE_HS_CONN_HANDLE_NONE)(void)ble_gap_terminate(b->connection,BLE_ERR_REM_USER_CONN_TERM);
}
static void attach_if_ready(BleBackend *b)
{
    if(!live(b)||!same_key(b)||!b->subscribed||!secure(b)||b->generation)return;
    if(radio_core_attach(RADIO_BLE,b->host_operation,&b->generation)!=ERR_OK)terminate(b);
}
static void key_refresh(BleBackend *b)
{
    uint32_t sequence=atomic_load(&credential_sequence);
    if(sequence==b->key_sequence||sequence&1)return;
    if(b->connection!=BLE_HS_CONN_HANDLE_NONE){terminate(b);return;}
    if(b->advertising){(void)ble_gap_adv_stop();b->advertising=0;}
    uint32_t pin=atomic_load(&credential_pin);uint8_t valid=atomic_load(&credential_valid);
    if(sequence!=atomic_load(&credential_sequence))return;
    b->pin=pin;b->key_valid=valid;b->key_sequence=sequence;
}
static int advertise(BleBackend *b)
{
    if(!live(b)||!b->synced||!same_key(b)||b->advertising||b->connection!=BLE_HS_CONN_HANDLE_NONE)return 0;
    struct ble_hs_adv_fields fields={0};
    fields.flags=BLE_HS_ADV_F_DISC_GEN|BLE_HS_ADV_F_BREDR_UNSUP;
    fields.uuids128=(ble_uuid128_t *)&service_uuid;fields.num_uuids128=1;fields.uuids128_is_complete=1;
    int rc=ble_gap_adv_set_fields(&fields);if(rc)return rc;
    memset(&fields,0,sizeof fields);fields.name=(const uint8_t *)b->name;
    fields.name_len=(uint8_t)strlen(b->name);fields.name_is_complete=1;
    rc=ble_gap_adv_rsp_set_fields(&fields);if(rc)return rc;
    const struct ble_gap_adv_params parameters={.conn_mode=BLE_GAP_CONN_MODE_UND,.disc_mode=BLE_GAP_DISC_MODE_GEN};
    rc=ble_gap_adv_start(b->own_address,NULL,BLE_HS_FOREVER,&parameters,gap_event,(void *)(uintptr_t)b->host_operation);
    if(!rc)b->advertising=1;
    return rc;
}
static int gap_event(struct ble_gap_event *event,void *arg)
{
    BleBackend *b=atomic_load(&backend);if(!live(b))return 0;
    uint32_t token=(uint32_t)(uintptr_t)arg;
    if(event->type==BLE_GAP_EVENT_CONNECT){
        if(token!=b->host_operation)return 0;
        b->advertising=0;
        if(event->connect.status){(void)advertise(b);return 0;}
        if(b->connection!=BLE_HS_CONN_HANDLE_NONE||!same_key(b)||b->connection_serial==UINT32_MAX){
            (void)ble_gap_terminate(event->connect.conn_handle,BLE_ERR_REM_USER_CONN_TERM);return 0;
        }
        b->connection=event->connect.conn_handle;b->connection_token=++b->connection_serial;
        b->security_deadline=(uint64_t)esp_timer_get_time()+15000000u;b->subscribed=0;
        if(ble_gap_set_event_cb(b->connection,gap_event,(void *)(uintptr_t)b->connection_token)!=0||
           ble_gap_security_initiate(b->connection)!=0)terminate(b);
        return 0;
    }
    if(event->type==BLE_GAP_EVENT_ADV_COMPLETE){
        if(token==b->host_operation){b->advertising=0;(void)advertise(b);}return 0;
    }
    if(!token||token!=b->connection_token)return 0;
    if(event->type==BLE_GAP_EVENT_DISCONNECT){
        if(event->disconnect.conn.conn_handle!=b->connection)return 0;
        detach(b);b->connection=BLE_HS_CONN_HANDLE_NONE;b->connection_token=0;
        key_refresh(b);(void)advertise(b);return 0;
    }
    if(!same_key(b)){terminate(b);return 0;}
    switch(event->type){
    case BLE_GAP_EVENT_PASSKEY_ACTION: {
        if(event->passkey.conn_handle!=b->connection)return 0;
        if(event->passkey.params.action!=BLE_SM_IOACT_DISP){terminate(b);return 0;}
        struct ble_sm_io io={.action=BLE_SM_IOACT_DISP,.passkey=b->pin};
        if(ble_sm_inject_io(b->connection,&io)!=0)terminate(b);
        break;
    }
    case BLE_GAP_EVENT_ENC_CHANGE:
        if(event->enc_change.conn_handle!=b->connection)return 0;
        if(event->enc_change.status||!secure(b))terminate(b);else attach_if_ready(b);
        break;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if(event->subscribe.conn_handle!=b->connection||event->subscribe.attr_handle!=b->tx_handle)return 0;
        b->subscribed=event->subscribe.cur_notify;
        if(!b->subscribed&&b->generation)terminate(b);else attach_if_ready(b);
        break;
    default:break; /* notify_tx is synchronous SDK admission, not a second consume. */
    }
    return 0;
}
static int access_value(uint16_t connection,uint16_t attribute,struct ble_gatt_access_ctxt *context,void *arg)
{
    (void)arg;BleBackend *b=atomic_load(&backend);
    if(!live(b)||!same_key(b)||connection!=b->connection||!secure(b))return BLE_ATT_ERR_INSUFFICIENT_AUTHEN;
    if(context->op!=BLE_GATT_ACCESS_OP_WRITE_CHR||attribute==b->tx_handle)return BLE_ATT_ERR_READ_NOT_PERMITTED;
    if(!b->generation||!b->subscribed)return BLE_ATT_ERR_INSUFFICIENT_AUTHOR;
    uint16_t length=OS_MBUF_PKTLEN(context->om),mtu=ble_att_mtu(connection);
    if(!length||mtu<23||length>mtu-3||length>RADIO_BLE_FRAGMENT_MAX)return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    uint8_t bytes[RADIO_BLE_FRAGMENT_MAX];uint16_t copied=0;
    if(ble_hs_mbuf_to_flat(context->om,bytes,sizeof bytes,&copied)!=0||copied!=length)return BLE_ATT_ERR_UNLIKELY;
    ErrorCode err=radio_core_feed(RADIO_BLE,b->host_operation,b->generation,bytes,length);
    crypto_wipe(bytes,sizeof bytes);
    return err==ERR_OK?0:err==HAL_BUSY?BLE_ATT_ERR_INSUFFICIENT_RES:BLE_ATT_ERR_UNLIKELY;
}
static void timer_event(struct ble_npl_event *event)
{
    (void)event;BleBackend *b=atomic_load(&backend);if(!live(b))return;
    key_refresh(b);
    if(b->connection==BLE_HS_CONN_HANDLE_NONE)(void)advertise(b);
    else if(!same_key(b))terminate(b);
    else if(!b->generation){
        if((uint64_t)esp_timer_get_time()>=b->security_deadline)terminate(b);
    }else{
        RadioStatus status;
        if(radio_core_link_status(RADIO_BLE,&status)!=ERR_OK||!status.connected||status.generation!=b->generation)terminate(b);
        else if(!secure(b)||!b->subscribed)terminate(b);
        else{
            uint16_t mtu=ble_att_mtu(b->connection),size=0;uint8_t bytes[RADIO_BLE_FRAGMENT_MAX];
            uint16_t capacity=mtu>3?mtu-3:0;if(capacity>sizeof bytes)capacity=sizeof bytes;
            if(capacity&&radio_core_tx_peek(RADIO_BLE,b->generation,bytes,capacity,&size)==ERR_OK){
                struct os_mbuf *packet=ble_hs_mbuf_from_flat(bytes,size);
                if(packet){
                    /* SDK consumes mbuf on success AND failure. HAL ring is only
                     * consumed after successful admission to this connection. */
                    int rc=ble_gatts_notify_custom(b->connection,b->tx_handle,packet);
                    if(!rc){if(radio_core_tx_consume(RADIO_BLE,b->generation,size)!=ERR_OK)terminate(b);}
                    else if(rc!=BLE_HS_ENOMEM&&rc!=BLE_HS_EBUSY&&rc!=BLE_HS_EAGAIN)terminate(b);
                }
            }
            crypto_wipe(bytes,sizeof bytes);
        }
    }
    if(live(b))(void)ble_npl_callout_reset(&b->tick,pdMS_TO_TICKS(10));
}
static void on_reset(int reason)
{
    BLE_RESET_REASON(reason);(void)reason;BleBackend *b=atomic_load(&backend);if(!live(b))return;
    atomic_store(&b->entropy_operation,0);atomic_store(&b->fatal,1);
    (void)radio_core_error(RADIO_BLE,b->host_operation,HAL_IO);
}
static void on_sync(void)
{
    BleBackend *b=atomic_load(&backend);if(!live(b))return;
    if(BLE_SYNC_RESULT(1,ble_hs_util_ensure_addr(0))!=0||BLE_SYNC_RESULT(2,ble_hs_id_infer_auto(0,&b->own_address))!=0){on_reset(0);return;}
    b->synced=1;key_refresh(b);
    if(radio_core_ready(RADIO_BLE,b->host_operation)!=ERR_OK){on_reset(0);return;}
    (void)advertise(b);(void)ble_npl_callout_reset(&b->tick,pdMS_TO_TICKS(10));
}
static void host_task(void *arg)
{
    BleBackend *b=arg;nimble_port_run();atomic_store(&b->running,0);vTaskDelete(NULL);
}
static ErrorCode stop_backend(BleBackend *b)
{
    atomic_store(&b->entropy_operation,0);atomic_store(&b->active,0);
    if(!b->initialized)return ERR_OK;
    if(b->timer_ready)ble_npl_callout_stop(&b->tick);
    if(atomic_load(&b->running)){
        if(nimble_port_stop()!=0)return HAL_IO;
        while(atomic_load(&b->running))vTaskDelay(1);
    }
    if(b->timer_ready){ble_npl_callout_deinit(&b->tick);b->timer_ready=0;}
    if(nimble_port_deinit()!=ESP_OK)return HAL_IO;
    b->initialized=0;b->synced=b->advertising=b->subscribed=b->key_valid=0;
    b->generation=b->connection_token=0;b->connection=BLE_HS_CONN_HANDLE_NONE;
    b->pin=0;b->key_sequence=UINT32_MAX;
    return ERR_OK;
}
static ErrorCode BLE_START_IMPL(BleBackend *b,uint32_t operation)
{
    if(BLE_RESULT(1,nvs_flash_init())!=ESP_OK)return HAL_IO; /* never erase default NVS */
    if(BLE_RESULT(2,nimble_port_init())!=ESP_OK)return HAL_IO;
    b->initialized=1;b->host_operation=operation;b->connection=BLE_HS_CONN_HANDLE_NONE;
    b->key_sequence=UINT32_MAX;atomic_store(&b->active,operation);atomic_store(&b->fatal,0);
    ble_hs_cfg.reset_cb=on_reset;ble_hs_cfg.sync_cb=on_sync;
    ble_hs_cfg.sm_io_cap=BLE_SM_IO_CAP_DISP_ONLY;ble_hs_cfg.sm_mitm=1;
    ble_hs_cfg.sm_sc=1;ble_hs_cfg.sm_sc_only=1;ble_hs_cfg.sm_bonding=0;
    ble_hs_cfg.sm_our_key_dist=0;ble_hs_cfg.sm_their_key_dist=0;
    ble_svc_gap_init();ble_svc_gatt_init();characteristics[1].val_handle=&b->tx_handle;
    if(BLE_RESULT(3,ble_gatts_count_cfg(services))!=0||BLE_RESULT(4,ble_gatts_add_svcs(services))!=0||
       BLE_RESULT(5,ble_svc_gap_device_name_set(b->name))!=0||BLE_RESULT(6,ble_att_set_preferred_mtu(247))!=0)return HAL_IO;
    if(BLE_RESULT(7,ble_npl_callout_init(&b->tick,nimble_port_get_dflt_eventq(),timer_event,NULL))!=0)return SYS_OUT_OF_MEMORY;
    b->timer_ready=1;atomic_store(&b->running,1);
    /* SDK's convenience helper uses priority21. Keep application host work
     * below Safety/Runtime/Comm, as required by the firmware context table. */
    if(BLE_RESULT(8,xTaskCreatePinnedToCore(host_task,"radio_ble_host",4096,b,3,NULL,0))!=pdPASS){atomic_store(&b->running,0);return SYS_OUT_OF_MEMORY;}
    /* Port init has enabled the Bluetooth controller. No SAR entropy setup. */
    atomic_store(&b->entropy_operation,operation);return ERR_OK;
}
#if defined(SBB_DIAG_RADIO_START_REASON) && SBB_DIAG_RADIO_START_REASON
static ErrorCode start_backend(BleBackend *b,uint32_t operation)
{
    const uint32_t caps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT|MALLOC_CAP_DMA;
    sbb_ble_start_diag.step=0;sbb_ble_start_diag.result=0;
    sbb_ble_start_diag.hal_error=ERR_OK;sbb_ble_start_diag.reset_reason=-1;
    sbb_ble_start_diag.sync_step=0;sbb_ble_start_diag.sync_error=0;
    ++sbb_ble_start_diag.attempts;
    sbb_ble_start_diag.dma_before=heap_caps_get_free_size(caps);
    sbb_ble_start_diag.dma_largest=heap_caps_get_largest_free_block(caps);
    ErrorCode error=ble_start_observed(b,operation);
    sbb_ble_start_diag.hal_error=error;
    sbb_ble_start_diag.dma_minimum=heap_caps_get_minimum_free_size(caps);
    return error;
}
#endif
static void worker_round(BleBackend *b,uint32_t *attempted)
{
    uint32_t wanted=atomic_load(&b->wanted);uint8_t fatal=atomic_exchange(&b->fatal,0);
    if(wanted==*attempted&&!fatal)return;
    if(stop_backend(b)!=ERR_OK){
        if(wanted)(void)radio_core_error(RADIO_BLE,wanted,HAL_IO);
        /* Retry teardown, but never start an operation just marked ERROR. */
        atomic_store(&b->fatal,1);
        return;
    }
    *attempted=wanted;
    /* A reset errors this operation. Do not restart the same Core epoch in
     * RADIO_ERROR; explicit disable/start is required for a fresh operation. */
    if(wanted&&!fatal){
        ErrorCode err=start_backend(b,wanted);
        if(err!=ERR_OK){
            if(stop_backend(b)!=ERR_OK)atomic_store(&b->fatal,1);
            (void)radio_core_error(RADIO_BLE,wanted,err);
        }
    }
}
static void worker(void *arg)
{
    BleBackend *b=arg;uint32_t attempted=0;
    for(;;){worker_round(b,&attempted);vTaskDelay(pdMS_TO_TICKS(10));}
}
static ErrorCode ensure_backend(void)
{
    if(atomic_load(&backend))return ERR_OK;
    BleBackend *created=NULL;ErrorCode err=hal_big_alloc(sizeof *created,(void **)&created);if(err!=ERR_OK)return err;
    memset(created,0,sizeof *created);created->connection=BLE_HS_CONN_HANDLE_NONE;
    uint64_t uid=0;(void)hal_unique_id(&uid);snprintf(created->name,sizeof created->name,"SBB-%016llx",(unsigned long long)uid);
    if(xTaskCreatePinnedToCore(worker,"radio_ble",4096,created,3,NULL,0)!=pdPASS){(void)hal_big_free(created);return SYS_OUT_OF_MEMORY;}
    atomic_store(&backend,created);return ERR_OK;
}
ErrorCode radio_ble_connect(void)
{
    uint8_t enabled=0;if(radio_core_status(&enabled)!=ERR_OK||!enabled)return HAL_FORBIDDEN;
    uint8_t psk[32];ErrorCode err=hal_radio_secret_get(psk);
    if(err==ERR_OK)err=radio_ble_key(psk);
    else if(err==HAL_UNKNOWN_ID)err=radio_ble_key(NULL);
    crypto_wipe(psk,sizeof psk);if(err!=ERR_OK)return err;
    err=ensure_backend();if(err!=ERR_OK)return err;
    BleBackend *b=atomic_load(&backend);uint32_t operation=0;
    err=radio_core_start(RADIO_BLE,NULL,&operation);if(err==ERR_OK)atomic_store(&b->wanted,operation);
    return err;
}
void radio_ble_disable(void)
{BleBackend *b=atomic_load(&backend);if(b){atomic_store(&b->wanted,0);atomic_store(&b->entropy_operation,0);}}
ErrorCode radio_ble_disconnect(uint32_t generation)
{
    BleBackend *b=atomic_load(&backend);if(!b)return HAL_UNKNOWN_ID;
    return radio_core_detach(RADIO_BLE,atomic_load(&b->wanted),generation);
}
ErrorCode radio_ble_key(const uint8_t psk[32])
{
    uint32_t sequence=atomic_load(&credential_sequence);
    if(sequence>=UINT32_MAX-2){atomic_store(&credential_valid,0);return HAL_BUSY;}
    uint32_t pin=0;uint64_t uid=0;ErrorCode err=ERR_OK;
    if(psk){err=hal_unique_id(&uid);if(err==ERR_OK)err=radio_ble_passkey(psk,uid,&pin);}
    atomic_store(&credential_sequence,sequence+1);atomic_store(&credential_valid,0);
    atomic_store(&credential_pin,pin);atomic_store(&credential_valid,psk&&err==ERR_OK);
    atomic_store(&credential_sequence,sequence+2);return err;
}
static void entropy_read(uint8_t *bytes,uint16_t length,void *context)
{(void)context;esp_fill_random(bytes,length);}
ErrorCode radio_ble_random(uint8_t *bytes,uint16_t length)
{
    BleBackend *b=atomic_load(&backend);if(!b){if(bytes&&length<=64)crypto_wipe(bytes,length);return HAL_BUSY;}
    return radio_entropy_fill(&b->entropy_operation,&b->wanted,bytes,length,entropy_read,NULL);
}
