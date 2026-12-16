/** IO-04/HAL-06: one platform worker owns channel lifetime. IRQs only
 * latch completion metadata; no timer APIs, buffer copies or deletion in ISR.
 * Timeout/cancel disables and deletes hardware before publishing completion. */
#include <string.h>
#include "driver/rmt_rx.h"
#include "driver/rmt_tx.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "board.h"
#include "error_codes.h"
#include "hal_platform_services.h"
#include "hal_pulse.h"
#include "hal_pin.h"
#include "hal_system.h"
#include "pulse_symbols.h"
#include "row_gpio_esp32s3.h"
#define ITEMS 256u
#define WORDS 512u
#define RMT_HZ 10000000u
#define RX_MAX_IDLE_NS 3276700u
typedef enum { IDLE, PREPARING, QUEUED, RUNNING, FINISHING, NOTICE } State;
typedef struct {
    rmt_encoder_t base;rmt_encoder_handle_t copy;PulseStreamEncoder stream;
} PulseEncoder;
typedef struct {
    State state;uint8_t rx,cancel,irq_done,gpio_owned;uint16_t count,length;
    uint32_t idle_us,timeout_us;uint64_t deadline;
    ErrorCode status;Completion done;uint32_t *target;
    rmt_channel_handle_t channel;rmt_encoder_handle_t encoder;PulseEncoder tx;
    /* DEC-MEM-RMT-20261216: one direction per row until cleanup AND notice.
       No storage is shared between rows. prepare() admits only IDLE jobs;
       FINISHING/NOTICE keep both views unavailable to the next operation. */
    union { uint32_t items[ITEMS]; uint32_t words[WORDS]; };
} PulseJob;
_Static_assert(WORDS >= ITEMS, "RX storage must also hold the full TX sequence");
static PulseJob jobs[BOARD_ROW_COUNT];
static portMUX_TYPE guard=portMUX_INITIALIZER_UNLOCKED;
static TaskHandle_t worker;
typedef struct {rmt_encoder_handle_t copy;rmt_channel_handle_t channel;} CopySink;
static uint8_t copy_word(void *arg,const uint32_t *word)
{
    CopySink *sink=arg;rmt_encode_state_t state=RMT_ENCODING_RESET;
    (void)sink->copy->encode(sink->copy,sink->channel,word,4,&state);
    return ((state&RMT_ENCODING_COMPLETE)?PULSE_SINK_CONSUMED:0)|
           ((state&RMT_ENCODING_MEM_FULL)?PULSE_SINK_FULL:0);
}
/* The tested portable encoder retains one symbol across hardware refills. */
static size_t encode(rmt_encoder_t *base,rmt_channel_handle_t channel,const void *data,
                     size_t size,rmt_encode_state_t *state)
{
    PulseEncoder *e=(PulseEncoder *)base;CopySink sink={e->copy,channel};uint8_t complete,full;
    uint32_t written=pulse_stream_encode(&e->stream,data,(uint16_t)(size/4),copy_word,&sink,&complete,&full);
    *state=(complete?RMT_ENCODING_COMPLETE:0)|(full?RMT_ENCODING_MEM_FULL:0);return written;
}
static esp_err_t reset_encoder(rmt_encoder_t *base)
{
    PulseEncoder *e=(PulseEncoder *)base;e->stream=(PulseStreamEncoder){0};
    return rmt_encoder_reset(e->copy);
}
static esp_err_t delete_encoder(rmt_encoder_t *base)
{
    PulseEncoder *e=(PulseEncoder *)base;esp_err_t err=rmt_del_encoder(e->copy);
    if(err==ESP_OK)e->copy=NULL;
    return err; /* Embedded encoder itself is static. */
}
static bool on_sent(rmt_channel_handle_t ch,const rmt_tx_done_event_data_t *e,void *arg)
{
    (void)ch;(void)e;PulseJob *job=arg;
    portENTER_CRITICAL_ISR(&guard);
    if(job->state==RUNNING) {job->irq_done=1;job->length=0;}
    portEXIT_CRITICAL_ISR(&guard);
    BaseType_t woken=pdFALSE;vTaskNotifyGiveFromISR(worker,&woken);return woken==pdTRUE;
}
static bool on_received(rmt_channel_handle_t ch,const rmt_rx_done_event_data_t *e,void *arg)
{
    (void)ch;PulseJob *job=arg;
    portENTER_CRITICAL_ISR(&guard);
    if(job->state==RUNNING) {job->irq_done=1;job->length=(uint16_t)e->num_symbols;}
    portEXIT_CRITICAL_ISR(&guard);
    BaseType_t woken=pdFALSE;vTaskNotifyGiveFromISR(worker,&woken);return woken==pdTRUE;
}
static ErrorCode free_channel(PulseJob *job)
{
    if(job->channel) {
        (void)rmt_disable(job->channel);
        if(rmt_del_channel(job->channel)!=ESP_OK)return HAL_BUSY;
        job->channel=NULL;
    }
    if(job->encoder) {if(rmt_del_encoder(job->encoder)!=ESP_OK)return HAL_BUSY;job->encoder=NULL;}
    return ERR_OK;
}
static ErrorCode start_channel(RowId row,PulseJob *job)
{
    if(job->rx) {
        rmt_rx_channel_config_t cfg={.gpio_num=board_rows[row].mcu_pin,
            .clk_src=RMT_CLK_SRC_DEFAULT,.resolution_hz=RMT_HZ,.mem_block_symbols=48};
        rmt_rx_event_callbacks_t cbs={.on_recv_done=on_received};
        if(rmt_new_rx_channel(&cfg,&job->channel)!=ESP_OK ||
           rmt_rx_register_event_callbacks(job->channel,&cbs,job)!=ESP_OK ||
           rmt_enable(job->channel)!=ESP_OK)return HAL_IO;
        uint64_t ns=(uint64_t)job->idle_us*1000u;
        rmt_receive_config_t rx={.signal_range_min_ns=100,
            .signal_range_max_ns=ns>RX_MAX_IDLE_NS?RX_MAX_IDLE_NS:(uint32_t)ns};
        return rmt_receive(job->channel,job->words,sizeof job->words,&rx)==ESP_OK?ERR_OK:HAL_IO;
    }
    uint8_t inhibited=1;(void)hal_safety_output_state(&inhibited);
    if(inhibited)return SAF_OVERCURRENT;
    uint8_t nonzero=0;
    for(unsigned i=0;i<job->count;++i)if(job->items[i]&0x7fffffffu)nonzero=1;
    if(!nonzero)return HAL_INVALID_PARAM;
    rmt_tx_channel_config_t cfg={.gpio_num=board_rows[row].mcu_pin,.clk_src=RMT_CLK_SRC_DEFAULT,
        .resolution_hz=RMT_HZ,.mem_block_symbols=48,.trans_queue_depth=1};
    rmt_copy_encoder_config_t enc={};rmt_tx_event_callbacks_t cbs={.on_trans_done=on_sent};
    if(rmt_new_tx_channel(&cfg,&job->channel)!=ESP_OK)return HAL_IO;
    memset(&job->tx,0,sizeof job->tx);
    if(rmt_new_copy_encoder(&enc,&job->tx.copy)!=ESP_OK)return HAL_IO;
    job->tx.base=(rmt_encoder_t){.encode=encode,.reset=reset_encoder,.del=delete_encoder};
    job->encoder=&job->tx.base;
    if(rmt_tx_register_event_callbacks(job->channel,&cbs,job)!=ESP_OK || rmt_enable(job->channel)!=ESP_OK)return HAL_IO;
    (void)hal_safety_output_state(&inhibited);if(inhibited)return SAF_OVERCURRENT;
    portENTER_CRITICAL(&guard);uint8_t cancel=job->cancel;portEXIT_CRITICAL(&guard);
    if(cancel)return HAL_TIMEOUT;
    rmt_transmit_config_t tx={.loop_count=0};
    return rmt_transmit(job->channel,job->encoder,job->items,(size_t)job->count*4,&tx)==ESP_OK?ERR_OK:HAL_IO;
}
static void finish(RowId row,PulseJob *job,ErrorCode status)
{
    portENTER_CRITICAL(&guard);job->state=FINISHING;job->status=status;uint16_t words=job->length;portEXIT_CRITICAL(&guard);
    (void)hal_pin_mode(row,PIN_INPUT);
    /* Retain handles, staging and the busy barrier if the driver cannot yet
       confirm cleanup. Never publish a false hardware-cancellation notice. */
    if(free_channel(job)!=ERR_OK)return;
    (void)hal_pin_mode(row,PIN_INPUT);
    if(job->gpio_owned){platform_row_digital_release((uint16_t)(1u<<row));job->gpio_owned=0;}
    uint16_t length=0;
    if(status==ERR_OK && job->rx)length=pulse_words_to_items(job->words,words,job->target,job->count);
    portENTER_CRITICAL(&guard);
    if(job->cancel) {status=HAL_TIMEOUT;length=0;}
    job->status=status;job->length=length;job->state=NOTICE;portEXIT_CRITICAL(&guard);
}
static void task(void *unused)
{
    (void)unused;
    for(;;) {
        for(unsigned row=0;row<BOARD_ROW_COUNT;++row) {
            PulseJob *job=&jobs[row];
            portENTER_CRITICAL(&guard);State state=job->state;uint8_t cancel=job->cancel;
            if(state==QUEUED) {job->state=RUNNING;job->deadline=job->timeout_us?hal_time_us()+job->timeout_us:0;}
            uint8_t done=job->irq_done;uint64_t deadline=job->deadline;portEXIT_CRITICAL(&guard);
            if(state==QUEUED) {
                ErrorCode err=cancel?HAL_TIMEOUT:start_channel((RowId)row,job);
                if(err!=ERR_OK)finish((RowId)row,job,err);
            } else if(state==FINISHING)finish((RowId)row,job,job->status);
            else if(state==RUNNING) {
                uint8_t inhibited=0;if(!job->rx)(void)hal_safety_output_state(&inhibited);
                if(cancel || inhibited || (deadline && (int64_t)(hal_time_us()-deadline)>=0))
                    finish((RowId)row,job,inhibited?SAF_OVERCURRENT:HAL_TIMEOUT);
                else if(done)finish((RowId)row,job,ERR_OK);
            }
            /* Nonblocking queue send while holding the metadata guard prevents
               a new call from racing the posted completion/IDLE handoff. */
            portENTER_CRITICAL(&guard);
            if(job->state==NOTICE) {
                HalCompletion c={job->done.operation_id,job->cancel?HAL_TIMEOUT:job->status,job->cancel?0:job->length};
                if(!job->done.queue || hal_queue_send(job->done.queue,&c)==ERR_OK)job->state=IDLE;
            }
            portEXIT_CRITICAL(&guard);
        }
        (void)ulTaskNotifyTake(pdTRUE,1);
    }
}
static ErrorCode prepare(RowId row,uint8_t rx,uint16_t count,uint32_t idle,uint32_t timeout,
                         Completion done,PulseJob **out)
{
    if(row>=BOARD_ROW_COUNT)return HAL_UNKNOWN_ID;
    if(!worker && xTaskCreatePinnedToCore(task,"pulse",4096,NULL,tskIDLE_PRIORITY+4,&worker,0)!=pdPASS)
        return SYS_OUT_OF_MEMORY;
    portENTER_CRITICAL(&guard);PulseJob *job=&jobs[row];
    if(job->state!=IDLE) {portEXIT_CRITICAL(&guard);return HAL_BUSY;}
    ErrorCode claim=platform_row_digital_claim((uint16_t)(1u<<row));
    if(claim!=ERR_OK){portEXIT_CRITICAL(&guard);return claim;}
    job->gpio_owned=1;job->state=PREPARING;job->rx=rx;job->cancel=job->irq_done=0;job->length=0;
    job->count=count;job->idle_us=idle;job->timeout_us=timeout;job->deadline=0;job->done=done;
    portEXIT_CRITICAL(&guard);*out=job;return ERR_OK;
}
ErrorCode hal_pulse_send(RowId row,const uint32_t *items,uint16_t count,Completion done)
{
    if(!items || !count || count>ITEMS)return HAL_INVALID_PARAM;
    PulseJob *job;ErrorCode err=prepare(row,0,count,0,0,done,&job);if(err!=ERR_OK)return err;
    memcpy(job->items,items,(size_t)count*4);
    portENTER_CRITICAL(&guard);job->state=QUEUED;portEXIT_CRITICAL(&guard);if(worker)xTaskNotifyGive(worker);return ERR_OK;
}
ErrorCode hal_pulse_receive(RowId row,uint32_t *buffer,uint16_t max,uint32_t idle,uint32_t timeout,Completion done)
{
    if(!buffer || !max || max>ITEMS || !idle || !timeout)return HAL_INVALID_PARAM;
    PulseJob *job;ErrorCode err=prepare(row,1,max,idle,timeout,done,&job);if(err!=ERR_OK)return err;
    job->target=buffer;portENTER_CRITICAL(&guard);job->state=QUEUED;portEXIT_CRITICAL(&guard);if(worker)xTaskNotifyGive(worker);return ERR_OK;
}
ErrorCode hal_pulse_cancel(RowId row,uint16_t id)
{
    if(row>=BOARD_ROW_COUNT)return HAL_UNKNOWN_ID;
    portENTER_CRITICAL(&guard);PulseJob *job=&jobs[row];
    if(job->state!=IDLE && (!id || id==job->done.operation_id))job->cancel=1;
    portEXIT_CRITICAL(&guard);if(worker)xTaskNotifyGive(worker);return ERR_OK;
}
ErrorCode hal_pulse_quiescent(RowId row)
{
    if(row>=BOARD_ROW_COUNT)return HAL_UNKNOWN_ID;
    portENTER_CRITICAL(&guard);uint8_t busy=jobs[row].state!=IDLE;portEXIT_CRITICAL(&guard);
    return busy?HAL_BUSY:ERR_OK;
}
