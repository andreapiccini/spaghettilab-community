/** Shared comm/runtime job state, protected by lock. PRG-01..05. */
#pragma once
#include "program_manager.h"
#include "hal_platform_services.h"
#include "flow_channel.h"
#include "scheduler.h"
#include "sha256.h"

typedef struct
{
    uint16_t token;
    uint8_t kind;
    uint8_t slot;
    uint8_t oldSlot;
    uint8_t boot;
    ErrorCode error;
} ProgramEvent;

enum
{
    PROGRAM_BOOT_RUNNING = 1,
    PROGRAM_BOOT_STOPPED = 2
};

enum
{
    PM_STARTED = 1,
    PM_TRIAL_OK,
    PM_FAILED,
    PM_STOPPED,
    PM_DETACHED,
    PM_CANCELLED,
    PM_RESTORED
};

/* Verified slot metadata and Runtime association: never inferred from persisted active. */
typedef struct
{
    uint8_t digest[32];
    uint32_t size;
} ProgramIdentitySlot;

typedef struct
{
    ProgramIdentitySlot slots[2];
    uint64_t generation;
    uint64_t attempt;
    uint8_t verifiedSlots;
    uint8_t bindingSlot;
    uint8_t flags;
    uint8_t transition;
    uint8_t stagingPhase;
    uint8_t verification;
    ErrorCode stagingError;
} ProgramIdentityState;

enum
{
    PROGRAM_ID_GENERATION_VALID = 1u,
    PROGRAM_ID_ATTEMPT_VALID = 2u,
    PROGRAM_ID_ASSOCIATED = 4u,
    PROGRAM_ID_MUTATING = 8u,
    PROGRAM_ID_VM_KNOWN = 16u,
    PROGRAM_ID_STAGING_KNOWN = 32u
};

typedef struct
{
    HalLock *lock;
    HalQueue *events;
    PackageState state;
    PackageState baseState;
    uint8_t active;
    uint8_t candidate;
    uint8_t ready;
    uint8_t busy;
    uint8_t boot;
    uint8_t jobKind;
    uint8_t loaded;
    uint8_t executing;
    uint32_t delete_epoch;
    ErrorCode stoppedBootError;
    const uint8_t *attached;
    uint32_t attached_size;
    ProgramStartGuard startGuard;
    uint8_t factoryActive;
    uint8_t factoryDone;
    ErrorCode factoryError;
    uint16_t token;
    uint32_t session;
    uint32_t jobSession;
    uint32_t request_id;
    FlowChannel channel;
    uint32_t total;
    uint32_t received;
    uint32_t next;
    uint8_t minor;
    uint16_t api;
    Sha256 sha;
    uint8_t digest[32];
    char name[33];
    uint8_t running_count;
    uint8_t running[16];
    uint32_t slowest;
    ProgramIdentityState identity;
} ProgramManager;

extern ProgramManager manager;
void program_runtime_command(const RuntimeCommand *command);
ErrorCode program_runtime_init(void);

ErrorCode program_loader_register(void);

ErrorCode program_erase_slot(PartitionId part);

ErrorCode program_manual_init(void);
void program_manual_command(const RuntimeCommand *command);
void program_manual_round(void);
/** Comm, manager lock held: request release before program lifecycle. */
ErrorCode program_manual_release(void);

void program_reconfigure_init(void);
void program_reconfigure_round(void);
ErrorCode program_runtime_detach(void);
ErrorCode program_runtime_prepare(const uint8_t *bytes, uint32_t size);
void program_runtime_attached(const uint8_t **bytes, uint32_t *size);

/** Caller owns manager.lock. */
uint8_t program_manual_idle_locked(void);
uint8_t program_reconfigure_idle_locked(void);

ErrorCode programIdentityRegister(void);
/* All Locked helpers require manager.lock; hashes run only in Comm/startup. */
void programIdentityBeginLocked(void);
void programIdentityRejectLocked(ErrorCode error);
void programIdentityInterruptLocked(void);
void programIdentityFinalizeLocked(uint8_t event, ErrorCode error);
void programIdentityStatusLocked(void);
void programIdentityBindingLocked(uint8_t associated);
void programIdentityMutating(uint8_t transition);
void programIdentityComplete(uint8_t slot, uint8_t transition);
ErrorCode programIdentityAttest(uint8_t slot, const uint8_t *bytes, uint32_t size,
                                const uint8_t *expected);
void programIdentityInvalidate(uint8_t slot);
