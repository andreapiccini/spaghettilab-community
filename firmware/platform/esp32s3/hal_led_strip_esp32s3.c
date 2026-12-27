#include "hal_cpu_tasks_esp32s3.h"
/**
 * @file hal_led_strip_esp32s3.c
 * @brief HAL "led_strip" on ESP32-S3: 16 WS2812B LEDs on LED_DATA (IO48).
 *        Backlog: HAL-13.
 *
 * RMT TX channel at 10 MHz (0.1 µs per tick) with a bytes encoder:
 *   bit 0 = 4 ticks high + 8 ticks low, bit 1 = 8 ticks high + 4 ticks low
 *   (1.2 µs per bit, about 800 kHz), most significant bit first, GRB order.
 * After the 48 data bytes a second transaction keeps the line low for
 * 300 µs (reset of recent WS2812B; 50 µs is not enough). The completion is
 * sent when the reset transaction is done, so a new write never cuts it.
 * The processor is free while the RMT sends (no busy wait).
 */
#include <stdbool.h>
#include <stdatomic.h>
#include <string.h>
#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "board.h"
#include "error_codes.h"
#include "hal_led_strip.h"
#include "hal_platform_services.h"
#define LED_COUNT 16
#define LED_RESOLUTION_HZ 10000000u
#define LED_RESET_TICKS 3000u
/* HAL-13 fault recovery guard, not a waveform or refresh-rate limit. */
#define LED_DRAIN_GUARD_US 50000u

typedef enum
{
    LED_IDLE,
    LED_PREPARING,
    LED_QUEUED,
    LED_DRAIN,
    LED_CLEANUP,
    LED_NOTICE
} LedState;

static atomic_int led_state = ATOMIC_VAR_INIT(LED_IDLE);
static TaskHandle_t led_worker;
static rmt_channel_handle_t led_channel;
static rmt_encoder_handle_t bytes_encoder;
static rmt_encoder_handle_t copy_encoder;
static uint8_t grb[LED_COUNT * 3];
static uint8_t enabled;
static uint8_t ready;
static Completion led_done;
static ErrorCode led_result;
static uint64_t drain_deadline;
#if defined(SBB_EXPERIMENT_LED_OTA_CACHE_SAFE) && SBB_EXPERIMENT_LED_OTA_CACHE_SAFE
/* Private, never mutated: initialized DRAM rather than flash rodata, because
 * the cache-safe SDK encoder also reads the reset payload with cache off. */
static rmt_symbol_word_t reset_symbol = {
#else
static const rmt_symbol_word_t reset_symbol = {
#endif
    .level0 = 0,
    .duration0 = LED_RESET_TICKS / 2,
    .level1 = 0,
    .duration1 = LED_RESET_TICKS / 2,
};
static uint8_t ledGpio(void)
{
    for (int i = 0; i < BOARD_SIGNAL_COUNT; ++i)
    {
        if (board_signals[i].id == SIGNAL_LED_DATA)
        {
            return board_signals[i].mcu_pin;
        }
    }
    return 48;
}

/* Only the worker touches SDK handles. Failed cleanup retains each owner for
 * retry; no new request may overwrite a payload while hardware can use it. */
static bool ledCleanup(void)
{
    ready = 0;
    if (enabled)
    {
        if (rmt_disable(led_channel) != ESP_OK)
        {
            return false;
        }
        enabled = 0;
    }
    if (led_channel)
    {
        if (rmt_del_channel(led_channel) != ESP_OK)
        {
            return false;
        }
        led_channel = NULL;
    }
    if (bytes_encoder)
    {
        if (rmt_del_encoder(bytes_encoder) != ESP_OK)
        {
            return false;
        }
        bytes_encoder = NULL;
    }
    if (copy_encoder)
    {
        if (rmt_del_encoder(copy_encoder) != ESP_OK)
        {
            return false;
        }
        copy_encoder = NULL;
    }
    return true;
}

static ErrorCode ledStart(void)
{
    if (ready)
    {
        return ERR_OK;
    }
    const rmt_tx_channel_config_t channelConfig = {
        .gpio_num = ledGpio(),
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = LED_RESOLUTION_HZ,
        .mem_block_symbols = 64,
        .trans_queue_depth = 4,
    };
    const rmt_bytes_encoder_config_t bytesConfig = {
        .bit0 = {.level0 = 1, .duration0 = 4, .level1 = 0, .duration1 = 8},
        .bit1 = {.level0 = 1, .duration0 = 8, .level1 = 0, .duration1 = 4},
        .flags.msb_first = 1,
    };
    static const rmt_copy_encoder_config_t copy_config;
    if (rmt_new_tx_channel(&channelConfig, &led_channel) != ESP_OK)
    {
        return HAL_IO;
    }
    if (rmt_new_bytes_encoder(&bytesConfig, &bytes_encoder) != ESP_OK ||
        rmt_new_copy_encoder(&copy_config, &copy_encoder) != ESP_OK ||
        rmt_enable(led_channel) != ESP_OK)
    {
        return HAL_IO;
    }
    enabled = ready = 1;
    return ERR_OK;
}

static void ledRound(void)
{
    switch (atomic_load_explicit(&led_state, memory_order_acquire))
    {
        case LED_QUEUED:
        {
            led_result = ledStart();
            if (led_result != ERR_OK)
            {
                atomic_store(&led_state, LED_CLEANUP);
                break;
            }
            const rmt_transmit_config_t once = {.loop_count = 0, .flags.queue_nonblocking = 1};
            if (rmt_transmit(led_channel, bytes_encoder, grb, sizeof grb, &once) != ESP_OK)
            {
                led_result = HAL_IO;
                atomic_store(&led_state, LED_CLEANUP);
                break;
            }
            drain_deadline = hal_time_us() + LED_DRAIN_GUARD_US;
            if (rmt_transmit(
                    led_channel, copy_encoder, &reset_symbol, sizeof reset_symbol, &once) != ESP_OK)
            {
                led_result = HAL_IO;
            }
            atomic_store(&led_state, LED_DRAIN);
            break;
        }
        case LED_DRAIN:
        {
            /* SDK5.5 retains the remaining inflight count on a partial wait timeout.
             * Never repeat either transmit while waiting for the accepted prefix. */
            esp_err_t err = rmt_tx_wait_all_done(led_channel, 10);
            if (err == ESP_OK)
            {
                uint32_t selectedState;
                if (led_result == ERR_OK)
                {
                    selectedState = LED_NOTICE;
                }
                else
                {
                    selectedState = LED_CLEANUP;
                }
                atomic_store(&led_state, selectedState);
            }
            else if (err != ESP_ERR_TIMEOUT || hal_time_us() >= drain_deadline)
            {
                if (led_result == ERR_OK)
                {
                    if (err == ESP_ERR_TIMEOUT)
                    {
                        led_result = HAL_TIMEOUT;
                    }
                    else
                    {
                        led_result = HAL_IO;
                    }
                }
                atomic_store(&led_state, LED_CLEANUP);
            }
            break;
        }
        case LED_CLEANUP:
            if (ledCleanup())
            {
                atomic_store(&led_state, LED_NOTICE);
            }
            break;
        case LED_NOTICE:
        {
            const HalCompletion c = {led_done.operation_id, led_result, 0};
            if (!led_done.queue || hal_queue_send(led_done.queue, &c) == ERR_OK)
            {
                atomic_store_explicit(&led_state, LED_IDLE, memory_order_release);
            }
            break;
        }
        default:
            break;
    }
}

static void ledTask(void *arg)
{
    (void)arg;
    SBB_CPU_TASK_REGISTER(HAL_CPU_TASK_LED, xTaskGetCurrentTaskHandle());

    for (;;)
    {
        (void)ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        for (;;)
        {
            int state = atomic_load_explicit(&led_state, memory_order_acquire);
            if (state == LED_IDLE || state == LED_PREPARING)
            {
                break;
            }
            ledRound();
            if (atomic_load(&led_state) != LED_IDLE)
            {
                vTaskDelay(1);
            }
        }
    }
}

ErrorCode hal_led_strip_write(const uint8_t colors[16][3], Completion done)
{
    if (!colors)
    {
        return HAL_INVALID_PARAM;
    }
    int expected = LED_IDLE;
    if (!atomic_compare_exchange_strong_explicit(
            &led_state, &expected, LED_PREPARING, memory_order_acquire, memory_order_relaxed))
    {
        return HAL_BUSY;
    }
    if (!led_worker)
    {
        TaskHandle_t created = NULL;
        if (xTaskCreatePinnedToCore(ledTask, "hal_led", 3072, NULL, 3, &created, 0) != pdPASS)
        {
            atomic_store_explicit(&led_state, LED_IDLE, memory_order_release);
            return SYS_OUT_OF_MEMORY;
        }
        led_worker = created;
    }

    for (unsigned i = 0; i < LED_COUNT; ++i)
    {
        grb[i * 3] = colors[i][1];
        grb[i * 3 + 1] = colors[i][0];
        grb[i * 3 + 2] = colors[i][2];
    }
    led_done = done;
    atomic_store_explicit(&led_state, LED_QUEUED, memory_order_release);
    xTaskNotifyGive(led_worker);
    return ERR_OK;
}
