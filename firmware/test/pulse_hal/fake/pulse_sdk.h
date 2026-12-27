#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define ESP_OK 0
#define ESP_FAIL -1
#define RMT_CLK_SRC_DEFAULT 0
#define pdPASS 1
#define pdTRUE 1
#define pdFALSE 0
#define portMAX_DELAY UINT32_MAX
#define tskIDLE_PRIORITY 0
#define portINITIALIZED 0
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(p) ((void)(p))
#define portEXIT_CRITICAL(p) ((void)(p))
#define portENTER_CRITICAL_ISR(p) ((void)(p))
#define portEXIT_CRITICAL_ISR(p) ((void)(p))
typedef int portMUX_TYPE;
typedef int esp_err_t;
typedef int BaseType_t;
typedef unsigned UBaseType_t;
typedef uint32_t TickType_t;
typedef void *TaskHandle_t;
typedef void (*TaskFunction_t)(void *);
typedef void *rmt_channel_handle_t;

typedef enum
{
    RMT_ENCODING_RESET = 0,
    RMT_ENCODING_COMPLETE = 1,
    RMT_ENCODING_MEM_FULL = 2
} rmt_encode_state_t;
typedef struct rmt_encoder_t rmt_encoder_t;
typedef rmt_encoder_t *rmt_encoder_handle_t;

struct rmt_encoder_t
{
    size_t (*encode)(rmt_encoder_t *, rmt_channel_handle_t, const void *, size_t,
                     rmt_encode_state_t *);
    esp_err_t (*reset)(rmt_encoder_t *);
    esp_err_t (*del)(rmt_encoder_t *);
};

typedef struct
{
    int gpio_num;
    int clk_src;
    uint32_t resolution_hz;
    size_t mem_block_symbols;
    size_t trans_queue_depth;
} rmt_tx_channel_config_t;

typedef rmt_tx_channel_config_t rmt_rx_channel_config_t;

typedef struct
{
    int unused;
} rmt_copy_encoder_config_t;

typedef struct
{
    int loop_count;
} rmt_transmit_config_t;

typedef struct
{
    uint32_t signal_range_min_ns;
    uint32_t signal_range_max_ns;
} rmt_receive_config_t;

typedef struct
{
    int unused;
} rmt_tx_done_event_data_t;

typedef struct
{
    size_t num_symbols;
} rmt_rx_done_event_data_t;

typedef struct
{
    bool (*on_trans_done)(rmt_channel_handle_t, const rmt_tx_done_event_data_t *, void *);
} rmt_tx_event_callbacks_t;

typedef struct
{
    bool (*on_recv_done)(rmt_channel_handle_t, const rmt_rx_done_event_data_t *, void *);
} rmt_rx_event_callbacks_t;

BaseType_t xTaskCreatePinnedToCore(TaskFunction_t, const char *, uint32_t, void *, UBaseType_t,
                                   TaskHandle_t *, BaseType_t);
void xTaskNotifyGive(TaskHandle_t);
void vTaskNotifyGiveFromISR(TaskHandle_t, BaseType_t *);
uint32_t ulTaskNotifyTake(BaseType_t, TickType_t);
esp_err_t rmt_new_tx_channel(const rmt_tx_channel_config_t *, rmt_channel_handle_t *);
esp_err_t rmt_new_rx_channel(const rmt_rx_channel_config_t *, rmt_channel_handle_t *);
esp_err_t rmt_new_copy_encoder(const rmt_copy_encoder_config_t *, rmt_encoder_handle_t *);
esp_err_t rmt_enable(rmt_channel_handle_t);
esp_err_t rmt_disable(rmt_channel_handle_t);
esp_err_t rmt_del_channel(rmt_channel_handle_t);
esp_err_t rmt_del_encoder(rmt_encoder_handle_t);
esp_err_t rmt_encoder_reset(rmt_encoder_handle_t);
esp_err_t rmt_transmit(rmt_channel_handle_t, rmt_encoder_handle_t, const void *, size_t,
                       const rmt_transmit_config_t *);
esp_err_t rmt_receive(rmt_channel_handle_t, void *, size_t, const rmt_receive_config_t *);
esp_err_t rmt_tx_register_event_callbacks(rmt_channel_handle_t, const rmt_tx_event_callbacks_t *,
                                          void *);
esp_err_t rmt_rx_register_event_callbacks(rmt_channel_handle_t, const rmt_rx_event_callbacks_t *,
                                          void *);
