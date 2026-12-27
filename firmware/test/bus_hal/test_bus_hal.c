#include <setjmp.h>
#include <stdlib.h>
#include <string.h>
#include "bus_sdk.h"
#include "unity.h"
#include "hal_bus.h"
#include "hal_platform_services.h"
#include "error_codes.h"

typedef struct
{
    unsigned size;
    unsigned count;
    unsigned head;
    unsigned live;
    uint8_t data[4][128];
} Queue;

static Queue queues[8];

static struct
{
    TaskFunction_t fn;
    void *arg;
    const char *name;
} tasks[8];

static unsigned created;
static unsigned deleted;
static unsigned taskCalls;
static unsigned task_count;
static unsigned transfers;
static unsigned completed;
static unsigned delays;
static unsigned backpressure;
static uint8_t queueFail;
static uint8_t taskFail;
static uint8_t preempt;
static uint8_t reenter;
static uint8_t dmaFail;
static unsigned dmaLive;
static unsigned uartReads;
static esp_err_t spiResult;
static esp_err_t uartInstallResult;
static esp_err_t i2cResult;
static esp_err_t uartConfigResult;
static esp_err_t uartPinResult;
static esp_err_t i2cAddError;
static esp_err_t i2cRemoveError;

typedef struct
{
    uint8_t live;
    uint8_t bus;
    uint16_t address;
} Device;

static Device devices[2][16];
static unsigned deviceLive[2];
static unsigned device_peak[2];
static unsigned deviceAdds[2];
static unsigned deviceRemoves[2];
static unsigned addAttempts;
static uint16_t lastAddress;
static uint16_t lastRemoveAddress;
static uint8_t inI2c;
static uint8_t pendingNotice;
static int uartWriteResult;
static int uartReadResult;
static unsigned uartInstalls;
static unsigned uartDeletes;
static HalCompletion notices[8];
static int noticeQueue;
static jmp_buf escaped;
static uint8_t tx[4] = {
    0x12,
    2,
    3,
    4,
};
static uint8_t rx[8];
static HalBusRegisterPair *expectedPair;
static uint64_t fakeUs;
static uint32_t pairStepUs;
static unsigned pairReads;
static esp_err_t pairResult[2];

uint64_t hal_time_us(void)
{
    return fakeUs;
}

static ErrorCode request(BusId bus, uint16_t op)
{
    uint16_t selectedAddress;
    if (bus == BUS_SPI_EXP)
    {
        selectedAddress = 0;
    }
    else
    {
        selectedAddress = 0x40;
    }
    return hal_bus_transfer(
        bus, selectedAddress, tx, 2, rx, 2, (Completion){(HalQueue *)&noticeQueue, op});
}

void setUp(void)
{
    transfers = completed = delays = backpressure = 0;
    expectedPair = NULL;
    fakeUs = 0;
    pairStepUs = 100;
    pairReads = 0;
    pairResult[0] = pairResult[1] = ESP_OK;
    queueFail = taskFail = preempt = reenter = dmaFail = 0;
    dmaLive = uartReads = 0;
    spiResult = uartInstallResult = ESP_OK;
    i2cResult = uartConfigResult = uartPinResult = i2cAddError = i2cRemoveError = ESP_OK;
    inI2c = pendingNotice = 0;
    uartWriteResult = 2;
    uartReadResult = 2;
}

void tearDown(void)
{
    TEST_ASSERT_EQUAL(0, dmaLive);
}

QueueHandle_t xQueueCreate(unsigned slots, unsigned size)
{
    TEST_ASSERT_EQUAL(4, slots);
    TEST_ASSERT_LESS_OR_EQUAL(128, size);
    if (queueFail)
    {
        return NULL;
    }

    for (unsigned n = 0; n < 8; ++n)
    {
        if (!queues[n].live)
        {
            memset(&queues[n], 0, sizeof queues[n]);
            queues[n].live = 1;
            queues[n].size = size;
            ++created;
            return &queues[n];
        }
    }
    TEST_FAIL_MESSAGE("unexpected queue leak");
    return NULL;
}

void vQueueDelete(QueueHandle_t handle)
{
    Queue *q = handle;
    TEST_ASSERT_NOT_NULL(q);
    TEST_ASSERT_TRUE(q->live);
    q->live = 0;
    ++deleted;
}

BaseType_t xQueueSend(QueueHandle_t handle, const void *data, TickType_t wait)
{
    Queue *q = handle;
    TEST_ASSERT_NOT_NULL(q);
    TEST_ASSERT_TRUE(q->live);
    TEST_ASSERT_EQUAL(0, wait);
    if (q->count == 4)
    {
        return 0;
    }
    memcpy(q->data[(q->head + q->count) % 4], data, q->size);
    ++q->count;
    return pdTRUE;
}

BaseType_t xQueueReceive(QueueHandle_t handle, void *data, TickType_t wait)
{
    Queue *q = handle;
    TEST_ASSERT_NOT_NULL(q);
    TEST_ASSERT_TRUE(q->live);
    TEST_ASSERT_EQUAL(portMAX_DELAY, wait);
    if (!q->count)
    {
        longjmp(escaped, 1);
    }
    memcpy(data, q->data[q->head], q->size);
    q->head = (q->head + 1) % 4;
    --q->count;
    return pdTRUE;
}

static void runWorker(unsigned n)
{
    TEST_ASSERT_LESS_THAN(task_count, n);
    if (!setjmp(escaped))
    {
        tasks[n].fn(tasks[n].arg);
    }
}

BaseType_t xTaskCreatePinnedToCore(TaskFunction_t fn, const char *name, uint32_t stack, void *arg,
                                   UBaseType_t priority, TaskHandle_t *out, BaseType_t core)
{
    (void)name;
    (void)out;
    TEST_ASSERT_EQUAL(4096, stack);
    TEST_ASSERT_EQUAL(4, priority);
    TEST_ASSERT_EQUAL(0, core);
    ++taskCalls;
    if (taskFail)
    {
        return 0;
    }
    if (reenter)
    {
        reenter = 0;
        TEST_ASSERT_EQUAL(HAL_BUSY, request(BUS_I2C_USER, 99));
    }
    unsigned n = task_count++;
    tasks[n].fn = fn;
    tasks[n].arg = arg;
    tasks[n].name = name;
    if (preempt)
    {
        runWorker(n);
    }
    return pdPASS;
}

void vTaskDelay(TickType_t ticks)
{
    TEST_ASSERT_EQUAL(1, ticks);
    ++delays;
}

void *heap_caps_calloc(size_t n, size_t size, unsigned caps)
{
    TEST_ASSERT_EQUAL(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL, caps);
    if (dmaFail)
    {
        return NULL;
    }
    void *p = calloc(n, size);
    if (p)
    {
        ++dmaLive;
    }
    return p;
}

void heap_caps_free(void *p)
{
    TEST_ASSERT_GREATER_THAN(0, dmaLive);
    --dmaLive;
    free(p);
}

ErrorCode hal_queue_send(HalQueue *q, const void *notice)
{
    TEST_ASSERT_EQUAL_PTR(&noticeQueue, q);
    if (backpressure)
    {
        --backpressure;
        return HAL_QUEUE_FULL;
    }
    TEST_ASSERT_LESS_THAN(8, completed);
    notices[completed++] = *(const HalCompletion *)notice;
    pendingNotice = 0;
    return ERR_OK;
}

esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t *cfg, i2c_master_bus_handle_t *out)
{
    *out = (void *)(uintptr_t)(cfg->i2c_port + 100);
    return ESP_OK;
}

esp_err_t i2c_master_probe(i2c_master_bus_handle_t bus, uint16_t address, int timeout)
{
    TEST_ASSERT_TRUE((uintptr_t)bus == 100 || (uintptr_t)bus == 101);
    TEST_ASSERT_EQUAL(50, timeout);
    lastAddress = address;
    return i2cResult;
}

esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t bus, const i2c_device_config_t *cfg,
                                    i2c_master_dev_handle_t *out)
{
    unsigned n = (unsigned)((uintptr_t)bus - 100);
    TEST_ASSERT_LESS_THAN(2, n);
    ++addAttempts;
    if (i2cAddError)
    {
        return i2cAddError;
    }

    for (unsigned slot = 0; slot < 16; ++slot)
    {
        if (!devices[n][slot].live)
        {
            Device *d = &devices[n][slot];
            *d = (Device){1, (uint8_t)n, cfg->device_address};
            *out = d;
            ++deviceAdds[n];
            ++deviceLive[n];
            if (deviceLive[n] > device_peak[n])
            {
                device_peak[n] = deviceLive[n];
            }
            TEST_ASSERT_LESS_OR_EQUAL(16, deviceLive[n]);
            return ESP_OK;
        }
    }
    TEST_FAIL_MESSAGE("SDK cache exceeded sixteen live handles");
    return ESP_FAIL;
}

esp_err_t i2c_master_bus_rm_device(i2c_master_dev_handle_t h)
{
    Device *d = h;
    TEST_ASSERT_NOT_NULL(d);
    TEST_ASSERT_TRUE(d->live);
    TEST_ASSERT_FALSE(inI2c);
    TEST_ASSERT_FALSE(pendingNotice);
    lastRemoveAddress = d->address;
    if (i2cRemoveError)
    {
        return i2cRemoveError;
    }
    d->live = 0;
    --deviceLive[d->bus];
    ++deviceRemoves[d->bus];
    return ESP_OK;
}

esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t h, const uint8_t *in, size_t ni,
                                      uint8_t *out, size_t no, int timeout)
{
    Device *d = h;
    TEST_ASSERT_TRUE(d->live);
    lastAddress = d->address;
    inI2c = 1;
    if (expectedPair)
    {
        unsigned i = pairReads++;
        TEST_ASSERT_LESS_THAN(2, i);
        TEST_ASSERT_EQUAL_PTR(&expectedPair->registers[i], in);
        TEST_ASSERT_EQUAL(1, ni);
        TEST_ASSERT_EQUAL_PTR(&expectedPair->data[i * 2], out);
        TEST_ASSERT_EQUAL(2, no);
        TEST_ASSERT_EQUAL(50, timeout);
        ++transfers;
        fakeUs += pairStepUs;
        esp_err_t result = pairResult[i];
        if (result == ESP_OK)
        {
            out[0] = (uint8_t)(0x20 + i);
            out[1] = (uint8_t)(0x60 + i);
        }
        if (i == 1 || result != ESP_OK)
        {
            expectedPair = NULL;
        }
        inI2c = 0;
        pendingNotice = 1;
        return result;
    }
    TEST_ASSERT_EQUAL_PTR(tx, in);
    TEST_ASSERT_EQUAL(2, ni);
    TEST_ASSERT_EQUAL(2, no);
    TEST_ASSERT_EQUAL(50, timeout);
    ++transfers;
    if (i2cResult == ESP_OK)
    {
        out[0] = 0x22;
        out[1] = 0x60;
    }
    inI2c = 0;
    pendingNotice = 1;
    return i2cResult;
}

esp_err_t i2c_master_transmit(i2c_master_dev_handle_t h, const uint8_t *in, size_t n, int timeout)
{
    (void)h;
    (void)in;
    (void)n;
    (void)timeout;
    return i2cResult;
}

esp_err_t i2c_master_receive(i2c_master_dev_handle_t h, uint8_t *out, size_t n, int timeout)
{
    (void)h;
    (void)out;
    (void)n;
    (void)timeout;
    return i2cResult;
}

esp_err_t spi_bus_initialize(int host, const spi_bus_config_t *cfg, int dma)
{
    (void)host;
    (void)cfg;
    (void)dma;
    return ESP_OK;
}

esp_err_t spi_bus_add_device(int host, const spi_device_interface_config_t *cfg,
                             spi_device_handle_t *out)
{
    (void)host;
    (void)cfg;
    *out = (void *)300;
    return ESP_OK;
}

esp_err_t spi_device_transmit(spi_device_handle_t h, spi_transaction_t *t)
{
    (void)h;
    TEST_ASSERT_EQUAL(t->length, t->rxlength);
    size_t n = t->rxlength / 8;
    const uint8_t *bytes = t->tx_buffer;
    TEST_ASSERT_EQUAL(tx[0], bytes[0]);
    if (n == 4)
    {
        for (unsigned i = 1; i < 4; ++i)
        {
            TEST_ASSERT_EQUAL(0, bytes[i]);
        }
    }
    if (spiResult == ESP_OK)
    {
        memcpy(t->rx_buffer, t->tx_buffer, n);
    }
    return spiResult;
}

esp_err_t uart_driver_install(int p, int rxbytes, int txbytes, int n, void *q, int flags)
{
    (void)p;
    (void)rxbytes;
    (void)txbytes;
    (void)n;
    (void)q;
    (void)flags;
    ++uartInstalls;
    return uartInstallResult;
}

esp_err_t uart_driver_delete(int p)
{
    (void)p;
    ++uartDeletes;
    return ESP_OK;
}

esp_err_t uart_param_config(int p, const uart_config_t *cfg)
{
    (void)p;
    (void)cfg;
    return uartConfigResult;
}

esp_err_t uart_set_pin(int p, int txpin, int rxpin, int rts, int cts)
{
    (void)p;
    (void)txpin;
    (void)rxpin;
    (void)rts;
    (void)cts;
    return uartPinResult;
}

int uart_write_bytes(int p, const void *in, size_t n)
{
    (void)p;
    (void)in;
    (void)n;
    return uartWriteResult;
}

int uart_read_bytes(int p, void *out, uint32_t n, TickType_t wait)
{
    (void)p;
    (void)n;
    ++uartReads;
    TEST_ASSERT_EQUAL(50, wait);
    if (uartReadResult > 0)
    {
        memset(out, 0x55, (unsigned)uartReadResult);
    }
    return uartReadResult;
}

static void test_failed_task_creation_does_not_publish_dead_queue(void)
{
    queueFail = 1;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, request(BUS_I2C_INTERNAL, 1));
    queueFail = 0;
    taskFail = 1;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, request(BUS_I2C_INTERNAL, 2));
    taskFail = 0;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_I2C_INTERNAL, 3));
    TEST_ASSERT_EQUAL(2, taskCalls);
    TEST_ASSERT_EQUAL(1, deleted);
    TEST_ASSERT_EQUAL(1, task_count);
    runWorker(0);
    TEST_ASSERT_EQUAL(1, completed);
    TEST_ASSERT_EQUAL(3, notices[0].operation_id);
    TEST_ASSERT_EQUAL_MEMORY("\x22\x60", rx, 2);
}

static void test_reentrant_first_admission_is_busy_and_preempted_worker_has_private_queue(void)
{
    reenter = preempt = 1;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_I2C_USER, 41));
    TEST_ASSERT_EQUAL(2, task_count);
    runWorker(1);
    TEST_ASSERT_EQUAL(1, completed);
    TEST_ASSERT_EQUAL(41, notices[0].operation_id);
}

static void test_four_slots_and_completion_backpressure_keep_order(void)
{
    for (unsigned n = 0; n < 4; ++n)
    {
        TEST_ASSERT_EQUAL(ERR_OK, request(BUS_I2C_INTERNAL, (uint16_t)(50 + n)));
    }
    TEST_ASSERT_EQUAL(HAL_BUSY, request(BUS_I2C_INTERNAL, 60));
    backpressure = 2;
    runWorker(0);
    TEST_ASSERT_EQUAL(4, completed);
    TEST_ASSERT_EQUAL(4, transfers);
    TEST_ASSERT_EQUAL(2, delays);

    for (unsigned n = 0; n < 4; ++n)
    {
        TEST_ASSERT_EQUAL(50 + n, notices[n].operation_id);
    }
}

static void test_i2c_errors_are_terminal_with_zero_rx_count(void)
{
    i2cResult = ESP_ERR_TIMEOUT;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_I2C_INTERNAL, 70));
    runWorker(0);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, notices[0].status);
    TEST_ASSERT_EQUAL(0, notices[0].length);
    completed = 0;
    i2cResult = ESP_FAIL;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_I2C_INTERNAL, 71));
    runWorker(0);
    TEST_ASSERT_EQUAL(HAL_NO_ACK, notices[0].status);
}

static void test_spi_worker_is_independent(void)
{
    preempt = 1;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_SPI_EXP, 80));
    runWorker(2);
    TEST_ASSERT_EQUAL(ERR_OK, notices[0].status);
    TEST_ASSERT_EQUAL_MEMORY(tx, rx, 2);
    completed = 0;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        hal_bus_transfer(BUS_SPI_EXP, 0, tx, 1, rx, 4, (Completion){(HalQueue *)&noticeQueue, 81}));
    runWorker(2);
    TEST_ASSERT_EQUAL(ERR_OK, notices[0].status);
    TEST_ASSERT_EQUAL(4, notices[0].length);
    completed = 0;
    dmaFail = 1;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_SPI_EXP, 82));
    runWorker(2);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, notices[0].status);
    TEST_ASSERT_EQUAL(0, notices[0].length);
    dmaFail = 0;
    completed = 0;
    spiResult = ESP_FAIL;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_SPI_EXP, 83));
    runWorker(2);
    TEST_ASSERT_EQUAL(HAL_IO, notices[0].status);
    TEST_ASSERT_EQUAL(0, notices[0].length);
    TEST_ASSERT_EQUAL(0, dmaLive);
}

static void test_uart_setup_short_write_and_read_errors_are_not_success(void)
{
    uartInstallResult = ESP_FAIL;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_UART_EXP, 89));
    runWorker(3);
    TEST_ASSERT_EQUAL(HAL_IO, notices[0].status);
    TEST_ASSERT_EQUAL(0, notices[0].length);
    TEST_ASSERT_EQUAL(0, uartDeletes);
    uartInstallResult = ESP_OK;
    completed = 0;
    uartConfigResult = ESP_FAIL;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_UART_EXP, 90));
    runWorker(3);
    TEST_ASSERT_EQUAL(HAL_IO, notices[0].status);
    TEST_ASSERT_EQUAL(0, notices[0].length);
    TEST_ASSERT_EQUAL(1, uartDeletes);
    uartConfigResult = ESP_OK;
    uartPinResult = ESP_FAIL;
    completed = 0;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_UART_EXP, 95));
    runWorker(3);
    TEST_ASSERT_EQUAL(HAL_IO, notices[0].status);
    TEST_ASSERT_EQUAL(2, uartDeletes);
    uartPinResult = ESP_OK;
    uartWriteResult = 1;
    completed = 0;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_UART_EXP, 91));
    runWorker(3);
    TEST_ASSERT_EQUAL(HAL_IO, notices[0].status);
    TEST_ASSERT_EQUAL(0, notices[0].length);
    TEST_ASSERT_EQUAL(0, uartReads);
    uartWriteResult = -1;
    completed = 0;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_UART_EXP, 96));
    runWorker(3);
    TEST_ASSERT_EQUAL(HAL_IO, notices[0].status);
    TEST_ASSERT_EQUAL(0, notices[0].length);
    uartWriteResult = 2;
    uartReadResult = -1;
    completed = 0;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_UART_EXP, 92));
    runWorker(3);
    TEST_ASSERT_EQUAL(HAL_IO, notices[0].status);
    TEST_ASSERT_EQUAL(0, notices[0].length);
    uartReadResult = 1;
    completed = 0;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_UART_EXP, 93));
    runWorker(3);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, notices[0].status);
    TEST_ASSERT_EQUAL(1, notices[0].length);
    uartReadResult = 2;
    completed = 0;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_UART_EXP, 94));
    runWorker(3);
    TEST_ASSERT_EQUAL(ERR_OK, notices[0].status);
    TEST_ASSERT_EQUAL(2, notices[0].length);
    TEST_ASSERT_EQUAL(4, uartInstalls);
    TEST_ASSERT_EQUAL(4, task_count);
    TEST_ASSERT_EQUAL(4, created - deleted);
    uartReadResult = 3;
    completed = 0;
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_UART_EXP, 97));
    runWorker(3);
    TEST_ASSERT_EQUAL(HAL_IO, notices[0].status);
    TEST_ASSERT_EQUAL(0, notices[0].length);
}

static void test_parameters_are_rejected_without_allocating_or_enqueuing(void)
{
    unsigned before = created;
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, request((BusId)4, 98));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      hal_bus_transfer(BUS_I2C_INTERNAL, 128, tx, 2, rx, 2, (Completion){0}));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      hal_bus_transfer(BUS_I2C_INTERNAL, 0x40, NULL, 2, rx, 2, (Completion){0}));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      hal_bus_transfer(BUS_I2C_INTERNAL, 0x40, tx, 0, rx, 0, (Completion){0}));
    TEST_ASSERT_EQUAL(before, created);
}

static void runBus(BusId bus)
{
    const char *selectedName;
    if (bus == BUS_I2C_INTERNAL)
    {
        selectedName = "bus_i2c0";
    }
    else
    {
        selectedName = "bus_i2c1";
    }
    const char *name = selectedName;
    unsigned task = 0;

    for (; task < task_count; ++task)
    {
        if (!strcmp(tasks[task].name, name))
        {
            break;
        }
    }
    TEST_ASSERT_LESS_THAN(task_count, task);
    runWorker(task);
}

static void exchange(BusId bus, uint16_t address, uint16_t op, ErrorCode expected)
{
    completed = 0;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        hal_bus_transfer(bus, address, tx, 2, rx, 2, (Completion){(HalQueue *)&noticeQueue, op}));
    runBus(bus);
    TEST_ASSERT_EQUAL(1, completed);
    TEST_ASSERT_EQUAL(op, notices[0].operation_id);
    TEST_ASSERT_EQUAL(expected, notices[0].status);
    if (expected == ERR_OK || expected == HAL_NO_ACK)
    {
        TEST_ASSERT_EQUAL(address, lastAddress);
    }
    UNITY_INT selectedExpected;
    if (expected == ERR_OK)
    {
        selectedExpected = 2;
    }
    else
    {
        selectedExpected = 0;
    }
    TEST_ASSERT_EQUAL(selectedExpected, notices[0].length);
}

static void test_i2c_cache_services_32_addresses_and_reopens_evicted_entries(void)
{
    exchange(BUS_I2C_INTERNAL, 0x40, 100, ERR_OK);
    unsigned internalAdds = deviceAdds[0];
    unsigned internalRemoves = deviceRemoves[0];

    for (unsigned pass = 0; pass < 2; ++pass)
    {
        for (unsigned address = 8; address < 40; ++address)
        {
            exchange(
                BUS_I2C_USER, (uint16_t)address, (uint16_t)(200 + pass * 32 + address), ERR_OK);
        }
    }
    TEST_ASSERT_EQUAL(16, deviceLive[1]);
    TEST_ASSERT_EQUAL(16, device_peak[1]);
    TEST_ASSERT_GREATER_THAN(0, deviceRemoves[1]);
    exchange(BUS_I2C_INTERNAL, 0x40, 300, ERR_OK);
    TEST_ASSERT_EQUAL(internalAdds, deviceAdds[0]);
    TEST_ASSERT_EQUAL(internalRemoves, deviceRemoves[0]);
}

static void test_failed_eviction_preserves_old_handle_and_failed_add_leaves_reusable_slot(void)
{
    unsigned adds = addAttempts;
    i2cRemoveError = ESP_FAIL;
    exchange(BUS_I2C_USER, 0x60, 310, HAL_IO);
    uint16_t victim = lastRemoveAddress;
    TEST_ASSERT_EQUAL(adds, addAttempts);
    TEST_ASSERT_EQUAL(16, deviceLive[1]);
    i2cRemoveError = ESP_OK;
    exchange(BUS_I2C_USER, victim, 311, ERR_OK);
    TEST_ASSERT_EQUAL(adds, addAttempts);
    i2cAddError = ESP_FAIL;
    exchange(BUS_I2C_USER, 0x60, 312, HAL_IO);
    TEST_ASSERT_EQUAL(15, deviceLive[1]);
    unsigned removed = deviceRemoves[1];
    i2cAddError = ESP_OK;
    exchange(BUS_I2C_USER, 0x60, 313, ERR_OK);
    TEST_ASSERT_EQUAL(16, deviceLive[1]);
    TEST_ASSERT_EQUAL(removed, deviceRemoves[1]);
}

static void test_nack_scan_does_not_exhaust_address_domain(void)
{
    i2cResult = ESP_FAIL;

    for (unsigned address = 0x30; address < 0x50; ++address)
    {
        exchange(BUS_I2C_USER, (uint16_t)address, (uint16_t)(400 + address), HAL_NO_ACK);
    }
    exchange(BUS_I2C_USER, 0x7f, 490, HAL_NO_ACK);
    exchange(BUS_I2C_USER, 0, 491, HAL_NO_ACK);
    i2cResult = ESP_OK;
    exchange(BUS_I2C_USER, 8, 500, ERR_OK);
    TEST_ASSERT_EQUAL(16, device_peak[1]);
    TEST_ASSERT_EQUAL(16, deviceLive[1]);
}

static void test_address_probe_uses_strict_nack_and_no_device_cache_slot(void)
{
    unsigned adds = addAttempts;
    const esp_err_t sdk[] = {
        ESP_OK,
        ESP_ERR_NOT_FOUND,
        ESP_ERR_TIMEOUT,
        ESP_ERR_INVALID_STATE,
        ESP_FAIL,
    };
    const ErrorCode expected[] = {
        ERR_OK,
        HAL_NO_ACK,
        HAL_TIMEOUT,
        HAL_IO,
        HAL_IO,
    };

    for (unsigned i = 0; i < 5; ++i)
    {
        completed = 0;
        i2cResult = sdk[i];
        TEST_ASSERT_EQUAL(
            ERR_OK,
            hal_bus_probe(BUS_I2C_INTERNAL,
                          0x21,
                          (Completion){(HalQueue *)&noticeQueue, (uint16_t)(600 + i)}));
        runBus(BUS_I2C_INTERNAL);
        TEST_ASSERT_EQUAL(1, completed);
        TEST_ASSERT_EQUAL(600 + i, notices[0].operation_id);
        TEST_ASSERT_EQUAL(expected[i], notices[0].status);
        TEST_ASSERT_EQUAL(0, notices[0].length);
    }
    TEST_ASSERT_EQUAL(adds, addAttempts);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_bus_probe(BUS_SPI_EXP, 0, (Completion){0}));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_bus_probe(BUS_I2C_INTERNAL, 128, (Completion){0}));
    i2cResult = ESP_OK;
}

static void test_pair_is_one_job_and_retains_completion_under_backpressure(void)
{
    HalBusRegisterPair pair = {.registers = {2, 4}, .max_span_us = 3000};
    expectedPair = &pair;
    fakeUs = 1000;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        hal_bus_read_register_pair(
            BUS_I2C_INTERNAL, 0x40, &pair, (Completion){(HalQueue *)&noticeQueue, 200}));
    TEST_ASSERT_EQUAL(ERR_OK, request(BUS_I2C_INTERNAL, 201));
    backpressure = 2;
    runWorker(0);
    TEST_ASSERT_EQUAL(2, pairReads);
    TEST_ASSERT_EQUAL(3, transfers);
    TEST_ASSERT_EQUAL(2, completed);
    TEST_ASSERT_EQUAL(200, notices[0].operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, notices[0].status);
    TEST_ASSERT_EQUAL(4, notices[0].length);
    TEST_ASSERT_EQUAL(201, notices[1].operation_id);
    TEST_ASSERT_EQUAL(2, delays);
    const uint8_t wanted[] = {
        0x20,
        0x60,
        0x21,
        0x61,
    };
    TEST_ASSERT_EQUAL_MEMORY(wanted, pair.data, 4);
    TEST_ASSERT_EQUAL_UINT64(1000, pair.started_us);
    TEST_ASSERT_EQUAL_UINT64(1200, pair.completed_us);
}

static void test_pair_failure_never_reports_partial_success_and_span_is_bounded(void)
{
    for (unsigned failed = 0; failed < 3; ++failed)
    {
        HalBusRegisterPair pair = {.registers = {2, 4}, .max_span_us = 3000};
        expectedPair = &pair;
        pairReads = completed = transfers = 0;
        if (failed == 2)
        {
            pairStepUs = 1600;
        }
        else
        {
            pairStepUs = 100;
        }
        if (failed == 0)
        {
            pairResult[0] = ESP_FAIL;
        }
        else
        {
            pairResult[0] = ESP_OK;
        }
        if (failed == 1)
        {
            pairResult[1] = ESP_ERR_TIMEOUT;
        }
        else
        {
            pairResult[1] = ESP_OK;
        }
        TEST_ASSERT_EQUAL(
            ERR_OK,
            hal_bus_read_register_pair(
                BUS_I2C_INTERNAL, 0x40, &pair, (Completion){(HalQueue *)&noticeQueue, 202}));
        runWorker(0);
        UNITY_INT selectedExpected2;
        if (failed == 0)
        {
            selectedExpected2 = 1;
        }
        else
        {
            selectedExpected2 = 2;
        }
        TEST_ASSERT_EQUAL(selectedExpected2, pairReads);
        TEST_ASSERT_EQUAL(1, completed);
        TEST_ASSERT_EQUAL(0, notices[0].length);
        UNITY_INT selectedExpected3;
        if (failed == 0)
        {
            selectedExpected3 = HAL_NO_ACK;
        }
        else
        {
            selectedExpected3 = HAL_TIMEOUT;
        }
        TEST_ASSERT_EQUAL(selectedExpected3, notices[0].status);
    }
    HalBusRegisterPair pair = {.max_span_us = 3000};
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      hal_bus_read_register_pair(
                          BUS_SPI_EXP, 0, &pair, (Completion){(HalQueue *)&noticeQueue, 203}));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      hal_bus_read_register_pair(BUS_I2C_INTERNAL, 0x40, &pair, (Completion){0}));
}

int main(int argc, char **argv)
{
    UNITY_BEGIN();
    if (argc == 2 && !strcmp(argv[1], "--cache-regression"))
    {
        RUN_TEST(test_i2c_cache_services_32_addresses_and_reopens_evicted_entries);
        return UNITY_END();
    }
    RUN_TEST(test_failed_task_creation_does_not_publish_dead_queue);
    if (argc != 2 || strcmp(argv[1], "--start-regression"))
    {
        RUN_TEST(test_reentrant_first_admission_is_busy_and_preempted_worker_has_private_queue);
        RUN_TEST(test_four_slots_and_completion_backpressure_keep_order);
        RUN_TEST(test_i2c_errors_are_terminal_with_zero_rx_count);
        RUN_TEST(test_pair_is_one_job_and_retains_completion_under_backpressure);
        RUN_TEST(test_pair_failure_never_reports_partial_success_and_span_is_bounded);
        RUN_TEST(test_spi_worker_is_independent);
        RUN_TEST(test_uart_setup_short_write_and_read_errors_are_not_success);
        RUN_TEST(test_parameters_are_rejected_without_allocating_or_enqueuing);
        RUN_TEST(test_i2c_cache_services_32_addresses_and_reopens_evicted_entries);
        RUN_TEST(test_failed_eviction_preserves_old_handle_and_failed_add_leaves_reusable_slot);
        RUN_TEST(test_nack_scan_does_not_exhaust_address_domain);
        RUN_TEST(test_address_probe_uses_strict_nack_and_no_device_cache_slot);
    }
    return UNITY_END();
}
