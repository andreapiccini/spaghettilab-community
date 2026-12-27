/**
 * @file bench_pulse.c
 * @brief Bench commands of HAL-06: pulse_square, onewire_reset.
 */
#include <stdio.h>
#include <stdlib.h>

#include "bench.h"
#include "error_codes.h"
#include "hal_platform_services.h"
#include "hal_pulse.h"

static ErrorCode waitDone(HalQueue *q, HalCompletion *c)
{
    while (hal_queue_receive(q, c, 100000) != ERR_OK)
    {
    }
    return c->status;
}

/* HAL-06: pulse_square R N US -> N high/low pulses of US microseconds. */
ErrorCode benchPulseSquare(int argc, char **argv)
{
    static uint32_t items[256];
    static HalQueue *q;
    if (argc < 4)
    {
        return HAL_INVALID_PARAM;
    }
    int n = atoi(argv[2]);
    uint32_t ticks = (uint32_t)strtoul(argv[3], NULL, 0) * 10u;
    if (n <= 0 || n > 128)
    {
        return HAL_INVALID_PARAM;
    }

    for (int i = 0; i < n; i++)
    {
        items[2 * i] = 0x80000000u | ticks;
        items[2 * i + 1] = ticks;
    }
    if (q == NULL && hal_queue_create(2, sizeof(HalCompletion), &q) != ERR_OK)
    {
        return SYS_OUT_OF_MEMORY;
    }
    ErrorCode err =
        hal_pulse_send((RowId)atoi(argv[1]), items, (uint16_t)(2 * n), (Completion){q, 1});
    HalCompletion c;
    if (err != ERR_OK)
    {
        return err;
    }
    else
    {
        return waitDone(q, &c);
    }
}

/* HAL-06: 480 us low, then receive for 1 ms and print the items. */
ErrorCode benchOnewireReset(int argc, char **argv)
{
    static uint32_t rx[64];
    static HalQueue *q;
    if (argc < 2)
    {
        return HAL_INVALID_PARAM;
    }
    RowId row = (RowId)atoi(argv[1]);
    if (q == NULL && hal_queue_create(2, sizeof(HalCompletion), &q) != ERR_OK)
    {
        return SYS_OUT_OF_MEMORY;
    }
    const uint32_t reset[1] = {4800u}; /* level 0, 480 us */
    HalCompletion c;
    ErrorCode err = hal_pulse_send(row, reset, 1, (Completion){q, 1});
    if (err == ERR_OK)
    {
        err = waitDone(q, &c);
    }
    if (err == ERR_OK)
    {
        err = hal_pulse_receive(row, rx, 64, 1000, 1000, (Completion){q, 2});
    }
    if (err == ERR_OK)
    {
        err = waitDone(q, &c);
    }
    if (err != ERR_OK)
    {
        return err;
    }
    if (c.length > sizeof rx / sizeof rx[0])
    {
        return HAL_IO;
    }

    for (uint16_t i = 0; i < c.length; i++)
    {
        int selectedValue;
        if ((rx[i] >> 31))
        {
            selectedValue = 'H';
        }
        else
        {
            selectedValue = 'L';
        }
        printf("%c%lu ", selectedValue, (unsigned long)((rx[i] & 0x7FFFFFFFu) / 10u));
    }
    printf("(us)\n");
    return ERR_OK;
}
