/**
 * @file hal_system_esp32s3.c
 * @brief HAL "system" on ESP32-S3: watchdog, reset reason, restart, load,
 *        free memory (HAL-03) and the interrupt ring (HAL-12).
 */
#include "esp_heap_caps.h"
#include "esp_random.h"
#include <string.h>
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include <stdatomic.h>
#include "hal_storage.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "error_codes.h"
#include "hal_system.h"
#include "hal_platform_services.h"
#include "board.h"
#include "esp_mac.h"

ErrorCode hal_boot_identity(uint8_t out[16])
{
    if (!out)
    {
        return HAL_INVALID_PARAM;
    }
    /* Correlation only: RF-off random output is not credential entropy. */
    esp_fill_random(out, 16);
    uint8_t bits = 0;

    for (unsigned index = 0; index < 16; index++)
    {
        bits |= out[index];
    }
    if (!bits)
    {
        return HAL_IO;
    }
    return ERR_OK;
}

/* FW-02: independent of the five firmware contexts and their watchdog feed.
 * It also covers a yielding initialization stall that keeps idle tasks alive. */
static esp_timer_handle_t boot_guard_timer;
static atomic_uint boot_guard_armed;

static void bootGuardExpired(void *argument)
{
    (void)argument;
    if (atomic_exchange(&boot_guard_armed, 0))
    {
        (void)hal_safety_output_inhibit();
        esp_restart();
    }
}

ErrorCode hal_boot_guard_start(uint32_t timeout_ms)
{
    if (!timeout_ms)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    ErrorCode err = hal_boot_info(&slot, &trial, &failed);
    if (err != ERR_OK || !trial)
    {
        return err;
    }
    if (atomic_load(&boot_guard_armed))
    {
        return ERR_OK;
    }
    if (!boot_guard_timer)
    {
        const esp_timer_create_args_t args = {.callback = bootGuardExpired,
                                              .name = "sbb_boot_trial"};
        if (esp_timer_create(&args, &boot_guard_timer) != ESP_OK)
        {
            return HAL_IO;
        }
    }
    int64_t remaining = (int64_t)((uint64_t)timeout_ms * 1000u) - esp_timer_get_time();
    atomic_store(&boot_guard_armed, 1);
    int conditionMatches;
    if (remaining > 0)
    {
        conditionMatches =
            (esp_timer_start_once(boot_guard_timer, (uint64_t)remaining) != ESP_OK) != 0;
    }
    else
    {
        conditionMatches = (esp_timer_start_once(boot_guard_timer, 1) != ESP_OK) != 0;
    }
    if (conditionMatches)
    {
        atomic_store(&boot_guard_armed, 0);
        return HAL_IO;
    }
    return ERR_OK;
}

ErrorCode hal_boot_guard_finish(void)
{
    atomic_store(&boot_guard_armed, 0);
    if (boot_guard_timer)
    {
        esp_err_t err = esp_timer_stop(boot_guard_timer);
        if (err != ESP_OK && err != ESP_ERR_INVALID_STATE)
        {
            return HAL_IO;
        }
    }
    return ERR_OK;
}

/* Backlog: HAL-03. Task watchdog; the calling task is subscribed. */
ErrorCode hal_watchdog_start(uint32_t timeout_ms)
{
    if (timeout_ms == 0)
    {
        return HAL_INVALID_PARAM;
    }
    const esp_task_wdt_config_t config = {
        .timeout_ms = timeout_ms,
        .idle_core_mask = 0,
        .trigger_panic = true,
    };
    if (esp_task_wdt_reconfigure(&config) != ESP_OK && esp_task_wdt_init(&config) != ESP_OK)
    {
        return HAL_IO;
    }
    esp_err_t err = esp_task_wdt_add(NULL);
    if ((err == ESP_OK || esp_task_wdt_status(NULL) == ESP_OK))
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}

ErrorCode hal_watchdog_feed(void)
{
    if (esp_task_wdt_reset() == ESP_OK)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}

/* Backlog: HAL-03. */
ErrorCode hal_reset_reason(ResetReason *reason)
{
    if (reason == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    switch (esp_reset_reason())
    {
        case ESP_RST_TASK_WDT:
        case ESP_RST_INT_WDT:
        case ESP_RST_WDT:
            *reason = RESET_WATCHDOG;
            break;
        case ESP_RST_PANIC:
            *reason = RESET_CRASH;
            break;
        case ESP_RST_SW:
            *reason = RESET_COMMAND;
            break;
        case ESP_RST_BROWNOUT:
            *reason = RESET_BROWNOUT;
            break;
        case ESP_RST_POWERON:
        default:
            *reason = RESET_POWER_ON;
            break;
    }
    return ERR_OK;
}

ErrorCode hal_restart(void)
{
    esp_restart();
    return ERR_OK; /* not reached */
}

/* Backlog: HAL-03. Load = 100% - idle share of both cores since the last
 * call (needs CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS). */
ErrorCode hal_cpu_load(uint8_t *percent)
{
    static configRUN_TIME_COUNTER_TYPE previous[2];
    static uint64_t last_time;
    static uint8_t sampled;
    if (percent == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    configRUN_TIME_COUNTER_TYPE idle[2] = {
        ulTaskGetIdleRunTimeCounterForCore(0),
        ulTaskGetIdleRunTimeCounterForCore(1),
    };
    uint64_t now = (uint64_t)esp_timer_get_time();
    uint64_t span = (now - last_time) * 2u;
    /* Modular subtraction in the SDK counter type survives 32-bit wrap. */
    uint64_t idleSpan = (uint64_t)(configRUN_TIME_COUNTER_TYPE)(idle[0] - previous[0]) +
                        (uint64_t)(configRUN_TIME_COUNTER_TYPE)(idle[1] - previous[1]);
    if (!sampled || !span || idleSpan >= span)
    {
        *percent = 0;
    }
    else
    {
        *percent = (uint8_t)(100u - idleSpan * 100u / span);
    }
    previous[0] = idle[0];
    previous[1] = idle[1];
    last_time = now;
    sampled = 1;
    return ERR_OK;
}

ErrorCode hal_memory_free(uint32_t *internal_bytes, uint32_t *psram_bytes)
{
    if (internal_bytes == NULL || psram_bytes == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    *internal_bytes = (uint32_t)heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    *psram_bytes = (uint32_t)heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    return ERR_OK;
}

/* ------------------------------------------------------------------------ */
/* Backlog: HAL-12. Interrupts with an immediate part.                       */
/*                                                                           */
/* The immediate part (irq_immediate) only reads the time and the level,     */
/* writes an IrqEvent into a static ring of 64 entries (D26) and sends a     */
/* wake notice (operation_id 0) to the queue given to hal_irq_set_notify.    */
/* Everything else (dispatch to subscribers) happens outside the interrupt   */
/* (BUS-04). One producer (the GPIO ISR) and one consumer (hal_irq_take):    */
/* head is written only by the consumer, tail only by the producer.          */
/* ------------------------------------------------------------------------ */
#include "driver/gpio.h"
#include "hal/gpio_ll.h"
#include "soc/gpio_struct.h"
#include "esp_intr_alloc.h"
#include "safety_alert_esp32s3.h"
#include "freertos/queue.h"

#include "decisions.h"
#include "platform_esp32s3.h"

#define IRQ_RING D26_IRQ_RING_SIZE
#define IRQ_SOURCES (BOARD_ROW_COUNT + BOARD_SIGNAL_COUNT)

typedef struct
{
    uint16_t network;
    uint8_t gpio;
} IrqArg;

/* IRQ_RING + 1 slots: one stays free so that head == tail means empty. */
static IrqEvent irq_ring[IRQ_RING + 1];
static volatile uint8_t irq_head; /* next entry to take (consumer) */
static volatile uint8_t irq_tail; /* next entry to write (producer) */
static volatile uint32_t irqLostCount;
static volatile uint32_t irqMaxUs;
static volatile uint32_t irqEvents;
static HalQueue *volatile irq_queue;
static IrqArg irqArgs[IRQ_SOURCES];
static bool isr_service_ready;

static void IRAM_ATTR irqImmediate(void *arg)
{
    const uint64_t now = (uint64_t)esp_timer_get_time(); /* first of all */
    const IrqArg *source = arg;
    const uint32_t level = (uint32_t)gpio_ll_get_level(&GPIO, source->gpio);
    const uint8_t tail = irq_tail;
    const uint8_t next = (uint8_t)((tail + 1u) % (IRQ_RING + 1u));
    irqEvents++;
    if (next == __atomic_load_n(&irq_head, __ATOMIC_ACQUIRE))
    {
        irqLostCount++;
    }
    else
    {
        irq_ring[tail] = (IrqEvent){source->network, 0, level, now};
        __atomic_store_n(&irq_tail, next, __ATOMIC_RELEASE);
        HalQueue *queue = irq_queue;
        if (queue != NULL)
        {
            const HalCompletion wake = {HAL_OPERATION_WAKE, ERR_OK, 0};
            BaseType_t woken = pdFALSE;
            (void)xQueueSendFromISR((QueueHandle_t)queue, &wake, &woken);
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
            /* The IRQ ring is Runtime-owned; notify its combined wait too. */
            if (hal_runtime_deadline_signal())
            {
                woken = pdTRUE;
            }
#endif
            if (woken)
            {
                portYIELD_FROM_ISR();
            }
        }
    }
    const uint32_t spent = (uint32_t)((uint64_t)esp_timer_get_time() - now);
    if (spent > irqMaxUs)
    {
        irqMaxUs = spent;
    }
}

/* Backlog: HAL-12. Rows are ids 0-15, signals follow in the argument table. */
ErrorCode hal_interrupt_register(PinRef pin, EdgeKind edge, uint16_t network)
{
    int slot;
    uint8_t gpio;
    if (!pin.is_signal)
    {
        if (pin.id >= BOARD_ROW_COUNT)
        {
            return HAL_UNKNOWN_ID;
        }
        slot = pin.id;
        gpio = board_rows[pin.id].mcu_pin;
    }
    else
    {
        slot = -1;

        for (int i = 0; i < BOARD_SIGNAL_COUNT; i++)
        {
            if (board_signals[i].id == pin.id)
            {
                slot = BOARD_ROW_COUNT + i;
                gpio = board_signals[i].mcu_pin;
                break;
            }
        }
        if (slot < 0)
        {
            return HAL_UNKNOWN_ID;
        }
    }
    gpio_int_type_t type;
    switch (edge)
    {
        case EDGE_RISING:
            type = GPIO_INTR_POSEDGE;
            break;
        case EDGE_FALLING:
            type = GPIO_INTR_NEGEDGE;
            break;
        case EDGE_BOTH:
            type = GPIO_INTR_ANYEDGE;
            break;
        default:
            return HAL_INVALID_PARAM;
    }
    if (!isr_service_ready)
    {
        esp_err_t err = gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
        if (err != ESP_OK)
        {
            return HAL_IO;
        }
        isr_service_ready = true;
    }
    irqArgs[slot] = (IrqArg){network, gpio};
    (void)gpio_isr_handler_remove((gpio_num_t)gpio);
    if (gpio_set_direction((gpio_num_t)gpio, GPIO_MODE_INPUT) != ESP_OK ||
        gpio_set_intr_type((gpio_num_t)gpio, type) != ESP_OK ||
        gpio_isr_handler_add((gpio_num_t)gpio, irqImmediate, &irqArgs[slot]) != ESP_OK ||
        gpio_intr_enable((gpio_num_t)gpio) != ESP_OK)
    {
        return HAL_IO;
    }
    return ERR_OK;
}

ErrorCode hal_irq_set_notify(HalQueue *queue)
{
    irq_queue = queue;
    return ERR_OK;
}

/* Backlog: HAL-12. Takes the oldest event; empty ring -> HAL_EMPTY. */
ErrorCode hal_irq_take(IrqEvent *event)
{
    if (event == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    const uint8_t head = irq_head;
    if (head == __atomic_load_n(&irq_tail, __ATOMIC_ACQUIRE))
    {
        return HAL_EMPTY;
    }
    *event = irq_ring[head];
    __atomic_store_n(&irq_head, (uint8_t)((head + 1u) % (IRQ_RING + 1u)), __ATOMIC_RELEASE);
    return ERR_OK;
}

ErrorCode hal_irq_lost(uint32_t *lost)
{
    if (lost == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    *lost = irqLostCount;
    return ERR_OK;
}

/* Backlog: HAL-12. Platform-only statistics for the bench (irq_stats). */
void esp32s3IrqStats(uint32_t *events, uint32_t *max_us)
{
    *events = irqEvents;
    *max_us = irqMaxUs;
}

/* COM-02: factory MAC in a zero-extended 64-bit identifier. */
ErrorCode hal_unique_id(uint64_t *id)
{
    if (!id)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t mac[6];
    if (esp_efuse_mac_get_default(mac) != ESP_OK)
    {
        return HAL_IO;
    }
    *id = 0;

    for (unsigned i = 0; i < sizeof mac; i++)
    {
        *id = (*id << 8) | mac[i];
    }
    return ERR_OK;
}

/* Backlog: SAF-01. Only the platform reads the BSP. */
ErrorCode hal_board_limits(uint16_t *fixed, uint16_t *matrix)
{
    if (!fixed || !matrix)
    {
        return HAL_INVALID_PARAM;
    }
    *fixed = board_limits.fixed_limit_ma;
    *matrix = board_limits.matrix_switch_ma;
    return ERR_OK;
}

/* SAF-02. ISR code/data are IRAM/DRAM. No BSP/flash reads, HAL calls, log,
 * allocation or I2C inside this handler. One short mux also serializes EN
 * writes on the other core; a late enable cannot undo an interrupt's inhibit.
 */
static portMUX_TYPE safety_mux = portMUX_INITIALIZER_UNLOCKED;
static uint8_t safety_gpio;
static uint8_t safety_en_gpio;
static uint8_t safety_armed;
static uint8_t safety_latched;
static uint8_t safety_inhibited;
static HalQueue *safety_notify;

static void IRAM_ATTR safety_alert_isr(void *arg)
{
    (void)arg;
    portENTER_CRITICAL_ISR(&safety_mux);
    uint8_t notify = !safety_latched;
    safety_latched = safety_inhibited = 1;
    gpio_ll_set_level(&GPIO, safety_en_gpio, 0);
    portEXIT_CRITICAL_ISR(&safety_mux);
    if (notify && safety_notify)
    {
        HalCompletion c = {HAL_OPERATION_SAFETY_ALERT, ERR_OK, 0};
        BaseType_t woken = pdFALSE;
        (void)xQueueSendFromISR((QueueHandle_t)safety_notify, &c, &woken);
        if (woken)
        {
            portYIELD_FROM_ISR();
        }
    }
}

ErrorCode platform_safety_vport_write(uint8_t gpio, uint8_t level)
{
    portENTER_CRITICAL(&safety_mux);
    ErrorCode err;
    if (level && safety_inhibited)
    {
        err = SAF_OVERCURRENT;
    }
    else
    {
        err = ERR_OK;
    }
    if (err == ERR_OK)
    {
        gpio_ll_set_level(&GPIO, gpio, (level != 0));
    }
    portEXIT_CRITICAL(&safety_mux);
    return err;
}

ErrorCode hal_safety_alert_arm(HalQueue *queue)
{
    if (!queue)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t alert = 255;
    uint8_t en = 255;

    for (unsigned i = 0; i < BOARD_SIGNAL_COUNT; ++i)
    {
        if (board_signals[i].id == SIGNAL_CURRENT_ALERT)
        {
            alert = board_signals[i].mcu_pin;
        }
        if (board_signals[i].id == SIGNAL_VPORT_EN)
        {
            en = board_signals[i].mcu_pin;
        }
    }
    if (alert == 255 || en == 255)
    {
        return HAL_UNKNOWN_ID;
    }
    if (gpio_set_level(en, 0) != ESP_OK || gpio_set_direction(en, GPIO_MODE_INPUT_OUTPUT) != ESP_OK)
    {
        return HAL_IO;
    }
    if (!isr_service_ready)
    {
        if (gpio_install_isr_service(ESP_INTR_FLAG_IRAM) != ESP_OK)
        {
            return HAL_IO;
        }
        isr_service_ready = true;
    }
    gpio_config_t config = {.pin_bit_mask = 1ULL << alert,
                            .mode = GPIO_MODE_INPUT,
                            .pull_up_en = GPIO_PULLUP_ENABLE,
                            .pull_down_en = GPIO_PULLDOWN_DISABLE,
                            .intr_type = GPIO_INTR_NEGEDGE};
    if (gpio_config(&config) != ESP_OK)
    {
        return HAL_IO;
    }
    portENTER_CRITICAL(&safety_mux);
    safety_gpio = alert;
    safety_en_gpio = en;
    safety_notify = queue;
    safety_armed = 1;
    portEXIT_CRITICAL(&safety_mux);
    (void)gpio_isr_handler_remove((gpio_num_t)alert);
    if (gpio_isr_handler_add((gpio_num_t)alert, safety_alert_isr, NULL) != ESP_OK ||
        gpio_intr_enable((gpio_num_t)alert) != ESP_OK)
    {
        return HAL_IO;
    }
    uint8_t active;
    uint8_t latched;
    (void)hal_safety_alert_state(&active, &latched);
    if (active)
    {
        portENTER_CRITICAL(&safety_mux);
        safety_latched = safety_inhibited = 1;
        gpio_ll_set_level(&GPIO, safety_en_gpio, 0);
        portEXIT_CRITICAL(&safety_mux);
        HalCompletion c = {HAL_OPERATION_SAFETY_ALERT, ERR_OK, 0};
        (void)hal_queue_send(queue, &c);
    }
    return ERR_OK;
}

ErrorCode hal_safety_alert_state(uint8_t *active, uint8_t *latched)
{
    if (!active || !latched)
    {
        return HAL_INVALID_PARAM;
    }
    portENTER_CRITICAL(&safety_mux);
    uint8_t armed = safety_armed;
    *active = armed && !gpio_ll_get_level(&GPIO, safety_gpio);
    *latched = safety_latched;
    portEXIT_CRITICAL(&safety_mux);
    if (armed)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_INVALID_PARAM;
    }
}

ErrorCode hal_safety_output_inhibit(void)
{
    portENTER_CRITICAL(&safety_mux);
    uint8_t armed = safety_armed;
    safety_inhibited = 1;
    if (armed)
    {
        gpio_ll_set_level(&GPIO, safety_en_gpio, 0);
    }
    portEXIT_CRITICAL(&safety_mux);
    if (armed)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_INVALID_PARAM;
    }
}

ErrorCode hal_safety_alert_clear(void)
{
    portENTER_CRITICAL(&safety_mux);
    ErrorCode err;
    if (!safety_armed || !gpio_ll_get_level(&GPIO, safety_gpio))
    {
        err = SAF_RECOVER_REFUSED;
    }
    else
    {
        err = ERR_OK;
    }
    if (err == ERR_OK)
    {
        safety_latched = safety_inhibited = 0;
    }
    portEXIT_CRITICAL(&safety_mux);
    return err;
}

ErrorCode hal_safety_output_state(uint8_t *inhibited)
{
    if (!inhibited)
    {
        return HAL_INVALID_PARAM;
    }
    portENTER_CRITICAL(&safety_mux);
    *inhibited = safety_inhibited;
    portEXIT_CRITICAL(&safety_mux);
    return ERR_OK;
}

ErrorCode hal_memory_total(uint32_t *internal_bytes, uint32_t *psram_bytes)
{
    if (!internal_bytes || !psram_bytes)
    {
        return HAL_INVALID_PARAM;
    }
    *internal_bytes = (uint32_t)heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    *psram_bytes = (uint32_t)heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
    return ERR_OK;
}

#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
#include "hal_cpu_profile_window.h"
/* Only Health/System calls this observer. Existing aggregate sampler is untouched. */
static HalCpuProfileAnchor cpuProfileAnchor;
#endif
ErrorCode hal_cpu_profile_read(HalCpuProfileSnapshot *snapshot)
{
    if (!snapshot)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    configRUN_TIME_COUNTER_TYPE a = ulTaskGetIdleRunTimeCounterForCore(0);
    configRUN_TIME_COUNTER_TYPE b = ulTaskGetIdleRunTimeCounterForCore(1);
    return hal_cpu_profile_window(&cpuProfileAnchor,
                                  (uint64_t)esp_timer_get_time(),
                                  a,
                                  b,
                                  sizeof(configRUN_TIME_COUNTER_TYPE) * 8u,
                                  snapshot);
#else
    return HAL_NOT_SUPPORTED;
#endif
}
