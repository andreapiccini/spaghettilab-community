/**
 * @file hal_pulse.h
 * @brief HAL family "pulse": send and receive pulse sequences on a row.
 *
 * Backlog: HAL-01 (interface), HAL-02 (sim), HAL-06 (micro).
 * Item = uint32: bit 31 level, bits 0-30 duration in 100 ns units (dati_8).
 */
#pragma once

#include "error_code.h"
#include "hal_types.h"

#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
/** Experimental startup-only, nonconcurrent and idempotent storage reservation.
 * Call before contexts or direct pulse use. Failure propagates; no partial TX. */
ErrorCode hal_pulse_storage_init(void);
#endif

/** Send snapshots all input items before returning; caller may release input
 * on successful admission. Receive borrows its output until terminal completion. */
ErrorCode hal_pulse_send(RowId row, const uint32_t *items, uint16_t count,
                         Completion done);
ErrorCode hal_pulse_receive(RowId row, uint32_t *buffer, uint16_t max,
                            uint32_t idle_us, uint32_t timeout_us,
                            Completion done);

/** Request physical cancellation (task context); 0 matches any operation.
 * Original completion is delivered only after hardware/buffer use ends. */
ErrorCode hal_pulse_cancel(RowId row,uint16_t operation_id);
/** HAL_BUSY until channel cleanup and terminal notice delivery finish. */
ErrorCode hal_pulse_quiescent(RowId row);
