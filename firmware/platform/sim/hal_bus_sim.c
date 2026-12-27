/**
 * @file hal_bus_sim.c
 * @brief Simulated HAL "bus": fake devices made of registers. Backlog: HAL-02.
 *
 * The first byte written is the register number, the following bytes are
 * written from there; a read reads from there. A transaction takes 100 us.
 * Only I2C has address ACKs. SPI models an idle-high input without a peer;
 * UART ignores address and times out on absent input. Configured peers use
 * the same register abstraction, not a physical wire/protocol simulation.
 */
#include <string.h>
#include <stdatomic.h>

#include "error_codes.h"
#include "hal_bus.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "sim_private.h"

#define BUS_COUNT 4
#define DEVICES_PER_BUS 128 /* external device models, not target MCU handles */
#define BUS_OP_US 100
#define UART_RX_TIMEOUT_US 50000

typedef struct
{
    uint8_t used;
    uint16_t address;
    uint8_t *registers;
    uint16_t size;
    uint8_t stride;
} SimDevice;

typedef struct
{
    uint8_t used;
    SimDevice *device;
    uint8_t *rx;
    uint16_t rx_len;
    uint16_t start;
    HalBusRegisterPair *pair;
    uint64_t pairStart;
    uint64_t pairEnd;
    uint8_t pairValid;
} BusJob;

static SimDevice devices[BUS_COUNT][DEVICES_PER_BUS];
static uint32_t latency[BUS_COUNT];
static ErrorCode i2cResult[2][128];
/* Each accepted operation owns its descriptor until completion. */
static BusJob jobs[64];
static atomic_flag jobsLock = ATOMIC_FLAG_INIT;

static void lockJobs(void)
{
    while (atomic_flag_test_and_set_explicit(&jobsLock, memory_order_acquire))
    {
    }
}

static void unlockJobs(void)
{
    atomic_flag_clear_explicit(&jobsLock, memory_order_release);
}

void simBusReset(void)
{
    memset(devices, 0, sizeof devices);
    memset(latency, 0, sizeof latency);
    memset(i2cResult, 0, sizeof i2cResult);
    memset(jobs, 0, sizeof jobs);
}

ErrorCode simAddI2cDevice(BusId bus, uint16_t address, uint8_t *registers, uint16_t size)
{
    if ((unsigned)bus >= BUS_COUNT || registers == NULL || size == 0 ||
        ((bus == BUS_I2C_INTERNAL || bus == BUS_I2C_USER) && address > 0x7f) ||
        (bus == BUS_SPI_EXP && address != 0))
    {
        return HAL_INVALID_PARAM;
    }
    if (bus == BUS_UART_EXP)
    {
        address = 0;

        for (unsigned i = 0; i < DEVICES_PER_BUS; ++i)
        {
            if (devices[bus][i].used)
            {
                return HAL_BUSY;
            }
        }
    }

    for (unsigned i = 0; i < DEVICES_PER_BUS; i++)
    {
        if (!devices[bus][i].used)
        {
            devices[bus][i] = (SimDevice){1, address, registers, size, 1};
            return ERR_OK;
        }
    }
    return HAL_BUSY;
}

/* PWR-01: devices such as INA226 address 16-bit registers, not bytes. */
ErrorCode simAddI2cWordDevice(BusId bus, uint16_t address, uint8_t *registers, uint16_t size)
{
    if (bus == BUS_UART_EXP)
    {
        address = 0;
    }
    ErrorCode err = simAddI2cDevice(bus, address, registers, size);
    if (err == ERR_OK)
    {
        for (unsigned i = 0; i < DEVICES_PER_BUS; ++i)
        {
            if (devices[bus][i].used && devices[bus][i].address == address)
            {
                devices[bus][i].stride = 2;
            }
        }
    }
    return err;
}

static void busFinish(void *arg)
{
    lockJobs();
    BusJob *job = arg;
    if (job->pair)
    {
        job->pair->started_us = job->pairStart;
        job->pair->completed_us = job->pairEnd;
        if (job->pairValid)
        {
            for (unsigned j = 0; j < 2; ++j)
            {
                for (unsigned i = 0; i < 2; ++i)
                {
                    uint32_t reg = (uint32_t)job->pair->registers[j] * job->device->stride + i;
                    if (reg < job->device->size)
                    {
                        job->pair->data[j * 2 + i] = job->device->registers[reg];
                    }
                    else
                    {
                        job->pair->data[j * 2 + i] = 0xff;
                    }
                }
            }
        }
        job->used = 0;
        unlockJobs();
        return;
    }

    for (uint16_t i = 0; i < job->rx_len; i++)
    {
        uint32_t reg = (uint32_t)job->start + i;
        if (job->device && reg < job->device->size)
        {
            job->rx[i] = job->device->registers[reg];
        }
        else
        {
            job->rx[i] = 0xFF;
        }
    }
    job->used = 0;
    unlockJobs();
}

/* Backlog: HAL-02. */
static ErrorCode transferLocked(BusId bus, uint16_t address, const uint8_t *tx, uint16_t tx_len,
                                uint8_t *rx, uint16_t rx_len, Completion done)
{
    if ((unsigned)bus >= BUS_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    if ((tx_len > 0 && tx == NULL) || (rx_len > 0 && rx == NULL) || (!tx_len && !rx_len) ||
        ((bus == BUS_I2C_INTERNAL || bus == BUS_I2C_USER) && address > 0x7f))
    {
        return HAL_INVALID_PARAM;
    }
    if (bus == BUS_SPI_EXP && address != 0)
    {
        uint64_t selectedDurationUs;
        if (latency[bus])
        {
            selectedDurationUs = latency[bus];
        }
        else
        {
            selectedDurationUs = BUS_OP_US;
        }
        return simOpSchedule(done, selectedDurationUs, HAL_INVALID_PARAM, 0, NULL, NULL);
    }
    if (bus == BUS_UART_EXP)
    {
        address = 0;
    }
    if ((bus == BUS_I2C_INTERNAL || bus == BUS_I2C_USER) && i2cResult[bus == BUS_I2C_USER][address])
    {
        uint64_t selectedDurationUs2;
        if (latency[bus])
        {
            selectedDurationUs2 = latency[bus];
        }
        else
        {
            selectedDurationUs2 = BUS_OP_US;
        }
        return simOpSchedule(
            done, selectedDurationUs2, i2cResult[bus == BUS_I2C_USER][address], 0, NULL, NULL);
    }
    SimDevice *device = NULL;

    for (unsigned i = 0; i < DEVICES_PER_BUS; i++)
    {
        if (devices[bus][i].used && devices[bus][i].address == address)
        {
            device = &devices[bus][i];
        }
    }
    if (device == NULL && bus != BUS_SPI_EXP)
    {
        ErrorCode status;
        if (bus == BUS_UART_EXP)
        {
            if (rx_len)
            {
                status = HAL_TIMEOUT;
            }
            else
            {
                status = ERR_OK;
            }
        }
        else
        {
            status = HAL_NO_ACK;
        }
        uint32_t duration;
        if (bus == BUS_UART_EXP && rx_len)
        {
            duration = UART_RX_TIMEOUT_US;
        }
        else
        {
            duration = BUS_OP_US;
        }
        uint64_t selectedDurationUs3;
        if (latency[bus])
        {
            selectedDurationUs3 = latency[bus];
        }
        else
        {
            selectedDurationUs3 = duration;
        }
        return simOpSchedule(done, selectedDurationUs3, status, 0, NULL, NULL);
    }
    BusJob *job = NULL;

    for (unsigned i = 0; i < 64; ++i)
    {
        if (!jobs[i].used)
        {
            job = &jobs[i];
            break;
        }
    }
    if (!job)
    {
        return HAL_BUSY;
    }
    uint16_t reg;
    if (tx_len > 0 && device)
    {
        reg = tx[0] * device->stride;
    }
    else
    {
        reg = 0;
    }
    *job = (BusJob){.used = 1, .device = device, .rx = rx, .rx_len = rx_len, .start = reg};
    uint64_t selectedDurationUs4;
    if (latency[bus])
    {
        selectedDurationUs4 = latency[bus];
    }
    else
    {
        selectedDurationUs4 = BUS_OP_US;
    }
    ErrorCode err = simOpSchedule(done, selectedDurationUs4, ERR_OK, rx_len, busFinish, job);
    if (err != ERR_OK)
    {
        job->used = 0;
        return err;
    }

    for (uint16_t i = 1; device && i < tx_len; i++)
    {
        uint32_t r = (uint32_t)reg + i - 1;
        if (r < device->size)
        {
            device->registers[r] = tx[i];
        }
    }
    return ERR_OK;
}

/* HAL-02/PWR-01: protect descriptors shared with the POSIX completion thread. */
ErrorCode hal_bus_transfer(BusId bus, uint16_t address, const uint8_t *tx, uint16_t tx_len,
                           uint8_t *rx, uint16_t rx_len, Completion done)
{
    lockJobs();
    ErrorCode err = transferLocked(bus, address, tx, tx_len, rx, rx_len, done);
    unlockJobs();
    return err;
}

ErrorCode hal_bus_probe(BusId bus, uint16_t address, Completion done)
{
    if ((unsigned)bus >= BUS_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    if ((bus != BUS_I2C_INTERNAL && bus != BUS_I2C_USER) || address > 0x7f)
    {
        return HAL_INVALID_PARAM;
    }
    lockJobs();
    ErrorCode result = i2cResult[bus == BUS_I2C_USER][address];
    if (!result)
    {
        result = HAL_NO_ACK;

        for (unsigned i = 0; i < DEVICES_PER_BUS; ++i)
        {
            if (devices[bus][i].used && devices[bus][i].address == address)
            {
                result = ERR_OK;
                break;
            }
        }
    }
    uint64_t selectedDurationUs5;
    if (latency[bus])
    {
        selectedDurationUs5 = latency[bus];
    }
    else
    {
        selectedDurationUs5 = BUS_OP_US;
    }
    ErrorCode err = simOpSchedule(done, selectedDurationUs5, result, 0, NULL, NULL);
    unlockJobs();
    return err;
}

ErrorCode hal_bus_read_register_pair(BusId bus, uint16_t address, HalBusRegisterPair *pair,
                                     Completion done)
{
    if ((bus != BUS_I2C_INTERNAL && bus != BUS_I2C_USER) || address > 0x7f || !pair ||
        !pair->max_span_us || !done.queue)
    {
        return HAL_INVALID_PARAM;
    }
    lockJobs();
    BusJob *job = NULL;
    SimDevice *device = NULL;

    for (unsigned i = 0; i < 64; ++i)
    {
        if (!jobs[i].used)
        {
            job = &jobs[i];
            break;
        }
    }
    if (!job)
    {
        unlockJobs();
        return HAL_BUSY;
    }

    for (unsigned i = 0; i < DEVICES_PER_BUS; ++i)
    {
        if (devices[bus][i].used && devices[bus][i].address == address)
        {
            device = &devices[bus][i];
        }
    }
    ErrorCode status = i2cResult[bus == BUS_I2C_USER][address];
    if (status == ERR_OK && !device)
    {
        status = HAL_NO_ACK;
    }
    uint32_t one;
    if (latency[bus])
    {
        one = latency[bus];
    }
    else
    {
        one = BUS_OP_US;
    }
    if (one > UINT32_MAX / 2u)
    {
        unlockJobs();
        return HAL_INVALID_PARAM;
    }
    uint32_t duration;
    if (status == ERR_OK)
    {
        duration = one * 2u;
    }
    else
    {
        duration = one;
    }
    if (status == ERR_OK && duration > pair->max_span_us)
    {
        status = HAL_TIMEOUT;
    }
    uint64_t started = hal_time_us();
    *job = (BusJob){.used = 1,
                    .device = device,
                    .pair = pair,
                    .pairStart = started,
                    .pairEnd = started + duration,
                    .pairValid = status == ERR_OK};
    uint16_t selectedLength;
    if (status == ERR_OK)
    {
        selectedLength = 4;
    }
    else
    {
        selectedLength = 0;
    }
    ErrorCode err = simOpSchedule(done, duration, status, selectedLength, busFinish, job);
    if (err != ERR_OK)
    {
        job->used = 0;
    }
    unlockJobs();
    return err;
}

/* PWR-01: unplug a fake sensor between transactions. */
ErrorCode simRemoveI2cDevice(BusId bus, uint16_t address)
{
    if ((unsigned)bus >= BUS_COUNT || (bus == BUS_SPI_EXP && address != 0))
    {
        return HAL_INVALID_PARAM;
    }
    if (bus == BUS_UART_EXP)
    {
        address = 0;
    }
    lockJobs();

    for (unsigned i = 0; i < DEVICES_PER_BUS; ++i)
    {
        if (devices[bus][i].used && devices[bus][i].address == address)
        {
            devices[bus][i].used = 0;
            unlockJobs();
            return ERR_OK;
        }
    }
    unlockJobs();
    return HAL_NO_ACK;
}

ErrorCode simAddBackboneExpanders(void)
{
    static uint8_t registers[3][8];
    const uint8_t addresses[] = {
        0x20,
        0x21,
        0x22,
    };

    for (unsigned chip = 0; chip < 3; ++chip)
    {
        uint8_t exists = 0;

        for (unsigned i = 0; i < DEVICES_PER_BUS; ++i)
        {
            if (devices[BUS_I2C_INTERNAL][i].used &&
                devices[BUS_I2C_INTERNAL][i].address == addresses[chip])
            {
                exists = 1;
            }
        }
        if (exists)
        {
            continue;
        }
        memset(registers[chip], 0xff, sizeof registers[chip]);
        ErrorCode err = simAddI2cDevice(
            BUS_I2C_INTERNAL, addresses[chip], registers[chip], sizeof registers[chip]);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    return ERR_OK;
}

ErrorCode simSetBusLatency(BusId bus, uint32_t microseconds)
{
    if ((unsigned)bus >= BUS_COUNT)
    {
        return HAL_INVALID_PARAM;
    }
    lockJobs();
    latency[bus] = microseconds;
    unlockJobs();
    return ERR_OK;
}

ErrorCode simI2cResult(BusId bus, uint16_t address, ErrorCode result)
{
    if ((bus != BUS_I2C_INTERNAL && bus != BUS_I2C_USER) || address > 0x7f)
    {
        return HAL_INVALID_PARAM;
    }
    lockJobs();
    i2cResult[bus == BUS_I2C_USER][address] = result;
    unlockJobs();
    return ERR_OK;
}
