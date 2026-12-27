/**
 * @file pulse_symbols.h
 * @brief Conversion between pulse items and RMT symbol words (no SDK, so it
 *        is unit-tested on the PC). Backlog: HAL-06.
 *
 * Item: bit 31 level, bits 0-30 duration in 100 ns ticks (dati_8).
 * Word (same layout as rmt_symbol_word_t): bits 0-14 duration0, bit 15
 * level0, bits 16-30 duration1, bit 31 level1. A half symbol holds at most
 * 32767 ticks (3.27 ms): longer items are split in several halves with the
 * same level. A zero RMT half ends the sequence; zero input items are skipped.
 */
#pragma once

#include <stdint.h>

#define PULSE_HALF_MAX_TICKS 32767u

/** Items -> words. Returns the number of words, or -1 if max_words is too
 *  small. *halves = number of half symbols used. */
int pulseItemsToWords(const uint32_t *items, uint16_t count, uint32_t *words, int max_words,
                      int *halves);

/** Words -> items, merging consecutive halves with the same level.
 *  Returns the number of items (at most max_items). */
uint16_t pulse_words_to_items(const uint32_t *words, int count, uint32_t *items, uint16_t maxItems);

/** Constant-space TX iterator. Zero-duration input items are skipped. The
 * final odd half is padded with the RMT zero-duration end marker. */
typedef struct
{
    const uint32_t *items;
    uint16_t count;
    uint16_t index;
    uint32_t remaining;
    uint32_t level;
} PulseWordStream;

void pulse_stream_init(PulseWordStream *stream, const uint32_t *items, uint16_t count);
uint8_t pulse_stream_next(PulseWordStream *stream, uint32_t *word);

/** Portable part of the actual streaming encoder. A sink may consume a
 * word, report full, or do both at an exact hardware-memory boundary. */
#define PULSE_SINK_CONSUMED 1u
#define PULSE_SINK_FULL 2u
typedef uint8_t (*PulseWordSink)(void *arg, const uint32_t *word);

typedef struct
{
    PulseWordStream stream;
    uint32_t word;
    uint8_t pending;
    uint8_t initialized;
} PulseStreamEncoder;

uint32_t pulse_stream_encode(PulseStreamEncoder *encoder, const uint32_t *items, uint16_t count,
                             PulseWordSink sink, void *arg, uint8_t *complete, uint8_t *full);
