/** Runtime-owned measurement resources. MEAS-01. */
#pragma once
#include "error_code.h"
#include "hal_types.h"
#define METER_FLOW_HOLDER 0xfeu

typedef enum
{
    METER_ADC,
    METER_DIGITAL,
    METER_RESOURCE_COUNT
} MeterResource;

ErrorCode meter_init(HalQueue *runtime_queue);
/** Immediate reservation, including against a second request by this holder. */
ErrorCode meter_reserve(uint8_t pt, MeterResource resource);
ErrorCode meter_release(uint8_t pt, MeterResource resource);
void meter_cancel_pt(uint8_t pt);
ErrorCode meter_measure_level(uint8_t pt, RowId row, uint8_t *level);
ErrorCode meter_measure_voltage(uint8_t pt, RowId row, float *volts);
ErrorCode meter_round(void);
/** Sole Runtime owner only. Capture and remainder run once, in this order.
 * Capture retains no lock on return; Entry may serve VM deadlines between
 * phases. The remainder reads current state after start/stop/cancel calls.
 * meter_round preserves the compatible uninterrupted aggregate entry. */
void meter_capture_round(void);
ErrorCode meter_round_after_capture(void);

/** kind 0=level, 1=voltage. First sample is due after one interval. */
ErrorCode meter_start_continuous(uint8_t pt, RowId row, uint8_t kind, uint32_t interval_ms,
                                 uint16_t topic);
ErrorCode meter_stop(RowId row);
ErrorCode meter_stop_for(uint8_t pt, RowId row);
void meter_pause(uint8_t paused);

ErrorCode meter_measure_frequency(uint8_t pt, RowId row, uint32_t window_ms, uint16_t operation_id);
/** Transform a frequency terminal notice into real-bits,status; 0=not owned. */
uint8_t meter_take_result(uint16_t id, ErrorCode status, uint16_t length, uint32_t values[2]);
uint8_t meter_cancel_operation(uint16_t id);
ErrorCode meter_quiescent(void);

#include "flow.pb.h"
/** Queue a capture request; validation and acquisition run in Runtime. */
ErrorCode meter_capture(const sbb_Capture *request, uint32_t request_id);
void meter_capture_trigger(void);
void meter_capture_cancel(void);
void meter_capture_on_completion(const HalCompletion *completion);

/** DBG-04: pure parameter validation, no row/resource reservation. Runtime
 * event captures have request_id=0 and carry the watch id/generation. */
ErrorCode meter_capture_validate(const sbb_Capture *request);
ErrorCode meter_capture_watch(const sbb_Capture *request, uint8_t watchpoint, uint32_t generation,
                              uint32_t session_epoch);
void meter_capture_cancel_watch(uint8_t watchpoint, uint32_t generation);

/** TOP-02 Runtime barrier: stop the trace and drain an owned Samples packet. */
void meter_recorder_cancel(void);
ErrorCode meter_recorder_quiescent(void);

/** Runtime only: conservative scheduling hint, no admission or release.
 * False includes initialization/pending work. Producers must publish then wake. */
uint8_t meter_runtime_idle(void);
