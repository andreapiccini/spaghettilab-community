/**
 * @file bench_irq.c
 * @brief Bench commands of HAL-12 (irq, irq_stats) and HAL-13 (leds,
 *        leds_rainbow).
 */
#include <stdio.h>
#include "bench_number.h"
#include "board.h"

#include "bench.h"
#include "error_codes.h"
#include "hal_led_strip.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "platform_esp32s3.h"

/* HAL-12: irq R -> register row R (both edges, network 0x0010 + R) and print
 * every event for 10 s. */
ErrorCode bench_irq(int argc, char **argv)
{
    static HalQueue *q;
    uint32_t parsed;
    if (argc != 2 || bench_number(argv[1], BOARD_ROW_COUNT - 1, &parsed))
    {
        return HAL_INVALID_PARAM;
    }
    if (q == NULL)
    {
        ErrorCode err = hal_queue_create(8, sizeof(HalCompletion), &q);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    const uint8_t row = (uint8_t)parsed;
    ErrorCode err = hal_irq_set_notify(q);
    if (err != ERR_OK)
    {
        return err;
    }
    err = hal_interrupt_register((PinRef){0, row}, EDGE_BOTH, (uint16_t)(0x0010u + row));
    if (err != ERR_OK)
    {
        (void)hal_irq_set_notify(NULL);
        return err;
    }
    const uint64_t end = hal_time_us() + 10000000u;

    while (hal_time_us() < end)
    {
        HalCompletion c;
        err = hal_queue_receive(q, &c, 100000);
        if (err != ERR_OK && err != HAL_TIMEOUT)
        {
            break;
        }
        IrqEvent ev;

        for (unsigned n = 0; n < 64; ++n)
        {
            err = hal_irq_take(&ev);
            if (err != ERR_OK)
            {
                break;
            }
            printf("network 0x%04x level %lu at %llu us\n",
                   ev.network,
                   (unsigned long)ev.value,
                   (unsigned long long)ev.timestamp_us);
        }
        if (err != ERR_OK && err != HAL_EMPTY)
        {
            break;
        }
        err = ERR_OK;
    }
    ErrorCode detached = hal_irq_set_notify(NULL);
    if (err == ERR_OK)
    {
        return detached;
    }
    else
    {
        return err;
    }
}

/* HAL-12: lost events, events seen, longest immediate part. */
ErrorCode benchIrqStats(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    uint32_t lost = 0;
    uint32_t events = 0;
    uint32_t max_us = 0;
    ErrorCode err = hal_irq_lost(&lost);
    if (err != ERR_OK)
    {
        return err;
    }
    esp32s3IrqStats(&events, &max_us);
    printf("events %lu lost %lu max %lu us\n",
           (unsigned long)events,
           (unsigned long)lost,
           (unsigned long)max_us);
    return ERR_OK;
}

static HalQueue *ledQueue;
static uint8_t ledPending;
static uint16_t ledSerial;

static ErrorCode ledsCollect(uint32_t wait)
{
    HalCompletion c;
    ErrorCode err = hal_queue_receive(ledQueue, &c, wait);
    if (err != ERR_OK)
    {
        return err;
    }
    if (!ledPending || c.operation_id != ledSerial)
    {
        return HAL_IO;
    }
    ledPending = 0;
    if (c.length)
    {
        return HAL_IO;
    }
    else
    {
        return c.status;
    }
}

static ErrorCode ledsPrepare(void)
{
    if (!ledQueue)
    {
        ErrorCode err = hal_queue_create(2, sizeof(HalCompletion), &ledQueue);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    if (ledPending)
    {
        ErrorCode err = ledsCollect(0);
        if (ledPending)
        {
            if (err == HAL_TIMEOUT)
            {
                return HAL_BUSY;
            }
            else
            {
                return err;
            }
        }
    }
    return ERR_OK;
}

/* HAL copies colors at admission. Timeout retains operation/notice ownership,
 * rather than letting an old notice complete a later command. */
static ErrorCode ledsWriteWait(const uint8_t colors[16][3], uint64_t deadline)
{
    ErrorCode err = ledsPrepare();
    if (err != ERR_OK)
    {
        return err;
    }
    ++ledSerial;
    if (!ledSerial || ledSerial == HAL_OPERATION_TIMER)
    {
        ledSerial = 1;
    }
    err = hal_led_strip_write(colors, (Completion){ledQueue, ledSerial});
    if (err != ERR_OK)
    {
        return err;
    }
    ledPending = 1;

    while (ledPending)
    {
        uint64_t now = hal_time_us();
        if (now >= deadline)
        {
            return IO_TIMEOUT;
        }
        uint32_t wait;
        if (deadline - now > 100000)
        {
            wait = (uint32_t)(100000);
        }
        else
        {
            wait = (uint32_t)(deadline - now);
        }
        err = ledsCollect(wait);
        if (!ledPending || (err != ERR_OK && err != HAL_TIMEOUT))
        {
            return err;
        }
    }
    return HAL_IO;
}

ErrorCode benchLeds(int argc, char **argv)
{
    uint32_t rgb[3];
    uint8_t colors[16][3];
    if (argc != 4)
    {
        return HAL_INVALID_PARAM;
    }

    for (unsigned k = 0; k < 3; ++k)
    {
        if (bench_number(argv[k + 1], 255, &rgb[k]))
        {
            return HAL_INVALID_PARAM;
        }
    }

    for (unsigned i = 0; i < 16; ++i)
    {
        for (unsigned k = 0; k < 3; ++k)
        {
            colors[i][k] = (uint8_t)rgb[k];
        }
    }
    return ledsWriteWait(colors, hal_time_us() + 1000000u);
}

/* Hue 0-255 -> RGB at 1/4 brightness (bench only). */
static void wheel(uint8_t hue, uint8_t rgb[3])
{
    const uint8_t sector = hue / 86;
    const uint8_t step = (uint8_t)((hue % 86) * 3);
    const uint8_t up = step / 4;
    const uint8_t down = (uint8_t)((255 - step) / 4);
    if (sector == 0)
    {
        rgb[0] = down;
    }
    else
    {
        if (sector == 1)
        {
            rgb[0] = 0;
        }
        else
        {
            rgb[0] = up;
        }
    }
    if (sector == 0)
    {
        rgb[1] = up;
    }
    else
    {
        if (sector == 1)
        {
            rgb[1] = down;
        }
        else
        {
            rgb[1] = 0;
        }
    }
    if (sector == 0)
    {
        rgb[2] = 0;
    }
    else
    {
        if (sector == 1)
        {
            rgb[2] = up;
        }
        else
        {
            rgb[2] = down;
        }
    }
}

/* HAL-13: leds_rainbow S -> moving rainbow, 50 writes per second, for S
 * seconds; prints the processor load at the end. */
ErrorCode benchLedsRainbow(int argc, char **argv)
{
    uint32_t seconds;
    uint8_t colors[16][3];
    uint8_t load = 0;
    if (argc != 2 || bench_number(argv[1], UINT32_MAX / 50u, &seconds) || !seconds)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = ledsPrepare();
    if (err != ERR_OK)
    {
        return err;
    }
    err = hal_cpu_load(&load);
    if (err != ERR_OK)
    {
        return err;
    }
    uint64_t next = hal_time_us();
    uint64_t end = next + (uint64_t)seconds * 1000000u;
    const uint32_t frames = seconds * 50u;

    for (uint32_t f = 0; f < frames; ++f)
    {
        uint64_t now = hal_time_us();
        if (now >= end)
        {
            return IO_TIMEOUT;
        }

        for (unsigned i = 0; i < 16; ++i)
        {
            wheel((uint8_t)(f * 4u + i * 16u), colors[i]);
        }
        uint64_t deadline = now + 1000000u;
        if (deadline > end)
        {
            deadline = end;
        }
        err = ledsWriteWait(colors, deadline);
        if (err != ERR_OK)
        {
            return err;
        }
        next += 20000u;

        for (now = hal_time_us(); now < next; now = hal_time_us())
        {
            HalCompletion unused;
            err = hal_queue_receive(ledQueue, &unused, (uint32_t)(next - now));
            if (err != HAL_TIMEOUT)
            {
                if (err == ERR_OK)
                {
                    return HAL_IO;
                }
                else
                {
                    return err;
                }
            }
        }
    }
    err = hal_cpu_load(&load);
    if (err != ERR_OK)
    {
        return err;
    }
    printf("load %u%%\n", load);
    return ERR_OK;
}
