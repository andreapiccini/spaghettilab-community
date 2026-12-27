#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define ESP_OK 0
#define ESP_FAIL -1
#define ESP_ERR_TIMEOUT 0x107
#define RMT_CLK_SRC_DEFAULT 0
#define pdPASS 1
#define pdTRUE 1
#define portMAX_DELAY UINT32_MAX
typedef int esp_err_t;
typedef int BaseType_t;
typedef unsigned UBaseType_t;
typedef uint32_t TickType_t;
typedef void *TaskHandle_t;
typedef void (*TaskFunction_t)(void *);
typedef void *rmt_channel_handle_t;
typedef void *rmt_encoder_handle_t;

typedef struct
{
    uint32_t duration0 : 15;
    uint32_t level0 : 1;
    uint32_t duration1 : 15;
    uint32_t level1 : 1;
} rmt_symbol_word_t;

typedef struct
{
    int gpio_num;
    int clk_src;
    uint32_t resolution_hz;
    size_t mem_block_symbols;
    size_t trans_queue_depth;
} rmt_tx_channel_config_t;

typedef struct
{
    rmt_symbol_word_t bit0;
    rmt_symbol_word_t bit1;

    struct
    {
        unsigned msb_first : 1;
    } flags;
} rmt_bytes_encoder_config_t;

typedef struct
{
    int unused;
} rmt_copy_encoder_config_t;

typedef struct
{
    int loop_count;

    struct
    {
        unsigned eot_level : 1;
        unsigned queue_nonblocking : 1;
    } flags;
} rmt_transmit_config_t;

typedef struct
{
    int unused;
} rmt_tx_done_event_data_t;

typedef struct
{
    bool (*on_trans_done)(rmt_channel_handle_t, const rmt_tx_done_event_data_t *, void *);
} rmt_tx_event_callbacks_t;

BaseType_t xTaskCreatePinnedToCore(TaskFunction_t, const char *, uint32_t, void *, UBaseType_t,
                                   TaskHandle_t *, BaseType_t);
void xTaskNotifyGive(TaskHandle_t);
uint32_t ulTaskNotifyTake(BaseType_t, TickType_t);
void vTaskDelay(TickType_t);
esp_err_t rmt_new_tx_channel(const rmt_tx_channel_config_t *, rmt_channel_handle_t *);
esp_err_t rmt_new_bytes_encoder(const rmt_bytes_encoder_config_t *, rmt_encoder_handle_t *);
esp_err_t rmt_new_copy_encoder(const rmt_copy_encoder_config_t *, rmt_encoder_handle_t *);
esp_err_t rmt_enable(rmt_channel_handle_t);
esp_err_t rmt_disable(rmt_channel_handle_t);
esp_err_t rmt_del_channel(rmt_channel_handle_t);
esp_err_t rmt_del_encoder(rmt_encoder_handle_t);
esp_err_t rmt_transmit(rmt_channel_handle_t, rmt_encoder_handle_t, const void *, size_t,
                       const rmt_transmit_config_t *);
esp_err_t rmt_tx_wait_all_done(rmt_channel_handle_t, int);
esp_err_t rmt_tx_register_event_callbacks(rmt_channel_handle_t, const rmt_tx_event_callbacks_t *,
                                          void *);
