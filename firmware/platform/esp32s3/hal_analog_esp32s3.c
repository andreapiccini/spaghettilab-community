/**
 * @file hal_analog_esp32s3.c
 * @brief HAL "analog" on ESP32-S3: one-shot and continuous ADC reads of the
 *        rows, with curve-fitting calibration. Backlog: HAL-04.
 *
 * One-shot: attenuation 12 dB, unit and channel from board_rows[row]; ADC2
 * used by the radio -> HAL_BUSY. Continuous (hal_analog_stream): ADC1 rows
 * only; ADC2 rows return HAL_INVALID_PARAM (Q-ADC2: check on the bench if
 * the continuous driver can use ADC2 on the ESP32-S3).
 * hal_analog_write (HAL-07): sigma-delta modulator on the GEN_PWM signal
 * (IO40, RC filter), density = mV * 255 / 3300 - 128.
 */
#include <string.h>
#include <stdatomic.h>
#include "esp_attr.h"
#include "sampler_backend.h"
#include "row_gpio_esp32s3.h"
#include "decisions.h"

#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_continuous.h"
#include "esp_adc/adc_oneshot.h"
#include "driver/sdm.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "board.h"
#include "error_codes.h"
#include "hal_analog.h"
#include "hal_pin.h"
#include "hal_system.h"
#include "hal_platform_services.h"

#define STREAM_FRAME_BYTES 256
#define STREAM_TASK_PRIORITY 4
#define STREAM_TASK_STACK 4096

static adc_oneshot_unit_handle_t units[2];
static adc_cali_handle_t cali[2];
static _Atomic unsigned analog_busy;

static uint8_t claimAnalog(void)
{
    unsigned free = 0;
    return atomic_compare_exchange_strong(&analog_busy, &free, 1);
}

static void releaseAnalog(void)
{
    atomic_store(&analog_busy, 0);
}

static ErrorCode unitOpen(uint8_t unit)
{
    if (unit < 1 || unit > 2)
    {
        return HAL_UNKNOWN_ID;
    }
    if (units[unit - 1] != NULL)
    {
        return ERR_OK;
    }
    int adcUnit = ADC_UNIT_2;
    if (unit == 1)
    {
        adcUnit = ADC_UNIT_1;
    }
    adc_oneshot_unit_init_cfg_t config = {
        .unit_id = adcUnit,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    if (adc_oneshot_new_unit(&config, &units[unit - 1]) != ESP_OK)
    {
        return HAL_IO;
    }
    adc_cali_curve_fitting_config_t caliConfig = {
        .unit_id = config.unit_id,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (cali[unit - 1] == NULL &&
        adc_cali_create_scheme_curve_fitting(&caliConfig, &cali[unit - 1]) != ESP_OK)
    {
        cali[unit - 1] = NULL; /* raw conversion fallback below */
    }
    return ERR_OK;
}

static int rawToMv(uint8_t unit, int raw)
{
    int mv = 0;
    if (cali[unit - 1] != NULL && adc_cali_raw_to_voltage(cali[unit - 1], raw, &mv) == ESP_OK)
    {
        return mv;
    }
    return raw * 3100 / 4095; /* uncalibrated estimate (12 dB, 12 bit) */
}

/* Backlog: HAL-04. */
static ErrorCode readRow(RowId row, uint16_t *mv)
{
    if (row >= BOARD_ROW_COUNT || mv == NULL)
    {
        return HAL_UNKNOWN_ID;
    }
    const RowPin *r = &board_rows[row];
    ErrorCode err = unitOpen(r->adc_unit);
    if (err != ERR_OK)
    {
        return err;
    }
    adc_oneshot_unit_handle_t h = units[r->adc_unit - 1];
    /* GPIO is restored after every read: configure it as analog every time. */
    adc_oneshot_chan_cfg_t ch = {.atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT};
    if (adc_oneshot_config_channel(h, r->adc_channel, &ch) != ESP_OK)
    {
        return HAL_IO;
    }
    int raw = 0;
    esp_err_t e = adc_oneshot_read(h, r->adc_channel, &raw);
    if (e == ESP_ERR_TIMEOUT)
    {
        return HAL_BUSY; /* ADC2 in use by the radio */
    }
    if (e != ESP_OK)
    {
        return HAL_IO;
    }
    *mv = (uint16_t)rawToMv(r->adc_unit, raw);
    return ERR_OK;
}

ErrorCode hal_analog_read(RowId row, uint16_t *mv)
{
    if (row >= BOARD_ROW_COUNT || !mv)
    {
        return HAL_UNKNOWN_ID;
    }
    if (!claimAnalog())
    {
        return HAL_BUSY;
    }
    ErrorCode err = platform_row_adc_claim(row);
    if (err != ERR_OK)
    {
        releaseAnalog();
        return err;
    }
    uint16_t value = 0;
    err = readRow(row, &value);
    ErrorCode ready = platform_row_adc_ready(row);
    if (err == ERR_OK && ready != ERR_OK)
    {
        err = ready;
    }
    if (err == ERR_OK && !platform_row_adc_valid(row))
    {
        err = HAL_BUSY;
    }
    ErrorCode restored = platform_row_adc_release(row);
    releaseAnalog();
    if (err == ERR_OK)
    {
        err = restored;
    }
    if (err == ERR_OK)
    {
        *mv = value;
    }
    return err;
}

typedef struct
{
    RowId row;
    uint32_t rate_hz;
    uint16_t *buffer;
    uint32_t count;
    Completion done;
} StreamRequest;

static QueueHandle_t streamQueue;

/* Platform task: runs one stream request at a time with the continuous
 * driver and posts the completion when count samples are converted. */
static void streamTask(void *arg)
{
    (void)arg;
    StreamRequest req;

    for (;;)
    {
        if (xQueueReceive(streamQueue, &req, portMAX_DELAY) != pdTRUE)
        {
            continue;
        }
        ErrorCode status = sampler_analog_start(req.row, req.rate_hz);
        uint8_t owned = status == ERR_OK;
        uint32_t got = 0;
        uint64_t deadline = hal_time_us() + (uint64_t)req.count * 1000000u / req.rate_hz + 2000000u;

        while (status == ERR_OK && got < req.count)
        {
            uint16_t values[128];
            uint16_t count = 0;
            uint16_t selectedMax;
            if (req.count - got > 128)
            {
                selectedMax = (uint16_t)(128);
            }
            else
            {
                selectedMax = (uint16_t)(req.count - got);
            }
            status = sampler_analog_read(values, selectedMax, &count);
            if (status == HAL_BUSY)
            {
                if (hal_time_us() >= deadline)
                {
                    status = HAL_TIMEOUT;
                }
                else
                {
                    status = ERR_OK;
                }
                vTaskDelay(1);
                continue;
            }
            if (status == ERR_OK)
            {
                memcpy(req.buffer + got, values, count * 2u);
                got += count;
            }
        }
        /* Stop/release only the acquisition this worker actually obtained. */
        if (owned)
        {
            ErrorCode stopped;

            do
            {
                stopped = sampler_analog_stop();
                if (stopped == HAL_BUSY)
                {
                    vTaskDelay(1);
                }
            } while (stopped == HAL_BUSY);
            if (status == ERR_OK && stopped != ERR_OK)
            {
                status = stopped;
            }
        }
        if (req.done.queue)
        {
            uint16_t selectedLength;
            if (got > 0xffff)
            {
                selectedLength = (uint16_t)(0xffff);
            }
            else
            {
                selectedLength = (uint16_t)(got);
            }
            HalCompletion notice = {req.done.operation_id, status, selectedLength};

            while (hal_queue_send(req.done.queue, &notice) != ERR_OK)
            {
                vTaskDelay(1);
            }
        }
    }
}

/* Backlog: HAL-04. Starts the stream and returns at once. */
ErrorCode hal_analog_stream(RowId row, uint32_t rate_hz, uint16_t *buffer, uint32_t count,
                            Completion done)
{
    if (row >= BOARD_ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    if (buffer == NULL || count == 0 || rate_hz == 0 || rate_hz > D9_ANALOG_RATE_HZ ||
        board_rows[row].adc_unit != 1)
    {
        return HAL_INVALID_PARAM;
    }
    if (streamQueue == NULL)
    {
        streamQueue = xQueueCreate(1, sizeof(StreamRequest));
        if (streamQueue == NULL || xTaskCreatePinnedToCore(streamTask,
                                                           "adc_stream",
                                                           STREAM_TASK_STACK,
                                                           NULL,
                                                           tskIDLE_PRIORITY + STREAM_TASK_PRIORITY,
                                                           NULL,
                                                           0) != pdPASS)
        {
            return SYS_OUT_OF_MEMORY;
        }
    }
    StreamRequest req = {row, rate_hz, buffer, count, done};
    if (xQueueSend(streamQueue, &req, 0) == pdTRUE)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_BUSY;
    }
}

/* Backlog: HAL-07. Only SIGNAL_GEN_PWM has an analog output. */
ErrorCode hal_analog_write(SignalId signal, uint16_t mv)
{
    static sdm_channel_handle_t sdm;
    if (signal != SIGNAL_GEN_PWM)
    {
        return HAL_UNKNOWN_ID;
    }
    if (mv > 3300)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t inhibited = 0;
    (void)hal_safety_output_state(&inhibited);
    if (mv && inhibited)
    {
        return SAF_OVERCURRENT;
    }
    if (sdm == NULL && mv == 0)
    {
        return hal_signal_write(SIGNAL_GEN_PWM, 0);
    }
    if (sdm == NULL)
    {
        int gpio = -1;

        for (int i = 0; i < BOARD_SIGNAL_COUNT; i++)
        {
            if (board_signals[i].id == SIGNAL_GEN_PWM)
            {
                gpio = board_signals[i].mcu_pin;
            }
        }
        sdm_config_t config = {
            .gpio_num = gpio,
            .clk_src = SDM_CLK_SRC_DEFAULT,
            .sample_rate_hz = 1000000,
        };
        if (sdm_new_channel(&config, &sdm) != ESP_OK ||
            sdm_channel_set_pulse_density(sdm, -128) != ESP_OK || sdm_channel_enable(sdm) != ESP_OK)
        {
            sdm = NULL;
            return HAL_IO;
        }
    }
    int density = (int)mv * 255 / 3300 - 128;
    if (density > 127)
    {
        density = 127;
    }
    (void)hal_safety_output_state(&inhibited);
    if (mv && inhibited)
    {
        density = -128;
    }
    ErrorCode err;
    if (sdm_channel_set_pulse_density(sdm, (int8_t)density) == ESP_OK)
    {
        err = ERR_OK;
    }
    else
    {
        err = HAL_IO;
    }
    (void)hal_safety_output_state(&inhibited);
    if (mv && inhibited)
    {
        (void)sdm_channel_set_pulse_density(sdm, -128);
        return SAF_OVERCURRENT;
    }
    return err;
}

/* MEAS-03: persistent ADC1 DMA source with overflow detection and decimation.
 * claim_analog serializes it against oneshot and legacy finite streams. */
static adc_continuous_handle_t capture_adc;
static uint8_t capture_started;
static uint8_t capture_claimed;
static RowId capture_row;
static DRAM_ATTR _Atomic unsigned sampler_adc_overflow;
static uint32_t capture_rate;
static uint32_t capture_phase;
static uint32_t capture_cursor;
static uint32_t capture_length;
static uint8_t capture_channel;
static uint8_t capture_frame[STREAM_FRAME_BYTES] __attribute__((aligned(4)));

static bool IRAM_ATTR sampler_adc_pool_overflow(adc_continuous_handle_t handle,
                                                const adc_continuous_evt_data_t *event, void *arg)
{
    (void)handle;
    (void)event;
    (void)arg;
    atomic_store_explicit(&sampler_adc_overflow, 1, memory_order_release);
    return false;
}

ErrorCode sampler_analog_start(RowId row, uint32_t rate_hz)
{
    if (row >= BOARD_ROW_COUNT || !rate_hz || rate_hz > D9_ANALOG_RATE_HZ)
    {
        return HAL_INVALID_PARAM;
    }
    if (board_rows[row].adc_unit != 1)
    {
        return HAL_NOT_SUPPORTED; /* SDK DMA ADC1 capability */
    }
    if (!claimAnalog())
    {
        return HAL_BUSY;
    }
    ErrorCode err = platform_row_adc_claim(row);
    if (err != ERR_OK)
    {
        releaseAnalog();
        return err;
    }
    uint8_t preparing = 1;
    capture_row = row;
    capture_claimed = 1;
    capture_rate = rate_hz;
    capture_phase = capture_cursor = capture_length = 0;
    capture_channel = board_rows[row].adc_channel;
    atomic_store(&sampler_adc_overflow, 0);
    err = unitOpen(1);
    if (err != ERR_OK)
    {
        goto failed;
    }
    if (adc_oneshot_del_unit(units[0]) != ESP_OK)
    {
        err = HAL_IO;
        goto failed;
    }
    units[0] = NULL;
    adc_continuous_handle_cfg_t allocation = {.max_store_buf_size = 4096,
                                              .conv_frame_size = STREAM_FRAME_BYTES};
    adc_digi_pattern_config_t pattern = {.atten = ADC_ATTEN_DB_12,
                                         .channel = capture_channel,
                                         .unit = ADC_UNIT_1,
                                         .bit_width = SOC_ADC_DIGI_MAX_BITWIDTH};
    adc_continuous_config_t config = {.pattern_num = 1,
                                      .adc_pattern = &pattern,
                                      .sample_freq_hz = D9_ANALOG_RATE_HZ,
                                      .conv_mode = ADC_CONV_SINGLE_UNIT_1,
                                      .format = ADC_DIGI_OUTPUT_FORMAT_TYPE2};
    adc_continuous_evt_cbs_t callbacks = {.on_pool_ovf = sampler_adc_pool_overflow};
    if (adc_continuous_new_handle(&allocation, &capture_adc) != ESP_OK ||
        adc_continuous_config(capture_adc, &config) != ESP_OK ||
        adc_continuous_register_event_callbacks(capture_adc, &callbacks, NULL) != ESP_OK ||
        adc_continuous_start(capture_adc) != ESP_OK)
    {
        err = HAL_IO;
        goto failed;
    }
    capture_started = 1;
    err = platform_row_adc_ready(row);
    preparing = 0;
    if (err != ERR_OK)
    {
        goto failed;
    }
    return ERR_OK;
failed:
    if (preparing)
    {
        (void)platform_row_adc_ready(row);
    }

    while (sampler_analog_stop() == HAL_BUSY)
    {
        vTaskDelay(1);
    }
    return err;
}

ErrorCode sampler_analog_read(uint16_t *samples, uint16_t max, uint16_t *count)
{
    if (!samples || !max || !count)
    {
        return HAL_INVALID_PARAM;
    }
    *count = 0;
    if (!capture_started)
    {
        return HAL_BUSY;
    }
    if (!platform_row_adc_valid(capture_row))
    {
        return HAL_IO;
    }
    if (atomic_load_explicit(&sampler_adc_overflow, memory_order_acquire))
    {
        return HAL_IO;
    }
    if (capture_cursor == capture_length)
    {
        capture_cursor = capture_length = 0;
        esp_err_t err = adc_continuous_read(
            capture_adc, capture_frame, sizeof capture_frame, &capture_length, 0);
        if (err == ESP_ERR_TIMEOUT)
        {
            return HAL_BUSY;
        }
        if (err != ESP_OK || capture_length % SOC_ADC_DIGI_RESULT_BYTES)
        {
            return HAL_IO;
        }
    }

    while (capture_cursor < capture_length && *count < max)
    {
        const adc_digi_output_data_t *data = (const void *)(capture_frame + capture_cursor);
        capture_cursor += SOC_ADC_DIGI_RESULT_BYTES;
        if (data->type2.channel != capture_channel || data->type2.unit != 0)
        {
            return HAL_IO;
        }
        capture_phase += capture_rate;
        if (capture_phase >= D9_ANALOG_RATE_HZ)
        {
            capture_phase -= D9_ANALOG_RATE_HZ;
            samples[(*count)++] = (uint16_t)rawToMv(1, data->type2.data);
        }
    }
    if (atomic_load_explicit(&sampler_adc_overflow, memory_order_acquire) ||
        !platform_row_adc_valid(capture_row))
    {
        *count = 0;
        return HAL_IO;
    }
    if (*count)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_BUSY;
    }
}

ErrorCode sampler_analog_stop(void)
{
    if (!capture_claimed)
    {
        return ERR_OK;
    }
    if (capture_started)
    {
        if (adc_continuous_stop(capture_adc) != ESP_OK)
        {
            return HAL_BUSY;
        }
        capture_started = 0;
    }
    if (capture_adc)
    {
        if (adc_continuous_deinit(capture_adc) != ESP_OK)
        {
            return HAL_BUSY;
        }
        capture_adc = NULL;
    }
    ErrorCode restored = platform_row_adc_release(capture_row);
    capture_claimed = 0;
    releaseAnalog();
    if (restored == ERR_OK)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}
