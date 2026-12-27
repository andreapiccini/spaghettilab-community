/** Runtime-owned asynchronous row transitions. Backlog: ROW-02. */
#pragma once
#include "error_code.h"
#include "hal_types.h"
#include "sbb_types.h"

typedef enum
{
    ROW_STATE_FREE,
    ROW_STATE_CHANGING,
    ROW_STATE_CONNECTED,
    ROW_STATE_LOCKED,
    ROW_STATE_FAULT
} RowState;

typedef struct
{
    RowMode mode;
    RowMode requested;
    RowState state;
    uint8_t net;
    OwnerId owner;
    ErrorCode last_error;
} RowStatus;

ErrorCode row_manager_init(void);
/** Cached assembly capability only; callable from every context, no I/O/wait.
 * Does not replace row ownership, state, Safety or per-operation validation.
 */
ErrorCode row_manager_mode_supported(RowMode mode);
/** Bind before contexts start; operation_id=0 suppresses caller completion. */
ErrorCode row_manager_set_queue(HalQueue *runtime_queue);
ErrorCode row_manager_configure_row(RowId row, RowMode mode, OwnerId who, uint16_t operation_id);
ErrorCode row_manager_row_state(RowId row, RowStatus *status);
ErrorCode row_manager_detach(uint16_t rows_mask);
ErrorCode row_manager_detach_all(void);
/** HAL_BUSY until every selected row was read back Hi-Z; otherwise final status. */
ErrorCode row_manager_detach_status(void);
/** Runtime/Scheduler only: same isolation result, no access to row internals.
 * Experimental snapshot publishes BUSY before new detach/VPORT work and OK
 * only after existing readback/commit gates; other contexts keep the locked
 * query. Startup/reinit require no concurrent consumers. OFF uses old query. */
ErrorCode row_manager_runtime_detach_status(void);
ErrorCode row_manager_on_completion(const HalCompletion *completion);
ErrorCode row_manager_round(void);

/** ROW-02: timeout cancellation; received=1 means the original notice was consumed. */
ErrorCode row_manager_cancel_operation(uint16_t operation_id, uint8_t received);
void row_manager_complete_operation(uint16_t operation_id);

/** ROW-04: nonblocking VPORT selection; poll vport_state for completion. */
typedef enum
{
    VPORT_3V3,
    VPORT_5V
} VportSource;

ErrorCode row_manager_set_vport(VportSource source, uint8_t enabled);
ErrorCode row_manager_vport_state(VportSource *source, uint8_t *enabled);
/** Only comm persists the validated source; runtime never writes flash. */
ErrorCode row_manager_comm_round(void);

/** Bind read-only Flow status after flow_channel_init, before contexts run. */
ErrorCode row_manager_flow_init(void);

/** Runtime records completed ADC measurements; status readers never start I/O.
 * voltage returns HAL_BUSY when no measurement is fresh within 100 ms. */
void row_manager_note_voltage(RowId row, float volts);
ErrorCode row_manager_voltage(RowId row, float *volts);

/** Runtime only: conservative scheduling hint, no admission or release.
 * False includes initialization/pending work. Producers must publish then wake. */
uint8_t row_manager_runtime_idle(void);
