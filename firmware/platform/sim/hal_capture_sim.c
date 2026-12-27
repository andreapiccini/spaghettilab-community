/** MEAS-02: actual injected transitions, cancellation and retained terminal notice. */
#include <stdint.h>
#include <stdatomic.h>
#include <stddef.h>
#include "hal_pwm_capture.h"
#include "hal_platform_services.h"
#include "sim_private.h"
#include "error_codes.h"

static struct
{
    uint8_t active, row, ended, canceled, overflow;
    uint16_t count, max;
    uint64_t start, deadline;
    uintptr_t generation;
    Edge *buffer;
    Completion done;
} cap;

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

void simCaptureReset(void)
{
    cap.active = 0;
    cap.generation++;
    atomic_flag_clear(&guard);
}

void simCaptureTick(uint64_t now)
{
    enter();
    if (cap.active && (cap.canceled || now >= cap.deadline))
    {
        cap.ended = 1;
        HalCompletion notice = {cap.done.operation_id,
                                cap.canceled   ? HAL_TIMEOUT
                                : cap.overflow ? HAL_IO
                                               : ERR_OK,
                                cap.count};
        if (!cap.done.queue || hal_queue_send(cap.done.queue, &notice) == ERR_OK)
        {
            cap.active = 0;
        }
    }
    leave();
}

void simCaptureEdge(RowId row, uint8_t level)
{
    enter();
    if (cap.active && !cap.ended && !cap.canceled && cap.row == row && hal_time_us() < cap.deadline)
    {
        if (cap.count == cap.max)
        {
            cap.overflow = 1;
        }
        else
        {
            cap.buffer[cap.count++] = (Edge){(uint32_t)(hal_time_us() - cap.start), level};
        }
    }
    leave();
}

ErrorCode hal_capture_edges(RowId row, uint32_t window_us, Edge *buffer, uint16_t max,
                            Completion done)
{
    if (row >= 16)
    {
        return HAL_UNKNOWN_ID;
    }
    if (!buffer || !max || !window_us)
    {
        return HAL_INVALID_PARAM;
    }
    enter();
    if (cap.active)
    {
        leave();
        return HAL_BUSY;
    }
    cap.active = 1;
    cap.row = row;
    cap.ended = cap.canceled = cap.overflow = 0;
    cap.count = 0;
    cap.max = max;
    cap.start = hal_time_us();
    cap.deadline = cap.start + window_us;
    cap.buffer = buffer;
    cap.done = done;
    ++cap.generation;
    leave();
    ErrorCode err = simOpSchedule((Completion){0}, window_us, ERR_OK, 0, NULL, NULL);
    if (err != ERR_OK)
    {
        enter();
        cap.active = 0;
        leave();
    }
    return err;
}

ErrorCode hal_capture_cancel(void)
{
    enter();
    if (!cap.active)
    {
        leave();
        return ERR_OK;
    }
    cap.canceled = 1;
    leave();
    simCaptureTick(hal_time_us());
    return ERR_OK;
}

ErrorCode hal_capture_quiescent(void)
{
    simCaptureTick(hal_time_us());
    enter();
    ErrorCode err = cap.active ? HAL_BUSY : ERR_OK;
    leave();
    return err;
}
