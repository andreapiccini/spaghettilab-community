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

/** Optional U77/CH446 assembly. Only startup may set this cached result.
 * UNKNOWN is not permission to energize a matrix connection. The getter is
 * safe from every context; no runtime re-probing or implicit fallback.
 */
typedef enum { MATRIX_UNKNOWN, MATRIX_ABSENT, MATRIX_PRESENT } MatrixPresence;
ErrorCode hal_matrix_presence_set(MatrixPresence presence);
ErrorCode hal_matrix_presence(MatrixPresence *presence);

ErrorCode hal_row_set_gates(RowId row, GateState gates, Completion done);
/** *gates is valid when the completion notice arrives. */
ErrorCode hal_row_read_gates(RowId row, GateState *gates, Completion done);
ErrorCode hal_matrix_connect(RowId row, uint8_t column, uint8_t connect,
                             Completion done);
/* ABSENT refuses connect. Disconnect reports an already-isolated absent
 * optional block through the normal completion contract, without I2C traffic.
 * A previously detected PRESENT device never silently becomes ABSENT on error.
 */
