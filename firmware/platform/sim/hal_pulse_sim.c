/** IO-04: snapshot pulse fixtures; cancellable jobs, retained notices. */
#include <string.h>
#include <stdatomic.h>
#include "hal_pulse.h"
#include "hal_system.h"
#include "hal_pin.h"
#include "hal_platform_services.h"
#include "sim_private.h"
#include "sim_control.h"
#include "error_codes.h"
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
/* SIM owns its existing fixtures; this hook models only startup compatibility. */
ErrorCode hal_pulse_storage_init(void)
{
    return ERR_OK;
}
#endif
#define ROWS 16u
#define ITEMS 256u

typedef struct
{
    uint8_t active;
    uint8_t cancel;
    uint8_t rx;
    uint8_t finished;
    uint16_t count;
    uint16_t length;
    uint64_t due;
    Completion done;
    uint32_t *target;
    ErrorCode status;
    uint32_t data[ITEMS];
} PulseJob;

static PulseJob jobs[ROWS];
static uint32_t inputs[ROWS][ITEMS];
static uint16_t inputCount[ROWS];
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

void simPulseReset(void)
{
    memset(jobs, 0, sizeof jobs);
    memset(inputs, 0, sizeof inputs);
    memset(inputCount, 0, sizeof inputCount);
    atomic_flag_clear(&guard);
}

ErrorCode simSetPulseInput(RowId row, const uint32_t *items, uint16_t count)
{
    if (row >= ROWS || count > ITEMS || (count && !items))
    {
        return HAL_INVALID_PARAM;
    }
    enter();
    if (count)
    {
        memcpy(inputs[row], items, (size_t)count * 4);
    }
    inputCount[row] = count;
    leave();
    return ERR_OK;
}

static void tick(void *arg)
{
    PulseJob *job = arg;
    enter();
    if (!job->active)
    {
        leave();
        return;
    }
    unsigned row = (unsigned)(job - jobs);
    uint8_t inhibited = 0;
    if (!job->rx)
    {
        (void)hal_safety_output_state(&inhibited);
    }
    if (!job->finished && (job->cancel || inhibited || hal_time_us() >= job->due))
    {
        if (job->cancel || inhibited)
        {
            if (inhibited)
            {
                job->status = SAF_OVERCURRENT;
            }
            else
            {
                job->status = HAL_TIMEOUT;
            }
            job->length = 0;
        }
        else if (job->rx && job->status == ERR_OK)
        {
            memcpy(job->target, job->data, (size_t)job->length * 4);
        }
        job->finished = 1;
        (void)hal_pin_mode((RowId)row, PIN_INPUT);
    }
    if (job->finished)
    {
        ErrorCode selectedStatus;
        if (job->cancel)
        {
            selectedStatus = HAL_TIMEOUT;
        }
        else
        {
            selectedStatus = job->status;
        }
        uint16_t selectedLength2;
        if (job->cancel)
        {
            selectedLength2 = 0;
        }
        else
        {
            selectedLength2 = job->length;
        }
        HalCompletion c = {job->done.operation_id, selectedStatus, selectedLength2};
        if (!job->done.queue || hal_queue_send(job->done.queue, &c) == ERR_OK)
        {
            job->active = 0;
            leave();
            return;
        }
    }
    uint64_t remaining;
    if (job->due > hal_time_us())
    {
        remaining = job->due - hal_time_us();
    }
    else
    {
        remaining = 1;
    }
    uint64_t selectedDurationUs;
    if (remaining > 1000)
    {
        selectedDurationUs = 1000;
    }
    else
    {
        selectedDurationUs = remaining;
    }
    (void)simOpSchedule((Completion){0}, selectedDurationUs, ERR_OK, 0, tick, job);
    leave();
}

static ErrorCode start(RowId row, const uint32_t *items, uint32_t *out, uint16_t count,
                       uint32_t idle, uint32_t timeout, Completion done)
{
    if (row >= ROWS)
    {
        return HAL_UNKNOWN_ID;
    }
    if (!count || count > ITEMS || (!items && (!out || !idle || !timeout)))
    {
        return HAL_INVALID_PARAM;
    }
    enter();
    PulseJob *job = &jobs[row];
    if (job->active)
    {
        leave();
        return HAL_BUSY;
    }
    uint8_t rx = out != NULL;
    uint64_t ticks = 0;
    uint16_t n;
    if (rx)
    {
        n = inputCount[row];
    }
    else
    {
        n = count;
    }
    if (n > count)
    {
        n = count;
    }
    const uint32_t *selectedSrc;
    if (rx)
    {
        selectedSrc = inputs[row];
    }
    else
    {
        selectedSrc = items;
    }
    const uint32_t *src = selectedSrc;

    for (unsigned i = 0; i < n; ++i)
    {
        ticks += src[i] & 0x7fffffffu;
    }
    uint32_t idleDurationUs = 0;
    if (rx)
    {
        idleDurationUs = idle;
    }
    uint64_t duration = (ticks + 9) / 10 + idleDurationUs;
    ErrorCode status = ERR_OK;
    if (rx && (!n || duration >= timeout))
    {
        duration = timeout;
        status = HAL_TIMEOUT;
        n = 0;
    }
    if (!rx && !ticks)
    {
        leave();
        return HAL_INVALID_PARAM;
    }
    uint16_t selectedLength;
    if (rx)
    {
        selectedLength = n;
    }
    else
    {
        selectedLength = 0;
    }
    *job = (PulseJob){.active = 1,
                      .rx = rx,
                      .count = count,
                      .length = selectedLength,
                      .done = done,
                      .target = out,
                      .due = hal_time_us() + duration,
                      .status = status};
    if (n)
    {
        memcpy(job->data, src, (size_t)n * 4);
    }
    uint64_t selectedDurationUs2;
    if (duration > 1000)
    {
        selectedDurationUs2 = 1000;
    }
    else
    {
        selectedDurationUs2 = duration;
    }
    ErrorCode err = simOpSchedule((Completion){0}, selectedDurationUs2, ERR_OK, 0, tick, job);
    if (err != ERR_OK)
    {
        job->active = 0;
    }
    leave();
    return err;
}

ErrorCode hal_pulse_send(RowId row, const uint32_t *items, uint16_t count, Completion done)
{
    if (!items)
    {
        return HAL_INVALID_PARAM;
    }
    return start(row, items, NULL, count, 0, 0, done);
}

ErrorCode hal_pulse_receive(RowId row, uint32_t *buffer, uint16_t max, uint32_t idle,
                            uint32_t timeout, Completion done)
{
    if (!buffer)
    {
        return HAL_INVALID_PARAM;
    }
    return start(row, NULL, buffer, max, idle, timeout, done);
}

ErrorCode hal_pulse_cancel(RowId row, uint16_t id)
{
    if (row >= ROWS)
    {
        return HAL_UNKNOWN_ID;
    }
    enter();
    if (jobs[row].active && (!id || jobs[row].done.operation_id == id))
    {
        jobs[row].cancel = 1;
    }
    leave();
    return ERR_OK;
}

ErrorCode hal_pulse_quiescent(RowId row)
{
    if (row >= ROWS)
    {
        return HAL_UNKNOWN_ID;
    }
    enter();
    uint8_t busy = jobs[row].active;
    leave();
    if (busy)
    {
        return HAL_BUSY;
    }
    else
    {
        return ERR_OK;
    }
}
