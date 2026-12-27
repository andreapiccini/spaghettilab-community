#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL -1
#define GPTIMER_CLK_SRC_DEFAULT 0
#define GPTIMER_COUNT_UP 1
typedef void *gptimer_handle_t;

typedef struct
{
    int clk_src;
    int direction;
    uint32_t resolution_hz;
    int intr_priority;
} gptimer_config_t;

typedef struct
{
    uint64_t alarm_count;
} gptimer_alarm_config_t;

typedef struct
{
    uint64_t alarm_value;
} gptimer_alarm_event_data_t;

typedef struct
{
    bool (*on_alarm)(gptimer_handle_t, const gptimer_alarm_event_data_t *, void *);
} gptimer_event_callbacks_t;

esp_err_t gptimer_new_timer(const gptimer_config_t *, gptimer_handle_t *);
esp_err_t gptimer_register_event_callbacks(gptimer_handle_t, const gptimer_event_callbacks_t *,
                                           void *);
esp_err_t gptimer_enable(gptimer_handle_t);
esp_err_t gptimer_start(gptimer_handle_t);
esp_err_t gptimer_get_raw_count(gptimer_handle_t, uint64_t *);
esp_err_t gptimer_set_alarm_action(gptimer_handle_t, const gptimer_alarm_config_t *);
