/**
 * @file hal_rows.h
 * @brief HAL family "rows": row gates (VCC / GND / Hi-Z) and matrix.
 *
 * Backlog: HAL-01 (interface), HAL-02 (sim), ROW-01 (micro).
 * Every function starts the operation and returns; the result arrives as a
 * HalCompletion in done.queue (D66).
 */
#pragma once

#include "error_code.h"
#include "hal_types.h"

/** State of the two gates of a row. */
typedef enum { GATES_HIZ, GATES_VCC, GATES_GND } GateState;

ErrorCode hal_row_set_gates(RowId row, GateState gates, Completion done);
/** *gates is valid when the completion notice arrives. */
ErrorCode hal_row_read_gates(RowId row, GateState *gates, Completion done);
ErrorCode hal_matrix_connect(RowId row, uint8_t column, uint8_t connect,
                             Completion done);
