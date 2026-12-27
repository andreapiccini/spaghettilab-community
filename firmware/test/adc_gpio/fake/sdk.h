#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <setjmp.h>
#include "hal_platform_services.h"
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL -1
#define ESP_ERR_TIMEOUT 0x107
#define ESP_ERR_NO_MEM 0x101
#define IRAM_ATTR
#define DRAM_ATTR
#define PIN_FUNC_GPIO 1
#define ADC_UNIT_1 0
#define ADC_UNIT_2 1
#define ADC_ULP_MODE_DISABLE 0
#define ADC_ATTEN_DB_12 12
#define ADC_BITWIDTH_DEFAULT 12
#define SOC_ADC_DIGI_MAX_BITWIDTH 12
#define SOC_ADC_DIGI_RESULT_BYTES 4
#define ADC_CONV_SINGLE_UNIT_1 1
#define ADC_DIGI_OUTPUT_FORMAT_TYPE2 2
#define SDM_CLK_SRC_DEFAULT 0
#define CONFIG_PM_ENABLE 0
#define SOC_GDMA_SUPPORTED 1
typedef int gpio_num_t;

typedef enum
{
    GPIO_MODE_DISABLE = 0,
    GPIO_MODE_INPUT = 1,
    GPIO_MODE_INPUT_OUTPUT = 3
} gpio_mode_t;

#define GPIO_PULLUP_ENABLE 1
#define GPIO_PULLUP_DISABLE 0
#define GPIO_PULLDOWN_DISABLE 0
#define GPIO_INTR_DISABLE 0

typedef struct
{
    uint64_t pin_bit_mask;
    gpio_mode_t mode;
    int pull_up_en;
    int pull_down_en;
    int intr_type;
} gpio_config_t;

typedef struct
{
    uint32_t fun_sel;
    uint32_t sig_out;
    uint32_t drv;
    bool pu;
    bool pd;
    bool ie;
    bool oe;
    bool oe_ctrl_by_periph;
    bool oe_inv;
    bool od;
    bool slp_sel;
} gpio_io_config_t;

esp_err_t gpio_config(const gpio_config_t *);
esp_err_t gpio_set_direction(gpio_num_t, gpio_mode_t);
esp_err_t gpio_set_level(gpio_num_t, uint32_t);
int gpio_get_level(gpio_num_t);
esp_err_t gpio_get_io_config(gpio_num_t, gpio_io_config_t *);
typedef void *adc_oneshot_unit_handle_t;
typedef void *adc_cali_handle_t;
typedef void *adc_continuous_handle_t;

typedef struct
{
    int unit_id;
    int ulp_mode;
} adc_oneshot_unit_init_cfg_t;

typedef struct
{
    int unit_id;
    int atten;
    int bitwidth;
} adc_cali_curve_fitting_config_t;

typedef struct
{
    int atten;
    int bitwidth;
} adc_oneshot_chan_cfg_t;

typedef struct
{
    uint32_t max_store_buf_size;
    uint32_t conv_frame_size;
} adc_continuous_handle_cfg_t;

typedef struct
{
    uint8_t atten;
    uint8_t channel;
    uint8_t unit;
    uint8_t bit_width;
} adc_digi_pattern_config_t;

typedef struct
{
    int pattern_num;
    adc_digi_pattern_config_t *adc_pattern;
    uint32_t sample_freq_hz;
    int conv_mode;
    int format;
} adc_continuous_config_t;

typedef struct
{
    int unused;
} adc_continuous_evt_data_t;

typedef struct
{
    bool (*on_pool_ovf)(adc_continuous_handle_t, const adc_continuous_evt_data_t *, void *);
} adc_continuous_evt_cbs_t;

typedef union
{
    struct
    {
        uint32_t data : 12;
        uint32_t channel : 4;
        uint32_t unit : 1;
    } type2;

    uint32_t val;
} adc_digi_output_data_t;

esp_err_t adc_oneshot_new_unit(const adc_oneshot_unit_init_cfg_t *, adc_oneshot_unit_handle_t *);
esp_err_t adc_oneshot_del_unit(adc_oneshot_unit_handle_t);
esp_err_t adc_oneshot_config_channel(adc_oneshot_unit_handle_t, int,
                                     const adc_oneshot_chan_cfg_t *);
esp_err_t adc_oneshot_read(adc_oneshot_unit_handle_t, int, int *);
esp_err_t adc_cali_create_scheme_curve_fitting(const adc_cali_curve_fitting_config_t *,
                                               adc_cali_handle_t *);
esp_err_t adc_cali_raw_to_voltage(adc_cali_handle_t, int, int *);
esp_err_t adc_continuous_new_handle(const adc_continuous_handle_cfg_t *, adc_continuous_handle_t *);
esp_err_t adc_continuous_config(adc_continuous_handle_t, const adc_continuous_config_t *);
esp_err_t adc_continuous_register_event_callbacks(adc_continuous_handle_t,
                                                  const adc_continuous_evt_cbs_t *, void *);
esp_err_t adc_continuous_start(adc_continuous_handle_t);
esp_err_t adc_continuous_stop(adc_continuous_handle_t);
esp_err_t adc_continuous_deinit(adc_continuous_handle_t);
esp_err_t adc_continuous_read(adc_continuous_handle_t, uint8_t *, uint32_t, uint32_t *, uint32_t);
typedef void *sdm_channel_handle_t;

typedef struct
{
    int gpio_num;
    int clk_src;
    int sample_rate_hz;
} sdm_config_t;

esp_err_t sdm_new_channel(const sdm_config_t *, sdm_channel_handle_t *);
esp_err_t sdm_channel_set_pulse_density(sdm_channel_handle_t, int8_t);
esp_err_t sdm_channel_enable(sdm_channel_handle_t);
typedef int BaseType_t;
typedef void *TaskHandle_t;
typedef void *QueueHandle_t;
typedef unsigned portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(p) ((void)(p))
#if defined(SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM) && SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM
void sdk_sampler_after_critical(void);
#define portEXIT_CRITICAL(p) ((void)(p), sdk_sampler_after_critical())
#else
#define portEXIT_CRITICAL(p) ((void)(p))
#endif
#define pdTRUE 1
#define pdPASS 1
#define tskIDLE_PRIORITY 0
#define portMAX_DELAY UINT32_MAX
#define pdMS_TO_TICKS(n) (n)
QueueHandle_t xQueueCreate(unsigned, unsigned);
int xQueueSend(QueueHandle_t, const void *, unsigned);
int xQueueReceive(QueueHandle_t, void *, unsigned);
int xTaskCreatePinnedToCore(void (*)(void *), const char *, unsigned, void *, unsigned,
                            TaskHandle_t *, unsigned);
unsigned ulTaskNotifyTake(int, unsigned);
void xTaskNotifyGive(TaskHandle_t);
void vTaskDelay(unsigned);
#define LEDC_LOW_SPEED_MODE 0
#define LEDC_USE_APB_CLK 0
typedef int ledc_timer_bit_t;
typedef int ledc_timer_t;
typedef int ledc_channel_t;

typedef struct
{
    int speed_mode;
    int duty_resolution;
    int timer_num;
    uint32_t freq_hz;
    int clk_cfg;
} ledc_timer_config_t;

typedef struct
{
    int gpio_num;
    int speed_mode;
    int channel;
    int timer_sel;
    uint32_t duty;
    uint32_t hpoint;
} ledc_channel_config_t;

esp_err_t ledc_timer_config(const ledc_timer_config_t *);
esp_err_t ledc_channel_config(const ledc_channel_config_t *);
esp_err_t ledc_stop(int, ledc_channel_t, uint32_t);
esp_err_t ledc_timer_pause(int, ledc_timer_t);
uint32_t ledc_get_freq(int, ledc_timer_t);
typedef void *mcpwm_cap_timer_handle_t;
typedef void *mcpwm_cap_channel_handle_t;
#define MCPWM_CAPTURE_CLK_SRC_DEFAULT 0
#define MCPWM_CAP_EDGE_POS 1

typedef struct
{
    uint32_t cap_value;
    int cap_edge;
} mcpwm_capture_event_data_t;

typedef struct
{
    int group_id;
    int clk_src;
} mcpwm_capture_timer_config_t;

typedef struct
{
    int gpio_num;
    int prescale;

    struct
    {
        unsigned pos_edge : 1;
        unsigned neg_edge : 1;
    } flags;
} mcpwm_capture_channel_config_t;

typedef struct
{
    bool (*on_cap)(mcpwm_cap_channel_handle_t, const mcpwm_capture_event_data_t *, void *);
} mcpwm_capture_event_callbacks_t;

#define portENTER_CRITICAL_ISR(p) ((void)(p))
#define portEXIT_CRITICAL_ISR(p) ((void)(p))
int64_t esp_timer_get_time(void);
esp_err_t mcpwm_new_capture_timer(const mcpwm_capture_timer_config_t *, mcpwm_cap_timer_handle_t *);
esp_err_t mcpwm_new_capture_channel(mcpwm_cap_timer_handle_t,
                                    const mcpwm_capture_channel_config_t *,
                                    mcpwm_cap_channel_handle_t *);
esp_err_t mcpwm_capture_timer_get_resolution(mcpwm_cap_timer_handle_t, uint32_t *);
esp_err_t mcpwm_capture_channel_register_event_callbacks(mcpwm_cap_channel_handle_t,
                                                         const mcpwm_capture_event_callbacks_t *,
                                                         void *);
esp_err_t mcpwm_capture_channel_enable(mcpwm_cap_channel_handle_t);
esp_err_t mcpwm_capture_channel_disable(mcpwm_cap_channel_handle_t);
esp_err_t mcpwm_del_capture_channel(mcpwm_cap_channel_handle_t);
esp_err_t mcpwm_capture_timer_enable(mcpwm_cap_timer_handle_t);
esp_err_t mcpwm_capture_timer_disable(mcpwm_cap_timer_handle_t);
esp_err_t mcpwm_capture_timer_start(mcpwm_cap_timer_handle_t);
esp_err_t mcpwm_capture_timer_stop(mcpwm_cap_timer_handle_t);
esp_err_t mcpwm_del_capture_timer(mcpwm_cap_timer_handle_t);
