/** DEV-01: Runtime owns topology/VM bindings; snapshot reads are locked.
 * Complete maintenance is serialized in Runtime, or in the R2 Core0 worker.
 * Teardown/rebuild must fence the entire asynchronous round, not just its lock. */
#pragma once
#include <stdint.h>
#include "error_code.h"
#include "hal_types.h"
#include "sbb_types.h"
#define DEVICE_REGISTRY_MAX 32u
#define DEVICE_NO_INSTANCE 0xffu

typedef struct
{
    uint16_t command;
    uint16_t token;
    int32_t argument;
    uint32_t deadline_ms;
} Command;

typedef struct
{
    uint8_t bus;
    uint16_t address;
    uint8_t rows[3];
} DeviceBinding;

typedef struct
{
    uint16_t device_id;
    uint16_t class_id;
    uint64_t board;
    uint16_t driver_chapter;
    uint8_t bus;
    uint16_t address;
    uint8_t rows[3];
    uint16_t first_topic_network;
    uint8_t topic_count;
} DeviceDescription;

typedef struct
{
    uint16_t device_id;
    uint16_t class_id;
    uint64_t board;
    uint8_t node;
    uint16_t driver_chapter;
    uint8_t instance;
    uint8_t local;
    DeviceBinding binding;
    uint8_t first_topic;
    uint8_t topic_count;
    uint16_t first_topic_network;
    DeviceState state;
    uint8_t retries;
    ErrorCode last_error;
    Command commands[4];
} DeviceEntry;

/** Once at boot. Detach (not init) is used between packages. */
ErrorCode device_registry_init(void);
/** Apply a validated topology at a stopped Runtime boundary. Topic numbers
 * may be unresolved until a package is loaded and declares its topics. */
ErrorCode device_registry_build(const DeviceDescription *devices, uint8_t count,
                                uint64_t this_board);
/** Preserve the topology while dropping every program-owned instance/queue. */
ErrorCode device_registry_detach(void);
/** Resolve all topic ranges after package topic declaration. */
ErrorCode device_registry_resolve_topics(void);
ErrorCode device_registry_set_instance(uint16_t device_id, uint8_t pt);
ErrorCode device_registry_locate(uint16_t device_id, uint64_t *board, uint8_t *instance);
ErrorCode device_registry_status(uint16_t device_id, DeviceState *state);
ErrorCode device_registry_binding(uint8_t pt, uint8_t field, uint32_t *value);
ErrorCode device_registry_count(uint8_t *count);
ErrorCode device_registry_entry(uint8_t index, DeviceEntry *entry);

/** Translate a driver template topic ordinal into this instance’s network topic. */
ErrorCode device_registry_topic(uint8_t pt, uint16_t ordinal, uint16_t *network);

/** DEV-02: bind before Runtime starts, load the verified four-byte command table. */
ErrorCode device_registry_bind_queue(HalQueue *runtime);
ErrorCode device_registry_load_commands(const uint8_t *commands, uint16_t count);
ErrorCode device_registry_allowed(uint16_t chapter, uint16_t command);
ErrorCode device_registry_command(uint16_t device_id, uint16_t command, int32_t argument,
                                  uint16_t token);
ErrorCode device_registry_next_command(uint8_t pt, Command *command);
ErrorCode device_registry_reply(uint16_t token, int32_t result, ErrorCode status);
ErrorCode device_registry_reply_from(uint8_t pt, uint16_t token, int32_t result, ErrorCode status);
/** VM requests use generation-tagged opaque tokens, never a reused pt+1. */
ErrorCode device_registry_submit(uint8_t caller, uint16_t operation, uint64_t deadline,
                                 uint16_t device_id, uint16_t command, int32_t argument);
/** Returns 1 when no notice can follow (release id), 2 if already posted. */
uint8_t device_registry_cancel_operation(uint16_t operation);
uint8_t device_registry_take_result(uint16_t operation, uint32_t values[2]);
void device_registry_cancel_all(void);
ErrorCode device_registry_quiescent(void);
/** Maintenance owner only; never run two rounds concurrently. */
ErrorCode device_registry_round(void);

/** DEV-03: activate after topic ownership and instances are bound, before Start. */
ErrorCode device_registry_watch_topics(void);
ErrorCode device_registry_start(void);
void device_registry_pause(uint8_t paused);
/** Driver-defined codes 0x8000..0xFFFF; automatic stale errors use DEV_DRIVER_ERROR. */
ErrorCode device_registry_report_error(uint8_t pt, ErrorCode code);

/** TOP-03: thread-safe admission; Runtime applies remote state transitions.
 * Read snapshots immediately reflect an unreachable board, including Recovery
 * where no Runtime task exists. Local drivers are never changed by this API. */
ErrorCode device_registry_set_board_reachable(uint64_t board, uint8_t reachable);

/** DEV-04 outward identity resolver, bound once at startup by Entry.
 * uid=0 selects source node; node=255 selects UID. Successful lifetimes stay
 * stable across heartbeats and change after incarnation/proof invalidation. */
typedef struct
{
    uint64_t board;
    uint32_t lifetime;
    uint8_t node;
} DeviceRemotePeer;

typedef ErrorCode (*DevicePeerResolver)(uint64_t uid, uint8_t node, DeviceRemotePeer *peer);
void device_registry_bind_remote(DevicePeerResolver resolver);
ErrorCode device_registry_remote_can_init(void);
ErrorCode device_registry_timeout_status(uint16_t operation);

/** Runtime only: conservative scheduling hint, no admission or release.
 * False includes initialization/pending work. Producers must publish then wake. */
uint8_t device_registry_runtime_idle(void);

#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_B) && SBB_EXPERIMENT_R2_EVENT_SERVICES_B
/** Conservative atomic work hint ONLY; never authorizes teardown or a command. */
uint8_t device_registry_maintenance_needed(void);
#endif
