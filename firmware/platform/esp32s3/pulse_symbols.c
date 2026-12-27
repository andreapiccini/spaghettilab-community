/**
 * @file pulse_symbols.c
 * @brief Pulse items <-> RMT symbol words. Backlog: HAL-06.
 */
#include "pulse_symbols.h"

#include <stddef.h>

static void putHalf(uint32_t *words, int index, uint32_t ticks, uint32_t level)
{
    uint32_t half = (ticks & 0x7FFFu) | ((level & 1u) << 15);
    if (index % 2 == 0)
    {
        words[index / 2] = half;
    }
    else
    {
        words[index / 2] |= half << 16;
    }
}

/* Backlog: HAL-06. */
int pulseItemsToWords(const uint32_t *items, uint16_t count, uint32_t *words, int max_words,
                      int *halves)
{
    int n = 0;

    for (uint16_t i = 0; i < count; i++)
    {
        uint32_t level = items[i] >> 31;
        uint32_t ticks = items[i] & 0x7FFFFFFFu;

        while (ticks > 0)
        {
            uint32_t part;
            if (ticks > PULSE_HALF_MAX_TICKS)
            {
                part = PULSE_HALF_MAX_TICKS;
            }
            else
            {
                part = ticks;
            }
            if ((n / 2) >= max_words)
            {
                return -1;
            }
            putHalf(words, n++, part, level);
            ticks -= part;
        }
    }
    if (halves != NULL)
    {
        *halves = n;
    }
    if (n % 2 == 1)
    {
        /* close the last word with a zero half (end marker) */
        words[n / 2] &= 0x0000FFFFu;
    }
    return (n + 1) / 2;
}

/* Backlog: HAL-06. */
uint16_t pulse_words_to_items(const uint32_t *words, int count, uint32_t *items, uint16_t maxItems)
{
    uint16_t n = 0;

    for (int w = 0; w < count; w++)
    {
        for (int h = 0; h < 2; h++)
        {
            uint32_t half;
            if (h == 0)
            {
                half = (words[w] & 0xFFFFu);
            }
            else
            {
                half = (words[w] >> 16);
            }
            uint32_t ticks = half & 0x7FFFu;
            uint32_t level = (half >> 15) & 1u;
            if (ticks == 0)
            {
                return n;
            }
            if (n > 0 && (items[n - 1] >> 31) == level)
            {
                items[n - 1] += ticks; /* same level: merge */
            }
            else if (n < maxItems)
            {
                items[n++] = (level << 31) | ticks;
            }
            else
            {
                return n;
            }
        }
    }
    return n;
}

void pulse_stream_init(PulseWordStream *s, const uint32_t *items, uint16_t count)
{
    *s = (PulseWordStream){.items = items, .count = count};
}

static uint8_t stream_half(PulseWordStream *s, uint32_t *half)
{
    while (!s->remaining && s->index < s->count)
    {
        uint32_t item = s->items[s->index++];
        s->remaining = item & 0x7fffffffu;
        s->level = item >> 31;
    }
    if (!s->remaining)
    {
        return 0;
    }
    uint32_t ticks;
    if (s->remaining > PULSE_HALF_MAX_TICKS)
    {
        ticks = PULSE_HALF_MAX_TICKS;
    }
    else
    {
        ticks = s->remaining;
    }
    s->remaining -= ticks;
    *half = ticks | (s->level << 15);
    return 1;
}

uint8_t pulse_stream_next(PulseWordStream *s, uint32_t *word)
{
    uint32_t first;
    uint32_t second = 0;
    if (!stream_half(s, &first))
    {
        return 0;
    }
    (void)stream_half(s, &second);
    *word = first | (second << 16);
    return 1;
}

uint32_t pulse_stream_encode(PulseStreamEncoder *e, const uint32_t *items, uint16_t count,
                             PulseWordSink sink, void *arg, uint8_t *complete, uint8_t *full)
{
    uint32_t written = 0;
    *complete = *full = 0;
    if (!e->initialized)
    {
        pulse_stream_init(&e->stream, items, count);
        e->initialized = 1;
    }

    for (;;)
    {
        if (!e->pending)
        {
            if (!pulse_stream_next(&e->stream, &e->word))
            {
                *complete = 1;
                break;
            }
            e->pending = 1;
        }
        uint8_t result = sink(arg, &e->word);
        if (result & PULSE_SINK_CONSUMED)
        {
            ++written;
            e->pending = 0;
        }
        if ((result & PULSE_SINK_FULL) || e->pending)
        {
            if (!e->pending)
            {
                if (pulse_stream_next(&e->stream, &e->word))
                {
                    e->pending = 1;
                }
                else
                {
                    *complete = 1;
                }
            }
            *full = 1;
            break;
        }
    }
    return written;
}
