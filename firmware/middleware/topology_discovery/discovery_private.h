/** TOP-01: CAN owns mutation; locked snapshots are available to every context. */
#pragma once
#include "topology_discovery.h"
#include "flow_channel.h"
#include "topology_plan.h"
typedef struct {
    RemoteBoard board;uint64_t next_try,proof_next,proof_challenge;uint32_t uptime,full_version,peer_lifetime;
    uint8_t proof_pending,proof_valid,proof_has_topology;
    uint8_t uid_tail[8],used,ready,pending,attempts,detached,checking;
} BoardSlot;
#if defined(SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM) && SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM
/* CAN/task-owned arrays retain the original discovery.lock lifetime. */
typedef struct {
    BoardSlot slots[TOPOLOGY_MAX_BOARDS];RemoteBoard view[TOPOLOGY_MAX_BOARDS];
    TopologyBoard expected[TOPOLOGY_MAX_BOARDS];
} DiscoveryTables;
#endif
extern struct Discovery {
    HalLock *lock;
#if defined(SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM) && SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM
    BoardSlot *slots;RemoteBoard *view;
#else
    BoardSlot slots[TOPOLOGY_MAX_BOARDS];RemoteBoard view[TOPOLOGY_MAX_BOARDS];
#endif
    uint32_t generation,full_version,peer_serial;uint64_t local_uid,challenge;uint8_t can_ready;
    #if defined(SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM) && SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM
    TopologyBoard *expected;
#else
    TopologyBoard expected[TOPOLOGY_MAX_BOARDS];
#endif
    uint8_t expected_count,has_topology;
} discovery;
void discovery_changed_locked(void);
void discovery_presence_event(const RemoteBoard *board);
ErrorCode discovery_flow_init(void);
