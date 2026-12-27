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
    uint8_t kind, slot, oldSlot, boot;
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

typedef struct
{
    HalLock *lock;
    HalQueue *events;
    PackageState state, baseState;
    uint8_t active, candidate, ready, busy, boot, jobKind;
    uint8_t loaded, executing;
    uint32_t delete_epoch;
    ErrorCode stoppedBootError;
    const uint8_t *attached;
    uint32_t attached_size;
    ProgramStartGuard startGuard;
    uint8_t factoryActive, factoryDone;
    ErrorCode factoryError;
    uint16_t token;
    uint32_t session, jobSession, request_id;
    FlowChannel channel;
    uint32_t total, received, next;
    uint8_t minor;
    uint16_t api;
    Sha256 sha;
    uint8_t digest[32];
    char name[33];
    uint8_t running_count, running[16];
    uint32_t slowest;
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
