/**
 * @file hal_pwm_capture.h
 * @brief HAL family "pwm_capture": square wave output and edge capture.
 *
 * Backlog: HAL-01 (interface), HAL-02 (sim), HAL-07 (micro).
 */
#pragma once

#include "error_code.h"
#include "hal_types.h"

/** One captured edge. */
typedef struct {
    uint32_t time_us;
    uint8_t level;
} Edge;

ErrorCode hal_pwm_start(PinRef pin, uint32_t hz, uint16_t duty_permille,
                        uint32_t *real_hz);
ErrorCode hal_pwm_stop(PinRef pin);
ErrorCode hal_capture_edges(RowId row, uint32_t window_us, Edge *buffer,
                            uint16_t max, Completion done);

/** Cancel accepted edge capture; its terminal notice still arrives exactly once.
 * Buffer remains borrowed until that notice. Queue pressure retains the job. */
ErrorCode hal_capture_cancel(void);
ErrorCode hal_capture_quiescent(void);
