/** TOP-02 private Comm/Runtime coordination and CAN reconciliation. */
#pragma once
#include "topology_plan.h"
ErrorCode topology_apply_init(void);
ErrorCode topology_apply_comm_round(void);
void topology_apply_can_round(void);
/** Snapshot metadata is committed, unlike the held Runtime candidate. */
void discovery_publish_topology(const TopologyPlan *plan);

/** Comm: one staging owner, using the existing inactive plan allocation. */
ErrorCode topology_apply_stage(TopologyPlan **plan);
ErrorCode topology_apply_submit(void);
void topology_apply_discard(void);
ErrorCode topology_transfer_init(void);
void topology_transfer_round(void);

ErrorCode topology_diff_init(void);
ErrorCode topology_diff_comm_round(void);
/** Comm-only scratch borrowing; never interrupts a deferred Boards reply. */
/* Success borrows the shared encoding lock: pair with send_acquired/release. */
ErrorCode discovery_flow_scratch(sbb_Frame **frame);

uint8_t discovery_source_compatible(uint64_t uid, uint32_t version);
