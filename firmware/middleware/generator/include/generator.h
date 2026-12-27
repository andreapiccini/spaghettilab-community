/** Runtime-owned single DC source; no borrowed caller storage. GEN-01. */
#pragma once
#include "error_code.h"
#include "hal_types.h"
ErrorCode generator_init(void);
ErrorCode generator_bind_queue(HalQueue *queue);
/** Begin 5 ms settling; result remains owned until its completion is consumed. */
ErrorCode generator_reference_begin(uint8_t pt, RowId row, float volts, uint16_t operation);
uint8_t generator_take_result(uint16_t operation, uint32_t values[2]);
uint8_t generator_cancel_operation(uint16_t operation);
void generator_cancel_pt(uint8_t pt);
ErrorCode generator_stop(RowId row);
ErrorCode generator_stop_for(uint8_t pt, RowId row);
ErrorCode generator_round(void);
/** Includes failed shutdown and unconsumed operation notices. */
ErrorCode generator_quiescent(void);

/** Direct row PWM; one pilot shared with the DC source. */
ErrorCode generator_square_wave(uint8_t pt, RowId row, float hz, uint8_t duty_percent,
                                float *real_hz);
