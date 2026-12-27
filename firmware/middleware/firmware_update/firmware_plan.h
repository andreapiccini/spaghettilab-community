/** FW-03: one verified image, one active destination, local board last.
 * Comm-owned policy only. The caller must fence identity lifetimes and must
 * complete a destination only after proof of the confirmed running image,
 * never merely after ExecuteCommand SUCCESS or a new Heartbeat/GetInfo. */
#pragma once
#include <stdint.h>
#include "error_code.h"
#define FW_PLAN_TARGETS 32u
#define FW_PLAN_REMOTE_TARGETS 31u

typedef struct
{
    uint64_t boards[FW_PLAN_TARGETS];
    uint64_t local_uid;
    ErrorCode error;
    uint8_t count;
    uint8_t index;
    uint8_t inflight;
    uint8_t halted;
} FirmwarePlan;

/** Complete explicit list, 1..32 nonzero distinct UIDs, at most 31 remote.
 * Preserve remote order; move local to the end even if listed first.
 * Invalid initialization leaves the old plan unchanged. */
ErrorCode firmware_plan_init(FirmwarePlan *plan, uint64_t local_uid, const uint64_t *boards,
                             uint8_t count);
/** Call only after image verification. BUS_EMPTY = all finished, HAL_BUSY =
 * active or paused. Successful next reserves exactly one UID. */
ErrorCode firmware_plan_next(FirmwarePlan *plan, uint64_t *board);
ErrorCode firmware_plan_current(const FirmwarePlan *plan, uint64_t *board);
/** UID must equal the current reservation. An accepted error is latched and
 * returned, preventing the next board or local reboot. */
ErrorCode firmware_plan_complete(FirmwarePlan *plan, uint64_t board, ErrorCode result);
/** Latch pause: current transfer may finish; no subsequent board starts.
 * A new Flow link alone cannot resume this plan. */
void firmware_plan_disconnect(FirmwarePlan *plan);
