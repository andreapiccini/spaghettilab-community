/** Legacy finite ADC stream shares the same resource and temporal semantics
 * as the new sampler. Accepted target lifetime ends only at terminal notice. */
#include <stdatomic.h>
#include <string.h>
#include "hal_analog.h"
#include "hal_platform_services.h"
#include "sim_private.h"
#include "board.h"
#include "decisions.h"
#include "error_codes.h"

static struct
{
    uint8_t active;
    uint8_t claimed;
    RowId row;
    uint16_t *target;
    uint32_t rate;
    uint32_t count;
    uint32_t got;
    uint64_t start;
    Completion done;
} stream;

static uint16_t sourceMv[16];
static atomic_flag guard = ATOMIC_FLAG_INIT;

static void enter(void)
{
    while (atomic_flag_test_and_set_explicit(&guard, memory_order_acquire))
    {
    }
}

static void leave(void)
{
    atomic_flag_clear_explicit(&guard, memory_order_release);
}

void simAnalogFiniteReset(void)
{
    memset(&stream, 0, sizeof stream);
    memset(sourceMv, 0, sizeof sourceMv);
    atomic_flag_clear(&guard);
}

static void tick(uint64_t now)
{
    if (stream.active == 1 && now >= stream.start)
    {
        uint64_t elapsed = now - stream.start;
        uint64_t due =
            elapsed / 1000000u * stream.rate + elapsed % 1000000u * stream.rate / 1000000u;
        if (due > stream.count)
        {
            due = stream.count;
        }

        while (stream.got < due)
        {
            stream.target[stream.got++] = sourceMv[stream.row];
        }
        if (stream.got == stream.count)
        {
            stream.active = 2;
            simAnalogRelease();
            stream.claimed = 0;
        }
    }
    if (stream.active == 2)
    {
        uint16_t selectedLength;
        if (stream.got > 0xffff)
        {
            selectedLength = (uint16_t)(0xffff);
        }
        else
        {
            selectedLength = (uint16_t)(stream.got);
        }
        HalCompletion event = {stream.done.operation_id, ERR_OK, selectedLength};
        if (!stream.done.queue || hal_queue_send(stream.done.queue, &event) == ERR_OK)
        {
            stream.active = 0;
            stream.target = NULL;
        }
    }
}

void simAnalogFiniteTick(uint64_t now)
{
    enter();
    tick(now);
    leave();
}

void simAnalogFiniteVoltage(RowId row, uint16_t mv)
{
    enter();
    tick(hal_time_us());
    if (row < 16)
    {
        sourceMv[row] = mv;
    }
    leave();
}

ErrorCode hal_analog_stream(RowId row, uint32_t rate, uint16_t *buffer, uint32_t count,
                            Completion done)
{
    if (row >= 16)
    {
        return HAL_UNKNOWN_ID;
    }
    if (!buffer || !count || !rate || rate > D9_ANALOG_RATE_HZ || board_rows[row].adc_unit != 1)
    {
        return HAL_INVALID_PARAM;
    }
    enter();
    if (stream.active || !simAnalogClaim())
    {
        leave();
        return HAL_BUSY;
    }
    stream.active = 1;
    stream.claimed = 1;
    stream.row = row;
    stream.rate = rate;
    stream.target = buffer;
    stream.count = count;
    stream.got = 0;
    stream.start = hal_time_us();
    stream.done = done;
    leave();
    uint64_t duration = ((uint64_t)count * 1000000u + rate - 1u) / rate;
    ErrorCode err = simOpSchedule((Completion){0}, duration, ERR_OK, 0, NULL, NULL);
    if (err != ERR_OK)
    {
        enter();
        stream.active = 0;
        if (stream.claimed)
        {
            simAnalogRelease();
            stream.claimed = 0;
        }
        leave();
    }
    return err;
}
