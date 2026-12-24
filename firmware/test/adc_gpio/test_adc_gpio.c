/** Actual target sources with modeled SDK effects and deterministic interleavings. */
#include "sdk.h"
#include "unity.h"
#include "board.h"
#include "error_codes.h"
#include "hal_analog.h"
#include "hal_sampler.h"
#include "hal_pwm_capture.h"
#include "hal_system.h"
#include "sampler_backend.h"
#include "row_gpio_esp32s3.h"
#include "decisions.h"
static gpio_io_config_t pins[64];static uint8_t levels[64],inhibited;
static unsigned config_calls,adc_configs,adc_reads,new_unit_fail,gpio_fail,channel_fail;
static unsigned dma_config_fail,dma_start_fail,dma_stop_fail,dma_delete_fail,dma_live,dma_running;
static esp_err_t read_error;static uint8_t dma_channel;static uint64_t now;
static void (*read_hook)(void),(*config_hook)(void),(*gpio_hook)(void),(*level_hook)(void);
static unsigned notices,task_create_fail;static HalCompletion notice;
static void analog_pin(int unit,int channel)
{
    for(unsigned row=0;row<BOARD_ROW_COUNT;row++)if(board_rows[row].adc_unit==(unsigned)unit+1&&board_rows[row].adc_channel==channel) {
        gpio_io_config_t *p=&pins[board_rows[row].mcu_pin];p->ie=p->oe=p->pu=p->pd=0;p->fun_sel=PIN_FUNC_GPIO;return;
    }
    TEST_FAIL_MESSAGE("unknown channel");
}
esp_err_t gpio_config(const gpio_config_t *c)
{
    config_calls++;if(gpio_fail){gpio_fail--;return ESP_FAIL;}
    for(unsigned pin=0;pin<64;pin++)if(c->pin_bit_mask&(UINT64_C(1)<<pin)) {
        pins[pin].ie=!!(c->mode&1);pins[pin].oe=!!(c->mode&2);pins[pin].pu=!!c->pull_up_en;
        pins[pin].pd=!!c->pull_down_en;pins[pin].fun_sel=PIN_FUNC_GPIO;pins[pin].oe_ctrl_by_periph=pins[pin].od=0;
    }
    if(gpio_hook){void (*hook)(void)=gpio_hook;gpio_hook=NULL;hook();}return ESP_OK;
}
esp_err_t gpio_set_direction(gpio_num_t pin,gpio_mode_t mode)
{pins[pin].ie=!!(mode&1);pins[pin].oe=!!(mode&2);return ESP_OK;}
esp_err_t gpio_set_level(gpio_num_t pin,uint32_t level){levels[pin]=!!level;return ESP_OK;}
int gpio_get_level(gpio_num_t pin){if(level_hook){void (*hook)(void)=level_hook;level_hook=NULL;hook();}return pins[pin].ie?levels[pin]:0;}
esp_err_t gpio_get_io_config(gpio_num_t pin,gpio_io_config_t *out){*out=pins[pin];return ESP_OK;}
esp_err_t adc_oneshot_new_unit(const adc_oneshot_unit_init_cfg_t *cfg,adc_oneshot_unit_handle_t *out)
{if(new_unit_fail){new_unit_fail--;return ESP_FAIL;}*out=(void *)(uintptr_t)(cfg->unit_id+1);return ESP_OK;}
esp_err_t adc_oneshot_del_unit(adc_oneshot_unit_handle_t h){(void)h;return ESP_OK;}
esp_err_t adc_oneshot_config_channel(adc_oneshot_unit_handle_t h,int channel,const adc_oneshot_chan_cfg_t *cfg)
{(void)cfg;adc_configs++;analog_pin((int)(uintptr_t)h-1,channel);return channel_fail?(channel_fail--,ESP_FAIL):ESP_OK;}
esp_err_t adc_oneshot_read(adc_oneshot_unit_handle_t h,int channel,int *raw)
{(void)h;(void)channel;adc_reads++;if(read_hook){void (*hook)(void)=read_hook;read_hook=NULL;hook();}*raw=1000;return read_error;}
esp_err_t adc_cali_create_scheme_curve_fitting(const adc_cali_curve_fitting_config_t *cfg,adc_cali_handle_t *out)
{*out=(void *)(uintptr_t)(cfg->unit_id+1);return ESP_OK;}
esp_err_t adc_cali_raw_to_voltage(adc_cali_handle_t h,int raw,int *mv){(void)h;*mv=raw;return ESP_OK;}
esp_err_t adc_continuous_new_handle(const adc_continuous_handle_cfg_t *cfg,adc_continuous_handle_t *out)
{(void)cfg;TEST_ASSERT_EQUAL(0,dma_live);dma_live=1;*out=(void *)3;return ESP_OK;}
esp_err_t adc_continuous_config(adc_continuous_handle_t h,const adc_continuous_config_t *cfg)
{(void)h;dma_channel=cfg->adc_pattern->channel;analog_pin(0,dma_channel);if(config_hook){void (*hook)(void)=config_hook;config_hook=NULL;hook();}return dma_config_fail?(dma_config_fail--,ESP_FAIL):ESP_OK;}
esp_err_t adc_continuous_register_event_callbacks(adc_continuous_handle_t h,const adc_continuous_evt_cbs_t *cb,void *arg)
{(void)h;(void)cb;(void)arg;return ESP_OK;}
esp_err_t adc_continuous_start(adc_continuous_handle_t h)
{(void)h;if(dma_start_fail){dma_start_fail--;return ESP_FAIL;}dma_running=1;return ESP_OK;}
esp_err_t adc_continuous_stop(adc_continuous_handle_t h)
{(void)h;if(dma_stop_fail){dma_stop_fail--;return ESP_FAIL;}dma_running=0;return ESP_OK;}
esp_err_t adc_continuous_deinit(adc_continuous_handle_t h)
{(void)h;if(dma_delete_fail){dma_delete_fail--;return ESP_FAIL;}TEST_ASSERT_EQUAL(0,dma_running);dma_live=0;return ESP_OK;}
esp_err_t adc_continuous_read(adc_continuous_handle_t h,uint8_t *bytes,uint32_t max,uint32_t *count,uint32_t wait)
{(void)h;(void)wait;unsigned n=max/4;if(n>8)n=8;adc_digi_output_data_t *out=(void *)bytes;for(unsigned i=0;i<n;i++){out[i].val=0;out[i].type2.data=1000;out[i].type2.channel=dma_channel;}*count=n*4;return ESP_OK;}
esp_err_t sdm_new_channel(const sdm_config_t *c,sdm_channel_handle_t *h){(void)c;*h=(void *)4;return ESP_OK;}
esp_err_t sdm_channel_set_pulse_density(sdm_channel_handle_t h,int8_t d){(void)h;(void)d;return ESP_OK;}
esp_err_t sdm_channel_enable(sdm_channel_handle_t h){(void)h;return ESP_OK;}
static unsigned ledc_stop_fail,ledc_pause_fail,ledc_channel_fail,cap_delete_fail;
static uint8_t ledc_gpio[4];static uint32_t ledc_hz[4];
esp_err_t ledc_timer_config(const ledc_timer_config_t *cfg){ledc_hz[cfg->timer_num]=cfg->freq_hz;return ESP_OK;}
esp_err_t ledc_channel_config(const ledc_channel_config_t *cfg)
{ledc_gpio[cfg->channel]=(uint8_t)cfg->gpio_num;pins[cfg->gpio_num].oe=pins[cfg->gpio_num].oe_ctrl_by_periph=1;return ledc_channel_fail?(ledc_channel_fail--,ESP_FAIL):ESP_OK;}
esp_err_t ledc_stop(int mode,ledc_channel_t channel,uint32_t level)
{(void)mode;if(ledc_stop_fail){ledc_stop_fail--;return ESP_FAIL;}levels[ledc_gpio[channel]]=(uint8_t)level;return ESP_OK;}
esp_err_t ledc_timer_pause(int mode,ledc_timer_t timer){(void)mode;(void)timer;return ledc_pause_fail?(ledc_pause_fail--,ESP_FAIL):ESP_OK;}
uint32_t ledc_get_freq(int mode,ledc_timer_t timer){(void)mode;return ledc_hz[timer];}
int64_t esp_timer_get_time(void){return (int64_t)now;}
esp_err_t mcpwm_new_capture_timer(const mcpwm_capture_timer_config_t *cfg,mcpwm_cap_timer_handle_t *out){(void)cfg;*out=(void *)5;return ESP_OK;}
esp_err_t mcpwm_new_capture_channel(mcpwm_cap_timer_handle_t t,const mcpwm_capture_channel_config_t *cfg,mcpwm_cap_channel_handle_t *out){(void)t;pins[cfg->gpio_num].ie=1;*out=(void *)6;return ESP_OK;}
esp_err_t mcpwm_capture_timer_get_resolution(mcpwm_cap_timer_handle_t t,uint32_t *out){(void)t;*out=1000000;return ESP_OK;}
esp_err_t mcpwm_capture_channel_register_event_callbacks(mcpwm_cap_channel_handle_t h,const mcpwm_capture_event_callbacks_t *cb,void *arg){(void)h;(void)cb;(void)arg;return ESP_OK;}
esp_err_t mcpwm_capture_channel_enable(mcpwm_cap_channel_handle_t h){(void)h;return ESP_OK;}
esp_err_t mcpwm_capture_channel_disable(mcpwm_cap_channel_handle_t h){(void)h;return ESP_OK;}
esp_err_t mcpwm_del_capture_channel(mcpwm_cap_channel_handle_t h){(void)h;return cap_delete_fail?(cap_delete_fail--,ESP_FAIL):ESP_OK;}
esp_err_t mcpwm_capture_timer_enable(mcpwm_cap_timer_handle_t t){(void)t;return ESP_OK;}
esp_err_t mcpwm_capture_timer_disable(mcpwm_cap_timer_handle_t t){(void)t;return ESP_OK;}
esp_err_t mcpwm_capture_timer_start(mcpwm_cap_timer_handle_t t){(void)t;return ESP_OK;}
esp_err_t mcpwm_capture_timer_stop(mcpwm_cap_timer_handle_t t){(void)t;return ESP_OK;}
esp_err_t mcpwm_del_capture_timer(mcpwm_cap_timer_handle_t t){(void)t;return ESP_OK;}
static struct {unsigned size,full;uint8_t bytes[64];} queue;
QueueHandle_t xQueueCreate(unsigned n,unsigned size){(void)n;TEST_ASSERT_LESS_OR_EQUAL(64,size);queue.size=size;queue.full=0;return &queue;}
int xQueueSend(QueueHandle_t q,const void *data,unsigned ticks){(void)q;(void)ticks;if(queue.full)return 0;memcpy(queue.bytes,data,queue.size);queue.full=1;return pdTRUE;}
static jmp_buf worker_exit;static uint8_t worker_active;static unsigned iterations,limit;
int xQueueReceive(QueueHandle_t q,void *data,unsigned ticks)
{(void)q;(void)ticks;if(!queue.full){if(worker_active)longjmp(worker_exit,1);return 0;}memcpy(data,queue.bytes,queue.size);queue.full=0;return pdTRUE;}
static struct {const char *name;void (*fn)(void *);} tasks[4];static unsigned task_count;
int xTaskCreatePinnedToCore(void (*fn)(void *),const char *name,unsigned stack,void *arg,unsigned priority,TaskHandle_t *out,unsigned core)
{(void)stack;(void)arg;(void)priority;(void)core;if(task_create_fail){task_create_fail--;return 0;}TEST_ASSERT_LESS_THAN(4,task_count);tasks[task_count].name=name;tasks[task_count].fn=fn;if(out)*out=&tasks[task_count];task_count++;return pdPASS;}
unsigned ulTaskNotifyTake(int clear,unsigned ticks)
{(void)clear;now+=(uint64_t)ticks*1000;if(worker_active&&iterations++>=limit)longjmp(worker_exit,1);return 1;}
void xTaskNotifyGive(TaskHandle_t t){(void)t;}
void vTaskDelay(unsigned ticks){now+=(uint64_t)ticks*1000;}
static void run_worker(const char *name,unsigned turns)
{
    void (*fn)(void *)=NULL;for(unsigned i=0;i<task_count;i++)if(!strcmp(tasks[i].name,name))fn=tasks[i].fn;
    TEST_ASSERT_NOT_NULL(fn);iterations=0;limit=turns;worker_active=1;
    if(!setjmp(worker_exit))fn(NULL);worker_active=0;
}
uint64_t hal_time_us(void){return now;}
ErrorCode hal_safety_output_state(uint8_t *value){*value=inhibited;return ERR_OK;}
ErrorCode platform_safety_vport_write(uint8_t pin,uint8_t level){levels[pin]=level;return ERR_OK;}
ErrorCode hal_queue_send(HalQueue *q,const void *item){(void)q;notice=*(const HalCompletion *)item;notices++;return ERR_OK;}
#if defined(SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM) && SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM
/* This executable models SDK/HAL boundaries itself; do not pull the SIM HAL
 * merely to reserve persistent storage for the actual ESP sampler source. */
static uint16_t test_fifo_storage[8192];
ErrorCode hal_big_static_alloc(uint32_t size,void **slot)
{if(size!=sizeof test_fifo_storage||!slot)return HAL_INVALID_PARAM;*slot=test_fifo_storage;return ERR_OK;}
static uint8_t test_digital_source;static unsigned digital_remaining,digital_value;
static void (*after_critical)(void);
void sdk_sampler_after_critical(void)
{if(after_critical){void (*hook)(void)=after_critical;after_critical=NULL;hook();}}
#endif
ErrorCode sampler_digital_start(uint16_t rows,uint32_t rate)
{
 (void)rows;(void)rate;
#if defined(SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM) && SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM
 if(test_digital_source)return ERR_OK;
#endif
 return HAL_NOT_SUPPORTED;
}
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
ErrorCode sampler_digital_start_with_workspace(uint16_t rows,uint32_t rate,const HalSamplerWorkspace *workspace)
{(void)workspace;return sampler_digital_start(rows,rate);}
#endif
ErrorCode sampler_digital_stop(void){return ERR_OK;}
ErrorCode sampler_digital_read(uint16_t *out,uint16_t max,uint16_t *count)
{
 (void)out;(void)max;*count=0;
#if defined(SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM) && SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM
 if(test_digital_source&&digital_remaining) {
  unsigned n=digital_remaining<max?digital_remaining:max;
  for(unsigned i=0;i<n;++i)out[i]=(uint16_t)digital_value++;
  digital_remaining-=n;*count=(uint16_t)n;return ERR_OK;
 }
#endif
 return HAL_BUSY;
}
void setUp(void)
{
#if defined(SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM) && SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM
    after_critical=NULL;test_digital_source=0;digital_remaining=digital_value=0;
    TEST_ASSERT_EQUAL(ERR_OK,hal_sampler_storage_init());
#endif
    inhibited=0;read_error=ESP_OK;new_unit_fail=gpio_fail=channel_fail=0;
    dma_config_fail=dma_start_fail=dma_stop_fail=dma_delete_fail=0;
    read_hook=config_hook=gpio_hook=level_hook=NULL;notices=0;worker_active=0;
    ledc_stop_fail=ledc_pause_fail=ledc_channel_fail=cap_delete_fail=task_create_fail=0;
    for(unsigned row=0;row<BOARD_ROW_COUNT;row++){TEST_ASSERT_EQUAL(ERR_OK,hal_pin_mode(row,PIN_INPUT));levels[board_rows[row].mcu_pin]=1;}
    config_calls=adc_configs=adc_reads=0;
}
void tearDown(void)
{
    TEST_ASSERT_EQUAL(0,dma_live);TEST_ASSERT_EQUAL(0,dma_running);
    inhibited=0;read_error=ESP_OK;new_unit_fail=gpio_fail=channel_fail=0;
    for(unsigned row=0;row<BOARD_ROW_COUNT;row++)TEST_ASSERT_EQUAL(ERR_OK,hal_pin_mode(row,PIN_INPUT));
    uint16_t mv;TEST_ASSERT_EQUAL(ERR_OK,hal_analog_read(4,&mv));
}
static void test_unit_failure_restores_input_and_releases_all_claims(void)
{new_unit_fail=1;uint16_t mv=77;TEST_ASSERT_EQUAL(HAL_IO,hal_analog_read(4,&mv));TEST_ASSERT_EQUAL(77,mv);uint8_t level;TEST_ASSERT_EQUAL(ERR_OK,hal_pin_read(4,&level));TEST_ASSERT_EQUAL(1,level);}
static void test_repeated_oneshot_restores_pullup_and_reconfigures_channel(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,hal_pin_mode(4,PIN_INPUT_PULLUP));
    for(unsigned i=0;i<3;i++){uint16_t mv=0;TEST_ASSERT_EQUAL(ERR_OK,hal_analog_read(4,&mv));TEST_ASSERT_EQUAL(1000,mv);TEST_ASSERT_TRUE(pins[board_rows[4].mcu_pin].ie);TEST_ASSERT_TRUE(pins[board_rows[4].mcu_pin].pu);uint8_t level;TEST_ASSERT_EQUAL(ERR_OK,hal_pin_read(4,&level));TEST_ASSERT_EQUAL(1,level);}
    TEST_ASSERT_EQUAL(3,adc_configs);
}
static void test_channel_and_read_errors_restore_gpio_without_exposing_values(void)
{
    uint16_t mv=77;channel_fail=1;TEST_ASSERT_EQUAL(HAL_IO,hal_analog_read(4,&mv));TEST_ASSERT_EQUAL(77,mv);
    read_error=ESP_ERR_TIMEOUT;TEST_ASSERT_EQUAL(HAL_BUSY,hal_analog_read(10,&mv));TEST_ASSERT_EQUAL(77,mv);
    read_error=ESP_FAIL;TEST_ASSERT_EQUAL(HAL_IO,hal_analog_read(4,&mv));TEST_ASSERT_EQUAL(77,mv);
    TEST_ASSERT_TRUE(pins[board_rows[4].mcu_pin].ie);TEST_ASSERT_TRUE(pins[board_rows[10].mcu_pin].ie);
}
static void change_mode_aba(void)
{TEST_ASSERT_EQUAL(HAL_BUSY,hal_pin_mode(4,PIN_INPUT_PULLUP));TEST_ASSERT_EQUAL(HAL_BUSY,hal_pin_mode(4,PIN_INPUT));TEST_ASSERT_EQUAL(HAL_BUSY,hal_pin_mode(4,PIN_INPUT_PULLUP));}
static void test_mode_aba_cancels_sample_and_restores_latest_input_mode(void)
{TEST_ASSERT_EQUAL(ERR_OK,hal_pin_mode(4,PIN_INPUT_PULLUP));uint16_t mv=77;read_hook=change_mode_aba;TEST_ASSERT_EQUAL(HAL_BUSY,hal_analog_read(4,&mv));TEST_ASSERT_EQUAL(77,mv);TEST_ASSERT_TRUE(pins[board_rows[4].mcu_pin].pu);}
static void try_output(void){TEST_ASSERT_EQUAL(HAL_BUSY,hal_pin_mode(4,PIN_OUTPUT));TEST_ASSERT_FALSE(pins[board_rows[4].mcu_pin].oe);}
static void test_adc_cannot_borrow_output_or_enable_output_during_conversion(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,hal_pin_mode(4,PIN_OUTPUT));uint16_t mv=77;TEST_ASSERT_EQUAL(HAL_BUSY,hal_analog_read(4,&mv));TEST_ASSERT_EQUAL(0,adc_configs);TEST_ASSERT_TRUE(pins[board_rows[4].mcu_pin].oe);
    TEST_ASSERT_EQUAL(ERR_OK,hal_pin_mode(4,PIN_INPUT));read_hook=try_output;TEST_ASSERT_EQUAL(ERR_OK,hal_analog_read(4,&mv));TEST_ASSERT_FALSE(pins[board_rows[4].mcu_pin].oe);
}
static void trip_safety(void){inhibited=1;TEST_ASSERT_EQUAL(HAL_BUSY,hal_pin_mode(4,PIN_INPUT));}
static void test_safety_input_during_conversion_never_restores_old_pullup(void)
{TEST_ASSERT_EQUAL(ERR_OK,hal_pin_mode(4,PIN_INPUT_PULLUP));read_hook=trip_safety;uint16_t mv=77;TEST_ASSERT_EQUAL(HAL_BUSY,hal_analog_read(4,&mv));TEST_ASSERT_EQUAL(77,mv);TEST_ASSERT_FALSE(pins[board_rows[4].mcu_pin].pu);TEST_ASSERT_TRUE(pins[board_rows[4].mcu_pin].ie);TEST_ASSERT_FALSE(pins[board_rows[4].mcu_pin].oe);}
static void fail_restore(void){gpio_fail=1;}
static void test_failed_restore_is_visible_and_requires_confirmed_input_repair(void)
{
    uint16_t mv=77;read_hook=fail_restore;TEST_ASSERT_EQUAL(HAL_IO,hal_analog_read(4,&mv));TEST_ASSERT_EQUAL(77,mv);uint8_t level=9;TEST_ASSERT_EQUAL(HAL_IO,hal_pin_read(4,&level));TEST_ASSERT_EQUAL(9,level);
    TEST_ASSERT_EQUAL(HAL_IO,hal_pin_mode(4,PIN_OUTPUT));TEST_ASSERT_EQUAL(ERR_OK,hal_pin_mode(4,PIN_INPUT));TEST_ASSERT_EQUAL(ERR_OK,hal_analog_read(4,&mv));
}
static void test_digital_mask_conflicts_and_partial_claim_rollback(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,platform_row_digital_claim(1u<<4));uint16_t mv;
    TEST_ASSERT_EQUAL(HAL_BUSY,hal_analog_read(4,&mv));TEST_ASSERT_EQUAL(HAL_BUSY,platform_row_digital_claim((1u<<3)|(1u<<4)));
    TEST_ASSERT_EQUAL(ERR_OK,platform_row_adc_claim(3));TEST_ASSERT_EQUAL(ERR_OK,platform_row_adc_ready(3));TEST_ASSERT_EQUAL(ERR_OK,platform_row_adc_release(3));platform_row_digital_release(1u<<4);
    TEST_ASSERT_EQUAL(ERR_OK,hal_analog_read(4,&mv));
}
static void test_dma_holds_pin_until_stop_and_delete_are_confirmed(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,hal_pin_mode(4,PIN_INPUT_PULLUP));TEST_ASSERT_EQUAL(ERR_OK,sampler_analog_start(4,D9_ANALOG_RATE_HZ));
    uint8_t level=77;TEST_ASSERT_EQUAL(HAL_BUSY,hal_pin_read(4,&level));TEST_ASSERT_EQUAL(77,level);TEST_ASSERT_EQUAL(HAL_BUSY,platform_row_digital_claim(1u<<4));
    uint16_t values[4],count;TEST_ASSERT_EQUAL(ERR_OK,sampler_analog_read(values,4,&count));TEST_ASSERT_EQUAL(4,count);
    dma_stop_fail=1;TEST_ASSERT_EQUAL(HAL_BUSY,sampler_analog_stop());TEST_ASSERT_EQUAL(HAL_BUSY,platform_row_digital_claim(1u<<4));
    dma_delete_fail=1;TEST_ASSERT_EQUAL(HAL_BUSY,sampler_analog_stop());TEST_ASSERT_EQUAL(HAL_BUSY,platform_row_digital_claim(1u<<4));
    TEST_ASSERT_EQUAL(ERR_OK,sampler_analog_stop());TEST_ASSERT_TRUE(pins[board_rows[4].mcu_pin].pu);
    TEST_ASSERT_EQUAL(ERR_OK,platform_row_digital_claim(1u<<4));platform_row_digital_release(1u<<4);
}
static void test_dma_start_failures_and_mode_change_restore_gpio(void)
{
    dma_config_fail=1;TEST_ASSERT_EQUAL(HAL_IO,sampler_analog_start(4,D9_ANALOG_RATE_HZ));TEST_ASSERT_EQUAL(0,dma_live);
    dma_start_fail=1;TEST_ASSERT_EQUAL(HAL_IO,sampler_analog_start(4,D9_ANALOG_RATE_HZ));TEST_ASSERT_EQUAL(0,dma_live);
    TEST_ASSERT_EQUAL(ERR_OK,sampler_analog_start(4,D9_ANALOG_RATE_HZ));TEST_ASSERT_EQUAL(ERR_OK,hal_pin_mode(4,PIN_INPUT_PULLUP));
    uint16_t values[4],count=9;TEST_ASSERT_EQUAL(HAL_IO,sampler_analog_read(values,4,&count));TEST_ASSERT_EQUAL(0,count);TEST_ASSERT_EQUAL(HAL_IO,sampler_analog_stop());TEST_ASSERT_TRUE(pins[board_rows[4].mcu_pin].pu);
}
static void test_actual_sampler_worker_preserves_gpio_cleanup_error_in_completion(void)
{
    HalSamplerConfig cfg={.rows=1u<<4,.analog=1,.rate_hz=D9_ANALOG_RATE_HZ};
    TEST_ASSERT_EQUAL(ERR_OK,hal_sampler_start(&cfg,(Completion){(HalQueue *)1,71}));run_worker("sampler",1);
    TEST_ASSERT_EQUAL(ERR_OK,hal_sampler_stop());gpio_fail=1;run_worker("sampler",3);
    TEST_ASSERT_EQUAL(1,notices);TEST_ASSERT_EQUAL(71,notice.operation_id);TEST_ASSERT_EQUAL(HAL_IO,notice.status);TEST_ASSERT_EQUAL(ERR_OK,hal_sampler_quiescent());
}
static void test_real_pwm_keeps_adc_excluded_until_stop_and_timer_pause_confirm(void)
{
    uint32_t hz;uint16_t mv;TEST_ASSERT_EQUAL(ERR_OK,hal_pwm_start((PinRef){0,4},10000,300,&hz));
    TEST_ASSERT_EQUAL(HAL_BUSY,hal_analog_read(4,&mv));uint8_t level=77;
    TEST_ASSERT_EQUAL(HAL_BUSY,hal_pin_read(4,&level));TEST_ASSERT_EQUAL(77,level);
    ledc_stop_fail=1;TEST_ASSERT_EQUAL(HAL_IO,hal_pwm_stop((PinRef){0,4}));TEST_ASSERT_EQUAL(HAL_BUSY,hal_analog_read(4,&mv));
    ledc_pause_fail=1;TEST_ASSERT_EQUAL(HAL_IO,hal_pwm_stop((PinRef){0,4}));TEST_ASSERT_EQUAL(HAL_BUSY,hal_analog_read(4,&mv));
    TEST_ASSERT_EQUAL(ERR_OK,hal_pwm_stop((PinRef){0,4}));TEST_ASSERT_EQUAL(ERR_OK,hal_pin_mode(4,PIN_INPUT));
    TEST_ASSERT_EQUAL(ERR_OK,hal_analog_read(4,&mv));
}
static void test_partial_pwm_start_retains_claim_until_explicit_cleanup(void)
{
    ledc_channel_fail=1;uint32_t hz;uint16_t mv;
    TEST_ASSERT_EQUAL(HAL_IO,hal_pwm_start((PinRef){0,4},10000,300,&hz));TEST_ASSERT_EQUAL(HAL_BUSY,hal_analog_read(4,&mv));
    TEST_ASSERT_EQUAL(ERR_OK,hal_pwm_stop((PinRef){0,4}));TEST_ASSERT_EQUAL(ERR_OK,hal_pin_mode(4,PIN_INPUT));TEST_ASSERT_EQUAL(ERR_OK,hal_analog_read(4,&mv));
}
static void test_real_edge_capture_retains_pin_until_sdk_channel_is_deleted(void)
{
    Edge edges[8];uint16_t mv;task_create_fail=1;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,hal_capture_edges(4,100000,edges,8,(Completion){(HalQueue *)1,72}));
    TEST_ASSERT_EQUAL(ERR_OK,hal_analog_read(4,&mv));
    TEST_ASSERT_EQUAL(ERR_OK,hal_capture_edges(4,100000,edges,8,(Completion){(HalQueue *)1,72}));
    TEST_ASSERT_EQUAL(HAL_BUSY,hal_analog_read(4,&mv));run_worker("edge_capture",1);
    TEST_ASSERT_EQUAL(ERR_OK,hal_capture_cancel());cap_delete_fail=1;run_worker("edge_capture",1);
    TEST_ASSERT_EQUAL(0,notices);TEST_ASSERT_EQUAL(HAL_BUSY,hal_capture_quiescent());TEST_ASSERT_EQUAL(HAL_BUSY,hal_analog_read(4,&mv));
    run_worker("edge_capture",1);TEST_ASSERT_EQUAL(1,notices);TEST_ASSERT_EQUAL(HAL_TIMEOUT,notice.status);
    TEST_ASSERT_EQUAL(ERR_OK,hal_capture_quiescent());TEST_ASSERT_EQUAL(ERR_OK,hal_analog_read(4,&mv));
}
static void try_adc_during_level_read(void)
{uint16_t mv=77;TEST_ASSERT_EQUAL(HAL_BUSY,hal_analog_read(4,&mv));TEST_ASSERT_EQUAL(77,mv);}
static void test_digital_read_and_adc_claim_have_no_check_then_use_gap(void)
{uint8_t level=77;level_hook=try_adc_during_level_read;TEST_ASSERT_EQUAL(ERR_OK,hal_pin_read(4,&level));TEST_ASSERT_EQUAL(1,level);TEST_ASSERT_EQUAL(0,adc_configs);}
static void test_safety_request_during_gpio_restore_replaces_old_pullup(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,hal_pin_mode(4,PIN_INPUT_PULLUP));gpio_hook=trip_safety;
    uint16_t mv=77;TEST_ASSERT_EQUAL(HAL_BUSY,hal_analog_read(4,&mv));TEST_ASSERT_EQUAL(77,mv);
    TEST_ASSERT_FALSE(pins[board_rows[4].mcu_pin].pu);TEST_ASSERT_FALSE(pins[board_rows[4].mcu_pin].oe);
}
static void test_unknown_peripheral_output_is_never_reconfigured_for_adc(void)
{
    unsigned pin=board_rows[4].mcu_pin;pins[pin].oe_ctrl_by_periph=1;uint16_t mv=77;
    TEST_ASSERT_EQUAL(HAL_BUSY,hal_analog_read(4,&mv));TEST_ASSERT_EQUAL(77,mv);TEST_ASSERT_EQUAL(0,adc_configs);
    TEST_ASSERT_TRUE(pins[pin].oe_ctrl_by_periph);TEST_ASSERT_EQUAL(ERR_OK,hal_pin_mode(4,PIN_INPUT));
}
static void try_pwm_during_adc(void)
{uint32_t hz=77;TEST_ASSERT_EQUAL(HAL_BUSY,hal_pwm_start((PinRef){0,4},10000,300,&hz));TEST_ASSERT_EQUAL(77,hz);}
static void test_real_pwm_start_cannot_steal_an_active_adc_pin(void)
{read_hook=try_pwm_during_adc;uint16_t mv;TEST_ASSERT_EQUAL(ERR_OK,hal_analog_read(4,&mv));TEST_ASSERT_EQUAL(1000,mv);TEST_ASSERT_FALSE(pins[board_rows[4].mcu_pin].oe);}
static void test_safety_cancellation_during_dma_configuration_unwinds_all_hardware(void)
{config_hook=trip_safety;TEST_ASSERT_EQUAL(HAL_BUSY,sampler_analog_start(4,D9_ANALOG_RATE_HZ));TEST_ASSERT_EQUAL(0,dma_live);TEST_ASSERT_EQUAL(0,dma_running);TEST_ASSERT_TRUE(pins[board_rows[4].mcu_pin].ie);TEST_ASSERT_FALSE(pins[board_rows[4].mcu_pin].oe);}
static void test_actual_finite_stream_reports_gpio_restore_failure(void)
{
    uint16_t samples[8];TEST_ASSERT_EQUAL(ERR_OK,hal_analog_stream(4,D9_ANALOG_RATE_HZ,samples,8,(Completion){(HalQueue *)1,73}));
    gpio_fail=1;run_worker("adc_stream",1);
    TEST_ASSERT_EQUAL(1,notices);TEST_ASSERT_EQUAL(73,notice.operation_id);TEST_ASSERT_EQUAL(HAL_IO,notice.status);
    TEST_ASSERT_EQUAL(8,notice.length);TEST_ASSERT_EQUAL(0,dma_live);
}
static void request_pullup_during_read(void){TEST_ASSERT_EQUAL(HAL_BUSY,hal_pin_mode(4,PIN_INPUT_PULLUP));}
static void test_later_mode_request_during_digital_read_is_applied_without_stale_result(void)
{
    uint8_t level=77;level_hook=request_pullup_during_read;
    TEST_ASSERT_EQUAL(HAL_BUSY,hal_pin_read(4,&level));TEST_ASSERT_EQUAL(77,level);TEST_ASSERT_TRUE(pins[board_rows[4].mcu_pin].pu);
    TEST_ASSERT_EQUAL(ERR_OK,hal_pin_read(4,&level));TEST_ASSERT_EQUAL(1,level);
}
#if defined(SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM) && SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM
static void stop_during_reserved_read(void)
{
 TEST_ASSERT_EQUAL(ERR_OK,hal_sampler_stop());run_worker("sampler",1);
 TEST_ASSERT_EQUAL(0,notices);TEST_ASSERT_EQUAL(HAL_BUSY,hal_sampler_quiescent());
}
static void test_psram_fifo_wrap_and_stop_during_reserved_read(void)
{
 test_digital_source=1;digital_remaining=10000;
 HalSamplerConfig cfg={.rows=1,.rate_hz=10000};
 TEST_ASSERT_EQUAL(ERR_OK,hal_sampler_start(&cfg,(Completion){(HalQueue*)1,123}));
 run_worker("sampler",1);unsigned total=0;uint16_t samples[512],count=0;
 while(total<10000) {
  TEST_ASSERT_EQUAL(ERR_OK,hal_sampler_read(samples,512,&count));TEST_ASSERT_GREATER_THAN(0,count);
  for(unsigned i=0;i<count;++i)TEST_ASSERT_EQUAL(total+i,samples[i]);
  total+=count;run_worker("sampler",1);
 }
 TEST_ASSERT_EQUAL(HAL_BUSY,hal_sampler_read(samples,512,&count));
 TEST_ASSERT_EQUAL(ERR_OK,hal_sampler_stop());run_worker("sampler",3);TEST_ASSERT_EQUAL(1,notices);
 TEST_ASSERT_EQUAL(ERR_OK,hal_sampler_quiescent());
 notices=0;digital_remaining=1024;digital_value=0;
 TEST_ASSERT_EQUAL(ERR_OK,hal_sampler_start(&cfg,(Completion){(HalQueue*)1,124}));run_worker("sampler",1);
 after_critical=stop_during_reserved_read;
 TEST_ASSERT_EQUAL(ERR_OK,hal_sampler_read(samples,512,&count));TEST_ASSERT_EQUAL(512,count);
 for(unsigned i=0;i<count;++i)TEST_ASSERT_EQUAL(i,samples[i]);
 run_worker("sampler",3);TEST_ASSERT_EQUAL(1,notices);TEST_ASSERT_EQUAL(ERR_OK,notice.status);
 TEST_ASSERT_EQUAL(ERR_OK,hal_sampler_quiescent());
}
#endif
int main(void)
{
    UNITY_BEGIN();RUN_TEST(test_unit_failure_restores_input_and_releases_all_claims);
    RUN_TEST(test_repeated_oneshot_restores_pullup_and_reconfigures_channel);RUN_TEST(test_channel_and_read_errors_restore_gpio_without_exposing_values);
    RUN_TEST(test_mode_aba_cancels_sample_and_restores_latest_input_mode);RUN_TEST(test_adc_cannot_borrow_output_or_enable_output_during_conversion);
    RUN_TEST(test_safety_input_during_conversion_never_restores_old_pullup);RUN_TEST(test_failed_restore_is_visible_and_requires_confirmed_input_repair);
    RUN_TEST(test_digital_mask_conflicts_and_partial_claim_rollback);RUN_TEST(test_dma_holds_pin_until_stop_and_delete_are_confirmed);
    RUN_TEST(test_dma_start_failures_and_mode_change_restore_gpio);RUN_TEST(test_actual_sampler_worker_preserves_gpio_cleanup_error_in_completion);
    RUN_TEST(test_real_pwm_keeps_adc_excluded_until_stop_and_timer_pause_confirm);RUN_TEST(test_partial_pwm_start_retains_claim_until_explicit_cleanup);RUN_TEST(test_real_edge_capture_retains_pin_until_sdk_channel_is_deleted);
    RUN_TEST(test_digital_read_and_adc_claim_have_no_check_then_use_gap);RUN_TEST(test_safety_request_during_gpio_restore_replaces_old_pullup);RUN_TEST(test_unknown_peripheral_output_is_never_reconfigured_for_adc);RUN_TEST(test_real_pwm_start_cannot_steal_an_active_adc_pin);RUN_TEST(test_safety_cancellation_during_dma_configuration_unwinds_all_hardware);RUN_TEST(test_actual_finite_stream_reports_gpio_restore_failure);
    RUN_TEST(test_later_mode_request_during_digital_read_is_applied_without_stale_result);
    #if defined(SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM) && SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM
    RUN_TEST(test_psram_fifo_wrap_and_stop_during_reserved_read);
#endif
    return UNITY_END();
}
