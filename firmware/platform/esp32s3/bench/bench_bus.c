/** HAL-05 bench: bounded waits, persistent borrowed buffers and correlated results. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <errno.h>
#include "bench.h"
#include "error_codes.h"
#include "hal_bus.h"
#include "hal_platform_services.h"
#define BENCH_BUS_BYTES 32
#define BENCH_BUS_WAIT_US 1000000u
#define BENCH_BUS_QUEUE 4

/* Two independent descriptors let the timing probe enqueue behind a real read.
 * No cancellation API exists: timed-out descriptors remain alive until notice. */
typedef struct
{
    uint8_t reg;
    uint8_t rx[BENCH_BUS_BYTES];
    uint8_t pending;
    uint16_t count;
    uint16_t operation;
    ErrorCode result;
} BenchBusJob;

static BenchBusJob jobs[2];
static HalQueue *queue;
static uint16_t serial;

static int pending(void)
{
    return jobs[0].pending || jobs[1].pending;
}

static ErrorCode collect(uint32_t wait)
{
    HalCompletion c;
    ErrorCode err = hal_queue_receive(queue, &c, wait);
    if (err != ERR_OK)
    {
        return err;
    }

    for (unsigned n = 0; n < 2; ++n)
    {
        if (jobs[n].pending && jobs[n].operation == c.operation_id)
        {
            jobs[n].pending = 0;
            jobs[n].result = c.status;
            if (c.status == ERR_OK && c.length != jobs[n].count)
            {
                jobs[n].result = HAL_IO;
            }
            return ERR_OK;
        }
    }
    return HAL_IO; /* unrelated/duplicate notice never releases another owner */
}

static ErrorCode prepare(void)
{
    if (!queue)
    {
        ErrorCode err = hal_queue_create(BENCH_BUS_QUEUE, sizeof(HalCompletion), &queue);
        if (err != ERR_OK)
        {
            return err;
        }
    }

    for (unsigned n = 0; n < BENCH_BUS_QUEUE; ++n)
    {
        ErrorCode err = collect(0);
        if (err == HAL_TIMEOUT)
        {
            break;
        }
        if (err != ERR_OK)
        {
            return err;
        }
    }
    if (pending())
    {
        return HAL_BUSY;
    }
    else
    {
        return ERR_OK;
    }
}

static ErrorCode submit(unsigned slot, BusId bus, uint16_t address, uint8_t reg, uint16_t count)
{
    BenchBusJob *job = &jobs[slot];
    ++serial;
    if (!serial || serial == HAL_OPERATION_TIMER)
    {
        serial = 1;
    }
    job->reg = reg;
    job->count = count;
    job->operation = serial;
    job->result = ERR_OK;
    ErrorCode err =
        hal_bus_transfer(bus, address, &job->reg, 1, job->rx, count, (Completion){queue, serial});
    if (err == ERR_OK)
    {
        job->pending = 1;
    }
    return err;
}

static ErrorCode waitAll(uint64_t deadline)
{
    while (pending())
    {
        uint64_t now = hal_time_us();
        if (now >= deadline)
        {
            return IO_TIMEOUT;
        }
        uint32_t wait;
        if (deadline - now > 10000)
        {
            wait = (uint32_t)(10000);
        }
        else
        {
            wait = (uint32_t)(deadline - now);
        }
        ErrorCode err = collect(wait);
        if (err != ERR_OK && err != HAL_TIMEOUT)
        {
            return err;
        }
    }

    for (unsigned n = 0; n < 2; ++n)
    {
        if (jobs[n].result != ERR_OK)
        {
            return jobs[n].result;
        }
    }
    return ERR_OK;
}

static ErrorCode number(const char *text, uint32_t maximum, uint32_t *value)
{
    char *end;
    errno = 0;
    unsigned long n = strtoul(text, &end, 0);
    if (errno || !*text || *text == '-' || *end || n > maximum)
    {
        return HAL_INVALID_PARAM;
    }
    *value = (uint32_t)n;
    return ERR_OK;
}

ErrorCode bench_i2c(int argc, char **argv)
{
    uint32_t bus;
    uint32_t address;
    uint32_t reg;
    uint32_t count;
    if (argc != 5 || number(argv[1], 1, &bus) || number(argv[2], 0x7f, &address) ||
        number(argv[3], 0xff, &reg) || number(argv[4], BENCH_BUS_BYTES, &count) || !count)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = prepare();
    if (err != ERR_OK)
    {
        return err;
    }
    jobs[0].result = jobs[1].result = ERR_OK;
    uint64_t end = hal_time_us() + BENCH_BUS_WAIT_US;
    BusId selectedBus;
    if (bus)
    {
        selectedBus = BUS_I2C_USER;
    }
    else
    {
        selectedBus = BUS_I2C_INTERNAL;
    }
    err = submit(0, selectedBus, (uint16_t)address, (uint8_t)reg, (uint16_t)count);
    if (err != ERR_OK)
    {
        return err;
    }
    err = waitAll(end);
    if (err == ERR_OK)
    {
        for (unsigned n = 0; n < count; ++n)
        {
            printf("0x%02X ", jobs[0].rx[n]);
        }
        printf("\n");
    }
    return err;
}

ErrorCode benchBusReturnTime(int argc, char **argv)
{
    (void)argv;
    if (argc != 1)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = prepare();
    if (err != ERR_OK)
    {
        return err;
    }
    jobs[0].result = jobs[1].result = ERR_OK;
    uint64_t t0 = hal_time_us();
    uint64_t end = t0 + BENCH_BUS_WAIT_US;
    err = submit(0, BUS_I2C_INTERNAL, 0x40, 0, BENCH_BUS_BYTES);
    uint64_t t1 = hal_time_us();
    if (err != ERR_OK)
    {
        return err;
    }
    ErrorCode queued = submit(1, BUS_I2C_INTERNAL, 0x40, 0, BENCH_BUS_BYTES);
    uint64_t t2 = hal_time_us();
    /* Even a refused second admission must not abandon the first buffer. */
    err = waitAll(end);
    if (queued != ERR_OK)
    {
        if (err != ERR_OK)
        {
            return err;
        }
        else
        {
            return queued;
        }
    }
    printf("returned in %llu us (cold return %llu us), transaction %llu us\n",
           (unsigned long long)(t2 - t1),
           (unsigned long long)(t1 - t0),
           (unsigned long long)(hal_time_us() - t0));
    return err;
}
