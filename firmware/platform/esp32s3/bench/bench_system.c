/**
 * @file bench_system.c
 * @brief Bench commands of HAL-03: time, reason, restart, wdt_starve, timer.
 */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "bench.h"
#include "error_codes.h"
#include "hal_platform_services.h"
#include "hal_system.h"

/* HAL-03: two hal_time_us 1 s apart and the difference. */
ErrorCode benchTime(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    uint64_t a = hal_time_us();
    vTaskDelay(pdMS_TO_TICKS(1000));
    uint64_t b = hal_time_us();
    printf("%llu %llu diff %llu\n",
           (unsigned long long)a,
           (unsigned long long)b,
           (unsigned long long)(b - a));
    return ERR_OK;
}

/* HAL-03. */
ErrorCode benchReason(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    static const char *const names[] = {
        "POWER_ON",
        "WATCHDOG",
        "CRASH",
        "COMMAND",
        "BROWNOUT",
    };
    ResetReason reason;
    ErrorCode err = hal_reset_reason(&reason);
    if (err == ERR_OK)
    {
        printf("%s\n", names[reason]);
    }
    return err;
}

/* HAL-03. */
ErrorCode benchRestart(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return hal_restart();
}

/* HAL-03: start the watchdog (1 s) and never feed it. */
ErrorCode benchWdtStarve(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    ErrorCode err = hal_watchdog_start(1000);
    if (err != ERR_OK)
    {
        return err;
    }
    printf("starving the watchdog\n");

    for (;;)
    {
        /* busy wait without feeding */
    }
}

/* HAL-03: 1 ms timer for N seconds, print how many ticks arrived. */
ErrorCode benchTimer(int argc, char **argv)
{
    if (argc > 2)
    {
        return HAL_INVALID_PARAM;
    }
    unsigned long seconds = 1;
    if (argc == 2)
    {
        char *end;
        errno = 0;
        seconds = strtoul(argv[1], &end, 10);
        if (errno || !*argv[1] || *end || *argv[1] == '-' || !seconds ||
            seconds > UINT32_MAX / 1000u)
        {
            return HAL_INVALID_PARAM;
        }
    }
    static HalQueue *queue;
    static uint8_t started;
    ErrorCode err;
    if (queue == NULL)
    {
        err = hal_queue_create(64, sizeof(HalCompletion), &queue);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    if (!started)
    {
        err = hal_timer_start(1000, queue);
        if (err != ERR_OK)
        {
            return err;
        }
        started = 1;
    }
    HalCompletion c;

    /* The one timer lives until bench restart. Do not count ticks accumulated
     * while another command owned the console; bound the drain to queue size. */
    for (unsigned n = 0; n < 64; ++n)
    {
        err = hal_queue_receive(queue, &c, 0);
        if (err == HAL_TIMEOUT)
        {
            break;
        }
        if (err != ERR_OK)
        {
            return err;
        }
    }
    uint64_t end = hal_time_us() + (uint64_t)seconds * 1000000u;
    unsigned ticks = 0;

    while (hal_time_us() < end)
    {
        err = hal_queue_receive(queue, &c, 10000);
        if (err == ERR_OK)
        {
            if (c.operation_id == HAL_OPERATION_TIMER && c.status == ERR_OK)
            {
                ++ticks;
            }
        }
        else if (err != HAL_TIMEOUT)
        {
            return err;
        }
    }
    printf("%u ticks\n", ticks);
    return ERR_OK;
}
