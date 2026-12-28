/** Reception and commits live in comm; flash never executes in runtime.
 * Backlog: PRG-01..05. The persisted active-slot byte is the commit point. */
#include <string.h>
#include "manager_private.h"
#include "package_view.h"
#include "decisions.h"
#include "diagnostics.h"
#include "error_codes.h"
#include "hal_storage.h"
#include "health_supervisor.h"
#include "safety_supervisor.h"
#include "settings.h"
#include "internal_bus.h"
#include "hal_system.h"
#include "isa.h"
#include "system_tables.h"
ProgramManager manager;

/* PRG-03/04: serialized transitions; Status remains available during trial. */
static void control(FlowChannel channel, const sbb_Frame *frame)
{
    uint8_t kind;
    if (frame->which_body == sbb_Frame_start_tag)
    {
        kind = CMD_SWAP;
    }
    else
    {
        if (frame->which_body == sbb_Frame_stop_tag)
        {
            kind = CMD_PACKAGE_STOP;
        }
        else
        {
            kind = CMD_DELETE;
        }
    }
    (void)hal_lock(manager.lock);
    ErrorCode err = ERR_OK;
    if (kind == CMD_SWAP && manager.startGuard)
    {
        err = manager.startGuard();
    }
    if (err == ERR_OK &&
        (manager.busy || manager.state == PACKAGE_RECEIVING || manager.state == PACKAGE_VERIFYING))
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    else if (err == ERR_OK && kind == CMD_SWAP && !manager.ready &&
             manager.baseState != PACKAGE_STOPPED)
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    else if (err == ERR_OK && kind == CMD_PACKAGE_STOP &&
             (manager.active == 255 || manager.baseState != PACKAGE_ACTIVE))
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    else if (err == ERR_OK && kind == CMD_DELETE && !frame->body.delete.confirm)
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    if (err == ERR_OK)
    {
        err = program_manual_release();
    }
    if (err == ERR_OK)
    {
        manager.busy = 1;
        manager.boot = 0;
        manager.jobKind = kind;
        manager.request_id = frame->request_id;
        manager.channel = channel;
        manager.jobSession = manager.session;
        manager.token++;
        if (kind == CMD_SWAP && manager.ready)
        {
            manager.state = PACKAGE_TRIAL;
        }
    }
    RuntimeCommand command = {.kind = kind, .arg = manager.token, .value = frame->request_id};
    (void)hal_unlock(manager.lock);
    if (err == ERR_OK)
    {
        err = scheduler_post_command(&command);
        if (err != ERR_OK)
        {
            (void)hal_lock(manager.lock);
            manager.busy = 0;
            if (manager.ready)
            {
                manager.state = PACKAGE_READY;
            }
            (void)hal_unlock(manager.lock);
        }
    }
    if (err != ERR_OK)
    {
        (void)flow_channel_reply_result(channel, frame->request_id, err, 0);
    }
}

/* PRG-01: snapshots are produced by runtime, never read its VM from comm. */
static void status(FlowChannel channel, const sbb_Frame *frame)
{
    sbb_Status snapshot = {0};
    /* Snapshot manager BEFORE shared Frame: Runtime replies take manager->Frame. */
    hal_lock(manager.lock);
    snapshot.program_state = manager.state;
    snapshot.running_count = manager.running_count;

    for (unsigned i = 0; i < manager.running_count; i++)
    {
        snapshot.running[i] = manager.running[i];
    }
    snapshot.slowest_turn_us = manager.slowest;
    hal_unlock(manager.lock);
    uint8_t bytes[8];
    uint8_t len;
    uint64_t when;
    Quality quality;
    if (internal_bus_read(TOPIC_BOARD_MODE, bytes, &len, &when, &quality) == ERR_OK && len == 4)
    {
        snapshot.board_mode = (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
                              ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
    }
    if (internal_bus_read(TOPIC_CPU_LOAD, bytes, &len, &when, &quality) == ERR_OK && len == 4)
    {
        memcpy(&snapshot.cpu_load, bytes, 4);
    }
    sbb_Frame *out = flow_channel_frame_acquire();
    out->request_id = frame->request_id;
    out->which_body = sbb_Frame_status_tag;
    out->body.status = snapshot;
    (void)flow_channel_send_acquired(channel, PRIORITY_REPLY, 0, 0);
}

/* PRG-01/03: queued transitions are invalidated; an already running trial
 * continues and can commit without the PC. Its old-session reply is suppressed. */
static void link_changed(uint8_t linked)
{
    (void)safety_supervisor_loader_invalidate();
    if (linked)
    {
        return;
    }
    (void)hal_lock(manager.lock);
    manager.session++;
    if (!manager.busy)
    {
        programIdentityInterruptLocked();
    }
    if (!manager.busy)
    {
        manager.ready = 0;
        manager.state = manager.baseState;
    }
    (void)hal_unlock(manager.lock);
    scheduler_on_event(0);
}

/* PRG-01. */
ErrorCode program_manager_init(void)
{
    memset(&manager, 0, sizeof manager);
    manager.active = manager.candidate = 255;
    manager.session = 1;
    manager.identity.bindingSlot = UINT8_MAX;
    manager.identity.flags =
        PROGRAM_ID_GENERATION_VALID | PROGRAM_ID_ATTEMPT_VALID | PROGRAM_ID_VM_KNOWN;
    manager.identity.transition = sbb_ProgramIdentity_Transition_TRANSITION_STABLE;
    ErrorCode err = hal_lock_create(&manager.lock);
    if (err == ERR_OK)
    {
        err = hal_queue_create(8, sizeof(ProgramEvent), &manager.events);
    }
    uint16_t len = 0;
    uint8_t active = 255;
    if (err == ERR_OK)
    {
        ErrorCode read = settings_read(SETTING_PACKAGE_ACTIVE_SLOT, &active, 1, &len);
        if (read != ERR_OK && read != HAL_UNKNOWN_ID)
        {
            err = read;
        }
        if (read == ERR_OK && (len != 1 || (active != 0 && active != 1 && active != 255)))
        {
            active = 255;
        }
        manager.active = active;
        if (active != UINT8_MAX)
        {
            manager.identity.transition = sbb_ProgramIdentity_Transition_TRANSITION_BOOT_RESTORE;
            manager.identity.flags |= PROGRAM_ID_MUTATING;
        }
    }
    if (err == ERR_OK)
    {
        err = program_loader_register();
        if (err == ERR_OK)
        {
            err = programIdentityRegister();
            if (err == ERR_OK)
            {
                err = programLoaderSafetyRegister();
            }
        }
    }
    const uint16_t tags[] = {
        sbb_Frame_start_tag,
        sbb_Frame_stop_tag,
        sbb_Frame_delete_tag,
        sbb_Frame_status_tag,
    };
    FlowHandler handlers[] = {
        control,
        control,
        control,
        status,
    };

    for (unsigned i = 0; err == ERR_OK && i < 4; i++)
    {
        err = flow_channel_register(tags[i], handlers[i]);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_on_link(link_changed);
    }
    if (err == ERR_OK)
    {
        err = program_manual_init();
    }
    if (err == ERR_OK)
    {
        err = program_runtime_init();
    }
    if (err == ERR_OK)
    {
        program_reconfigure_init();
    }
    return err;
}

/* PRG-01: readable from any context. */
ErrorCode program_manager_state(PackageState *state)
{
    if (!state)
    {
        return SYS_INVALID_VALUE;
    }
    (void)hal_lock(manager.lock);
    *state = manager.state;
    (void)hal_unlock(manager.lock);
    return ERR_OK;
}

/* PRG-05: validate before posting boot; corruption falls back to empty/Idle. */
static ErrorCode bootSaved(uint8_t stopped)
{
    if (stopped)
    {
        hal_lock(manager.lock);
        ErrorCode admission;
        if (manager.busy || manager.ready || manager.executing)
        {
            admission = PRG_STATE_NOT_ALLOWED;
        }
        else
        {
            admission = ERR_OK;
        }
        if (admission == ERR_OK)
        {
            manager.stoppedBootError = ERR_OK;
        }
        uint8_t loaded = manager.loaded;
        hal_unlock(manager.lock);
        if (admission != ERR_OK || loaded)
        {
            return admission;
        }
    }
    if (manager.active == 255)
    {
        return ERR_OK;
    }
    const uint8_t *bytes;
    uint32_t size;
    uint32_t at = 0;
    ErrorCode err = hal_storage_map((PartitionId)(PARTITION_PKG_0 + manager.active), &bytes, &size);
    uint32_t total;
    if (err == ERR_OK && size >= 16)
    {
        total = pkgU32(bytes + 8);
    }
    else
    {
        total = 0;
    }
    if (err == ERR_OK)
    {
        if (total <= size)
        {
            err = program_manager_verify(bytes, total, &at);
        }
        else
        {
            err = PRG_INTEGRITY;
        }
    }
    if (err != ERR_OK)
    {
        diagnostics_log(
            LOG_ERROR, LOG_SOURCE_PROGRAM_MANAGER, PRG_INTEGRITY, manager.active, (int32_t)at);
        if (stopped)
        {
            manager.stoppedBootError = err;
            return err;
        }
        hal_lock(manager.lock);
        manager.active = 255;
        manager.state = manager.baseState = PACKAGE_EMPTY;
        hal_unlock(manager.lock);
        /* Failed saved bytes were never associated with the interpreter. */
        programIdentityComplete(UINT8_MAX, sbb_ProgramIdentity_Transition_TRANSITION_STABLE);
        return ERR_OK;
    }
    err = programIdentityAttest(manager.active, bytes, total, NULL);
    if (err != ERR_OK)
    {
        return err;
    }
    manager.candidate = manager.active;
    manager.ready = manager.busy = 1;
    if (stopped)
    {
        manager.boot = PROGRAM_BOOT_STOPPED;
    }
    else
    {
        manager.boot = PROGRAM_BOOT_RUNNING;
    }
    manager.jobKind = CMD_SWAP;
    manager.jobSession = manager.session;
    manager.token++;
    manager.state = PACKAGE_VERIFYING;
    RuntimeCommand command = {.kind = CMD_SWAP, .arg = manager.token};
    err = scheduler_post_command(&command);
    if (err != ERR_OK)
    {
        manager.busy = manager.ready = 0;
        manager.state = PACKAGE_EMPTY;
        if (stopped)
        {
            manager.stoppedBootError = err;
        }
    }
    return err;
}

ErrorCode program_manager_boot(void)
{
    return bootSaved(0);
}

ErrorCode program_manager_boot_stopped(void)
{
    return bootSaved(1);
}

ErrorCode program_manager_boot_stopped_poll(void)
{
    hal_lock(manager.lock);
    ErrorCode err;
    if (manager.busy)
    {
        err = HAL_BUSY;
    }
    else
    {
        err = manager.stoppedBootError;
    }
    hal_unlock(manager.lock);
    return err;
}

/* PRG-03/04: comm commits or erases only after runtime has detached code. */
ErrorCode program_manager_round(void)
{
    ProgramEvent event;

    while (hal_queue_receive(manager.events, &event, 0) == ERR_OK)
    {
        (void)hal_lock(manager.lock);
        if (!manager.busy || manager.token != event.token)
        {
            (void)hal_unlock(manager.lock);
            continue;
        }
        uint8_t reply = manager.jobSession == manager.session && !manager.boot;
        uint32_t id = manager.request_id;
        FlowChannel channel = manager.channel;
        (void)hal_unlock(manager.lock);
        ErrorCode err = event.error;
        if (event.kind == PM_TRIAL_OK)
        {
            err = settings_write(
                SETTING_PACKAGE_SHA256, manager.digest, 32, LOG_SOURCE_PROGRAM_MANAGER);
            if (err == ERR_OK)
            {
                err = settings_write(SETTING_PACKAGE_NAME,
                                     (uint8_t *)manager.name,
                                     (uint16_t)strlen(manager.name),
                                     LOG_SOURCE_PROGRAM_MANAGER);
            }
            if (err == ERR_OK)
            {
                err = settings_write(
                    SETTING_PACKAGE_ACTIVE_SLOT, &event.slot, 1, LOG_SOURCE_PROGRAM_MANAGER);
            }
            if (err != ERR_OK)
            {
                RuntimeCommand back = {.kind = CMD_ROLLBACK, .arg = event.token, .value = err};
                ErrorCode queued = scheduler_post_command(&back);
                if (queued == ERR_OK)
                {
                    continue;
                }
                err = queued;
            }
        }
        else if (event.kind == PM_DETACHED && err == ERR_OK)
        {
            uint8_t none = 255;
            err = settings_write(SETTING_PACKAGE_ACTIVE_SLOT, &none, 1, LOG_SOURCE_PROGRAM_MANAGER);
            if (err == ERR_OK)
            {
                err = program_erase_slot(PARTITION_PKG_0);
            }
            if (err == ERR_OK)
            {
                err = program_erase_slot(PARTITION_PKG_1);
            }
            /* Runtime is already empty even if an erase failed. */
        }
        if (err != ERR_OK && event.kind != PM_CANCELLED)
        {
            diagnostics_log(LOG_ERROR, LOG_SOURCE_PROGRAM_MANAGER, err, event.slot, event.oldSlot);
        }
        (void)hal_lock(manager.lock);
        if (event.kind == PM_TRIAL_OK && err == ERR_OK)
        {
            manager.active = event.slot;
        }
        if (event.kind == PM_STARTED)
        {
            manager.active = event.slot;
        }
        if (event.kind == PM_DETACHED)
        {
            manager.active = 255;
            if (err == ERR_OK && ++manager.delete_epoch == 0)
            {
                ++manager.delete_epoch;
            }
        }
        if (manager.boot == PROGRAM_BOOT_STOPPED)
        {
            manager.stoppedBootError = err;
        }
        manager.busy = manager.factoryActive;
        if (manager.factoryActive)
        {
            manager.factoryDone = 1;
            manager.factoryError = err;
        }
        if (event.kind != PM_STOPPED || manager.boot == PROGRAM_BOOT_STOPPED)
        {
            manager.ready = 0;
        }
        if (event.kind == PM_CANCELLED)
        {
            manager.state = manager.baseState;
        }
        else if (event.kind == PM_STOPPED)
        {
            manager.state = manager.baseState = PACKAGE_STOPPED;
        }
        else if (event.kind == PM_FAILED || event.kind == PM_RESTORED)
        {
            manager.active = event.oldSlot;
            if (event.oldSlot == 255)
            {
                manager.state = manager.baseState = PACKAGE_EMPTY;
            }
            else
            {
                if (event.boot)
                {
                    manager.state = manager.baseState = PACKAGE_STOPPED;
                }
                else
                {
                    manager.state = manager.baseState = PACKAGE_ACTIVE;
                }
            }
        }
        else if (event.kind == PM_DETACHED)
        {
            manager.state = manager.baseState = PACKAGE_EMPTY;
        }
        else
        {
            if (manager.active == 255)
            {
                manager.state = manager.baseState = PACKAGE_EMPTY;
            }
            else
            {
                manager.state = manager.baseState = PACKAGE_ACTIVE;
            }
        }
        programIdentityFinalizeLocked(event.kind, err);
        (void)hal_unlock(manager.lock);
        if (reply)
        {
            (void)flow_channel_reply_result(channel, id, err, 0);
        }
    }
    return ERR_OK;
}

ErrorCode program_manager_factory_begin(void)
{
    if (!manager.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(manager.lock);
    if (manager.busy || manager.factoryActive || manager.state == PACKAGE_RECEIVING ||
        manager.state == PACKAGE_VERIFYING)
    {
        hal_unlock(manager.lock);
        return PRG_STATE_NOT_ALLOWED;
    }
    manager.factoryActive = 1;
    manager.factoryDone = 0;
    manager.factoryError = HAL_BUSY;
    manager.busy = manager.boot = 1;
    manager.jobKind = CMD_DELETE;
    manager.jobSession = manager.session;
    manager.token++;
    RuntimeCommand command = {.kind = CMD_DELETE, .arg = manager.token};
    hal_unlock(manager.lock);
    ErrorCode err = scheduler_post_command(&command);
    if (err != ERR_OK)
    {
        hal_lock(manager.lock);
        manager.factoryActive = manager.busy = 0;
        hal_unlock(manager.lock);
    }
    return err;
}

ErrorCode program_manager_factory_poll(void)
{
    if (!manager.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(manager.lock);
    ErrorCode err;
    if (!manager.factoryActive)
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    else
    {
        if (!manager.factoryDone)
        {
            err = HAL_BUSY;
        }
        else
        {
            err = manager.factoryError;
        }
    }
    hal_unlock(manager.lock);
    return err;
}

void program_manager_factory_finish(ErrorCode status)
{
    if (status == ERR_OK)
    {
        return; /* Remain reserved until restart. */
    }
    hal_lock(manager.lock);
    manager.factoryActive = manager.busy = 0;
    hal_unlock(manager.lock);
}

ErrorCode program_manager_execution(ProgramExecution *snapshot)
{
    if (!snapshot || !manager.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(manager.lock);
    *snapshot = (ProgramExecution){
        manager.state, manager.loaded, manager.executing, manager.busy, manager.delete_epoch};
    hal_unlock(manager.lock);
    return ERR_OK;
}

void program_manager_set_start_guard(ProgramStartGuard guard)
{
    manager.startGuard = guard;
}

/* Comm context: report real sector progress while allowing System to run
 * between SDK flash critical sections; a stuck sector gets no heartbeat. */
ErrorCode program_erase_slot(PartitionId part)
{
    return program_erase_slot_fenced(part, NULL);
}

ErrorCode program_erase_slot_fenced(PartitionId part, const HalStorageFence *fence)
{
    if (part == PARTITION_PKG_0 || part == PARTITION_PKG_1)
    {
        programIdentityInvalidate((uint8_t)(part - PARTITION_PKG_0));
    }
#if defined(SBB_EXPERIMENT_INACTIVE_MAP_RELEASE) && SBB_EXPERIMENT_INACTIVE_MAP_RELEASE
    /* Loader: inactive candidate only; Delete: successful PM_DETACHED first.
     * Never invalidate a live program pointer to make a flash write faster. */
    if (part != PARTITION_PKG_0 && part != PARTITION_PKG_1)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode release = hal_storage_release_map(part);
    if (release != ERR_OK)
    {
        return release;
    }
#endif
    for (uint32_t offset = 0; offset < 131072; offset += 4096)
    {
        if (health_supervisor_is_stopping())
        {
            return SYS_WATCHDOG;
        }
        ErrorCode err;
        if (fence)
        {
            err = hal_storage_erase_fenced(part, offset, 4096, fence);
        }
        else
        {
            err = hal_storage_erase(part, offset, 4096);
        }
        if (err != ERR_OK)
        {
            return err;
        }
        health_supervisor_heartbeat(PART_COMM);
    }
    return ERR_OK;
}

void program_manager_set_loader_context_guard(ProgramStartGuard guard)
{
    manager.loaderContextGuard = guard;
}
