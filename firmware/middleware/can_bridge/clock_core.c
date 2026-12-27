#include <limits.h>
#include <string.h>
#include "clock_core.h"
#include "error_codes.h"
_Static_assert(sizeof(CanClock) <= 160, "common clock state must remain bounded");

void can_clock_init(CanClock *c, uint8_t local)
{
    if (c)
    {
        memset(c, 0, sizeof *c);
        c->local = local;
        c->interval = CAN_CLOCK_PERIOD_US;
    }
}

ErrorCode can_clock_establish_epoch(CanClock *c, uint64_t local, uint64_t common)
{
    if (!c || local > INT64_MAX || common > CAN_CLOCK_WIRE_MAX)
    {
        return HAL_INVALID_PARAM;
    }
    if (c->masterValid)
    {
        return HAL_FORBIDDEN;
    }
    return can_clock_inherit_epoch(c, local, common);
}

ErrorCode can_clock_inherit_epoch(CanClock *c, uint64_t local, uint64_t common)
{
    if (!c || local > INT64_MAX || common > CAN_CLOCK_WIRE_MAX)
    {
        return HAL_INVALID_PARAM;
    }
    if (c->mapped)
    {
        return HAL_FORBIDDEN;
    }
    c->phase = (int64_t)common - (int64_t)local;
    c->mapped = 1;
    return ERR_OK;
}

ErrorCode can_clock_advance_epoch(CanClock *c, uint64_t local, uint64_t common)
{
    if (!c || local > INT64_MAX || common > CAN_CLOCK_WIRE_MAX)
    {
        return HAL_INVALID_PARAM;
    }
    uint64_t current;
    ErrorCode err = can_clock_common(c, local, &current);
    if (err != ERR_OK)
    {
        return err;
    }
    if (common <= current)
    {
        return HAL_FORBIDDEN;
    }
    c->phase = (int64_t)common - (int64_t)local;
    c->pending = c->previousTxValid = c->masterValid = c->pairValid = c->goodValid = 0;
    return ERR_OK;
}

ErrorCode can_clock_publisher(CanClock *c, uint8_t enabled)
{
    if (!c || enabled > 1 || c->local < 1 || c->local > 125)
    {
        return HAL_INVALID_PARAM;
    }
    if (enabled && !c->mapped)
    {
        return HAL_BUSY;
    }
    if (c->publisher != enabled)
    {
        c->publisher = enabled;
        c->pending = 0;
        c->previousTxValid = 0;
    }
    return ERR_OK;
}

ErrorCode can_clock_common(const CanClock *c, uint64_t local, uint64_t *common)
{
    if (!c || !common || local > INT64_MAX)
    {
        return HAL_INVALID_PARAM;
    }
    if (!c->mapped)
    {
        return HAL_BUSY;
    }
    if (c->phase >= 0)
    {
        if (local > UINT64_MAX - (uint64_t)c->phase)
        {
            return HAL_INVALID_PARAM;
        }
        *common = local + (uint64_t)c->phase;
    }
    else
    {
        uint64_t magnitude = (uint64_t)(-(c->phase + 1)) + 1;
        if (local < magnitude)
        {
            return HAL_INVALID_PARAM;
        }
        *common = local - magnitude;
    }
    return ERR_OK;
}

ErrorCode can_clock_local(const CanClock *c, uint64_t common, uint64_t *local)
{
    if (!c || !local)
    {
        return HAL_INVALID_PARAM;
    }
    if (!c->mapped)
    {
        return HAL_BUSY;
    }
    if (c->phase >= 0)
    {
        if (common < (uint64_t)c->phase)
        {
            return HAL_INVALID_PARAM;
        }
        *local = common - (uint64_t)c->phase;
    }
    else
    {
        uint64_t magnitude = (uint64_t)(-(c->phase + 1)) + 1;
        if (common > UINT64_MAX - magnitude)
        {
            return HAL_INVALID_PARAM;
        }
        *local = common + magnitude;
    }
    if (*local <= INT64_MAX)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_INVALID_PARAM;
    }
}

static void baseline(CanClock *c, uint8_t source, uint8_t tid, uint64_t at)
{
    c->master = source;
    c->masterValid = c->pairValid = 1;
    c->last_tid = tid;
    c->previousRx = at;
}

ErrorCode can_clock_receive(CanClock *c, uint8_t source, uint8_t tid, const uint8_t bytes[7],
                            uint64_t at, uint64_t now)
{
    if (!c || !bytes || source < 1 || source > 125 || source == c->local || tid > 31 || at > now ||
        now > INT64_MAX || now - at > CAN_CLOCK_PERIOD_US)
    {
        return HAL_INVALID_PARAM;
    }
    /* A publisher is itself a candidate master. Listening to a higher-ID
     * publisher would feed its own delayed clock estimate back into itself. */
    if (c->publisher && source > c->local)
    {
        return HAL_BUSY;
    }
    uint64_t previous = 0;

    for (unsigned i = 0; i < 7; i++)
    {
        previous |= (uint64_t)bytes[i] << (8 * i);
    }
    uint8_t expired = c->masterValid && at >= c->previousRx && at - c->previousRx > 3 * c->interval;
    if (!c->masterValid || source < c->master || expired)
    {
        c->goodValid = 0;
        c->interval = CAN_CLOCK_PERIOD_US;
        baseline(c, source, tid, at);
        return HAL_BUSY;
    }
    if (source != c->master)
    {
        return HAL_BUSY;
    }
    if (at <= c->previousRx || tid == c->last_tid)
    {
        return COM_INVALID_MESSAGE;
    }
    unsigned distance = (tid - c->last_tid) & 31;
    if (distance > 16)
    {
        return COM_INVALID_MESSAGE;
    }
    uint64_t interval = at - c->previousRx;
    if (!c->pairValid || distance != 1 || !previous || interval > CAN_CLOCK_PERIOD_US)
    {
        baseline(c, source, tid, at);
        return HAL_BUSY;
    }
    int64_t phase = (int64_t)previous - (int64_t)c->previousRx;
    /* A rebooted isolated authority can advertise its new boot-relative time.
     * Preserve the surviving clock for witness recovery instead of accepting a
     * multi-second backward epoch change as an ordinary synchronization. */
    if (c->mapped && phase < c->phase &&
        ((uint64_t)c->phase - (uint64_t)phase) > CAN_CLOCK_SNAPSHOT_US)
    {
        return COM_INVALID_MESSAGE;
    }
    c->phase = phase;
    c->mapped = c->goodValid = 1;
    c->goodAt = at;
    c->interval = interval;
    baseline(c, source, tid, at);
    return ERR_OK;
}

uint8_t can_clock_fresh(const CanClock *c, uint64_t now)
{
    if (!c || !c->mapped || now > INT64_MAX)
    {
        return 0;
    }
    if (c->publisher && (!c->masterValid || c->master >= c->local ||
                         (now >= c->previousRx && now - c->previousRx > 3 * c->interval)))
    {
        return 1;
    }
    return c->goodValid && now >= c->goodAt && now - c->goodAt <= 3 * c->interval;
}

ErrorCode can_clock_decode_ms(const CanClock *c, uint16_t wire, uint64_t now, uint64_t *local)
{
    if (!local)
    {
        return HAL_INVALID_PARAM;
    }
    uint64_t common;
    ErrorCode err = can_clock_common(c, now, &common);
    if (err != ERR_OK)
    {
        return err;
    }
    uint64_t ms = common / 1000;
    int32_t delta = (uint16_t)(wire - (uint16_t)ms);
    if (delta >= 32768)
    {
        delta -= 65536;
    }
    if (delta == -32768)
    {
        return COM_INVALID_MESSAGE; /* exactly half-range is ambiguous */
    }
    if (delta < 0 && (uint64_t)(-delta) > ms)
    {
        return COM_INVALID_MESSAGE;
    }
    uint64_t expanded;
    if (delta < 0)
    {
        expanded = ms - (uint32_t)(-delta);
    }
    else
    {
        expanded = ms + (uint32_t)delta;
    }
    expanded *= 1000;
    err = can_clock_local(c, expanded, local);
    /* Millisecond quantization may round a value from the first local ms to
     * just before local boot. Only that sub-ms underflow is clamped. */
    if (err == HAL_INVALID_PARAM && c->phase > 0 && expanded < (uint64_t)c->phase &&
        (uint64_t)c->phase - expanded < 1000)
    {
        *local = 0;
        return ERR_OK;
    }
    return err;
}

ErrorCode can_clock_prepare_tx(CanClock *c, uint64_t now, uint8_t tid, uint8_t bytes[7],
                               uint32_t *ticket)
{
    if (!c || !bytes || !ticket || tid > 31 || now > INT64_MAX)
    {
        return HAL_INVALID_PARAM;
    }
    if (!c->publisher)
    {
        return HAL_FORBIDDEN;
    }
    if (c->local < 1 || c->local > 125)
    {
        return HAL_INVALID_PARAM;
    }
    if (c->pending || c->serial == UINT32_MAX)
    {
        return HAL_BUSY;
    }
    uint64_t previous = 0;
    if (c->previousTxValid && tid == ((c->previousTxTid + 1) & 31) && now >= c->previousTx &&
        now - c->previousTx <= CAN_CLOCK_PERIOD_US)
    {
        previous = c->previousTxCommon;
    }

    for (unsigned i = 0; i < 7; i++)
    {
        bytes[i] = (uint8_t)(previous >> (8 * i));
    }
    c->pending = ++c->serial;
    c->pendingAt = now;
    c->pendingTid = tid;
    *ticket = c->pending;
    return ERR_OK;
}

ErrorCode can_clock_reject_tx(CanClock *c, uint32_t ticket)
{
    if (!c || !ticket)
    {
        return HAL_INVALID_PARAM;
    }
    if (c->pending != ticket)
    {
        return HAL_UNKNOWN_ID;
    }
    c->pending = 0;
    return ERR_OK;
}

ErrorCode can_clock_complete_tx(CanClock *c, uint32_t ticket, uint64_t at, uint64_t now,
                                ErrorCode status)
{
    if (!c || !ticket)
    {
        return HAL_INVALID_PARAM;
    }
    if (!c->publisher || c->pending != ticket)
    {
        return HAL_UNKNOWN_ID;
    }
    if (status == ERR_OK && (at < c->pendingAt || at > now))
    {
        return HAL_INVALID_PARAM;
    }
    c->pending = 0;
    c->previousTxValid = 0;
    if (status != ERR_OK)
    {
        return status;
    }
    uint64_t common;
    ErrorCode err = can_clock_common(c, at, &common);
    if (err != ERR_OK || common > CAN_CLOCK_WIRE_MAX)
    {
        return HAL_INVALID_PARAM;
    }
    c->previousTx = at;
    c->previousTxCommon = common;
    c->previousTxTid = c->pendingTid;
    c->previousTxValid = 1;
    return ERR_OK;
}
