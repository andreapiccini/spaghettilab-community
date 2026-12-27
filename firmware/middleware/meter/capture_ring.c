/** MEAS-03: trigger-centered windows, bounded memory, no fabricated samples. */
#include <string.h>
#include "capture_ring.h"
#include "error_codes.h"

ErrorCode capture_ring_init(CaptureRing *r, uint16_t *data, uint32_t capacity, uint32_t samples,
                            uint8_t pre_percent, uint8_t analog, uint8_t kind, uint16_t mask,
                            uint16_t thresholdMv)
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

void capture_ring_trigger(CaptureRing *r)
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

uint8_t capture_ring_push(CaptureRing *r, uint16_t sample)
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

ErrorCode capture_ring_get(const CaptureRing *r, uint32_t index, uint16_t *sample)
{
    if (!r || !sample || !r->complete || index >= r->window)
    {
        return SYS_INVALID_VALUE;
    }
    *sample = r->data[(r->start + index) % r->capacity];
    return ERR_OK;
}

#if defined(SBB_EXPERIMENT_CAPTURE_RING_BLOCK) && SBB_EXPERIMENT_CAPTURE_RING_BLOCK
void capture_ring_push_block(CaptureRing *r, const uint16_t *samples, uint16_t count)
{
    if (!r || !r->data || !samples)
    {
        return;
    }

    while (count && !r->complete)
    {
        uint32_t n;
        uint32_t contiguous = r->capacity - r->write;
        if (!r->triggered && r->count >= r->pre)
        {
            /* Search first, then append the non-triggering history in bulk.
             * The scalar owner applies the actual trigger sample unchanged. */
            n = 0;
            if (!r->forced && r->kind)
            {
                uint32_t limit;
                if (count < contiguous)
                {
                    limit = count;
                }
                else
                {
                    limit = contiguous;
                }
                uint8_t previous = high(r, r->previous);
                uint8_t have = r->havePrevious;

                for (; n < limit; ++n)
                {
                    uint8_t current = high(r, samples[n]);
                    uint8_t trigger = 0;
                    switch (r->kind)
                    {
                        case 1:
                            trigger = have && !previous && current;
                            break;
                        case 2:
                            trigger = have && previous && !current;
                            break;
                        case 3:
                            trigger = current;
                            break;
                        case 4:
                            trigger = !current;
                            break;
                    }
                    if (trigger)
                    {
                        break;
                    }
                    previous = current;
                    have = 1;
                }
            }
            if (!n)
            {
                (void)capture_ring_push(r, *samples++);
                --count;
                continue;
            }
        }
        else
        {
            if (r->triggered)
            {
                n = r->remaining;
            }
            else
            {
                n = r->pre - r->count;
            }
        }
        if (n > count)
        {
            n = count;
        }
        if (n > contiguous)
        {
            n = contiguous;
        }
        memcpy(r->data + r->write, samples, n * sizeof *samples);
        r->write += n;
        if (r->write == r->capacity)
        {
            r->write = 0;
        }
        if (n >= r->capacity - r->count)
        {
            r->count = r->capacity;
        }
        else
        {
            r->count += n;
        }
        r->previous = samples[n - 1];
        r->havePrevious = 1;
        if (r->triggered)
        {
            r->remaining -= n;
            if (!r->remaining)
            {
                r->complete = 1;
            }
        }
        samples += n;
        count -= (uint16_t)n;
    }
}
#endif
