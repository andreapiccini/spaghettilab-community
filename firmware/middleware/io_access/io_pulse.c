/** IO-04: aligned, persistent pulse staging and physical cancellation. */
#include <string.h>
#include "io_private.h"
#include "hal_pulse.h"
#include "hal_pin.h"
#include "hal_system.h"
#include "hal_platform_services.h"
#include "row_manager.h"
#include "decisions.h"
#include "error_codes.h"
#define ITEMS 256u

typedef struct
{
    uint16_t id;
    uint8_t pt;
    uint8_t rx;
    uint8_t cancel;
    void *target;
    uint64_t deadline;
    uint16_t max;
    uint32_t *items;
} PulseJob;

static PulseJob jobs[16];

void io_pulse_boot_reset(void)
{
    memset(jobs, 0, sizeof jobs);
}

static void detach(unsigned row)
{
    PulseJob *job = &jobs[row];
    job->cancel = 1;
    job->target = NULL;
    (void)hal_pulse_cancel((RowId)row, job->id);
}

void io_pulse_detach_all(void)
{
    for (unsigned r = 0; r < 16; ++r)
    {
        if (jobs[r].id)
        {
            detach(r);
        }
    }
}

void io_pulse_detach_pt(uint8_t pt)
{
    for (unsigned r = 0; r < 16; ++r)
    {
        if (jobs[r].id && jobs[r].pt == pt)
        {
            detach(r);
        }
    }
}

uint8_t io_pulse_owns(uint8_t row, uint8_t pt)
{
    return row < 16 && jobs[row].id && jobs[row].pt == pt;
}

uint8_t io_pulse_cancel_operation(uint16_t id)
{
    if (!id)
    {
        return 0;
    }

    for (unsigned r = 0; r < 16; ++r)
    {
        if (jobs[r].id == id)
        {
            detach(r);
            if (jobs[r].rx)
            {
                return 3;
            }
            else
            {
                return 2;
            }
        }
    }
    return 0;
}

ErrorCode io_pulse_set_deadline(uint16_t id, uint64_t deadline)
{
    for (unsigned r = 0; r < 16; ++r)
    {
        if (jobs[r].id == id)
        {
            jobs[r].deadline = deadline;
            return ERR_OK;
        }
    }
    return SYS_INVALID_VALUE;
}

void io_pulse_round(void)
{
    for (unsigned r = 0; r < 16; ++r)
    {
        if (jobs[r].id && !jobs[r].cancel)
        {
            RowStatus state;
            uint8_t inhibited = 0;
            if (!jobs[r].rx)
            {
                (void)hal_safety_output_state(&inhibited);
            }
            int conditionMatches;
            conditionMatches = ((int64_t)(hal_time_us() - jobs[r].deadline) >= 0) != 0;
            if (!conditionMatches)
            {
                conditionMatches = (inhibited) != 0;
            }
            if (!conditionMatches)
            {
                conditionMatches = (row_manager_row_state((RowId)r, &state) != ERR_OK) != 0;
            }
            if (!conditionMatches)
            {
                conditionMatches = (state.state != ROW_STATE_CONNECTED) != 0;
            }
            if (!conditionMatches)
            {
                if (jobs[r].rx)
                {
                    conditionMatches = (state.mode != (ROW_MODE_INPUT)) != 0;
                }
                else
                {
                    conditionMatches = (state.mode != (ROW_MODE_OUTPUT)) != 0;
                }
            }
            if (conditionMatches)
            {
                detach(r);
            }
        }
    }
}

static ErrorCode start(uint8_t pt, uint16_t chapter, RowId row, const void *items, void *target,
                       uint16_t count, uint32_t idle, uint32_t timeout, uint16_t id)
{
    if (count > ITEMS)
    {
        return IO_SEQUENCE_TOO_LONG;
    }
    if (!count || !id || id >= 0x8000 || !io_runtime_queue())
    {
        return SYS_INVALID_VALUE;
    }
    uint8_t rx = target != NULL;
    RowMode selectedNeeded;
    if (rx)
    {
        selectedNeeded = ROW_MODE_INPUT;
    }
    else
    {
        selectedNeeded = ROW_MODE_OUTPUT;
    }
    ErrorCode err = io_access_check_row(pt, chapter, row, selectedNeeded);
    if (err != ERR_OK)
    {
        return err;
    }
    if ((!rx && !items) || (rx && (!idle || !timeout)))
    {
        return SYS_INVALID_VALUE;
    }
    uint8_t inhibited = 0;
    if (!rx)
    {
        (void)hal_safety_output_state(&inhibited);
    }
    if (inhibited)
    {
        return SAF_OVERCURRENT;
    }
    err = io_access_acquire(pt, chapter, RES_PULSE, row, 0, id);
    if (err != ERR_OK)
    {
        return err;
    }
    PulseJob *job = &jobs[row];
    if (job->id)
    {
        err = HAL_BUSY;
        goto fail;
    }
    job->id = id;
    job->pt = pt;
    job->rx = rx;
    job->cancel = 0;
    job->target = target;
    job->max = count;
    uint64_t timeoutUs;
    if (rx)
    {
        timeoutUs = timeout;
    }
    else
    {
        timeoutUs = (uint64_t)D15_PULSE_TIMEOUT_MS * 1000u;
    }
    job->deadline = hal_time_us() + timeoutUs;
    err = hal_big_alloc((uint32_t)count * 4, (void **)&job->items);
    if (err != ERR_OK)
    {
        memset(job, 0, sizeof *job);
        goto fail;
    }
    if (!rx)
    {
        memcpy(job->items, items, (size_t)count * 4); /* May be an unaligned VM buffer. */
    }
    Completion done = {io_runtime_queue(), id};
    if (rx)
    {
        err = hal_pulse_receive(row, job->items, count, idle, timeout, done);
    }
    else
    {
        err = hal_pulse_send(row, job->items, count, done);
    }
    if (err == ERR_OK)
    {
        /* HAL send snapshots the aligned input before returning. Only RX
         * staging remains borrowed until its physical completion arrives. */
        if (!rx)
        {
            (void)hal_big_free(job->items);
            job->items = NULL;
        }
        return ERR_OK;
    }
    (void)hal_big_free(job->items);
    memset(job, 0, sizeof *job);
fail:
    (void)io_access_release(pt, RES_PULSE, row, 0);
    return err;
}

ErrorCode io_access_pulse_send(uint8_t pt, uint16_t chapter, RowId row, const void *items,
                               uint16_t count, uint16_t id)
{
    return start(pt, chapter, row, items, NULL, count, 0, 0, id);
}

ErrorCode io_access_pulse_receive(uint8_t pt, uint16_t chapter, RowId row, void *buffer,
                                  uint16_t max, uint32_t idle, uint32_t timeout, uint16_t id)
{
    if (!buffer)
    {
        return SYS_INVALID_VALUE;
    }
    return start(pt, chapter, row, NULL, buffer, max, idle, timeout, id);
}

uint8_t io_pulse_on_completion(HalCompletion *c)
{
    if (!c)
    {
        return 0;
    }

    for (unsigned row = 0; row < 16; ++row)
    {
        PulseJob *job = &jobs[row];
        if (!job->id || job->id != c->operation_id)
        {
            continue;
        }
        uint8_t kind;
        if (job->rx)
        {
            kind = 3;
        }
        else
        {
            kind = 2;
        }
        if (job->cancel || (int64_t)(hal_time_us() - job->deadline) >= 0 ||
            c->status == HAL_TIMEOUT)
        {
            c->status = IO_TIMEOUT;
        }
        RowStatus state;
        int conditionMatches2;
        conditionMatches2 = (c->status == ERR_OK) != 0;
        if (conditionMatches2)
        {
            conditionMatches2 = (row_manager_row_state((RowId)row, &state) != ERR_OK) != 0;
            if (!conditionMatches2)
            {
                conditionMatches2 = (state.state != ROW_STATE_CONNECTED) != 0;
            }
            if (!conditionMatches2)
            {
                if (job->rx)
                {
                    conditionMatches2 = (state.mode != (ROW_MODE_INPUT)) != 0;
                }
                else
                {
                    conditionMatches2 = (state.mode != (ROW_MODE_OUTPUT)) != 0;
                }
            }
        }
        if (conditionMatches2)
        {
            c->status = IO_ROW_MODE;
        }
        if (c->status == ERR_OK && c->length > job->max)
        {
            c->status = HAL_IO;
        }
        if (c->status == ERR_OK && job->rx)
        {
            memcpy(job->target, job->items, (size_t)c->length * 4);
        }
        if (c->status == ERR_OK && !job->rx)
        {
            c->status = hal_pin_mode((RowId)row, PIN_OUTPUT);
        }
        if (c->status != ERR_OK)
        {
            c->length = 0;
        }
        (void)io_access_release(job->pt, RES_PULSE, (uint8_t)row, 0);
        if (job->items)
        {
            (void)hal_big_free(job->items);
        }
        memset(job, 0, sizeof *job);
        return kind;
    }
    return 0;
}

ErrorCode io_pulse_quiescent(void)
{
    for (unsigned row = 0; row < 16; ++row)
    {
        if (jobs[row].id)
        {
            return HAL_BUSY;
        }
    }
    return ERR_OK;
}
