/** INA226 acquisition, owned by the safety context. Backlog: PWR-01. */
#pragma once
#include "error_code.h"
#include "hal_types.h"
#define POWER_READING_MAX_AGE_US 150000u /* DEC-POWER-10HZ-20261219 */

typedef struct
{
    float volts;
    float amps;
    uint64_t timestamp_us;
    ErrorCode status;
} PowerReading;

/** Nonblocking startup: configuration is completed by round/completion. */
ErrorCode power_init(HalQueue *safety_queue);
ErrorCode power_round(void);
ErrorCode power_on_completion(const HalCompletion *completion);
/** Thread-safe snapshot; invalid, failed or >150 ms old readings fail closed. */
ErrorCode power_last_reading(PowerReading *reading);
/** DEC-POWER-10HZ refresh exception: task-context, coalesced one-shot request.
 * not_before must not be in the future. Only Safety starts I2C, after any
 * current request really completes. ERR_OK admits a request, not a result.
 * An unsuccessful attempt retains the ordinary 100 ms retry policy. */
ErrorCode power_request_refresh(uint64_t not_before_us);
/** Snapshot also requiring voltage acquisition START at/after not_before;
 * completion time alone cannot validate a pair spanning a VPORT change. */
ErrorCode power_last_reading_after(uint64_t not_before_us, PowerReading *reading);

/** PWR-02: startup state, then CAN binding after can_bridge_init. */
ErrorCode power_quota_init(void);
/** can_queue contains CanFrame, including an internal invalid-id wake marker. */
ErrorCode power_can_init(HalQueue *can_queue);
ErrorCode power_can_round(void);
/** Thread-safe manual claims; row claims are tracked separately. */
ErrorCode power_request_quota(uint16_t ma);
ErrorCode power_release_quota(uint16_t ma);
/** USB controller only; default total is 1500 mA. Nonzero CAN totals are
 * selected deterministically by lowest confirmed announcer UID. */
ErrorCode power_set_available_ma(uint16_t ma);
ErrorCode power_quota_snapshot(uint16_t *reserved, uint16_t *available);
ErrorCode power_peer_quota(uint8_t node, uint16_t *reserved);
/** Safety/RM integration: checks are pure, dispatch reserves once per row,
 * and only completed HiZ readback releases. Each POWER row claims D2 mA. */
ErrorCode power_row_quota_check(RowId row);
ErrorCode power_row_quota_reserve(RowId row);
void power_row_quota_release(RowId row);

/** Startup binding; callback runs only in CAN, after the quota lock is released.
 * Carries current confirmed UID and last announced reservation for inventory. */
typedef void (*PowerQuotaObserver)(uint64_t uid, uint16_t reserved_ma);
void power_set_quota_observer(PowerQuotaObserver observer);
