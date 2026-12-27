/** MEAS-03: concurrent source injection, FIFO reads and retained cancellation. */
#define _POSIX_C_SOURCE 200809L
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>
#include "hal_sampler.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "error_codes.h"
static atomic_uint producing;
static atomic_uint quiet;

static void delay_us(unsigned us)
{
    struct timespec t = {0, (long)us * 1000};
    nanosleep(&t, NULL);
}

static void producer(void)
{
    static uint8_t level;
    if (atomic_load(&producing))
    {
        atomic_store(&quiet, 0);
        level ^= 1;
        simSetRowLevel(2, level);
        uint16_t selectedMv;
        if (level)
        {
            selectedMv = 1200;
        }
        else
        {
            selectedMv = 2400;
        }
        simSetRowMv(2, selectedMv);
    }
    else
    {
        atomic_store(&quiet, 1);
    }
    delay_us(137);
}

int main(void)
{
    simReset();
    HalQueue *queue;
    hal_queue_create(1, sizeof(HalCompletion), &queue);
    simSetRowMv(2, 1200);
    atomic_store(&producing, 1);
    if (hal_context_create(producer, CONTEXT_SYSTEM, GROUP_SYSTEM, 2, 8192) != ERR_OK)
    {
        return 1;
    }
    HalSamplerConfig cfg = {.rows = 4, .analog = 1, .rate_hz = 1000};
    if (hal_sampler_start(&cfg, (Completion){queue, 51}) != ERR_OK)
    {
        return 2;
    }
    uint64_t end = hal_time_us() + 40000;
    unsigned total = 0;

    while (hal_time_us() < end)
    {
        uint16_t values[32];
        uint16_t count;
        ErrorCode err = hal_sampler_read(values, 32, &count);
        if (err != ERR_OK && err != HAL_BUSY)
        {
            return 3;
        }

        for (unsigned i = 0; i < count; ++i)
        {
            if (values[i] != 1200 && values[i] != 2400)
            {
                return 4;
            }
        }
        total += count;
        delay_us(100);
    }
    if (total < 10)
    {
        return 5;
    }
    atomic_store(&producing, 0);
    end = hal_time_us() + 100000;

    while (!atomic_load(&quiet) && hal_time_us() < end)
    {
        delay_us(100);
    }
    if (!atomic_load(&quiet))
    {
        return 11;
    }
    simSetRowMv(2, 2200);
    end = hal_time_us() + 20000;
    unsigned updated = 0;

    while (hal_time_us() < end)
    {
        uint16_t values[32];
        uint16_t count;
        ErrorCode err = hal_sampler_read(values, 32, &count);
        if (err != ERR_OK && err != HAL_BUSY)
        {
            return 6;
        }

        for (unsigned i = 0; i < count; ++i)
        {
            if (values[i] == 2200)
            {
                ++updated;
            }
        }
        delay_us(100);
    }
    if (!updated)
    {
        return 7;
    }
    HalCompletion filler = {.operation_id = 777};
    hal_queue_send(queue, &filler);
    hal_sampler_stop();
    if (hal_sampler_quiescent() != HAL_BUSY)
    {
        return 8;
    }
    HalCompletion notice;
    hal_queue_receive(queue, &notice, 0);
    if (notice.operation_id != 777 || hal_queue_receive(queue, &notice, 100000) != ERR_OK ||
        notice.operation_id != 51)
    {
        return 9;
    }
    if (hal_sampler_quiescent() != ERR_OK)
    {
        return 10;
    }
    simReset();
    puts("Concurrent temporal sampler and retained terminal notice passed");
    return 0;
}
