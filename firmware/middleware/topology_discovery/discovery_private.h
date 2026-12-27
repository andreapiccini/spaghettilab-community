/** TOP-01: CAN owns mutation; locked snapshots are available to every context. */
#pragma once
#include "topology_discovery.h"
#include "flow_channel.h"
#include "topology_plan.h"

typedef struct
{
    RemoteBoard board;
    uint64_t nextTry;
    uint64_t proofNext;
    uint64_t proofChallenge;
    uint32_t uptime;
    uint32_t fullVersion;
    uint32_t peerLifetime;
    uint8_t proofPending;
    uint8_t proofValid;
    uint8_t proofHasTopology;
    uint8_t uidTail[8];
    uint8_t used;
    uint8_t ready;
    uint8_t pending;
    uint8_t attempts;
    uint8_t detached;
    uint8_t checking;
} BoardSlot;
#if defined(SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM) && SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM
/* CAN/task-owned arrays retain the original discovery.lock lifetime. */
typedef struct
{
    BoardSlot slots[TOPOLOGY_MAX_BOARDS];
    RemoteBoard view[TOPOLOGY_MAX_BOARDS];
    TopologyBoard expected[TOPOLOGY_MAX_BOARDS];
} DiscoveryTables;
#endif
extern struct Discovery
{
    HalLock *lock;
#if defined(SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM) && SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM
    BoardSlot *slots;
    RemoteBoard *view;
#else
    BoardSlot slots[TOPOLOGY_MAX_BOARDS];
    RemoteBoard view[TOPOLOGY_MAX_BOARDS];
#endif
    uint32_t generation;
    uint32_t fullVersion;
    uint32_t peerSerial;
    uint64_t local_uid;
    uint64_t challenge;
    uint8_t canReady;
#if defined(SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM) && SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM
    TopologyBoard *expected;
#else
    TopologyBoard expected[TOPOLOGY_MAX_BOARDS];
#endif
    uint8_t expected_count;
    uint8_t hasTopology;
} discovery;

void discoveryChangedLocked(void);
void discovery_presence_event(const RemoteBoard *board);
ErrorCode discovery_flow_init(void);
