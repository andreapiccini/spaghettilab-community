#pragma once
#include "device_registry.h"
#include "hal_platform_services.h"
#define REGISTRY_TOKEN_BYTES 8192u

typedef enum
{
    REQUEST_FREE,
    REQUEST_WAITING,
    REQUEST_READY,
    REQUEST_POSTED
} RequestState;

typedef struct
{
    RequestState state;
    uint8_t caller;
    uint8_t driver;
    uint8_t dispatched;
    uint8_t cancelled;
    uint16_t token;
    uint16_t operation;
    uint32_t remoteGeneration;
    uint8_t remote;
    uint64_t deadline;
    int32_t result;
    ErrorCode status;
} DeviceRequest;

typedef struct
{
    uint16_t token;
    uint8_t driver;
    uint8_t dispatched;
    uint8_t remote;
    uint32_t remoteGeneration;
    uint64_t deadline;
} RawCommandToken;
#if defined(SBB_EXPERIMENT_REGISTRY_TABLES_PSRAM) && SBB_EXPERIMENT_REGISTRY_TABLES_PSRAM
/* Persistent task-only tables, same capacities and lock as the internal header. */
typedef struct
{
    DeviceEntry entries[DEVICE_REGISTRY_MAX];
    DeviceRequest requests[32];
    RawCommandToken raw[128];
} RegistryTables;
#endif
typedef struct
{
    HalLock *lock;
    uint64_t remoteAcceptAfter;
    uint32_t epoch;
    uint32_t remoteSerial;
    DevicePeerResolver peer;
#if defined(SBB_EXPERIMENT_REGISTRY_TABLES_PSRAM) && SBB_EXPERIMENT_REGISTRY_TABLES_PSRAM
    DeviceEntry *entries;
#else
    DeviceEntry entries[DEVICE_REGISTRY_MAX];
#endif
    uint8_t count;
    uint8_t remoteAccepting;
    uint8_t remoteKnown[DEVICE_REGISTRY_MAX];
    uint8_t remoteReachable[DEVICE_REGISTRY_MAX];
    uint8_t remoteDirty[DEVICE_REGISTRY_MAX];
    uint8_t remoteLost[DEVICE_REGISTRY_MAX];
    HalQueue *runtime;
    const uint8_t *commandTable;
    uint16_t commandCount;
    uint8_t queued[DEVICE_REGISTRY_MAX];
    uint8_t wakePending;
    uint8_t postCursor;
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
    void *token_storage;
    uint32_t tokenUsed;
#else
    uint8_t token_storage[REGISTRY_TOKEN_BYTES];
#endif
    uint16_t generation[32];
#if defined(SBB_EXPERIMENT_REGISTRY_TABLES_PSRAM) && SBB_EXPERIMENT_REGISTRY_TABLES_PSRAM
    DeviceRequest *requests;
    RawCommandToken *raw;
#else
    DeviceRequest requests[32];
    RawCommandToken raw[128];
#endif
} RegistryState;

extern RegistryState registry;
#define REGISTRY_TOKENS ((uint8_t *)registry.token_storage)
DeviceEntry *registry_find(uint16_t id);
void registry_cancel_all_locked(void);
uint8_t registry_quiet_locked(void);

ErrorCode registry_health_init(void);
void registry_health_detach_locked(void);
void registry_health_stop_locked(void);
void registry_health_round(void);
void registry_state_event(const DeviceEntry *entry);
ErrorCode registry_enqueue_retry_locked(unsigned index);
void registry_remove_retries_locked(unsigned index);

void registry_reachability_round(void);

ErrorCode registry_target_locked(uint16_t id, uint16_t command, DeviceEntry **entry);
void registryCompleteLocked(DeviceRequest *request, int32_t result, ErrorCode status);
uint32_t registry_remote_generation_locked(uint16_t token);
void registry_remote_complete_locked(uint16_t token, uint32_t generation, int32_t result,
                                     ErrorCode status);
void registry_remote_reset_locked(void);
void registry_remote_round(void);

void registry_remote_init(void);

ErrorCode registry_remote_admit_locked(uint16_t device, uint16_t command, int32_t argument,
                                       uint64_t deadline, uint16_t *token);
void registry_remote_retire_locked(uint16_t token);
uint8_t registry_remote_driver_reply_locked(uint16_t token, int32_t result, ErrorCode status);

uint64_t registry_remote_deadline_locked(uint16_t token);

/** Reachability admission captures only publication metadata under the registry
 * lock. Runtime later changes quality/state; data after the cutoff is retained. */
void registry_health_reachability_capture_locked(unsigned index);
void registry_health_reachability_apply_locked(unsigned index);
void registry_health_command_success_locked(unsigned index);
void registry_health_driver_reply_locked(uint8_t driver, ErrorCode status, uint64_t deadline);

/** Caller owns registry.lock; terminal replay cache is not discarded. */
uint8_t registry_remote_idle_locked(void);

#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_B) && SBB_EXPERIMENT_R2_EVENT_SERVICES_B
/** Caller owns registry.lock; conservative scheduling hint, not admission. */
void registry_mark_work_locked(void);
#else
#define registry_mark_work_locked() ((void)0)
#endif
