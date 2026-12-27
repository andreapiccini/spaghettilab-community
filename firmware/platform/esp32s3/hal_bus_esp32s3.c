#include "hal_cpu_tasks_esp32s3.h"
/**
 * @file hal_bus_esp32s3.c
 * @brief HAL "bus" on ESP32-S3: I2C, SPI and UART without blocking the
 *        caller. Backlog: HAL-05.
 *
 * One request queue (4 slots) and one platform task per bus (system group,
 * priority 4). hal_bus_transfer checks the parameters, queues the request
 * and returns at once (HAL_BUSY if the queue is full); the task runs the
 * blocking driver call and writes the HalCompletion into done.queue.
 * Bus pins and speeds: board_buses[] (HAL-11).
 */
#include <string.h>
#include <stdatomic.h>

#include "esp_heap_caps.h"
#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "board.h"
#include "error_codes.h"
#include "hal_bus.h"
#include "hal_platform_services.h"

#define BUS_COUNT 4
#define BUS_QUEUE_SLOTS 4
#define BUS_TASK_PRIORITY 4
#if defined(SBB_EXPERIMENT_INTERNAL_I2C_PRIORITY) && SBB_EXPERIMENT_INTERNAL_I2C_PRIORITY
#define INTERNAL_I2C_TASK_PRIORITY 6
#else
#define INTERNAL_I2C_TASK_PRIORITY BUS_TASK_PRIORITY
#endif
#define BUS_TASK_STACK 4096
#define BUS_TIMEOUT_MS 50
#define I2C_CACHE_SLOTS 16
#define SPI_MAX_CS 1
#define UART_PORT UART_NUM_1
#define UART_BUFFER 1024

#if defined(SBB_EXPERIMENT_I2C_PAIR_URGENT) && SBB_EXPERIMENT_I2C_PAIR_URGENT
#include "esp_attr.h"
#include "esp_timer.h"
static atomic_uint i2c_urgent_owner;
static uint64_t i2c_urgent_until;
static UBaseType_t i2c_urgent_previous;
static uint32_t i2c_urgent_expiries;
#if defined(SBB_DIAG_I2C_URGENT_SELFTEST) && SBB_DIAG_I2C_URGENT_SELFTEST
static uint32_t i2cUrgentSelftest;
#endif
TickType_t __real_xTaskGetTickCount(void);

TickType_t IRAM_ATTR __wrap_xTaskGetTickCount(void)
{
    TickType_t result = __real_xTaskGetTickCount();
    unsigned owner = atomic_load_explicit(&i2c_urgent_owner, memory_order_acquire);
    if (owner && !xPortInIsrContext() &&
        owner == (uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle() &&
        (uint64_t)esp_timer_get_time() >= i2c_urgent_until)
    {
        atomic_store_explicit(&i2c_urgent_owner, 0, memory_order_release);
        ++i2c_urgent_expiries;
        vTaskPrioritySet(NULL, i2c_urgent_previous);
    }
    return result;
}

static void i2cUrgentBegin(void)
{
    i2c_urgent_previous = uxTaskPriorityGet(NULL);
#if defined(SBB_DIAG_I2C_URGENT_SELFTEST) && SBB_DIAG_I2C_URGENT_SELFTEST
    if (i2cUrgentSelftest == 2u)
    {
        return; /* failed bench check: do not boost */
    }
#endif
    i2c_urgent_until = (uint64_t)esp_timer_get_time() + 1000u;
    atomic_store_explicit(
        &i2c_urgent_owner, (uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle(), memory_order_release);
    vTaskPrioritySet(NULL, configMAX_PRIORITIES - 1);
}

static void i2cUrgentEnd(void)
{
    atomic_store_explicit(&i2c_urgent_owner, 0, memory_order_release);
    vTaskPrioritySet(NULL, i2c_urgent_previous);
}
#endif

#if defined(SBB_DIAG_I2C_STAGES) && SBB_DIAG_I2C_STAGES
#include "esp_attr.h"
#include "esp_timer.h"

typedef struct
{
    uint32_t begin;
    uint32_t waitEnter;
    uint32_t notified;
    uint32_t resumed;
    uint32_t end;
    uint16_t status;
    uint16_t flags;
    uint32_t interrupted_task;
    uint32_t scheduler_state;
    uint32_t original_woken;
    uint32_t off_cpu_us;
    uint32_t offCpuCount;
    uint32_t max_off_cpu_us;
    uint32_t maxOffCpuTask;
} I2cCallTiming;

static struct
{
    I2cCallTiming live[2];
    I2cCallTiming fault[2];
    uint32_t pairs;
    uint32_t faults;
    uint32_t statusBeforeSpan;
    uint32_t faultSpan;
} sbb_i2c_stage_diag;

static atomic_uint i2cDiagOwner;
static atomic_uint i2cDiagQueue;
static atomic_uint i2cDiagSlot;
static atomic_uint i2cDiagSeen;
static uint32_t i2cDiagOffStart;
static uint32_t i2cDiagOffTask;
_Static_assert(sizeof sbb_i2c_stage_diag + sizeof(i2cDiagOwner) * 4 + sizeof(i2cDiagOffStart) +
                       sizeof(i2cDiagOffTask) <=
                   256,
               "I2C timestamp-only diagnostic budget");
_Static_assert(sizeof(TaskHandle_t) == 4, "32-bit task identity metadata");
void __real_vTaskSwitchContext(void);

void IRAM_ATTR __wrap_vTaskSwitchContext(void)
{
    /* Preserve the kernel selection verbatim. Private core0 timing only. */
    if (xPortGetCoreID() != 0)
    {
        __real_vTaskSwitchContext();
        return;
    }
    unsigned slot = atomic_load_explicit(&i2cDiagSlot, memory_order_acquire);
    uint32_t owner = atomic_load_explicit(&i2cDiagOwner, memory_order_relaxed);
    uint32_t before = (uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle();
    uint32_t stamp;
    if (slot)
    {
        stamp = (uint32_t)esp_timer_get_time();
    }
    else
    {
        stamp = 0;
    }
    __real_vTaskSwitchContext();
    if (!slot)
    {
        return;
    }
    uint32_t after = (uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle();
    if (before == owner && after != owner)
    {
        i2cDiagOffStart = stamp;
        i2cDiagOffTask = after;
        ++sbb_i2c_stage_diag.live[slot - 1].offCpuCount;
    }
    else if (before != owner && after == owner)
    {
        uint32_t elapsed = (uint32_t)esp_timer_get_time() - i2cDiagOffStart;
        I2cCallTiming *timing = &sbb_i2c_stage_diag.live[slot - 1];
        timing->off_cpu_us += elapsed;
        if (elapsed > timing->max_off_cpu_us)
        {
            timing->max_off_cpu_us = elapsed;
            timing->maxOffCpuTask = i2cDiagOffTask;
        }
    }
}

BaseType_t __real_xQueueReceive(QueueHandle_t, void *, TickType_t);
BaseType_t __real_xQueueGenericSendFromISR(QueueHandle_t, const void *, BaseType_t *, BaseType_t);

BaseType_t IRAM_ATTR __wrap_xQueueReceive(QueueHandle_t queue, void *buffer, TickType_t wait)
{
    unsigned slot = atomic_load_explicit(&i2cDiagSlot, memory_order_acquire);
    if (slot && (uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle() ==
                    atomic_load_explicit(&i2cDiagOwner, memory_order_relaxed))
    {
        /* SDK event queue is learned without reading SDK-private objects.
         * If its first notification preceded this point, flags remain invalid. */
        atomic_store_explicit(&i2cDiagQueue, (uint32_t)(uintptr_t)queue, memory_order_release);
        sbb_i2c_stage_diag.live[slot - 1].waitEnter = (uint32_t)esp_timer_get_time();
        BaseType_t result = __real_xQueueReceive(queue, buffer, wait);
        sbb_i2c_stage_diag.live[slot - 1].resumed = (uint32_t)esp_timer_get_time();
        if (result == pdTRUE)
        {
            sbb_i2c_stage_diag.live[slot - 1].flags |= 2u;
        }
        return result;
    }
    return __real_xQueueReceive(queue, buffer, wait);
}

BaseType_t IRAM_ATTR __wrap_xQueueGenericSendFromISR(QueueHandle_t queue, const void *item,
                                                     BaseType_t *woken, BaseType_t position)
{
    BaseType_t result = __real_xQueueGenericSendFromISR(queue, item, woken, position);
    unsigned slot = atomic_load_explicit(&i2cDiagSlot, memory_order_acquire);
    if (result == pdTRUE && slot &&
        (uint32_t)(uintptr_t)queue == atomic_load_explicit(&i2cDiagQueue, memory_order_acquire))
    {
        unsigned bit = 1u << (slot - 1);
        unsigned seen = atomic_load_explicit(&i2cDiagSeen, memory_order_relaxed);
        /* Only the core0 I2C ISR writes seen/notified while a call is active.
         * Task clears seen only before publishing slot1, with no pending call. */
        if (!(seen & bit))
        {
            sbb_i2c_stage_diag.live[slot - 1].notified = (uint32_t)esp_timer_get_time();
        }
        else
        {
            seen |= bit << 8; /* Multiple accepted events are marked, never merged. */
        }
        sbb_i2c_stage_diag.live[slot - 1].interrupted_task =
            (uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle();
        sbb_i2c_stage_diag.live[slot - 1].scheduler_state = (uint32_t)xTaskGetSchedulerState();
        if (woken)
        {
            sbb_i2c_stage_diag.live[slot - 1].original_woken = (uint32_t)*woken;
        }
        else
        {
            sbb_i2c_stage_diag.live[slot - 1].original_woken = UINT32_MAX;
        }
        atomic_store_explicit(&i2cDiagSeen, seen | bit, memory_order_release);
#if defined(SBB_EXPERIMENT_I2C_EVENT_YIELD) && SBB_EXPERIMENT_I2C_EVENT_YIELD
        /* SDK ISR already yields on this flag. Request only a normal kernel
         * selection: higher-priority Safety/radio tasks retain precedence. */
        if (woken)
        {
            *woken = pdTRUE;
        }
#endif
    }
    return result;
}

static void i2cDiagBegin(unsigned i)
{
    if (!i)
    {
        memset(sbb_i2c_stage_diag.live, 0, sizeof sbb_i2c_stage_diag.live);
        atomic_store_explicit(&i2cDiagSeen, 0, memory_order_relaxed);
    }
    sbb_i2c_stage_diag.live[i].begin = (uint32_t)esp_timer_get_time();
    atomic_store_explicit(&i2cDiagSlot, i + 1, memory_order_release);
}

static void i2cDiagEnd(unsigned i, ErrorCode status)
{
    sbb_i2c_stage_diag.live[i].end = (uint32_t)esp_timer_get_time();
    atomic_store_explicit(&i2cDiagSlot, 0, memory_order_release);
    unsigned seen = atomic_load_explicit(&i2cDiagSeen, memory_order_acquire);
    unsigned bit = 1u << i;
    sbb_i2c_stage_diag.live[i].status = status;
    if (seen & bit)
    {
        sbb_i2c_stage_diag.live[i].flags |= 1u;
    }
    if (seen & (bit << 8))
    {
        sbb_i2c_stage_diag.live[i].flags |= 4u;
    }
}
#endif

typedef struct
{
    uint16_t address;
    const uint8_t *tx;
    uint16_t tx_len;
    uint8_t *rx;
    uint16_t rx_len;
    Completion done;
    HalBusRegisterPair *pair;
} BusRequest;

typedef struct
{
    uint16_t address;
    i2c_master_dev_handle_t handle;
} I2cDevice;

typedef struct
{
    BusId bus;
    QueueHandle_t queue;
} BusWorker;

static BusWorker workers[BUS_COUNT];
static _Atomic(QueueHandle_t) requests[BUS_COUNT];
/* Remains reserved after successful publication. A stale NULL observer must
 * never win another initialization after the first worker has started. */
static _Atomic uint8_t reserved[BUS_COUNT];
static i2c_master_bus_handle_t i2c_bus[2];
static I2cDevice i2c_devices[2][I2C_CACHE_SLOTS];
static uint8_t i2c_next[2];
static spi_device_handle_t spi_devices[SPI_MAX_CS];
static int uart_ready;

static const BusPins *busPins(BusId bus)
{
    for (int i = 0; i < BOARD_BUS_COUNT; i++)
    {
        if (board_buses[i].id == bus)
        {
            return &board_buses[i];
        }
    }
    return NULL;
}

static ErrorCode mapError(esp_err_t e)
{
    if (e == ESP_OK)
    {
        return ERR_OK;
    }
    if (e == ESP_ERR_TIMEOUT)
    {
        return HAL_TIMEOUT;
    }
    return HAL_NO_ACK;
}

/* I2C: open the bus and the device handle the first time they are used. */
static ErrorCode i2cRun(BusId bus, const BusRequest *r)
{
    int n;
    if (bus == BUS_I2C_INTERNAL)
    {
        n = 0;
    }
    else
    {
        n = 1;
    }
    const BusPins *pins = busPins(bus);
    if (i2c_bus[n] == NULL)
    {
        i2c_master_bus_config_t config = {
            .i2c_port = n,
            .sda_io_num = pins->pin[0],
            .scl_io_num = pins->pin[1],
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
            .flags.enable_internal_pullup = false, /* 4.7 k on the board */
        };
        if (i2c_new_master_bus(&config, &i2c_bus[n]) != ESP_OK)
        {
            return HAL_IO;
        }
    }
    /* A zero-payload descriptor is admitted only by hal_bus_probe. The SDK's
     * dedicated probe distinguishes address NACK from timeout/driver errors;
     * ordinary transactions do not provide that strict distinction in5.5.4.
     * It needs no cached device handle and preserves the descriptor size.
     */
    if (!r->tx_len && !r->rx_len)
    {
        esp_err_t found = i2c_master_probe(i2c_bus[n], r->address, BUS_TIMEOUT_MS);
        if (found == ESP_OK)
        {
            return ERR_OK;
        }
        else
        {
            if (found == ESP_ERR_NOT_FOUND)
            {
                return HAL_NO_ACK;
            }
            else
            {
                if (found == ESP_ERR_TIMEOUT)
                {
                    return HAL_TIMEOUT;
                }
                else
                {
                    return HAL_IO;
                }
            }
        }
    }
    i2c_master_dev_handle_t dev = NULL;

    for (int i = 0; i < I2C_CACHE_SLOTS && dev == NULL; i++)
    {
        if (i2c_devices[n][i].handle != NULL && i2c_devices[n][i].address == r->address)
        {
            dev = i2c_devices[n][i].handle;
        }
    }
    if (dev == NULL)
    {
        unsigned slot = 0;

        while (slot < I2C_CACHE_SLOTS && i2c_devices[n][slot].handle)
        {
            ++slot;
        }
        if (slot == I2C_CACHE_SLOTS)
        {
            slot = i2c_next[n];
            /* This bus has exactly one worker and synchronous SDK calls. The
             * previous operation and completion delivery have both finished;
             * no client can retain this private SDK handle. */
            if (i2c_master_bus_rm_device(i2c_devices[n][slot].handle) != ESP_OK)
            {
                return HAL_IO;
            }
            i2c_devices[n][slot].handle = NULL;
            i2c_next[n] = (uint8_t)((slot + 1u) % I2C_CACHE_SLOTS);
        }
        i2c_device_config_t dcfg = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = r->address,
            .scl_speed_hz = pins->hz,
        };
        i2c_master_dev_handle_t candidate = NULL;
        if (i2c_master_bus_add_device(i2c_bus[n], &dcfg, &candidate) != ESP_OK)
        {
            return HAL_IO;
        }
        i2c_devices[n][slot] = (I2cDevice){r->address, candidate};
        dev = candidate;
    }
    esp_err_t e;
    if (r->tx_len > 0 && r->rx_len > 0)
    {
        e = i2c_master_transmit_receive(dev, r->tx, r->tx_len, r->rx, r->rx_len, BUS_TIMEOUT_MS);
    }
    else if (r->tx_len > 0)
    {
        e = i2c_master_transmit(dev, r->tx, r->tx_len, BUS_TIMEOUT_MS);
    }
    else
    {
        e = i2c_master_receive(dev, r->rx, r->rx_len, BUS_TIMEOUT_MS);
    }
    return mapError(e);
}

/* SPI: mode 0, speed from the BSP, CS = address (0 -> IO33). Full duplex:
 * rx gets the bytes clocked during tx followed by rx_len - tx_len more. */
static ErrorCode spiRun(const BusRequest *r)
{
    const BusPins *pins = busPins(BUS_SPI_EXP);
    if (r->address >= SPI_MAX_CS)
    {
        return HAL_INVALID_PARAM;
    }
    if (spi_devices[r->address] == NULL)
    {
        spi_bus_config_t bus = {
            .sclk_io_num = pins->pin[0],
            .mosi_io_num = pins->pin[1],
            .miso_io_num = pins->pin[2],
            .quadwp_io_num = -1,
            .quadhd_io_num = -1,
        };
        esp_err_t e = spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO);
        if (e != ESP_OK && e != ESP_ERR_INVALID_STATE)
        {
            return HAL_IO;
        }
        spi_device_interface_config_t dev = {
            .mode = 0,
            .clock_speed_hz = (int)pins->hz,
            .spics_io_num = pins->pin[3],
            .queue_size = 1,
        };
        if (spi_bus_add_device(SPI2_HOST, &dev, &spi_devices[r->address]) != ESP_OK)
        {
            return HAL_IO;
        }
    }
    uint16_t len;
    if (r->tx_len > r->rx_len)
    {
        len = r->tx_len;
    }
    else
    {
        len = r->rx_len;
    }
    /* SPI clocks max(TX,RX). Pad the TX tail instead of allowing the SDK
       to read beyond a shorter caller buffer. DMA storage is internal. */
    uint8_t *padded = heap_caps_calloc(len, 1, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!padded)
    {
        return SYS_OUT_OF_MEMORY;
    }
    if (r->tx_len)
    {
        memcpy(padded, r->tx, r->tx_len);
    }
    void *selectedRxBuffer;
    if (r->rx_len > 0)
    {
        selectedRxBuffer = r->rx;
    }
    else
    {
        selectedRxBuffer = NULL;
    }
    spi_transaction_t t = {
        .length = (size_t)len * 8u,
        .rxlength = (size_t)r->rx_len * 8u,
        .tx_buffer = padded,
        .rx_buffer = selectedRxBuffer,
    };
    ErrorCode err;
    if (spi_device_transmit(spi_devices[r->address], &t) == ESP_OK)
    {
        err = ERR_OK;
    }
    else
    {
        err = HAL_IO;
    }
    heap_caps_free(padded);
    return err;
}

/* UART: address ignored; write tx, then read rx_len bytes within 50 ms. */
static ErrorCode uartRun(const BusRequest *r, uint16_t *received)
{
    *received = 0;
    const BusPins *pins = busPins(BUS_UART_EXP);
    if (!uart_ready)
    {
        uart_config_t config = {
            .baud_rate = (int)pins->hz,
            .data_bits = UART_DATA_8_BITS,
            .parity = UART_PARITY_DISABLE,
            .stop_bits = UART_STOP_BITS_1,
            .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
            .source_clk = UART_SCLK_DEFAULT,
        };
        if (uart_driver_install(UART_PORT, UART_BUFFER, UART_BUFFER, 0, NULL, 0) != ESP_OK)
        {
            return HAL_IO;
        }
        if (uart_param_config(UART_PORT, &config) != ESP_OK ||
            uart_set_pin(
                UART_PORT, pins->pin[0], pins->pin[1], UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) !=
                ESP_OK)
        {
            (void)uart_driver_delete(UART_PORT); /* only the driver we just installed */
            return HAL_IO;
        }
        uart_ready = 1;
    }
    if (r->tx_len > 0 && uart_write_bytes(UART_PORT, r->tx, r->tx_len) != (int)r->tx_len)
    {
        return HAL_IO;
    }
    if (r->rx_len > 0)
    {
        int n = uart_read_bytes(UART_PORT, r->rx, r->rx_len, pdMS_TO_TICKS(BUS_TIMEOUT_MS));
        if (n < 0 || (unsigned)n > r->rx_len)
        {
            return HAL_IO;
        }
        *received = (uint16_t)n;
        if (*received < r->rx_len)
        {
            return HAL_TIMEOUT;
        }
    }
    return ERR_OK;
}

static void busTask(void *arg)
{
    const BusWorker *worker = arg;
    BusId bus = worker->bus;
#if defined(SBB_DIAG_I2C_STAGES) && SBB_DIAG_I2C_STAGES
    if (bus == BUS_I2C_INTERNAL)
    {
        atomic_store(&i2cDiagOwner, (uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle());
    }
#endif
    if (bus == BUS_I2C_INTERNAL)
    {
        SBB_CPU_TASK_REGISTER(HAL_CPU_TASK_I2C_INTERNAL, xTaskGetCurrentTaskHandle());
    }
#if defined(SBB_DIAG_I2C_URGENT_SELFTEST) && SBB_DIAG_I2C_URGENT_SELFTEST
    if (bus == BUS_I2C_INTERNAL)
    {
        i2cUrgentBegin();
        uint64_t until = (uint64_t)esp_timer_get_time() + 1500u;

        while ((uint64_t)esp_timer_get_time() < until)
        {
            (void)__wrap_xTaskGetTickCount();
        }
        if (uxTaskPriorityGet(NULL) == i2c_urgent_previous &&
            !atomic_load_explicit(&i2c_urgent_owner, memory_order_acquire) &&
            i2c_urgent_expiries == 1u)
        {
            i2cUrgentSelftest = 1u;
        }
        else
        {
            i2cUrgentSelftest = 2u;
        }
        i2cUrgentEnd();
        i2c_urgent_expiries = 0;
    }
#endif
    QueueHandle_t queue = worker->queue;
    BusRequest r;

    for (;;)
    {
        if (xQueueReceive(queue, &r, portMAX_DELAY) != pdTRUE)
        {
            continue;
        }
        uint16_t length = r.rx_len;
        ErrorCode status;
        switch (bus)
        {
            case BUS_I2C_INTERNAL:
            case BUS_I2C_USER:
                if (r.pair)
                {
                    HalBusRegisterPair *pair = r.pair;
#if defined(SBB_EXPERIMENT_I2C_PAIR_URGENT) && SBB_EXPERIMENT_I2C_PAIR_URGENT
                    if (bus == BUS_I2C_INTERNAL)
                    {
                        i2cUrgentBegin();
                    }
#endif
                    pair->started_us = hal_time_us();
                    status = ERR_OK;

                    for (unsigned i = 0; i < 2 && status == ERR_OK; ++i)
                    {
                        BusRequest part = {.address = r.address,
                                           .tx = &pair->registers[i],
                                           .tx_len = 1,
                                           .rx = &pair->data[i * 2],
                                           .rx_len = 2};
#if defined(SBB_DIAG_I2C_STAGES) && SBB_DIAG_I2C_STAGES
                        if (bus == BUS_I2C_INTERNAL)
                        {
                            i2cDiagBegin(i);
                        }
#endif
                        status = i2cRun(bus, &part);
#if defined(SBB_DIAG_I2C_STAGES) && SBB_DIAG_I2C_STAGES
                        if (bus == BUS_I2C_INTERNAL)
                        {
                            i2cDiagEnd(i, status);
                        }
#endif
                    }
                    pair->completed_us = hal_time_us();
#if defined(SBB_EXPERIMENT_I2C_PAIR_URGENT) && SBB_EXPERIMENT_I2C_PAIR_URGENT
                    if (bus == BUS_I2C_INTERNAL)
                    {
                        i2cUrgentEnd();
                    }
#endif
#if defined(SBB_DIAG_I2C_STAGES) && SBB_DIAG_I2C_STAGES
                    if (bus == BUS_I2C_INTERNAL)
                    {
                        ++sbb_i2c_stage_diag.pairs;
                        uint64_t span = pair->completed_us - pair->started_us;
                        if (status != ERR_OK || span > pair->max_span_us)
                        {
                            ++sbb_i2c_stage_diag.faults;
                            sbb_i2c_stage_diag.statusBeforeSpan = status;
                            if (span <= UINT32_MAX)
                            {
                                sbb_i2c_stage_diag.faultSpan = (uint32_t)span;
                            }
                            else
                            {
                                sbb_i2c_stage_diag.faultSpan = UINT32_MAX;
                            }
                            memcpy(sbb_i2c_stage_diag.fault,
                                   sbb_i2c_stage_diag.live,
                                   sizeof sbb_i2c_stage_diag.fault);
                        }
                    }
#endif
                    if (status == ERR_OK &&
                        pair->completed_us - pair->started_us > pair->max_span_us)
                    {
                        status = HAL_TIMEOUT;
                    }
                    length = 4;
                }
                else
                {
                    status = i2cRun(bus, &r);
                }
                break;
            case BUS_SPI_EXP:
                status = spiRun(&r);
                break;
            default:
                status = uartRun(&r, &length);
                break;
        }
        if (status != ERR_OK && bus != BUS_UART_EXP)
        {
            length = 0;
        }
        if (r.done.queue != NULL)
        {
            HalCompletion c = {r.done.operation_id, status, length};

            /* The descriptor/buffers remain owned until delivery. Losing
               this notice would leak ownership and strand a waiter. */
            while (hal_queue_send(r.done.queue, &c) != ERR_OK)
            {
                vTaskDelay(1);
            }
        }
    }
}

/* Backlog: HAL-05. Returns at once; the result arrives in done.queue. */
static ErrorCode submit(BusId bus, uint16_t address, const uint8_t *tx, uint16_t tx_len,
                        uint8_t *rx, uint16_t rx_len, Completion done, uint8_t probe,
                        HalBusRegisterPair *pair)
{
    if ((unsigned)bus >= BUS_COUNT || busPins(bus) == NULL)
    {
        return HAL_UNKNOWN_ID;
    }
    if ((tx_len > 0 && tx == NULL) || (rx_len > 0 && rx == NULL) ||
        (!probe && !pair && tx_len == 0 && rx_len == 0) ||
        (probe && bus != BUS_I2C_INTERNAL && bus != BUS_I2C_USER) ||
        ((bus == BUS_I2C_INTERNAL || bus == BUS_I2C_USER) && address > 0x7F))
    {
        return HAL_INVALID_PARAM;
    }
    QueueHandle_t queue = atomic_load(&requests[bus]);
    if (!queue)
    {
        uint8_t expected = 0;
        if (!atomic_compare_exchange_strong(&reserved[bus], &expected, 1))
        {
            return HAL_BUSY;
        }
        static const char *const names[BUS_COUNT] = {
            "bus_i2c0",
            "bus_i2c1",
            "bus_spi",
            "bus_uart",
        };
        queue = xQueueCreate(BUS_QUEUE_SLOTS, sizeof(BusRequest));
        if (!queue)
        {
            atomic_store(&reserved[bus], 0);
            return SYS_OUT_OF_MEMORY;
        }
        workers[bus] = (BusWorker){bus, queue};
        /* The child can preempt this call. Its private immutable context is
         * already valid, but no other caller can enqueue until publication. */
        int conditionMatches;
        if (bus == BUS_I2C_INTERNAL)
        {
            conditionMatches =
                (xTaskCreatePinnedToCore(busTask,
                                         names[bus],
                                         BUS_TASK_STACK,
                                         &workers[bus],
                                         tskIDLE_PRIORITY + (INTERNAL_I2C_TASK_PRIORITY),
                                         NULL,
                                         0) != pdPASS) != 0;
        }
        else
        {
            conditionMatches = (xTaskCreatePinnedToCore(busTask,
                                                        names[bus],
                                                        BUS_TASK_STACK,
                                                        &workers[bus],
                                                        tskIDLE_PRIORITY + (BUS_TASK_PRIORITY),
                                                        NULL,
                                                        0) != pdPASS) != 0;
        }
        if (conditionMatches)
        {
            vQueueDelete(queue);
            workers[bus].queue = NULL;
            atomic_store(&reserved[bus], 0);
            return SYS_OUT_OF_MEMORY;
        }
        atomic_store(&requests[bus], queue);
    }
    BusRequest r = {address, tx, tx_len, rx, rx_len, done, pair};
    if (xQueueSend(queue, &r, 0) == pdTRUE)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_BUSY;
    }
}

ErrorCode hal_bus_transfer(BusId bus, uint16_t address, const uint8_t *tx, uint16_t tx_len,
                           uint8_t *rx, uint16_t rx_len, Completion done)
{
    return submit(bus, address, tx, tx_len, rx, rx_len, done, 0, NULL);
}

ErrorCode hal_bus_probe(BusId bus, uint16_t address, Completion done)
{
    return submit(bus, address, NULL, 0, NULL, 0, done, 1, NULL);
}

ErrorCode hal_bus_read_register_pair(BusId bus, uint16_t address, HalBusRegisterPair *pair,
                                     Completion done)
{
    if ((bus != BUS_I2C_INTERNAL && bus != BUS_I2C_USER) || !pair || !pair->max_span_us ||
        !done.queue)
    {
        return HAL_INVALID_PARAM;
    }
    return submit(bus, address, NULL, 0, NULL, 0, done, 0, pair);
}
