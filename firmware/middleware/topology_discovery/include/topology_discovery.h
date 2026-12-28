/** TOP-01: stable board identities, snapshots and bounded Flow pages. */
#pragma once
#include "error_code.h"
#include "hal_types.h"
#include "sbb_types.h"
#define TOPOLOGY_MAX_BOARDS 32u

/** Index zero is this board; indexes 1..31 remain stable for retained UIDs.
 * A committed topology may retire only LOST identities it no longer references,
 * after their old subscriptions and Bus epochs have been invalidated.
 * name is the user/product label, firmware the standard major.minor version.
 * An unconfirmed node has unique_id=0; it cannot own received topics. */
typedef struct
{
    uint64_t unique_id;
    uint64_t last_seen_us;
    RemoteBoardState state;
    uint16_t api_level;
    uint16_t quota_ma;
    uint8_t node;
    uint8_t isa_major;
    uint8_t isa_minor;
    uint8_t topology_version;
    uint8_t source_index;
    uint8_t firmware_major;
    char firmware[16];
    char name[25];
} RemoteBoard;

/** Startup after Flow/settings; works in Recovery without CAN. */
ErrorCode topology_discovery_init(void);
/** Startup after can_bridge_init; no CAN task exists in Recovery. */
ErrorCode topology_discovery_can_init(void);
/** CAN context only: presence, information queries and lease transitions. */
ErrorCode topology_discovery_round(void);
/** Comm only: page retries and session invalidation. */
ErrorCode topology_discovery_comm_round(void);
/** A separate immutable view, valid until the next list call. Callers that
 * overlap readers use the caller-owned snapshot variant below. */
ErrorCode topology_discovery_list(const RemoteBoard **boards, uint8_t *count);
ErrorCode topology_discovery_snapshot(RemoteBoard *boards, uint8_t capacity, uint8_t *count,
                                      uint32_t *generation);
/** Confirmed, present identities only; a node reuse cannot satisfy an old UID. */
ErrorCode topology_discovery_find(uint64_t unique_id, RemoteBoard *board);

#include "flow.pb.h"
/** TOP-02 outward application lifecycle; the middleware never owns a VM. */
typedef ErrorCode (*TopologyChange)(void *context);

typedef struct
{
    ErrorCode (*reserve)(void);
    ErrorCode (*cancel)(void);
    ErrorCode (*begin)(TopologyChange install, TopologyChange rollback, void *context);
    ErrorCode (*poll)(void);
    ErrorCode (*finish)(uint8_t commit);
    ErrorCode (*done)(void);
    void (*fatal)(ErrorCode error);
    ErrorCode (*validate_devices)(const uint16_t *ids, uint8_t count);
} TopologyLifecycle;

void topology_discovery_bind_lifecycle(const TopologyLifecycle *lifecycle);
/** Comm only: ERR_OK means accepted; poll result after subsequent rounds.
 * Invalid input leaves persistent topology, registry and execution untouched. */
ErrorCode topology_discovery_apply(const sbb_Topology *topology);
ErrorCode topology_discovery_apply_result(void);
/** Startup only, before package boot. Erased storage is an empty topology;
 * corruption is reported, never automatically erased. */
ErrorCode topology_discovery_load_saved(void);
/** Startup/Runtime package boundary after driver/topic binding, before Start. */
ErrorCode topology_discovery_topics_ready(void);
uint32_t topology_discovery_version(void);

/** A validated committed topology is present (version zero is valid too). */
uint8_t topology_discovery_has_saved(void);

/** TOP-03 committed expected UID snapshot; excludes a held candidate. */
typedef struct
{
    uint64_t boards[TOPOLOGY_MAX_BOARDS];
    uint32_t version;
    uint32_t generation;
    uint8_t count;
    uint8_t valid;
} TopologyExpected;

ErrorCode topology_discovery_expected(TopologyExpected *expected);

typedef struct
{
    uint64_t missing[32];
    uint64_t incompatible[32];
    uint64_t extra[32];
    uint32_t version;
    uint32_t generation;
    uint32_t roster_generation;
    uint32_t expected_generation;
    uint8_t missing_count;
    uint8_t incompatible_count;
    uint8_t extra_count;
    uint8_t valid;
    uint8_t versions_verified;
} TopologyDifference;

/** Comm-only classification; returns a complete caller-owned snapshot. */
ErrorCode topology_discovery_compare(TopologyDifference *difference);

/** Full-version proof from the confirmed UID, invalidated on reboot/loss. */
ErrorCode topology_discovery_version_proof(uint64_t uid, uint32_t *version, uint8_t *valid);

/** DEV-04: expected, compatible peer incarnation. requested_node=255 selects
 * by UID; requested_uid=0 selects by node. Outputs change only on success. */
ErrorCode topology_discovery_peer(uint64_t requested_uid, uint8_t requested_node, uint64_t *uid,
                                  uint8_t *node, uint32_t *lifetime);

/** CAN-context callback bound by Entry to the power quota observer. Unknown,
 * unconfirmed and LOST UIDs cannot replace current inventory reservations. */
void topology_discovery_note_quota(uint64_t uid, uint16_t reserved_ma);

/** Small applied/publication reference; no roster copy or lifecycle effects. */
typedef struct
{
    uint32_t version;
    uint32_t revision;
    uint8_t known;
    uint8_t valid;
    uint8_t transitioning;
} TopologyAppliedReference;

/* Comm context only: phase is owned by the existing Comm apply state machine. */
ErrorCode topology_discovery_applied_reference(TopologyAppliedReference *reference);
