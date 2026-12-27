/**
 * @file hal_pwm_capture_esp32s3.c
 * @brief HAL "pwm_capture" on ESP32-S3: square wave with LEDC, edge capture
 *        with the MCPWM capture unit. Backlog: HAL-07.
 *
 * PWM: one LEDC timer and channel per active pin (at most 4). Resolution
 * from the frequency: bits = log2(80 MHz / Hz), at most 13 (at 1 MHz 6 bits
 * remain); impossible frequency -> HAL_INVALID_PARAM; *real_hz = frequency
 * really obtained. Capture: both edges; the callback stores time and level;
 * at the end of the window (one-shot esp_timer) a HalCompletion with
 * length = number of edges. Only one capture at a time (else HAL_BUSY).
 */
#include <string.h>
#include <stdatomic.h>
#include "hal_system.h"

#include "driver/gpio.h"
#include "row_gpio_esp32s3.h"
#include "driver/ledc.h"
#include "driver/mcpwm_cap.h"
#include "esp_timer.h"

#include "board.h"
#include "error_codes.h"
#include "hal_platform_services.h"
#include "hal_pwm_capture.h"

#define PWM_SLOTS 4
#define APB_HZ 80000000u
#define MAX_BITS 13

typedef struct
{
    uint8_t used;
    uint8_t gpio;
} PwmSlot;

static PwmSlot slots[PWM_SLOTS];
static atomic_flag pwm_guard = ATOMIC_FLAG_INIT;

static int pinGpio(PinRef pin)
{
    if (pin.is_signal > 1)
    {
        return -1;
    }
    if (!pin.is_signal)
    {
        if (pin.id < BOARD_ROW_COUNT)
        {
            return board_rows[pin.id].mcu_pin;
        }
        else
        {
            return -1;
        }
    }

    for (int i = 0; i < BOARD_SIGNAL_COUNT; i++)
    {
        if (board_signals[i].id == (SignalId)pin.id)
        {
            return board_signals[i].mcu_pin;
        }
    }
    return -1;
}

/* Backlog: HAL-07. */
static ErrorCode pwmStart(PinRef pin, uint32_t hz, uint16_t duty_permille, uint32_t *real_hz)
{
    int gpio = pinGpio(pin);
    if (gpio < 0)
    {
        return HAL_UNKNOWN_ID;
    }
    if (hz == 0 || duty_permille > 1000)
    {
        return HAL_INVALID_PARAM;
    }
    int bits = 0;

    while (bits < MAX_BITS && (APB_HZ / hz) >= (2u << bits))
    {
        bits++;
    }
    if (bits < 1)
    {
        return HAL_INVALID_PARAM;
    }
    int slot = -1;

    for (int i = 0; i < PWM_SLOTS; i++)
    {
        if (slots[i].used && slots[i].gpio == gpio)
        {
            slot = i;
        }
    }

    for (int i = 0; i < PWM_SLOTS && slot < 0; i++)
    {
        if (!slots[i].used)
        {
            slot = i;
        }
    }
    if (slot < 0)
    {
        return HAL_BUSY;
    }
    uint8_t fresh = !slots[slot].used;
    if (fresh && !pin.is_signal)
    {
        ErrorCode claim = platform_row_digital_claim((uint16_t)(1u << pin.id));
        if (claim != ERR_OK)
        {
            return claim;
        }
    }
    ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = (ledc_timer_bit_t)bits,
        .timer_num = (ledc_timer_t)slot,
        .freq_hz = hz,
        .clk_cfg = LEDC_USE_APB_CLK,
    };
    if (ledc_timer_config(&timer) != ESP_OK)
    {
        if (fresh && !pin.is_signal)
        {
            platform_row_digital_release((uint16_t)(1u << pin.id));
        }
        return HAL_INVALID_PARAM;
    }
    slots[slot] = (PwmSlot){1, (uint8_t)gpio};
    uint32_t max_duty = (1u << bits);
    uint32_t selectedDuty;
    if (duty_permille == 1000)
    {
        selectedDuty = 0;
    }
    else
    {
        selectedDuty = (max_duty * duty_permille + 500u) / 1000u;
    }
    ledc_channel_config_t channel = {
        .gpio_num = gpio,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = (ledc_channel_t)slot,
        .timer_sel = (ledc_timer_t)slot,
        .duty = selectedDuty,
        .hpoint = 0,
    };
    if (ledc_channel_config(&channel) != ESP_OK)
    {
        return HAL_IO;
    }
    if ((duty_permille == 0 || duty_permille == 1000) &&
        ledc_stop(LEDC_LOW_SPEED_MODE, (ledc_channel_t)slot, duty_permille == 1000) != ESP_OK)
    {
        return HAL_IO;
    }
    if (real_hz != NULL)
    {
        *real_hz = ledc_get_freq(LEDC_LOW_SPEED_MODE, (ledc_timer_t)slot);
    }
    return ERR_OK;
}

static ErrorCode pwm_stop(PinRef pin)
{
    int gpio = pinGpio(pin);
    if (gpio < 0)
    {
        return HAL_UNKNOWN_ID;
    }

    for (int i = 0; i < PWM_SLOTS; i++)
    {
        if (slots[i].used && slots[i].gpio == gpio)
        {
            if (ledc_stop(LEDC_LOW_SPEED_MODE, (ledc_channel_t)i, 0) != ESP_OK)
            {
                return HAL_IO;
            }
            if (ledc_timer_pause(LEDC_LOW_SPEED_MODE, (ledc_timer_t)i) != ESP_OK)
            {
                return HAL_IO;
            }
            slots[i].used = 0;
            if (!pin.is_signal)
            {
                platform_row_digital_release((uint16_t)(1u << pin.id));
            }
        }
    }
    return ERR_OK;
}

/* Task-side serialization: Safety and Runtime may stop different pins.
 * Do not block or spin across SDK calls; the owner retries HAL_BUSY. */
ErrorCode hal_pwm_start(PinRef pin, uint32_t hz, uint16_t duty, uint32_t *actual)
{
    if (atomic_flag_test_and_set_explicit(&pwm_guard, memory_order_acquire))
    {
        return HAL_BUSY;
    }
    uint8_t inhibited = 0;
    ErrorCode err = hal_safety_output_state(&inhibited);
    if (err == ERR_OK)
    {
        if (inhibited)
        {
            err = SAF_OVERCURRENT;
        }
        else
        {
            err = pwmStart(pin, hz, duty, actual);
        }
    }
    uint8_t after = 0;
    ErrorCode safety = hal_safety_output_state(&after);
    if (err == ERR_OK && (safety != ERR_OK || after))
    {
        if (safety != ERR_OK)
        {
            err = safety;
        }
        else
        {
            err = SAF_OVERCURRENT;
        }
        (void)pwm_stop(pin);
    }
    atomic_flag_clear_explicit(&pwm_guard, memory_order_release);
    return err;
}

ErrorCode hal_pwm_stop(PinRef pin)
{
    if (atomic_flag_test_and_set_explicit(&pwm_guard, memory_order_acquire))
    {
        return HAL_BUSY;
    }
    ErrorCode err = pwm_stop(pin);
    atomic_flag_clear_explicit(&pwm_guard, memory_order_release);
    return err;
}

/* MEAS-02: the worker exclusively owns hardware lifetime. ISR storage and
 * job state are guarded; queue pressure never drops the terminal notice. */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

typedef enum
{
    CAP_IDLE,
    CAP_QUEUED,
    CAP_RUNNING,
    CAP_FINISHING,
    CAP_NOTICE
} CaptureState;

typedef struct
{
    CaptureState state;
    RowId row;
    uint8_t canceled;
    uint8_t overflow;
    uint8_t first;
    uint8_t channelOn;
    uint8_t timerOn;
    uint8_t timerStarted;
    uint8_t gpioOwned;
    uint32_t resolution_hz;
    uint32_t startTicks;
    uint64_t deadline;
    Edge *buffer;
    uint16_t max;
    uint16_t count;
    Completion done;
    ErrorCode status;
    mcpwm_cap_timer_handle_t timer;
    mcpwm_cap_channel_handle_t channel;
} Capture;

static Capture cap;
static portMUX_TYPE capture_guard = portMUX_INITIALIZER_UNLOCKED;
static TaskHandle_t capture_worker;

static bool onEdge(mcpwm_cap_channel_handle_t channel, const mcpwm_capture_event_data_t *event,
                   void *arg)
{
    (void)channel;
    (void)arg;
    portENTER_CRITICAL_ISR(&capture_guard);
    if (cap.state == CAP_RUNNING && !cap.canceled && (uint64_t)esp_timer_get_time() < cap.deadline)
    {
        if (cap.first)
        {
            cap.startTicks = event->cap_value;
            cap.first = 0;
        }
        if (cap.count == cap.max)
        {
            cap.overflow = 1;
        }
        else
        {
            uint32_t ticks = event->cap_value - cap.startTicks;
            cap.buffer[cap.count++] =
                (Edge){(uint32_t)((uint64_t)ticks * 1000000u / cap.resolution_hz),
                       event->cap_edge == MCPWM_CAP_EDGE_POS};
        }
    }
    portEXIT_CRITICAL_ISR(&capture_guard);
    return false;
}

static ErrorCode captureOpen(void)
{
    mcpwm_capture_timer_config_t timer = {.group_id = 0, .clk_src = MCPWM_CAPTURE_CLK_SRC_DEFAULT};
    mcpwm_capture_channel_config_t channel = {.gpio_num = board_rows[cap.row].mcu_pin,
                                              .prescale = 1,
                                              .flags.pos_edge = 1,
                                              .flags.neg_edge = 1};
    mcpwm_capture_event_callbacks_t callbacks = {.on_cap = onEdge};
    if (mcpwm_new_capture_timer(&timer, &cap.timer) != ESP_OK ||
        mcpwm_new_capture_channel(cap.timer, &channel, &cap.channel) != ESP_OK ||
        mcpwm_capture_timer_get_resolution(cap.timer, &cap.resolution_hz) != ESP_OK ||
        mcpwm_capture_channel_register_event_callbacks(cap.channel, &callbacks, NULL) != ESP_OK)
    {
        return HAL_IO;
    }
    portENTER_CRITICAL(&capture_guard);
    cap.state = CAP_RUNNING;
    portEXIT_CRITICAL(&capture_guard);
    if (mcpwm_capture_channel_enable(cap.channel) != ESP_OK)
    {
        return HAL_IO;
    }
    cap.channelOn = 1;
    if (mcpwm_capture_timer_enable(cap.timer) != ESP_OK)
    {
        return HAL_IO;
    }
    cap.timerOn = 1;
    if (mcpwm_capture_timer_start(cap.timer) != ESP_OK)
    {
        return HAL_IO;
    }
    cap.timerStarted = 1;
    return ERR_OK;
}

static ErrorCode captureClose(void)
{
    if (cap.timerStarted)
    {
        if (mcpwm_capture_timer_stop(cap.timer) != ESP_OK)
        {
            return HAL_BUSY;
        }
        cap.timerStarted = 0;
    }
    if (cap.channelOn)
    {
        if (mcpwm_capture_channel_disable(cap.channel) != ESP_OK)
        {
            return HAL_BUSY;
        }
        cap.channelOn = 0;
    }
    if (cap.channel)
    {
        if (mcpwm_del_capture_channel(cap.channel) != ESP_OK)
        {
            return HAL_BUSY;
        }
        cap.channel = NULL;
    }
    if (cap.timerOn)
    {
        if (mcpwm_capture_timer_disable(cap.timer) != ESP_OK)
        {
            return HAL_BUSY;
        }
        cap.timerOn = 0;
    }
    if (cap.timer)
    {
        if (mcpwm_del_capture_timer(cap.timer) != ESP_OK)
        {
            return HAL_BUSY;
        }
        cap.timer = NULL;
    }
    if (cap.gpioOwned)
    {
        platform_row_digital_release((uint16_t)(1u << cap.row));
        cap.gpioOwned = 0;
    }
    return ERR_OK;
}

static void captureRun(void *argument)
{
    (void)argument;

    for (;;)
    {
        uint32_t selectedWaitTicks;
        if (pdMS_TO_TICKS(1))
        {
            selectedWaitTicks = pdMS_TO_TICKS(1);
        }
        else
        {
            selectedWaitTicks = 1;
        }
        (void)ulTaskNotifyTake(pdTRUE, selectedWaitTicks);
        portENTER_CRITICAL(&capture_guard);
        CaptureState state = cap.state;
        portEXIT_CRITICAL(&capture_guard);
        if (state == CAP_QUEUED)
        {
            ErrorCode err = captureOpen();
            portENTER_CRITICAL(&capture_guard);
            if (err != ERR_OK)
            {
                cap.status = err;
                cap.state = CAP_FINISHING;
            }
            state = cap.state;
            portEXIT_CRITICAL(&capture_guard);
        }
        if (state == CAP_RUNNING)
        {
            portENTER_CRITICAL(&capture_guard);
            if (cap.canceled || (uint64_t)esp_timer_get_time() >= cap.deadline)
            {
                cap.state = CAP_FINISHING;
            }
            state = cap.state;
            portEXIT_CRITICAL(&capture_guard);
        }
        if (state == CAP_FINISHING && captureClose() == ERR_OK)
        {
            portENTER_CRITICAL(&capture_guard);
            cap.state = CAP_NOTICE;
            state = CAP_NOTICE;
            portEXIT_CRITICAL(&capture_guard);
        }
        if (state == CAP_NOTICE)
        {
            portENTER_CRITICAL(&capture_guard);
            ErrorCode selectedStatus;
            if (cap.canceled)
            {
                selectedStatus = HAL_TIMEOUT;
            }
            else
            {
                if (cap.status)
                {
                    selectedStatus = cap.status;
                }
                else
                {
                    if (cap.overflow)
                    {
                        selectedStatus = HAL_IO;
                    }
                    else
                    {
                        selectedStatus = ERR_OK;
                    }
                }
            }
            HalCompletion notice = {cap.done.operation_id, selectedStatus, cap.count};
            Completion done = cap.done;
            portEXIT_CRITICAL(&capture_guard);
            if (!done.queue || hal_queue_send(done.queue, &notice) == ERR_OK)
            {
                portENTER_CRITICAL(&capture_guard);
                cap.state = CAP_IDLE;
                portEXIT_CRITICAL(&capture_guard);
            }
        }
    }
}

ErrorCode hal_capture_edges(RowId row, uint32_t window_us, Edge *buffer, uint16_t max,
                            Completion done)
{
    if (row >= BOARD_ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    if (!buffer || !max || !window_us)
    {
        return HAL_INVALID_PARAM;
    }
    portENTER_CRITICAL(&capture_guard);
    if (cap.state != CAP_IDLE)
    {
        portEXIT_CRITICAL(&capture_guard);
        return HAL_BUSY;
    }
    ErrorCode claim = platform_row_digital_claim((uint16_t)(1u << row));
    if (claim != ERR_OK)
    {
        portEXIT_CRITICAL(&capture_guard);
        return claim;
    }
    cap = (Capture){.gpioOwned = 1,
                    .state = CAP_QUEUED,
                    .row = row,
                    .first = 1,
                    .buffer = buffer,
                    .max = max,
                    .done = done,
                    .deadline = (uint64_t)esp_timer_get_time() + window_us};
    portEXIT_CRITICAL(&capture_guard);
    if (!capture_worker &&
        xTaskCreatePinnedToCore(captureRun, "edge_capture", 4096, NULL, 4, &capture_worker, 0) !=
            pdPASS)
    {
        portENTER_CRITICAL(&capture_guard);
        cap.state = CAP_IDLE;
        cap.gpioOwned = 0;
        platform_row_digital_release((uint16_t)(1u << row));
        portEXIT_CRITICAL(&capture_guard);
        return SYS_OUT_OF_MEMORY;
    }
    xTaskNotifyGive(capture_worker);
    return ERR_OK;
}

ErrorCode hal_capture_cancel(void)
{
    portENTER_CRITICAL(&capture_guard);
    if (cap.state != CAP_IDLE)
    {
        cap.canceled = 1;
    }
    portEXIT_CRITICAL(&capture_guard);
    if (capture_worker)
    {
        xTaskNotifyGive(capture_worker);
    }
    return ERR_OK;
}

ErrorCode hal_capture_quiescent(void)
{
    portENTER_CRITICAL(&capture_guard);
    ErrorCode err;
    if (cap.state == CAP_IDLE)
    {
        err = ERR_OK;
    }
    else
    {
        err = HAL_BUSY;
    }
    portEXIT_CRITICAL(&capture_guard);
    return err;
}
