/** Actual NimBLE backend, not a second BLE/Flow implementation. SDK-boundary
 * models below supply link encryption/events/buffers, never Flow admission. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "sim_control.h"
#include "ble_sdk.h"
#include "../../platform/esp32s3/radio_ble.c"
struct ble_hs_cfg_mock ble_hs_cfg;
static struct {
    unsigned init,stop,deinit,adv,terminated,notifies,allocations,frees,tasks;
    int init_error,stop_error,notify_error,nvs_error,task_error,timer_error;
    uint8_t controller,connected,mbuf_busy,alloc_fail,entropy_cut;
    struct ble_gap_conn_desc peer;
    uint16_t mtu;
    TaskFunction_t host;void *host_arg;
    ble_gap_event_fn adv_cb,conn_cb;void *adv_arg,*conn_arg;
    uint32_t rx_flags,tx_flags,passkey;
    uint8_t tx[4096];unsigned length;
} sdk;
static uint8_t psk[32];static uint32_t attempted;
int xTaskCreatePinnedToCore(TaskFunction_t fn,const char *name,uint32_t stack,void *arg,unsigned priority,void *handle,int core)
{
    (void)handle;TEST_ASSERT_EQUAL(4096,stack);TEST_ASSERT_EQUAL(3,priority);TEST_ASSERT_EQUAL(0,core);
    sdk.tasks++;if(sdk.task_error)return 0;
    if(!strcmp(name,"radio_ble_host")){sdk.host=fn;sdk.host_arg=arg;}return pdPASS;
}
void vTaskDelete(void *task){(void)task;}
void vTaskDelay(unsigned ticks){(void)ticks;}
int nimble_port_init(void){sdk.init++;if(sdk.init_error)return sdk.init_error;sdk.controller=1;return 0;}
int nimble_port_stop(void)
{
    sdk.stop++;if(sdk.stop_error)return sdk.stop_error;
    if(sdk.host) { sdk.host(sdk.host_arg); }
    return 0;
}
int nimble_port_deinit(void)
{TEST_ASSERT_FALSE(atomic_load(&atomic_load(&backend)->running));sdk.deinit++;sdk.controller=0;return 0;}
void nimble_port_run(void){}
struct ble_npl_eventq *nimble_port_get_dflt_eventq(void){static struct ble_npl_eventq q;return &q;}
int ble_npl_callout_init(struct ble_npl_callout *co,struct ble_npl_eventq *q,ble_npl_event_fn *cb,void *arg)
{(void)q;if(sdk.timer_error)return -1;co->initialized=1;co->callback=cb;co->arg=arg;return 0;}
int ble_npl_callout_reset(struct ble_npl_callout *co,unsigned ticks)
{TEST_ASSERT_TRUE(co->initialized);TEST_ASSERT_EQUAL(10,ticks);co->scheduled=1;return 0;}
void ble_npl_callout_stop(struct ble_npl_callout *co){co->scheduled=0;}
void ble_npl_callout_deinit(struct ble_npl_callout *co){TEST_ASSERT_FALSE(co->scheduled);co->initialized=0;}
int64_t esp_timer_get_time(void){return (int64_t)hal_time_us();}
void esp_fill_random(void *bytes,size_t size)
{
    TEST_ASSERT_TRUE(sdk.controller);memset(bytes,0x93,size);
    if(sdk.entropy_cut)radio_ble_disable();
}
int nvs_flash_init(void){return sdk.nvs_error;}
int ble_gap_conn_find(uint16_t handle,struct ble_gap_conn_desc *desc)
{if(!sdk.connected||handle!=sdk.peer.conn_handle)return 1;*desc=sdk.peer;return 0;}
int ble_gap_terminate(uint16_t handle,uint8_t reason)
{TEST_ASSERT_EQUAL(sdk.peer.conn_handle,handle);TEST_ASSERT_EQUAL(19,reason);sdk.terminated++;return 0;}
int ble_gap_set_event_cb(uint16_t handle,ble_gap_event_fn cb,void *arg)
{TEST_ASSERT_EQUAL(sdk.peer.conn_handle,handle);sdk.conn_cb=cb;sdk.conn_arg=arg;return 0;}
int ble_gap_security_initiate(uint16_t handle){TEST_ASSERT_EQUAL(sdk.peer.conn_handle,handle);return 0;}
int ble_gap_adv_set_fields(const struct ble_hs_adv_fields *f)
{TEST_ASSERT_EQUAL(1,f->num_uuids128);TEST_ASSERT_EQUAL_MEMORY(service_uuid.value,f->uuids128->value,16);return 0;}
int ble_gap_adv_rsp_set_fields(const struct ble_hs_adv_fields *f)
{TEST_ASSERT_TRUE(f->name_is_complete);TEST_ASSERT_LESS_THAN(24,f->name_len);return 0;}
int ble_gap_adv_start(uint8_t address,const void *peer,int32_t duration,const struct ble_gap_adv_params *p,ble_gap_event_fn cb,void *arg)
{(void)address;(void)peer;TEST_ASSERT_EQUAL(BLE_HS_FOREVER,duration);TEST_ASSERT_EQUAL(BLE_GAP_CONN_MODE_UND,p->conn_mode);sdk.adv++;sdk.adv_cb=cb;sdk.adv_arg=arg;return 0;}
int ble_gap_adv_stop(void){return 0;}
int ble_sm_inject_io(uint16_t handle,struct ble_sm_io *io)
{TEST_ASSERT_EQUAL(sdk.peer.conn_handle,handle);TEST_ASSERT_EQUAL(BLE_SM_IOACT_DISP,io->action);sdk.passkey=io->passkey;return 0;}
uint16_t ble_att_mtu(uint16_t handle){TEST_ASSERT_EQUAL(sdk.peer.conn_handle,handle);return sdk.mtu;}
int ble_att_set_preferred_mtu(uint16_t mtu){TEST_ASSERT_EQUAL(247,mtu);return 0;}
int ble_hs_mbuf_to_flat(const struct os_mbuf *m,void *bytes,uint16_t capacity,uint16_t *copied)
{if(m->length>capacity)return 1;memcpy(bytes,m->bytes,m->length);*copied=m->length;return 0;}
struct os_mbuf *ble_hs_mbuf_from_flat(const void *bytes,uint16_t length)
{
    static struct os_mbuf m;if(sdk.alloc_fail)return NULL;
    TEST_ASSERT_FALSE(sdk.mbuf_busy);TEST_ASSERT_LESS_OR_EQUAL(244,length);
    sdk.mbuf_busy=1;sdk.allocations++;m.length=length;memcpy(m.bytes,bytes,length);return &m;
}
int ble_gatts_notify_custom(uint16_t handle,uint16_t attribute,struct os_mbuf *m)
{
    TEST_ASSERT_EQUAL(sdk.peer.conn_handle,handle);TEST_ASSERT_EQUAL(12,attribute);TEST_ASSERT_TRUE(sdk.mbuf_busy);
    sdk.mbuf_busy=0;sdk.frees++;sdk.notifies++;
    if(!sdk.notify_error){TEST_ASSERT_LESS_OR_EQUAL(sizeof sdk.tx,sdk.length+m->length);memcpy(sdk.tx+sdk.length,m->bytes,m->length);sdk.length+=m->length;}
    return sdk.notify_error;
}
int ble_gatts_count_cfg(const struct ble_gatt_svc_def *s){TEST_ASSERT_EQUAL(BLE_GATT_SVC_TYPE_PRIMARY,s->type);return 0;}
int ble_gatts_add_svcs(const struct ble_gatt_svc_def *s)
{sdk.rx_flags=s->characteristics[0].flags;sdk.tx_flags=s->characteristics[1].flags;*s->characteristics[1].val_handle=12;return 0;}
int ble_hs_util_ensure_addr(int random){TEST_ASSERT_EQUAL(0,random);return 0;}
int ble_hs_id_infer_auto(int privacy,uint8_t *address){TEST_ASSERT_EQUAL(0,privacy);*address=0;return 0;}
void ble_svc_gap_init(void){}
void ble_svc_gatt_init(void){}
int ble_svc_gap_device_name_set(const char *name){TEST_ASSERT_EQUAL(0,strncmp(name,"SBB-",4));return 0;}
void setUp(void)
{
    test_reset_all();atomic_store(&backend,NULL);atomic_store(&credential_sequence,0);atomic_store(&credential_pin,0);atomic_store(&credential_valid,0);
    memset(&sdk,0,sizeof sdk);memset(&ble_hs_cfg,0,sizeof ble_hs_cfg);sdk.mtu=247;attempted=0;
    for(unsigned i=0;i<32;i++)psk[i]=(uint8_t)i;
    TEST_ASSERT_EQUAL(ERR_OK,hal_radio_enable(1));TEST_ASSERT_EQUAL(ERR_OK,hal_radio_secret_set(psk));
}
void tearDown(void)
{
    BleBackend *b=atomic_load(&backend);if(b){radio_ble_disable();sdk.stop_error=0;(void)stop_backend(b);}
}
static void test_passkey_independent_hmac_golden_and_invalid_inputs(void)
{
    /* Python stdlib HMAC-SHA256, key 00..1f, domain + LE64(0x12345678).
     * Fixed golden checks production C independently of its own derivation. */
    uint32_t pin=1;
    TEST_ASSERT_EQUAL(ERR_OK,radio_ble_passkey(psk,UINT64_C(0x12345678),&pin));
    TEST_ASSERT_EQUAL_UINT32(978063,pin);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,radio_ble_passkey(NULL,1,&pin));
    TEST_ASSERT_EQUAL_UINT32(0,pin);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,radio_ble_passkey(psk,0,&pin));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,radio_ble_passkey(psk,1,NULL));
}
static BleBackend *start(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,radio_ble_connect());BleBackend *b=atomic_load(&backend);TEST_ASSERT_NOT_NULL(b);
    worker_round(b,&attempted);TEST_ASSERT_EQUAL(1,sdk.init);TEST_ASSERT_NOT_NULL(ble_hs_cfg.sync_cb);ble_hs_cfg.sync_cb();return b;
}
static void connect_peer(void)
{
    sdk.connected=1;sdk.peer.conn_handle=41;sdk.peer.sec_state=(struct ble_gap_sec_state){0};
    struct ble_gap_event event={.type=BLE_GAP_EVENT_CONNECT};event.connect.conn_handle=41;
    TEST_ASSERT_EQUAL(0,sdk.adv_cb(&event,sdk.adv_arg));
}
static void encrypted(void)
{
    sdk.peer.sec_state=(struct ble_gap_sec_state){1,1,16};
    struct ble_gap_event event={.type=BLE_GAP_EVENT_ENC_CHANGE};event.enc_change.conn_handle=41;
    TEST_ASSERT_EQUAL(0,sdk.conn_cb(&event,sdk.conn_arg));
}
static void subscribed(void)
{
    struct ble_gap_event event={.type=BLE_GAP_EVENT_SUBSCRIBE};event.subscribe.conn_handle=41;event.subscribe.attr_handle=12;event.subscribe.cur_notify=1;
    TEST_ASSERT_EQUAL(0,sdk.conn_cb(&event,sdk.conn_arg));
}
static void disconnect_peer(void)
{
    struct ble_gap_event event={.type=BLE_GAP_EVENT_DISCONNECT};event.disconnect.conn=sdk.peer;
    sdk.connected=0;TEST_ASSERT_EQUAL(0,sdk.conn_cb(&event,sdk.conn_arg));
}
static int write_bytes(unsigned n)
{
    struct os_mbuf message={.length=n};for(unsigned i=0;i<n&&i<sizeof message.bytes;i++)message.bytes[i]=(uint8_t)i;
    struct ble_gatt_access_ctxt context={BLE_GATT_ACCESS_OP_WRITE_CHR,&message};return access_value(41,11,&context,NULL);
}
static void test_no_default_passkey_unpaired_rf_has_entropy_but_no_advertising(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,hal_radio_secret_erase());BleBackend *b=start();TEST_ASSERT_EQUAL(0,sdk.adv);
    RadioStatus status;radio_core_link_status(RADIO_BLE,&status);TEST_ASSERT_EQUAL(RADIO_LISTENING,status.state);
    uint8_t random[32];TEST_ASSERT_EQUAL(ERR_OK,radio_ble_random(random,32));TEST_ASSERT_EQUAL(0x93,random[0]);
    TEST_ASSERT_EQUAL(ERR_OK,radio_ble_key(psk));timer_event(NULL);TEST_ASSERT_EQUAL(1,sdk.adv);TEST_ASSERT_TRUE(b->key_valid);
}
static void test_encrypted_authenticated_subscription_before_core_attach_and_rx(void)
{
    BleBackend *b=start();TEST_ASSERT_EQUAL(1,ble_hs_cfg.sm_mitm);TEST_ASSERT_EQUAL(1,ble_hs_cfg.sm_sc_only);TEST_ASSERT_EQUAL(0,ble_hs_cfg.sm_bonding);
    TEST_ASSERT_TRUE(sdk.rx_flags&BLE_GATT_CHR_F_WRITE_ENC);TEST_ASSERT_TRUE(sdk.rx_flags&BLE_GATT_CHR_F_WRITE_AUTHEN);TEST_ASSERT_FALSE(sdk.rx_flags&BLE_GATT_CHR_F_WRITE_NO_RSP);
    TEST_ASSERT_TRUE(sdk.tx_flags&BLE_GATT_CHR_F_NOTIFY_INDICATE_AUTHEN);
    connect_peer();TEST_ASSERT_EQUAL(0,b->generation);TEST_ASSERT_EQUAL(BLE_ATT_ERR_INSUFFICIENT_AUTHEN,write_bytes(20));
    encrypted();TEST_ASSERT_EQUAL(0,b->generation);TEST_ASSERT_EQUAL(BLE_ATT_ERR_INSUFFICIENT_AUTHOR,write_bytes(20));
    subscribed();TEST_ASSERT_GREATER_THAN(0,b->generation);TEST_ASSERT_EQUAL(0,write_bytes(244));
    RadioEvent event;TEST_ASSERT_EQUAL(ERR_OK,hal_radio_receive(&event));TEST_ASSERT_EQUAL(RADIO_CONNECTED_EVENT,event.kind);
    unsigned bytes=0;while(hal_radio_receive(&event)==ERR_OK){TEST_ASSERT_EQUAL(RADIO_DATA,event.kind);for(unsigned i=0;i<event.length;i++)TEST_ASSERT_EQUAL((uint8_t)(bytes+i),event.data[i]);bytes+=event.length;}
    TEST_ASSERT_EQUAL(244,bytes);
}
static void test_smp_pin_derived_not_static_and_weak_encryption_refused(void)
{
    BleBackend *b=start();connect_peer();struct ble_gap_event event={.type=BLE_GAP_EVENT_PASSKEY_ACTION};event.passkey.conn_handle=41;event.passkey.params.action=BLE_SM_IOACT_DISP;
    sdk.conn_cb(&event,sdk.conn_arg);uint32_t expected;uint64_t uid;hal_unique_id(&uid);radio_ble_passkey(psk,uid,&expected);TEST_ASSERT_EQUAL(expected,sdk.passkey);
    sdk.peer.sec_state=(struct ble_gap_sec_state){1,0,16};event.type=BLE_GAP_EVENT_ENC_CHANGE;event.enc_change.conn_handle=41;
    sdk.conn_cb(&event,sdk.conn_arg);TEST_ASSERT_GREATER_THAN(0,sdk.terminated);TEST_ASSERT_EQUAL(0,b->generation);
}
static void test_tx_mtu_fragmentation_busy_ownership_and_exact_order(void)
{
    BleBackend *b=start();connect_peer();encrypted();subscribed();sdk.mtu=23;
    uint8_t bytes[512];for(unsigned i=0;i<sizeof bytes;i++)bytes[i]=(uint8_t)i;uint16_t sent=0,pending;
    TEST_ASSERT_EQUAL(ERR_OK,hal_radio_send(RADIO_BLE,b->generation,bytes,sizeof bytes,&sent));TEST_ASSERT_EQUAL(512,sent);
    sdk.notify_error=BLE_HS_ENOMEM;timer_event(NULL);TEST_ASSERT_EQUAL(ERR_OK,hal_radio_tx_pending(RADIO_BLE,b->generation,&pending));TEST_ASSERT_EQUAL(512,pending);TEST_ASSERT_EQUAL(sdk.allocations,sdk.frees);
    sdk.notify_error=0;sdk.alloc_fail=1;timer_event(NULL);TEST_ASSERT_EQUAL(0,sdk.length);
    sdk.alloc_fail=0;for(unsigned i=0;i<30;i++)timer_event(NULL);
    TEST_ASSERT_EQUAL(512,sdk.length);TEST_ASSERT_EQUAL_MEMORY(bytes,sdk.tx,sizeof bytes);TEST_ASSERT_EQUAL(sdk.allocations,sdk.frees);
    TEST_ASSERT_EQUAL(ERR_OK,hal_radio_tx_pending(RADIO_BLE,b->generation,&pending));TEST_ASSERT_EQUAL(0,pending);
}
static void test_rx_backpressure_refuses_whole_write_and_keeps_stream(void)
{
    start();connect_peer();encrypted();subscribed();
    TEST_ASSERT_EQUAL(0,write_bytes(244));TEST_ASSERT_EQUAL(0,write_bytes(244));TEST_ASSERT_EQUAL(0,write_bytes(244));
    TEST_ASSERT_EQUAL(BLE_ATT_ERR_INSUFFICIENT_RES,write_bytes(244));
    unsigned bytes=0;RadioEvent e;while(hal_radio_receive(&e)==ERR_OK)if(e.kind==RADIO_DATA)bytes+=e.length;
    TEST_ASSERT_EQUAL(732,bytes);TEST_ASSERT_EQUAL(0,write_bytes(244));
    sdk.mtu=23;TEST_ASSERT_EQUAL(BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN,write_bytes(21));
}
static void test_old_connection_and_operation_callbacks_cannot_touch_new_peer(void)
{
    BleBackend *b=start();connect_peer();encrypted();subscribed();uint32_t old_generation=b->generation;void *old=sdk.conn_arg;
    disconnect_peer();connect_peer();encrypted();subscribed();TEST_ASSERT_NOT_EQUAL(old_generation,b->generation);uint32_t generation=b->generation;
    struct ble_gap_event e={.type=BLE_GAP_EVENT_ENC_CHANGE};e.enc_change.conn_handle=41;e.enc_change.status=99;
    sdk.conn_cb(&e,old);TEST_ASSERT_EQUAL(generation,b->generation);TEST_ASSERT_EQUAL(0,sdk.terminated);
    void *old_operation=sdk.adv_arg;radio_ble_disable();hal_radio_enable(0);worker_round(b,&attempted);TEST_ASSERT_EQUAL(1,sdk.deinit);
    hal_radio_enable(1);TEST_ASSERT_EQUAL(ERR_OK,radio_ble_connect());worker_round(b,&attempted);on_sync();
    e.type=BLE_GAP_EVENT_CONNECT;e.connect.status=0;e.connect.conn_handle=41;gap_event(&e,old_operation);TEST_ASSERT_EQUAL(BLE_HS_CONN_HANDLE_NONE,b->connection);
}
static void test_repair_revocation_and_security_deadline_close_without_data(void)
{
    BleBackend *b=start();connect_peer();encrypted();subscribed();
    TEST_ASSERT_EQUAL(ERR_OK,radio_ble_key(NULL));TEST_ASSERT_EQUAL(BLE_ATT_ERR_INSUFFICIENT_AUTHEN,write_bytes(1));timer_event(NULL);TEST_ASSERT_GREATER_THAN(0,sdk.terminated);TEST_ASSERT_EQUAL(0,b->generation);
    disconnect_peer();unsigned before=sdk.adv;timer_event(NULL);TEST_ASSERT_EQUAL(before,sdk.adv);
    TEST_ASSERT_EQUAL(ERR_OK,radio_ble_key(psk));timer_event(NULL);connect_peer();sim_advance_us(15000001);timer_event(NULL);TEST_ASSERT_GREATER_THAN(1,sdk.terminated);
}
static void test_disable_race_wipes_true_entropy_and_quiesces_host_before_free(void)
{
    BleBackend *b=start();uint8_t bytes[32];sdk.entropy_cut=1;
    TEST_ASSERT_EQUAL(HAL_BUSY,radio_ble_random(bytes,sizeof bytes));for(unsigned i=0;i<sizeof bytes;i++)TEST_ASSERT_EQUAL(0,bytes[i]);
    worker_round(b,&attempted);TEST_ASSERT_EQUAL(1,sdk.stop);TEST_ASSERT_EQUAL(1,sdk.deinit);TEST_ASSERT_FALSE(b->timer_ready);TEST_ASSERT_FALSE(sdk.controller);
}
static void test_init_and_task_failures_do_not_publish_ready_or_leak_sdk(void)
{
    sdk.init_error=1;TEST_ASSERT_EQUAL(ERR_OK,radio_ble_connect());BleBackend *b=atomic_load(&backend);worker_round(b,&attempted);
    RadioStatus status;radio_core_link_status(RADIO_BLE,&status);TEST_ASSERT_EQUAL(RADIO_ERROR,status.state);TEST_ASSERT_FALSE(sdk.controller);TEST_ASSERT_EQUAL(0,sdk.adv);
    sdk.init_error=0;radio_ble_disable();hal_radio_enable(0);worker_round(b,&attempted);hal_radio_enable(1);
    TEST_ASSERT_EQUAL(ERR_OK,radio_ble_connect());sdk.timer_error=1;worker_round(b,&attempted);TEST_ASSERT_EQUAL(1,sdk.deinit);TEST_ASSERT_FALSE(sdk.controller);
}
static void test_reset_errors_operation_instead_of_restart_loop(void)
{
    BleBackend *b=start();connect_peer();encrypted();subscribed();ble_hs_cfg.reset_cb(7);worker_round(b,&attempted);worker_round(b,&attempted);
    TEST_ASSERT_EQUAL(1,sdk.init);TEST_ASSERT_EQUAL(1,sdk.deinit);RadioStatus status;radio_core_link_status(RADIO_BLE,&status);TEST_ASSERT_EQUAL(RADIO_ERROR,status.state);
}
static void test_failed_stop_retries_teardown_without_restarting_error_epoch(void)
{
    BleBackend *b=start();connect_peer();encrypted();subscribed();
    sdk.stop_error=1;ble_hs_cfg.reset_cb(7);worker_round(b,&attempted);
    TEST_ASSERT_EQUAL(1,sdk.init);TEST_ASSERT_EQUAL(0,sdk.deinit);
    TEST_ASSERT_TRUE(atomic_load(&b->running));TEST_ASSERT_TRUE(atomic_load(&b->fatal));
    uint8_t bytes[8];TEST_ASSERT_EQUAL(HAL_BUSY,radio_ble_random(bytes,sizeof bytes));
    sdk.stop_error=0;worker_round(b,&attempted);worker_round(b,&attempted);
    TEST_ASSERT_EQUAL(2,sdk.stop);TEST_ASSERT_EQUAL(1,sdk.deinit);TEST_ASSERT_EQUAL(1,sdk.init);
    RadioStatus status;radio_core_link_status(RADIO_BLE,&status);TEST_ASSERT_EQUAL(RADIO_ERROR,status.state);
}
int main(void)
{
    UNITY_BEGIN();RUN_TEST(test_no_default_passkey_unpaired_rf_has_entropy_but_no_advertising);
    RUN_TEST(test_encrypted_authenticated_subscription_before_core_attach_and_rx);RUN_TEST(test_smp_pin_derived_not_static_and_weak_encryption_refused);
    RUN_TEST(test_tx_mtu_fragmentation_busy_ownership_and_exact_order);RUN_TEST(test_rx_backpressure_refuses_whole_write_and_keeps_stream);
    RUN_TEST(test_old_connection_and_operation_callbacks_cannot_touch_new_peer);RUN_TEST(test_repair_revocation_and_security_deadline_close_without_data);
    RUN_TEST(test_disable_race_wipes_true_entropy_and_quiesces_host_before_free);RUN_TEST(test_init_and_task_failures_do_not_publish_ready_or_leak_sdk);
    RUN_TEST(test_reset_errors_operation_instead_of_restart_loop);
    RUN_TEST(test_failed_stop_retries_teardown_without_restarting_error_epoch);
    RUN_TEST(test_passkey_independent_hmac_golden_and_invalid_inputs);return UNITY_END();
}
