/** HAL-09 final bench: asynchronous receiver and bounded, confirmed CAN sends. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <errno.h>
#include <stdatomic.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "bench.h"
#include "error_codes.h"
#include "hal_comm.h"
#include "hal_platform_services.h"
#define CAN_FRAME_WAIT_US 200000u
#define CAN_COMMAND_WAIT_US 5000000u
#define CAN_BENCH_TOKEN 1u /* this diagnostic image has only one TX producer */
static HalQueue *canRx;
static _Atomic uint32_t canReceived;
static _Atomic unsigned receiver_state; /*0 absent,1 starting,2 ready,3 failed*/
static _Atomic ErrorCode receiverError;
static uint8_t txPending; /* command-loop owner; retained until result consumed */

static void canCountTask(void *arg)
{
    (void)arg;
    ErrorCode err = hal_can_set_receiver(canRx);
    if (err == ERR_OK)
    {
        atomic_store(&receiver_state, 2);

        for (;;)
        {
            CanFrame frame;
            err = hal_queue_receive(canRx, &frame, 100000);
            if (err == ERR_OK)
            {
                atomic_fetch_add_explicit(&canReceived, 1, memory_order_relaxed);
            }
            else if (err != HAL_TIMEOUT)
            {
                break;
            }
        }
    }
    (void)hal_can_set_receiver(NULL);
    atomic_store(&receiverError, err);
    atomic_store(&receiver_state, 3);
    vTaskDelete(NULL);
}

/* Called by the console owner only. Initialization itself never blocks it. */
ErrorCode benchCanInit(void)
{
    unsigned state = atomic_load(&receiver_state);
    if (state == 2)
    {
        return ERR_OK;
    }
    if (state == 1)
    {
        return HAL_BUSY;
    }
    if (state == 3)
    {
        return atomic_load(&receiverError);
    }
    if (!canRx)
    {
        ErrorCode err = hal_queue_create(64, sizeof(CanFrame), &canRx);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    atomic_store(&receiver_state, 1);
    if (xTaskCreatePinnedToCore(canCountTask, "can_count", 3072, NULL, 2, NULL, 0) != pdPASS)
    {
        atomic_store(&receiver_state, 0);
        return SYS_OUT_OF_MEMORY;
    }
    if (atomic_load(&receiver_state) == 2)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_BUSY;
    }
}

ErrorCode benchCanSend(int argc, char **argv)
{
    if (argc < 1 || argc > 2)
    {
        return HAL_INVALID_PARAM;
    }
    unsigned long count = 1;
    if (argc == 2)
    {
        char *end;
        errno = 0;
        count = strtoul(argv[1], &end, 10);
        if (errno || !*argv[1] || *end || *argv[1] == '-' || !count || count > UINT32_MAX)
        {
            return HAL_INVALID_PARAM;
        }
    }
    ErrorCode err = benchCanInit();
    if (err != ERR_OK)
    {
        return err;
    }
    uint64_t stamp;
    ErrorCode result;
    if (txPending)
    {
        err = hal_can_tx_result(CAN_BENCH_TOKEN, &stamp, &result);
        if (err != ERR_OK)
        {
            return err; /* never reuse a token still owned by HAL */
        }
        txPending = 0;
    }
    uint64_t commandEnd = hal_time_us() + CAN_COMMAND_WAIT_US;

    for (uint32_t i = 0; i < count; ++i)
    {
        uint8_t data[4] = {
            i & 0xff,
            (i >> 8) & 0xff,
            (i >> 16) & 0xff,
            i >> 24,
        };
        uint64_t end = hal_time_us() + CAN_FRAME_WAIT_US;
        if (end > commandEnd)
        {
            end = commandEnd;
        }

        do
        {
            if (hal_time_us() >= end)
            {
                return IO_TIMEOUT;
            }
            err = hal_can_send_until(0x123, data, sizeof data, end, CAN_BENCH_TOKEN);
            if (err == HAL_QUEUE_FULL)
            {
                vTaskDelay(1);
            }
        } while (err == HAL_QUEUE_FULL);
        if (err != ERR_OK)
        {
            return err;
        }
        txPending = 1;

        for (;;)
        {
            err = hal_can_tx_result(CAN_BENCH_TOKEN, &stamp, &result);
            if (err == ERR_OK)
            {
                txPending = 0;
                if (result != ERR_OK)
                {
                    return result;
                }
                break;
            }
            if (err != HAL_BUSY)
            {
                return err;
            }
            if (hal_time_us() >= end)
            {
                return IO_TIMEOUT;
            }
            vTaskDelay(1);
        }
    }
    return ERR_OK;
}

ErrorCode benchCanCount(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    ErrorCode err = benchCanInit();
    if (err == ERR_OK)
    {
        printf("%lu frames\n",
               (unsigned long)atomic_load_explicit(&canReceived, memory_order_relaxed));
    }
    return err;
}

ErrorCode benchCanState(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    static const char *const names[] = {
        "ACTIVE",
        "PASSIVE",
        "BUS_OFF",
    };
    ErrorCode err = benchCanInit();
    if (err != ERR_OK)
    {
        return err;
    }
    CanState state;
    err = hal_can_state(&state);
    if (err == ERR_OK)
    {
        if ((unsigned)state >= sizeof names / sizeof names[0])
        {
            return HAL_IO;
        }
        printf("%s\n", names[state]);
    }
    return err;
}
