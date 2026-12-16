/** Actual ESP backend, deterministic SDK/task model. Not ISR/MCU timing proof. */
#include <setjmp.h>
#include <string.h>
#include "unity.h"
#ifndef PULSE_HAL_SOURCE
#define PULSE_HAL_SOURCE "../../platform/esp32s3/hal_pulse_esp32s3.c"
#endif
#include PULSE_HAL_SOURCE

typedef struct {
    unsigned used,active,rx; const void *payload;size_t bytes;
    uint32_t snapshot[ITEMS];void *arg;
    rmt_tx_event_callbacks_t tx_cb;rmt_rx_event_callbacks_t rx_cb;
} Channel;
static Channel channels[BOARD_ROW_COUNT];
static rmt_encoder_t copies[BOARD_ROW_COUNT];
static unsigned copy_count,notice_count,queue_full,delete_busy,encoder_busy,task_fail;
static unsigned rounds,lease_mask,releases,setup_fail;
static uint8_t inhibited;
static uint64_t now;
static HalCompletion notices[64];
static int task_token,queue_token;
static TaskFunction_t driver;
static jmp_buf pause_task;
static uint32_t input[ITEMS],output[ITEMS];
static Completion completion(unsigned id){return (Completion){(HalQueue *)&queue_token,(uint16_t)id};}
void setUp(void)
{
    memset(jobs,0,sizeof jobs);worker=NULL;guard=portMUX_INITIALIZER_UNLOCKED;
    memset(channels,0,sizeof channels);memset(copies,0,sizeof copies);
    copy_count=notice_count=queue_full=delete_busy=encoder_busy=task_fail=0;
    rounds=lease_mask=releases=setup_fail=0;inhibited=0;now=0;driver=NULL;
    memset(output,0,sizeof output);
    for(unsigned i=0;i<ITEMS;++i)input[i]=(i&1?0x80000000u:0)|(i+1);
}
void tearDown(void){}
uint64_t hal_time_us(void){return now;}
ErrorCode hal_safety_output_state(uint8_t *value){*value=inhibited;return ERR_OK;}
ErrorCode hal_pin_mode(RowId row,PinMode mode)
{TEST_ASSERT_LESS_THAN(BOARD_ROW_COUNT,row);TEST_ASSERT_EQUAL(PIN_INPUT,mode);return ERR_OK;}
ErrorCode platform_row_digital_claim(uint16_t rows)
{if(lease_mask&rows)return HAL_BUSY;lease_mask|=rows;return ERR_OK;}
void platform_row_digital_release(uint16_t rows)
{TEST_ASSERT_EQUAL(rows,lease_mask&rows);lease_mask&=~rows;++releases;}
BaseType_t xTaskCreatePinnedToCore(TaskFunction_t fn,const char *name,uint32_t stack,void *arg,UBaseType_t priority,TaskHandle_t *out,BaseType_t core)
{
    TEST_ASSERT_EQUAL_STRING("pulse",name);TEST_ASSERT_EQUAL(4096,stack);
    TEST_ASSERT_NULL(arg);TEST_ASSERT_EQUAL(4,priority);TEST_ASSERT_EQUAL(0,core);
    if(task_fail)return 0;
    driver=fn;*out=&task_token;return pdPASS;
}
void xTaskNotifyGive(TaskHandle_t handle){TEST_ASSERT_EQUAL_PTR(&task_token,handle);}
void vTaskNotifyGiveFromISR(TaskHandle_t handle,BaseType_t *woken)
{TEST_ASSERT_EQUAL_PTR(&task_token,handle);*woken=pdFALSE;}
uint32_t ulTaskNotifyTake(BaseType_t clear,TickType_t ticks)
{
    TEST_ASSERT_EQUAL(pdTRUE,clear);TEST_ASSERT_EQUAL(1,ticks);
    if(!--rounds)longjmp(pause_task,1);
    return 0;
}
static void run(unsigned count)
{TEST_ASSERT_NOT_NULL(driver);rounds=count;if(!setjmp(pause_task))driver(NULL);}
static esp_err_t new_channel(unsigned rx,rmt_channel_handle_t *out)
{
    if(setup_fail)return ESP_FAIL;
    for(unsigned i=0;i<BOARD_ROW_COUNT;++i)if(!channels[i].used){
        channels[i]=(Channel){.used=1,.rx=rx};*out=&channels[i];return ESP_OK;
    }
    return ESP_FAIL;
}
esp_err_t rmt_new_tx_channel(const rmt_tx_channel_config_t *c,rmt_channel_handle_t *out)
{TEST_ASSERT_EQUAL(10000000,c->resolution_hz);TEST_ASSERT_EQUAL(48,c->mem_block_symbols);TEST_ASSERT_EQUAL(1,c->trans_queue_depth);return new_channel(0,out);}
esp_err_t rmt_new_rx_channel(const rmt_rx_channel_config_t *c,rmt_channel_handle_t *out)
{TEST_ASSERT_EQUAL(10000000,c->resolution_hz);TEST_ASSERT_EQUAL(48,c->mem_block_symbols);return new_channel(1,out);}
esp_err_t rmt_enable(rmt_channel_handle_t c){TEST_ASSERT_NOT_NULL(c);return ESP_OK;}
esp_err_t rmt_disable(rmt_channel_handle_t c){((Channel *)c)->active=0;return ESP_OK;}
esp_err_t rmt_del_channel(rmt_channel_handle_t handle)
{
    Channel *c=handle;if(delete_busy)return ESP_FAIL;
    TEST_ASSERT_EQUAL(0,c->active);c->used=0;return ESP_OK;
}
esp_err_t rmt_new_copy_encoder(const rmt_copy_encoder_config_t *c,rmt_encoder_handle_t *out)
{(void)c;TEST_ASSERT_LESS_THAN(BOARD_ROW_COUNT,copy_count);*out=&copies[copy_count++];return ESP_OK;}
esp_err_t rmt_del_encoder(rmt_encoder_handle_t e)
{if(encoder_busy)return ESP_FAIL;return e->del?e->del(e):ESP_OK;}
esp_err_t rmt_encoder_reset(rmt_encoder_handle_t e){(void)e;return ESP_OK;}
esp_err_t rmt_tx_register_event_callbacks(rmt_channel_handle_t handle,const rmt_tx_event_callbacks_t *cb,void *arg)
{Channel *c=handle;c->tx_cb=*cb;c->arg=arg;return ESP_OK;}
esp_err_t rmt_rx_register_event_callbacks(rmt_channel_handle_t handle,const rmt_rx_event_callbacks_t *cb,void *arg)
{Channel *c=handle;c->rx_cb=*cb;c->arg=arg;return ESP_OK;}
esp_err_t rmt_transmit(rmt_channel_handle_t handle,rmt_encoder_handle_t e,const void *data,size_t bytes,const rmt_transmit_config_t *cfg)
{
    Channel *c=handle;TEST_ASSERT_NOT_NULL(e);TEST_ASSERT_EQUAL(0,c->rx);TEST_ASSERT_EQUAL(0,cfg->loop_count);
    TEST_ASSERT_LESS_OR_EQUAL(sizeof c->snapshot,bytes);c->payload=data;c->bytes=bytes;c->active=1;memcpy(c->snapshot,data,bytes);return ESP_OK;
}
esp_err_t rmt_receive(rmt_channel_handle_t handle,void *data,size_t bytes,const rmt_receive_config_t *cfg)
{
    Channel *c=handle;TEST_ASSERT_EQUAL(1,c->rx);TEST_ASSERT_EQUAL(WORDS*4,bytes);
    TEST_ASSERT_EQUAL(100,cfg->signal_range_min_ns);TEST_ASSERT_EQUAL(100000,cfg->signal_range_max_ns);
    c->payload=data;c->bytes=bytes;c->active=1;return ESP_OK;
}
ErrorCode hal_queue_send(HalQueue *q,const void *item)
{TEST_ASSERT_EQUAL_PTR(&queue_token,q);if(queue_full)return HAL_BUSY;TEST_ASSERT_LESS_THAN(64,notice_count);notices[notice_count++]=*(const HalCompletion *)item;return ERR_OK;}
static void sent(unsigned row)
{Channel *c=jobs[row].channel;TEST_ASSERT_NOT_NULL(c);TEST_ASSERT_EQUAL_MEMORY(c->snapshot,c->payload,c->bytes);c->tx_cb.on_trans_done(c,NULL,c->arg);}
static void received(unsigned row,unsigned n)
{Channel *c=jobs[row].channel;rmt_rx_done_event_data_t e={.num_symbols=n};TEST_ASSERT_NOT_NULL(c);c->rx_cb.on_recv_done(c,&e,c->arg);}
static ErrorCode send_row(unsigned row,unsigned id)
{return hal_pulse_send((RowId)row,input,ITEMS,completion(id));}
static ErrorCode receive_row(unsigned row,unsigned id)
{return hal_pulse_receive((RowId)row,output,ITEMS,100,1000,completion(id));}
static void test_storage_budget_and_all_row_descriptors(void)
{
    TEST_ASSERT_EQUAL(16,BOARD_ROW_COUNT);TEST_ASSERT_EQUAL(256,ITEMS);TEST_ASSERT_EQUAL(512,WORDS);
    TEST_ASSERT_EQUAL_PTR(jobs[0].items,jobs[0].words);
    TEST_ASSERT_EQUAL(1024,sizeof jobs[0].items);TEST_ASSERT_EQUAL(2048,sizeof jobs[0].words);
    TEST_ASSERT_EQUAL(16,sizeof jobs/sizeof jobs[0]);
    for(unsigned r=0;r<BOARD_ROW_COUNT;++r)TEST_ASSERT_EQUAL(ERR_OK,send_row(r,r+1));
    TEST_ASSERT_EQUAL(0xffff,lease_mask);
    for(unsigned r=0;r<BOARD_ROW_COUNT;++r)TEST_ASSERT_EQUAL(HAL_BUSY,receive_row(r,99));
}
static void test_full_tx_snapshot_then_full_rx_same_row(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,send_row(0,10));memset(input,0,sizeof input);run(1);
    Channel *c=jobs[0].channel;for(unsigned i=0;i<ITEMS;++i)TEST_ASSERT_EQUAL((i&1?0x80000000u:0)|(i+1),((const uint32_t *)c->payload)[i]);
    TEST_ASSERT_EQUAL(HAL_BUSY,receive_row(0,11));sent(0);run(1);TEST_ASSERT_EQUAL(1,notice_count);TEST_ASSERT_EQUAL(10,notices[0].operation_id);
    TEST_ASSERT_EQUAL(ERR_OK,receive_row(0,12));run(1);c=jobs[0].channel;
    for(unsigned i=0;i<WORDS;++i)((uint32_t *)c->payload)[i]=0x00018001u;
    received(0,WORDS);run(1);TEST_ASSERT_EQUAL(2,notice_count);TEST_ASSERT_EQUAL(ITEMS,notices[1].length);
    for(unsigned i=0;i<ITEMS;++i)TEST_ASSERT_EQUAL(i&1?1u:0x80000001u,output[i]);
    input[0]=0x80000025u;TEST_ASSERT_EQUAL(ERR_OK,send_row(0,13));run(1);sent(0);run(1);TEST_ASSERT_EQUAL(3,notice_count);
}
static void test_different_rows_never_alias(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,send_row(0,20));TEST_ASSERT_EQUAL(ERR_OK,receive_row(1,21));run(1);
    Channel *tx=jobs[0].channel,*rx=jobs[1].channel;TEST_ASSERT_NOT_EQUAL((uintptr_t)tx->payload,(uintptr_t)rx->payload);
    memset((void *)rx->payload,0xa5,rx->bytes);TEST_ASSERT_EQUAL_MEMORY(tx->snapshot,tx->payload,tx->bytes);
    sent(0);received(1,0);run(1);TEST_ASSERT_EQUAL(2,notice_count);TEST_ASSERT_EQUAL(0,lease_mask);
}
static void test_notice_backpressure_keeps_both_directions_busy(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,send_row(0,30));run(1);queue_full=1;sent(0);run(2);
    TEST_ASSERT_EQUAL(NOTICE,jobs[0].state);TEST_ASSERT_EQUAL(0,notice_count);TEST_ASSERT_EQUAL(HAL_BUSY,hal_pulse_quiescent(0));
    TEST_ASSERT_EQUAL(HAL_BUSY,receive_row(0,31));TEST_ASSERT_EQUAL(HAL_BUSY,send_row(0,32));
    queue_full=0;run(1);TEST_ASSERT_EQUAL(ERR_OK,hal_pulse_quiescent(0));TEST_ASSERT_EQUAL(30,notices[0].operation_id);TEST_ASSERT_EQUAL(ERR_OK,receive_row(0,33));
}
static void test_cancel_and_incomplete_channel_or_encoder_cleanup(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,send_row(0,40));run(1);delete_busy=1;TEST_ASSERT_EQUAL(ERR_OK,hal_pulse_cancel(0,40));run(2);
    TEST_ASSERT_EQUAL(FINISHING,jobs[0].state);TEST_ASSERT_EQUAL(0,notice_count);TEST_ASSERT_EQUAL(1,lease_mask);
    TEST_ASSERT_EQUAL(HAL_BUSY,receive_row(0,41));delete_busy=0;encoder_busy=1;run(1);
    TEST_ASSERT_EQUAL(FINISHING,jobs[0].state);TEST_ASSERT_EQUAL(1,lease_mask);TEST_ASSERT_EQUAL(HAL_BUSY,receive_row(0,42));
    encoder_busy=0;run(1);TEST_ASSERT_EQUAL(1,notice_count);TEST_ASSERT_EQUAL(HAL_TIMEOUT,notices[0].status);TEST_ASSERT_EQUAL(40,notices[0].operation_id);
    TEST_ASSERT_EQUAL(ERR_OK,receive_row(0,43));run(1);TEST_ASSERT_EQUAL(ERR_OK,hal_pulse_cancel(0,43));run(1);TEST_ASSERT_EQUAL(43,notices[1].operation_id);TEST_ASSERT_EQUAL(HAL_TIMEOUT,notices[1].status);
}
static void test_timeout_and_late_irq_do_not_release_notice_early(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,receive_row(0,50));run(1);Channel *c=jobs[0].channel;delete_busy=1;now=1001;run(1);
    received(0,WORDS);run(1);TEST_ASSERT_EQUAL(FINISHING,jobs[0].state);TEST_ASSERT_EQUAL(0,notice_count);TEST_ASSERT_EQUAL(HAL_BUSY,send_row(0,51));
    delete_busy=0;queue_full=1;run(1);TEST_ASSERT_EQUAL(NOTICE,jobs[0].state);TEST_ASSERT_EQUAL(0,notice_count);
    c->rx_cb.on_recv_done(c,&(rmt_rx_done_event_data_t){WORDS},c->arg);run(1);queue_full=0;run(1);
    TEST_ASSERT_EQUAL(1,notice_count);TEST_ASSERT_EQUAL(HAL_TIMEOUT,notices[0].status);TEST_ASSERT_EQUAL(0,notices[0].length);TEST_ASSERT_EQUAL(ERR_OK,send_row(0,52));
}
static void test_setup_failure_cancel_queued_and_safety_keep_existing_statuses(void)
{
    task_fail=1;TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,send_row(0,60));task_fail=0;
    setup_fail=1;TEST_ASSERT_EQUAL(ERR_OK,receive_row(0,61));run(1);TEST_ASSERT_EQUAL(HAL_IO,notices[0].status);TEST_ASSERT_EQUAL(0,lease_mask);setup_fail=0;
    TEST_ASSERT_EQUAL(ERR_OK,send_row(0,62));TEST_ASSERT_EQUAL(ERR_OK,hal_pulse_cancel(0,62));run(1);TEST_ASSERT_EQUAL(HAL_TIMEOUT,notices[1].status);
    inhibited=1;TEST_ASSERT_EQUAL(ERR_OK,send_row(0,63));run(1);TEST_ASSERT_EQUAL(SAF_OVERCURRENT,notices[2].status);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,hal_pulse_send(0,input,ITEMS+1,completion(64)));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,hal_pulse_receive(0,output,ITEMS+1,100,1000,completion(65)));
}
int main(void)
{
    UNITY_BEGIN();RUN_TEST(test_storage_budget_and_all_row_descriptors);
    RUN_TEST(test_full_tx_snapshot_then_full_rx_same_row);RUN_TEST(test_different_rows_never_alias);
    RUN_TEST(test_notice_backpressure_keeps_both_directions_busy);RUN_TEST(test_cancel_and_incomplete_channel_or_encoder_cleanup);
    RUN_TEST(test_timeout_and_late_irq_do_not_release_notice_early);RUN_TEST(test_setup_failure_cancel_queued_and_safety_keep_existing_statuses);
    return UNITY_END();
}
