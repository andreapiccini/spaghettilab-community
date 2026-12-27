#pragma once
#include "meter.h"
void meter_async_init(HalQueue *queue);
void meter_async_cancel_pt(uint8_t pt);
ErrorCode meter_sample_level(RowId row, uint8_t *value);
ErrorCode meter_sample_voltage(RowId row, float *value);
void meter_frequency_init(HalQueue *queue);
void meter_frequency_cancel_pt(uint8_t pt);
void meter_frequency_round(void);
ErrorCode meter_frequency_stop(uint8_t pt, RowId row);
ErrorCode meter_capture_init(HalQueue *queue);
void meter_capture_round(void);
ErrorCode meter_capture_quiescent(void);
uint8_t meter_frequency_pending(uint8_t pt);

#include "flow_channel.h"

enum
{
    METER_SAMPLES_CAPTURE = 1,
    METER_SAMPLES_RECORDER = 2
};

void meter_samples_init(void);
ErrorCode meter_samples_claim(uint8_t owner);
ErrorCode meterSamplesSend(uint8_t owner, FlowChannel channel, const sbb_Frame *frame,
                           uint32_t epoch);
/** Consumes a currently held Flow Frame lease on success AND failure. */
ErrorCode meter_samples_send_acquired(uint8_t owner, FlowChannel channel, uint32_t epoch);
uint8_t meter_samples_pending(uint8_t owner, uint32_t epoch);
void meter_samples_release(uint8_t owner);

ErrorCode meter_recorder_init(HalQueue *queue);
void meter_recorder_round(void);

uint8_t meter_capture_runtime_idle(void);
uint8_t meter_recorder_runtime_idle(void);
uint8_t meter_samples_runtime_idle(void);
