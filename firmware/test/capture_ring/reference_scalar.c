/* Frozen pre-block scalar semantics, regression oracle only.
 * Keep independent from the optimized implementation; not firmware code. */
/** MEAS-03: trigger-centered windows, bounded memory, no fabricated samples. */
#include <string.h>
#include "capture_ring.h"
#include "error_codes.h"

ErrorCode referenceCaptureRingInit(CaptureRing *r, uint16_t *data, uint32_t capacity,
                                   uint32_t samples, uint8_t pre_percent, uint8_t analog,
                                   uint8_t kind, uint16_t mask, uint16_t thresholdMv)
{
    if (!r || !data || !samples || samples > capacity || pre_percent > 100 || analog > 1 ||
        kind > 4 || (!analog && kind && (!mask || (mask & (mask - 1u)))))
    {
        return SYS_INVALID_VALUE;
    }
    memset(r, 0, sizeof *r);
    r->data = data;
    r->capacity = capacity;
    r->window = samples;
    if (kind)
    {
        r->pre = (uint32_t)((uint64_t)samples * pre_percent / 100);
    }
    else
    {
        r->pre = 0;
    }
    r->analog = analog;
    r->kind = kind;
    r->triggerMask = mask;
    r->thresholdMv = thresholdMv;
    return ERR_OK;
}

void referenceCaptureRingTrigger(CaptureRing *r)
{
    if (r && !r->complete)
    {
        r->forced = 1;
    }
}

static uint8_t high(const CaptureRing *r, uint16_t sample)
{
    if (r->analog)
    {
        return sample >= r->thresholdMv;
    }
    else
    {
        return (sample & r->triggerMask) != 0;
    }
}

uint8_t referenceCaptureRingPush(CaptureRing *r, uint16_t sample)
{
    if (!r || !r->data || r->complete)
    {
        if (r)
        {
            return r->complete;
        }
        else
        {
            return 0;
        }
    }
    if (!r->triggered && r->count >= r->pre)
    {
        uint8_t current = high(r, sample);
        uint8_t previous = high(r, r->previous);
        uint8_t trigger = r->forced;
        switch (r->kind)
        {
            case 0:
                trigger = 1;
                break;
            case 1:
                trigger |= r->havePrevious && !previous && current;
                break;
            case 2:
                trigger |= r->havePrevious && previous && !current;
                break;
            case 3:
                trigger |= current;
                break;
            case 4:
                trigger |= !current;
                break;
        }
        if (trigger)
        {
            r->triggered = 1;
            r->remaining = r->window - r->pre;
            r->start = (r->write + r->capacity - r->pre) % r->capacity;
            /* At 100% pretrigger, the trigger is just after the last sample. */
            if (!r->remaining)
            {
                r->complete = 1;
                return 1;
            }
        }
    }
    r->data[r->write] = sample;
    r->write = (r->write + 1) % r->capacity;
    if (r->count < r->capacity)
    {
        ++r->count;
    }
    r->previous = sample;
    r->havePrevious = 1;
    if (r->triggered && --r->remaining == 0)
    {
        r->complete = 1;
    }
    return r->complete;
}

ErrorCode referenceCaptureRingGet(const CaptureRing *r, uint32_t index, uint16_t *sample)
{
    if (!r || !sample || !r->complete || index >= r->window)
    {
        return SYS_INVALID_VALUE;
    }
    *sample = r->data[(r->start + index) % r->capacity];
    return ERR_OK;
}
