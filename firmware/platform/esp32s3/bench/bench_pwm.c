/** HAL-07 diagnostics: validated input and retained asynchronous capture. */
#include <stdio.h>
#include "bench.h"
#include "bench_number.h"
#include "board.h"
#include "hal_analog.h"
#include "hal_platform_services.h"
#include "hal_pwm_capture.h"

ErrorCode bench_pwm(int argc, char **argv)
{
    uint32_t row;
    uint32_t hz;
    uint32_t duty;
    uint32_t real = 0;
    if (argc != 4 || bench_number(argv[1], BOARD_ROW_COUNT - 1, &row) ||
        bench_number(argv[2], UINT32_MAX, &hz) || !hz || bench_number(argv[3], 1000, &duty))
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = hal_pwm_start((PinRef){0, (uint8_t)row}, hz, (uint16_t)duty, &real);
    if (err == ERR_OK)
    {
        printf("%lu Hz\n", (unsigned long)real);
    }
    return err;
}

ErrorCode benchPwmStop(int argc, char **argv)
{
    uint32_t row;
    if (argc != 2 || bench_number(argv[1], BOARD_ROW_COUNT - 1, &row))
    {
        return HAL_INVALID_PARAM;
    }
    return hal_pwm_stop((PinRef){0, (uint8_t)row});
}

static Edge edges[1024];
static HalQueue *captureQueue;
static uint8_t capturePending;
static uint16_t captureSerial;

/* A diagnostic deadline does not release the HAL's borrowed buffer. */
static ErrorCode captureCollect(uint32_t wait, uint16_t *length)
{
    HalCompletion c;
    ErrorCode err = hal_queue_receive(captureQueue, &c, wait);
    if (err != ERR_OK)
    {
        return err;
    }
    if (!capturePending || c.operation_id != captureSerial)
    {
        return HAL_IO;
    }
    capturePending = 0;
    if (c.length > 1024)
    {
        return HAL_IO;
    }
    *length = c.length;
    return c.status;
}

ErrorCode benchCapture(int argc, char **argv)
{
    uint32_t row;
    uint32_t ms;
    uint16_t length = 0;
    if (argc != 3 || bench_number(argv[1], BOARD_ROW_COUNT - 1, &row) ||
        bench_number(argv[2], UINT32_MAX / 1000u, &ms) || !ms)
    {
        return HAL_INVALID_PARAM;
    }
    if (!captureQueue)
    {
        ErrorCode err = hal_queue_create(2, sizeof(HalCompletion), &captureQueue);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    if (capturePending)
    {
        ErrorCode err = captureCollect(0, &length);
        if (capturePending)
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
        /* A retired previous result is not the result of this new command. */
    }
    ++captureSerial;
    if (!captureSerial || captureSerial == HAL_OPERATION_TIMER)
    {
        captureSerial = 1;
    }
    ErrorCode err = hal_capture_edges(
        (RowId)row, ms * 1000u, edges, 1024, (Completion){captureQueue, captureSerial});
    if (err != ERR_OK)
    {
        return err;
    }
    capturePending = 1;
    uint64_t deadline = hal_time_us() + (uint64_t)ms * 1000u + 1000000u;

    while (capturePending)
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
        err = captureCollect(wait, &length);
        if (err != ERR_OK && err != HAL_TIMEOUT)
        {
            return err;
        }
        if (!capturePending)
        {
            if (err == ERR_OK)
            {
                printf("%u edges\n", length);
            }
            return err;
        }
    }
    return HAL_IO;
}

ErrorCode benchRef(int argc, char **argv)
{
    uint32_t mv;
    if (argc != 2 || bench_number(argv[1], 3300, &mv))
    {
        return HAL_INVALID_PARAM;
    }
    return hal_analog_write(SIGNAL_GEN_PWM, (uint16_t)mv);
}
