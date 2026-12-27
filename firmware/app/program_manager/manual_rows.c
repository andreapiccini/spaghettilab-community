/** Flow manual rows: Comm validates/copies; Runtime alone changes hardware.
 * One bounded batch, no Frame copy. Session loss cancels queued work and
 * isolates touched rows. Success means actual row-manager readback completed.
 */
#include <string.h>
#include <stdatomic.h>
#include "manager_private.h"
#include "row_manager.h"
#include "meter.h"
#include "generator.h"
#include "io_access.h"
#include "internal_bus.h"
#include "system_tables.h"
#include "health_supervisor.h"
#include "error_codes.h"

enum
{
    MANUAL_IDLE,
    MANUAL_QUEUED,
    MANUAL_APPLY,
    MANUAL_WAIT,
    MANUAL_CLEAN
};

static struct
{
    uint8_t stage;
    uint8_t count;
    uint8_t next;
    uint8_t cancel;
    uint8_t cleanStarted;
    uint8_t modes[16];
    uint8_t rows[16];
    uint16_t touched;
    uint16_t owned;
    uint32_t session;
    uint32_t epoch;
    uint32_t id;
    uint32_t position;
    FlowChannel channel;
    uint64_t deadline;
    ErrorCode error;
} manual;

/* Authoritative quiet predicate, published under manager.lock before release.
 * Every future writer must use manual_unlock or publish before its caller
 * releases the manager lock. This is not a periodic cache. */
static atomic_uint manual_work;
_Static_assert(sizeof(atomic_uint) == 4 && _Alignof(atomic_uint) >= 4, "bounded manual hint");

static void manualPublishLocked(void)
{
    atomic_store_explicit(&manual_work,
                          manual.stage != MANUAL_IDLE || manual.owned || manual.cancel || manual.id,
                          memory_order_release);
}

static void manualUnlock(void)
{
    manualPublishLocked();
    hal_unlock(manager.lock);
}

/* Caller holds manager.lock. No code may run while manual hardware changes. */
static ErrorCode allowed(void)
{
    uint8_t bytes[8];
    uint8_t len;
    uint64_t at;
    Quality quality;
    if (manager.busy || manager.executing || manager.factoryActive ||
        health_supervisor_is_stopping())
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (manager.state == PACKAGE_RECEIVING || manager.state == PACKAGE_VERIFYING ||
        manager.state == PACKAGE_TRIAL)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (internal_bus_read(TOPIC_BOARD_MODE, bytes, &len, &at, &quality) != ERR_OK || len != 4 ||
        quality != QUALITY_GOOD)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    uint32_t mode = (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) | ((uint32_t)bytes[2] << 16) |
                    ((uint32_t)bytes[3] << 24);
    if (mode == BOARD_MODE_IDLE || mode == BOARD_MODE_STANDBY)
    {
        return ERR_OK;
    }
    else
    {
        return PRG_STATE_NOT_ALLOWED;
    }
}

static void reply(ErrorCode error)
{
    if (manual.session != manager.session || manual.epoch != flow_channel_epoch())
    {
        return;
    }
    sbb_Frame *out = flow_channel_frame_acquire();
    out->request_id = manual.id;
    out->which_body = sbb_Frame_result_tag;
    out->body.result.ok = error == ERR_OK;
    out->body.result.error = error;
    out->body.result.position = manual.position;
    (void)flow_channel_send_acquired(manual.channel, PRIORITY_REPLY, manual.epoch, 0);
}

static void set_rows(FlowChannel channel, const sbb_Frame *frame)
{
    const sbb_SetRows *request = &frame->body.set_rows;
    ErrorCode err = ERR_OK;
    uint16_t seen = 0;
    uint32_t position = 0;
    if (!request->rows_count || request->rows_count > 16)
    {
        err = HAL_INVALID_PARAM;
    }

    for (unsigned i = 0; err == ERR_OK && i < request->rows_count; i++)
    {
        uint32_t row = request->rows[i].row;
        uint32_t mode = request->rows[i].mode;
        position = i;
        if (row >= 16)
        {
            err = ROW_UNKNOWN;
        }
        else if (mode > ROW_MODE_NET || (seen & (1u << row)))
        {
            err = HAL_INVALID_PARAM;
        }
        else
        {
            seen |= (uint16_t)(1u << row);
        }
    }
    hal_lock(manager.lock);
    if (err == ERR_OK)
    {
        err = allowed();
    }

    for (unsigned i = 0; err == ERR_OK && i < request->rows_count; ++i)
    {
        position = i;
        err = row_manager_mode_supported((RowMode)request->rows[i].mode);
    }
    if (manual.owned && (manual.session != manager.session || manual.epoch != flow_channel_epoch()))
    {
        manual.cancel = 1;
    }
    if (err == ERR_OK && (manual.stage != MANUAL_IDLE || manual.cancel))
    {
        err = HAL_BUSY;
    }
    if (err == ERR_OK)
    {
        manual.stage = MANUAL_QUEUED;
        manual.session = manager.session;
        manual.epoch = flow_channel_epoch();
        manual.channel = channel;
        manual.id = frame->request_id;
        manual.count = (uint8_t)request->rows_count;
        manual.next = 0;
        manual.cleanStarted = 0;
        manual.touched = 0;
        manual.position = 0;
        manual.error = ERR_OK;

        for (unsigned i = 0; i < manual.count; i++)
        {
            manual.rows[i] = (uint8_t)request->rows[i].row;
            manual.modes[i] = (uint8_t)request->rows[i].mode;
        }
        RuntimeCommand command = {.kind = CMD_SET_ROWS, .value = manual.epoch};
        err = scheduler_post_command(&command);
        if (err != ERR_OK)
        {
            manual.stage = MANUAL_IDLE;
            manual.id = 0;
        }
    }
    manualUnlock();
    if (err != ERR_OK)
    {
        (void)flow_channel_reply_result(channel, frame->request_id, err, position);
    }
}

ErrorCode program_manual_init(void)
{
    memset(&manual, 0, sizeof manual);
    atomic_store_explicit(&manual_work, 0, memory_order_release);
    return flow_channel_register(sbb_Frame_set_rows_tag, set_rows);
}

ErrorCode program_manual_release(void)
{
    if (manual.stage != MANUAL_IDLE || manual.owned || manual.cancel)
    {
        manual.cancel = 1;
        manualPublishLocked();
        return HAL_BUSY;
    }
    return ERR_OK;
}

void program_manual_command(const RuntimeCommand *command)
{
    hal_lock(manager.lock);
    if (manual.stage == MANUAL_QUEUED && command->value == manual.epoch)
    {
        ErrorCode err;
        if (manual.session == manager.session && manual.epoch == flow_channel_epoch() &&
            !manual.cancel)
        {
            err = allowed();
        }
        else
        {
            err = PRG_STATE_NOT_ALLOWED;
        }
        if (err == ERR_OK && (meter_quiescent() != ERR_OK || generator_quiescent() != ERR_OK ||
                              io_access_quiescent() != ERR_OK))
        {
            err = HAL_BUSY;
        }

        /* Validate every row before admitting any physical change. */
        for (unsigned i = 0; err == ERR_OK && i < manual.count; i++)
        {
            RowStatus row;
            err = row_manager_mode_supported((RowMode)manual.modes[i]);
            manual.position = i;
            if (err == ERR_OK)
            {
                err = row_manager_row_state(manual.rows[i], &row);
            }
            if (err == ERR_OK && (row.state == ROW_STATE_CHANGING))
            {
                err = HAL_BUSY;
            }
            if (err == ERR_OK && (row.state == ROW_STATE_LOCKED))
            {
                err = ROW_LOCKED;
            }
            if (err == ERR_OK && row.owner != OWNER_FLOW && row.mode != ROW_MODE_FREE)
            {
                err = ROW_FORBIDDEN;
            }
            if (err == ERR_OK && manual.modes[i] == ROW_MODE_NET && !row.net)
            {
                err = ROW_FORBIDDEN;
            }
        }
        if (err == ERR_OK)
        {
            manual.stage = MANUAL_APPLY;
            manual.deadline = hal_time_us() + 500000;
            manual.position = 0;
        }
        else
        {
            reply(err);
            manual.id = 0;
            manual.stage = MANUAL_IDLE;
        }
    }
    manualUnlock();
}

void program_manual_round(void)
{
    if (!atomic_load_explicit(&manual_work, memory_order_acquire))
    {
        return;
    }
    hal_lock(manager.lock);
    uint8_t stale = manual.session != manager.session || manual.epoch != flow_channel_epoch();
    if ((manual.stage != MANUAL_IDLE || manual.owned) &&
        (stale || manual.cancel || allowed() != ERR_OK))
    {
        manual.cancel = 1;
        /* Leave a queued command tombstone until scheduler consumes it. */
        if (manual.stage != MANUAL_QUEUED && manual.stage != MANUAL_CLEAN)
        {
            manual.error = PRG_STATE_NOT_ALLOWED;
            manual.stage = MANUAL_CLEAN;
        }
    }
    if ((manual.stage == MANUAL_APPLY || manual.stage == MANUAL_WAIT) &&
        hal_time_us() >= manual.deadline)
    {
        manual.error = HAL_TIMEOUT;
        manual.stage = MANUAL_CLEAN;
    }
    if (manual.stage == MANUAL_APPLY)
    {
        /* At most16 nonblocking admissions per Runtime round. */
        while (manual.next < manual.count)
        {
            unsigned i = manual.next;
            manual.position = i;
            ErrorCode err =
                row_manager_configure_row(manual.rows[i], (RowMode)manual.modes[i], OWNER_FLOW, 0);
            if (err != ERR_OK)
            {
                manual.error = err;
                manual.stage = MANUAL_CLEAN;
                break;
            }
            manual.touched |= (uint16_t)(1u << manual.rows[i]);
            manual.owned |= (uint16_t)(1u << manual.rows[i]);
            manual.next++;
        }
        if (manual.next == manual.count)
        {
            manual.stage = MANUAL_WAIT;
        }
    }
    if (manual.stage == MANUAL_WAIT)
    {
        uint8_t waiting = 0;

        for (unsigned i = 0; i < manual.count; i++)
        {
            RowStatus row;
            ErrorCode err = row_manager_row_state(manual.rows[i], &row);
            if (err == ERR_OK && row.state == ROW_STATE_CHANGING)
            {
                waiting = 1;
                continue;
            }
            if (err == ERR_OK)
            {
                err = row.last_error;
            }
            if (err == ERR_OK && (row.mode != (RowMode)manual.modes[i] ||
                                  (row.mode != ROW_MODE_FREE && row.owner != OWNER_FLOW)))
            {
                err = ROW_CHANGE_FAILED;
            }
            if (err != ERR_OK)
            {
                manual.position = i;
                manual.error = err;
                manual.stage = MANUAL_CLEAN;
                break;
            }
        }
        if (manual.stage == MANUAL_WAIT && !waiting)
        {
            manual.position = 0;
            reply(ERR_OK);
            manual.id = 0;
            manual.stage = MANUAL_IDLE;

            for (unsigned i = 0; i < manual.count; i++)
            {
                if (manual.modes[i] == ROW_MODE_FREE)
                {
                    manual.owned &= (uint16_t)~(1u << manual.rows[i]);
                }
            }
        }
    }
    if (manual.stage == MANUAL_CLEAN)
    {
        if (!manual.cleanStarted)
        {
            meter_capture_cancel();
            manual.cleanStarted = 1;
        }
        if (meter_quiescent() != ERR_OK)
        {
            manualUnlock();
            return;
        }
        uint16_t mask = manual.owned;
        if (mask)
        {
            (void)row_manager_detach(mask);
            manual.owned = 0;
        }
        ErrorCode err = row_manager_detach_status();
        if (err != HAL_BUSY)
        {
            if (manual.id)
            {
                ErrorCode selectedError;
                if (manual.error)
                {
                    selectedError = manual.error;
                }
                else
                {
                    selectedError = err;
                }
                reply(selectedError);
            }
            manual.stage = MANUAL_IDLE;
            manual.cancel = manual.cleanStarted = 0;
            manual.id = 0;
            manual.touched = 0;
        }
    }
    /* A cancelled queued command with no active rows needs no physical work. */
    if (manual.stage == MANUAL_IDLE && !manual.owned)
    {
        manual.cancel = 0;
    }
    manualUnlock();
}

uint8_t program_manual_idle_locked(void)
{
    return manual.stage == MANUAL_IDLE && !manual.owned && !manual.cancel && !manual.id;
}
