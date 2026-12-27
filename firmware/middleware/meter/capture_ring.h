/** MEAS-03 private portable pre/post-trigger ring, samples are uint16_t. */
#pragma once
#include <stdint.h>
#include "error_code.h"

typedef struct
{
    uint16_t *data;
    uint32_t capacity;
    uint32_t window;
    uint32_t pre;
    uint32_t write;
    uint32_t count;
    uint32_t remaining;
    uint32_t start;
    uint16_t previous;
    uint16_t triggerMask;
    uint16_t thresholdMv;
    uint8_t analog;
    uint8_t kind;
    uint8_t havePrevious;
    uint8_t triggered;
    uint8_t complete;
    uint8_t forced;
} CaptureRing;

ErrorCode capture_ring_init(CaptureRing *ring, uint16_t *data, uint32_t capacity, uint32_t samples,
                            uint8_t pre_percent, uint8_t analog, uint8_t trigger_kind,
                            uint16_t triggerMask, uint16_t thresholdMv);
/** Request a trigger at the next sample, after enough prehistory exists. */
void capture_ring_trigger(CaptureRing *ring);
/** Push one true acquired sample. Returns 1 when the fixed window is complete. */
uint8_t capture_ring_push(CaptureRing *ring, uint16_t sample);
ErrorCode capture_ring_get(const CaptureRing *ring, uint32_t index, uint16_t *sample);

#if defined(SBB_EXPERIMENT_CAPTURE_RING_BLOCK) && SBB_EXPERIMENT_CAPTURE_RING_BLOCK
/** Same scalar state and acquired sample order; buffers must not overlap. */
void capture_ring_push_block(CaptureRing *ring, const uint16_t *samples, uint16_t count);
#endif
