/**
 * @file hal_pin.h
 * @brief HAL family "pin": digital level of rows and board signals.
 *
 * Backlog: HAL-01 (interface), HAL-02 (sim), HAL-04 (micro).
 */
#pragma once

#include "error_code.h"
#include "hal_types.h"

/** Digital direction of a row. */
typedef enum
{
    PIN_INPUT,
    PIN_OUTPUT,
    PIN_INPUT_PULLUP
} PinMode;

ErrorCode hal_pin_mode(RowId row, PinMode mode);
ErrorCode hal_pin_write(RowId row, uint8_t level);
ErrorCode hal_pin_read(RowId row, uint8_t *level);
ErrorCode hal_signal_write(SignalId signal, uint8_t level);
ErrorCode hal_signal_read(SignalId signal, uint8_t *level);
