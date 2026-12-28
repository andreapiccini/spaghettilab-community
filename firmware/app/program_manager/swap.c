/** Runtime-only program replacement and five-second trial. PRG-03..05. */

#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
#define LIGHT_SPAN(n) hal_latency_light_span(n)
#else
#define LIGHT_SPAN(n) ((void)0)
#endif
#include <stdatomic.h>
#include <string.h>
#include "manager_private.h"
#include "package_view.h"
#include "crc32.h"
#include "decisions.h"
#include "diagnostics.h"
#include "error_codes.h"
#include "hal_storage.h"
#include "internal_bus.h"
#include "interpreter.h"
#include "row_manager.h"
#include "io_access.h"
#include "device_registry.h"
#include "meter.h"
#include "generator.h"
#include "system_tables.h"
#include "runtime_services.h"
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
/* Runtime-owned admission cache; telemetry output never owns these decisions. */
static uint8_t status_valid;
static uint8_t status_loaded;
static uint8_t status_executing;
static uint32_t status_generation;
static uint32_t status_alive;
#if defined(SBB_EXPERIMENT_VM_STATUS_REVISION) && SBB_EXPERIMENT_VM_STATUS_REVISION
static RuntimeStatusInput status_input_cache;
static uint32_t status_input_revision;
static uint8_t status_input_valid;
static uint8_t status_input_posted;
#endif
#endif
static uint8_t trial;
static ErrorCode (*topics_ready)(void);

void program_manager_set_topics_ready(ErrorCode (*ready)(void))
{
    topics_ready = ready;
}

static const uint8_t *attached_bytes;
static uint32_t attached_size;

void program_runtime_attached(const uint8_t **bytes, uint32_t *size)
{
    *bytes = attached_bytes;
    *size = attached_size;
}

static uint64_t trial_start;
static uint16_t trial_token;
static uint8_t trial_slot;
static uint8_t previous_slot;
static uint8_t previous_stopped;
static atomic_uint trial_state;
static atomic_uint trial_start_low;
/* ROW-02: no unload/start/delete acknowledgment before physical isolation. */
static RuntimeCommand pending_command;
static uint8_t pending;
static uint8_t replay;
static uint16_t restore_token;
static ErrorCode restore_reason;
static uint8_t restore_old;
static uint8_t restore_kind;

/* PRG-03: publisher-context hook only touches atomics; no VM or swap here. */
static void fault(uint8_t topic, const Event *event)
{
    (void)topic;
    (void)event;
    if ((uint32_t)((uint32_t)hal_time_us() - atomic_load(&trial_start_low)) <
        D16_TRIAL_TIME_MS * 1000u)
    {
        unsigned active = 1;
        atomic_compare_exchange_strong(&trial_state, &active, 2);
    }
}

/* PRG-03: all state transitions pass through the runtime-command boundary. */
static void emit(uint8_t kind, uint16_t token, ErrorCode error, uint8_t slot, uint8_t old)
{
    ProgramEvent event = {token,
                          kind,
                          slot,
                          old,
                          (uint8_t)((kind == PM_FAILED || kind == PM_RESTORED) && previous_stopped),
                          error};
    ErrorCode err = hal_queue_send(manager.events, &event);
    if (err != ERR_OK)
    {
        diagnostics_log(LOG_ERROR, LOG_SOURCE_PROGRAM_MANAGER, err, kind, token);
    }
}

/* PRG-03/04: system topics/actions survive; program bindings never do. */
ErrorCode program_runtime_detach(void)
{
    programIdentityMutating(0);
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    scheduler_poll_async_services();
#endif
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    ErrorCode lease = runtime_services_registry_close();
    if (lease != ERR_OK)
    {
        return lease;
    }
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    ErrorCode publicationLease = runtime_services_publish_close();
    if (publicationLease != ERR_OK)
    {
        return publicationLease;
    }
#endif
    ErrorCode err = row_manager_detach_status();
    if (err == ERR_OK)
    {
        err = io_access_quiescent();
    }
    if (err == ERR_OK)
    {
        err = device_registry_quiescent();
    }
    if (err == ERR_OK)
    {
        err = meter_quiescent();
    }
    if (err == ERR_OK)
    {
        err = generator_quiescent();
    }
    if (err == ERR_OK)
    {
        err = internal_bus_remove_user_topics();
    }
    if (err == ERR_OK)
    {
        err = interpreter_unload();
        attached_bytes = NULL;
        attached_size = 0;
        hal_lock(manager.lock);
        manager.attached = NULL;
        manager.attached_size = 0;
        programIdentityBindingLocked(0);
        hal_unlock(manager.lock);
    }
    if (err == ERR_OK)
    {
        err = device_registry_detach();
    }
#if defined(SBB_EXPERIMENT_INACTIVE_MAP_RELEASE) && SBB_EXPERIMENT_INACTIVE_MAP_RELEASE
    /* Every package reader has retired; rollback remaps the stored slot. */
    if (err == ERR_OK)
    {
        err = hal_storage_release_map(PARTITION_PKG_0);
    }
    if (err == ERR_OK)
    {
        err = hal_storage_release_map(PARTITION_PKG_1);
    }
#endif
    /* interpreter_unload clears I/O declarations while retaining queue binding. */
    scheduler_program_changed();
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    (void)runtime_services_registry_open();
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    (void)runtime_services_publish_open();
#endif
    return err;
}

/* PRG-03: materialize package topic owners as context ids. Foreign writable
 * topics belong to Flow; other foreign topics await CAN binding (CAN-03).
 * Driver instances are materialized by DEV-01, not by this loader. */
static ErrorCode declareTopicEntry(const uint8_t *t, uint8_t count)
{
    uint16_t chapter = pkgU16(t + 6);
    OwnerId owner;
    if (chapter == UINT16_MAX && (t[10] & TOPIC_FLAG_WRITABLE))
    {
        owner = OWNER_FLOW;
    }
    else
    {
        owner = OWNER_CAN;
    }

    for (uint8_t pt = 0; pt < count; ++pt)
    {
        ProtothreadContext *ctx;
        interpreter_context(pt, &ctx);
        if (ctx->chapter == chapter)
        {
            owner = OWNER_PROTOTHREAD(pt);
            break;
        }
    }
    uint8_t local;
    return internal_bus_declare(pkgU16(t),
                                (TopicKind)t[2],
                                (TopicFormat)t[3],
                                pkgU16(t + 4),
                                owner,
                                pkgU16(t + 8),
                                t[10],
                                &local);
}

static ErrorCode declareTopics(const uint8_t *bytes)
{
    const uint8_t *index = bytes + 16 + 4 * 8;
    const uint8_t *topics = bytes + pkgU32(index);
    uint16_t n = pkgU16(index + 4);
    uint8_t count;
    uint8_t devices;
    interpreter_count(&count);
    device_registry_count(&devices);

    /* DeviceEntry stores first local index + count: allocate each range as
       a block, independently of the package's topic serialization order. */
    for (unsigned d = 0; d < devices; ++d)
    {
        DeviceEntry device;
        device_registry_entry((uint8_t)d, &device);

        for (unsigned t = 0; t < device.topic_count; ++t)
        {
            uint16_t network = (uint16_t)(device.first_topic_network + t);
            const uint8_t *entry = NULL;

            for (unsigned k = 0; k < n; ++k)
            {
                if (pkgU16(topics + 12 * k) == network)
                {
                    entry = topics + 12 * k;
                    break;
                }
            }
            if (!entry)
            {
                return BUS_UNKNOWN_TOPIC;
            }
            ErrorCode err = declareTopicEntry(entry, count);
            if (err != ERR_OK)
            {
                return err;
            }
        }
    }

    for (unsigned i = 0; i < n; ++i)
    {
        const uint8_t *t = topics + 12 * i;
        uint16_t network = pkgU16(t);
        uint8_t bound = 0;

        for (unsigned d = 0; d < devices; ++d)
        {
            DeviceEntry device;
            device_registry_entry((uint8_t)d, &device);
            if (network >= device.first_topic_network &&
                network < (uint32_t)device.first_topic_network + device.topic_count)
            {
                bound = 1;
                break;
            }
        }
        if (!bound)
        {
            ErrorCode err = declareTopicEntry(t, count);
            if (err != ERR_OK)
            {
                return err;
            }
        }
    }
    return ERR_OK;
}

/* DEV-01: class ids are not interpreted here. Preflight every local chapter
 * and total context count before adding any driver to the fresh interpreter. */
static ErrorCode preflightDevices(void)
{
    uint8_t n;
    uint8_t count;
    ErrorCode err = device_registry_count(&n);
    if (err != ERR_OK)
    {
        return err;
    }
    interpreter_count(&count);

    for (unsigned i = 0; i < n; ++i)
    {
        DeviceEntry e;
        device_registry_entry((uint8_t)i, &e);
        if (!e.local)
        {
            continue;
        }
        uint16_t class_id;
        if (e.instance != DEVICE_NO_INSTANCE)
        {
            return PRG_STATE_NOT_ALLOWED;
        }
        if (interpreter_driver_info(e.driver_chapter, &class_id) != ERR_OK ||
            class_id != e.class_id)
        {
            return PRG_VERIFY_FAILED;
        }
        if (++count > MAX_PROTOTHREADS)
        {
            return PRG_LIMITS;
        }
    }
    return ERR_OK;
}

static ErrorCode attachDevices(const uint8_t *bytes)
{
    uint8_t n;
    ErrorCode err = device_registry_count(&n);
    if (err != ERR_OK)
    {
        return err;
    }
    const uint8_t *index = bytes + 16 + 4 * 8;
    const uint8_t *topics = bytes + pkgU32(index);

    for (unsigned i = 0; i < n; ++i)
    {
        DeviceEntry e;
        device_registry_entry((uint8_t)i, &e);
        if (!e.local)
        {
            continue;
        }

        for (unsigned t = 0; t < e.topic_count; ++t)
        {
            uint16_t network = (uint16_t)(e.first_topic_network + t);
            uint8_t owned = 0;

            for (unsigned k = 0; k < pkgU16(index + 4); ++k)
            {
                if (pkgU16(topics + 12 * k) == network &&
                    pkgU16(topics + 12 * k + 6) == e.driver_chapter)
                {
                    owned = 1;
                }
            }
            if (!owned)
            {
                return IO_NOT_DECLARED;
            }
            TopicInfo info;
            ErrorCode topicErr = internal_bus_info(network, &info);
            if (topicErr != ERR_OK)
            {
                return topicErr;
            }
            if (info.owner != OWNER_CAN)
            {
                return BUS_NOT_OWNER;
            }
        }
    }
    err = device_registry_resolve_topics();
    if (err != ERR_OK)
    {
        return err;
    }

    for (unsigned i = 0; i < n; ++i)
    {
        DeviceEntry e;
        device_registry_entry((uint8_t)i, &e);
        if (!e.local)
        {
            continue;
        }
        uint8_t pt;
        err = interpreter_add_instance(e.driver_chapter, e.device_id, &pt);
        if (err == ERR_OK)
        {
            err = device_registry_set_instance(e.device_id, pt);
        }

        for (unsigned t = 0; t < e.topic_count && err == ERR_OK; ++t)
        {
            err = internal_bus_bind_owner(
                (uint16_t)(e.first_topic_network + t), OWNER_CAN, OWNER_PROTOTHREAD(pt));
        }
        if (err != ERR_OK)
        {
            return err;
        }
    }
    return device_registry_watch_topics();
}

/* DRV-01: startup-only local fixture; same verification and binding as slots.
 * Call after registry initialization and before execution contexts start. */
ErrorCode program_runtime_prepare(const uint8_t *bytes, uint32_t size)
{
    programIdentityMutating(0);
    ErrorCode err = interpreter_load(bytes, size);
    if (err == ERR_OK)
    {
        const uint8_t *commands = bytes + 16 + 6 * 8;
        err = device_registry_load_commands(bytes + pkgU32(commands), pkgU16(commands + 4));
    }
    if (err == ERR_OK)
    {
        err = preflightDevices();
    }
    if (err == ERR_OK)
    {
        err = declareTopics(bytes);
    }
    if (err == ERR_OK)
    {
        err = attachDevices(bytes);
    }
    if (err == ERR_OK && topics_ready)
    {
        err = topics_ready();
    }
    if (err == ERR_OK)
    {
        attached_bytes = bytes;
        attached_size = size;
        hal_lock(manager.lock);
        manager.attached = bytes;
        manager.attached_size = size;
        programIdentityBindingLocked(1);
        hal_unlock(manager.lock);
    }
    return err;
}

ErrorCode program_manager_prepare_local(const uint8_t *bytes, uint32_t size)
{
    uint32_t position;
    ErrorCode err = program_manager_verify(bytes, size, &position);
    if (err == ERR_OK)
    {
        err = program_runtime_prepare(bytes, size);
        if (err == ERR_OK)
        {
            programIdentityComplete(UINT8_MAX, sbb_ProgramIdentity_Transition_TRANSITION_STABLE);
        }
        return err;
    }
    else
    {
        return err;
    }
}

/* PRG-03/05: verification already ran in comm. CRC recheck guards storage
 * corruption; flash erasure/write is forbidden while this slot executes. */
static ErrorCode loadSlot(uint8_t slot, uint8_t run)
{
    ErrorCode err = program_runtime_detach();
    if (err != ERR_OK || slot == 255)
    {
        return err;
    }
    const uint8_t *bytes;
    uint32_t size;
    err = hal_storage_map((PartitionId)(PARTITION_PKG_0 + slot), &bytes, &size);
    if (err != ERR_OK)
    {
        return err;
    }
    uint32_t total;
    if (size >= 16)
    {
        total = pkgU32(bytes + 8);
    }
    else
    {
        total = 0;
    }
    if (total < 80 || total > size || memcmp(bytes, "SBBP", 4) ||
        crc32_update(0, bytes + 16, total - 16) != pkgU32(bytes + 12))
    {
        return PRG_INTEGRITY;
    }
    err = program_runtime_prepare(bytes, total);
    if (err == ERR_OK)
    {
        uint8_t count;
        (void)interpreter_count(&count);
        if (count && run)
        {
            err = scheduler_start_all();
        }
    }
    if (err != ERR_OK)
    {
        (void)program_runtime_detach();
    }
    return err;
}

/* PRG-03: restore old slot or empty/Idle. Never leave failed new code running. */
static void restoreNow(uint16_t token, ErrorCode reason, uint8_t old, uint8_t kind)
{
    trial = 0;
    atomic_store(&trial_state, 0);
    ErrorCode err = loadSlot(old, 1);
    if (err != ERR_OK)
    {
        (void)program_runtime_detach();
        old = 255;
    }
    else if (previous_stopped && old != 255)
    {
        (void)scheduler_stop_all();
    }
    programIdentityComplete(old, sbb_ProgramIdentity_Transition_TRANSITION_ROLLBACK);
    emit(kind, token, reason, 255, old);
}

/* Stop VM turns now; runtime continues pumping row completions while waiting. */
static void restore(uint16_t token, ErrorCode reason, uint8_t old, uint8_t kind)
{
    programIdentityMutating(sbb_ProgramIdentity_Transition_TRANSITION_ROLLBACK);
    trial = 0;
    atomic_store(&trial_state, 0);
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    (void)runtime_services_registry_close();
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    (void)runtime_services_publish_close();
#endif
    (void)scheduler_stop_all();
    (void)row_manager_detach_all();
    restore_token = token;
    restore_reason = reason;
    restore_old = old;
    restore_kind = kind;
    pending = 2;
}

/* PRG-03: callbacks are registered at startup before threads launch. */
ErrorCode program_runtime_init(void)
{
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    status_valid = 0;
    status_generation = status_alive = 0;
    status_loaded = status_executing = 0;
#if defined(SBB_EXPERIMENT_VM_STATUS_REVISION) && SBB_EXPERIMENT_VM_STATUS_REVISION
    status_input_valid = status_input_posted = 0;
#endif
#endif
    topics_ready = NULL;
    attached_bytes = NULL;
    attached_size = 0;
    trial = 0;
    pending = replay = 0;
    atomic_store(&trial_state, 0);
    atomic_store(&trial_start_low, 0);
    uint8_t sub;
    ErrorCode err = internal_bus_add_subscriber(
        LOG_SOURCE_PROGRAM_MANAGER, SUBSCRIBER_SYSTEM_ACTION, fault, &sub);
    if (err == ERR_OK)
    {
        err = internal_bus_subscribe(TOPIC_PROTOTHREAD_ERROR, sub, NULL);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_subscribe(TOPIC_SAFETY_FAULT, sub, NULL);
    }
    if (err == ERR_OK)
    {
        scheduler_set_command_handler(program_runtime_command);
    }
    return err;
}

/* PRG-03/04: scheduler calls only between turns. Job fields are immutable
 * while busy; a disconnected queued job is acknowledged without execution. */
void program_runtime_command(const RuntimeCommand *command)
{
    if (command->kind == CMD_SET_ROWS)
    {
        program_manual_command(command);
        return;
    }
    (void)hal_lock(manager.lock);
    uint8_t valid = manager.busy && manager.token == command->arg;
    uint8_t cancelled = manager.jobSession != manager.session && !manager.boot;
    uint8_t slot = manager.candidate;
    uint8_t old = manager.active;
    uint8_t ready = manager.ready;
    uint8_t boot = manager.boot;
    uint8_t wasStopped = manager.baseState == PACKAGE_STOPPED;
    (void)hal_unlock(manager.lock);
    if (!valid)
    {
        return;
    }
    if (command->kind == CMD_ROLLBACK)
    {
        restore(command->arg, (ErrorCode)command->value, previous_slot, PM_RESTORED);
        return;
    }
    if (cancelled && !replay)
    {
        emit(PM_CANCELLED, command->arg, PRG_STATE_NOT_ALLOWED, 255, old);
        return;
    }
    if (command->kind == CMD_DELETE)
    {
        programIdentityMutating(sbb_ProgramIdentity_Transition_TRANSITION_DELETING);
    }
    else if (command->kind == CMD_PACKAGE_STOP)
    {
        programIdentityMutating(sbb_ProgramIdentity_Transition_TRANSITION_STOPPING);
    }
    else if (command->kind == CMD_SWAP)
    {
        programIdentityMutating(sbb_ProgramIdentity_Transition_TRANSITION_STARTING);
    }
    if (!replay && (command->kind == CMD_DELETE || command->kind == CMD_PACKAGE_STOP ||
                    (command->kind == CMD_SWAP && ready)))
    {
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
        (void)runtime_services_registry_close();
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
        (void)runtime_services_publish_close();
#endif
        (void)scheduler_stop_all();
        (void)row_manager_detach_all();
        pending_command = *command;
        pending = 1;
        return;
    }
    if (command->kind == CMD_DELETE)
    {
        trial = 0;
        atomic_store(&trial_state, 0);
        ErrorCode detached = program_runtime_detach();
        if (detached == ERR_OK)
        {
            programIdentityComplete(UINT8_MAX, sbb_ProgramIdentity_Transition_TRANSITION_DELETING);
        }
        emit(PM_DETACHED, command->arg, detached, 255, old);
        return;
    }
    if (command->kind == CMD_PACKAGE_STOP)
    {
        ErrorCode err;
        if (replay)
        {
            err = ERR_OK;
        }
        else
        {
            err = scheduler_stop_all();
        }
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
        (void)runtime_services_registry_open();
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
        (void)runtime_services_publish_open();
#endif
        if (err == ERR_OK)
        {
            programIdentityComplete(old, sbb_ProgramIdentity_Transition_TRANSITION_STOPPING);
        }
        emit(PM_STOPPED, command->arg, err, old, old);
        return;
    }
    if (command->kind != CMD_SWAP)
    {
        return;
    }
    if (!ready)
    {
        uint8_t count;
        (void)interpreter_count(&count);
        ErrorCode err;
        if (count)
        {
            err = scheduler_start_all();
        }
        else
        {
            err = ERR_OK;
        }
        uint8_t selectedKind;
        if (err == ERR_OK)
        {
            selectedKind = PM_STARTED;
        }
        else
        {
            selectedKind = PM_STOPPED;
        }
        if (err == ERR_OK)
        {
            programIdentityComplete(old, sbb_ProgramIdentity_Transition_TRANSITION_STARTING);
        }
        emit(selectedKind, command->arg, err, old, old);
        return;
    }
    atomic_store(&trial_state, 0);
    previous_stopped = wasStopped || boot == PROGRAM_BOOT_STOPPED;
    ErrorCode err = loadSlot(slot, boot != PROGRAM_BOOT_STOPPED);
    if (err != ERR_OK)
    {
        if (boot == PROGRAM_BOOT_STOPPED)
        {
            (void)program_runtime_detach();
            emit(PM_FAILED, command->arg, err, 255, old);
        }
        else
        {
            restore(command->arg, err, old, PM_FAILED);
        }
        return;
    }
    if (boot)
    {
        uint8_t selectedKind2;
        if (boot == PROGRAM_BOOT_STOPPED)
        {
            selectedKind2 = PM_STOPPED;
        }
        else
        {
            selectedKind2 = PM_STARTED;
        }
        programIdentityComplete(slot, sbb_ProgramIdentity_Transition_TRANSITION_STABLE);
        emit(selectedKind2, command->arg, ERR_OK, slot, old);
        return;
    }
    trial_slot = slot;
    previous_slot = old;
    trial_token = command->arg;
    trial_start = hal_time_us();
    trial = 1;
    atomic_store(&trial_start_low, (uint32_t)trial_start);
    atomic_store(&trial_state, 1);
    programIdentityComplete(slot, sbb_ProgramIdentity_Transition_TRANSITION_TRIAL);
}

#if defined(SBB_EXPERIMENT_PREFIX_HEARTBEAT_COLD_SPLIT) &&                                         \
    SBB_EXPERIMENT_PREFIX_HEARTBEAT_COLD_SPLIT
/* Keep stopped-program replacement work outside the hot Runtime prefix. */
static void __attribute__((noinline)) completePendingReplacement(void)
{
#include "pending_body.inc"
}
#endif

/* PRG-03: called after the scheduler, so a trap from this turn is observed
 * before a success event. Timer/fault CAS linearizes trial completion. */
/* A swap first stops execution and waits for peripheral cleanup. Attach or
 * restore a package only after isolation is known: an old DMA job may still
 * own its buffers even though the VM has already stopped. */
#if defined(SBB_EXPERIMENT_ROUND_ACCOUNTING_IRAM) && SBB_EXPERIMENT_ROUND_ACCOUNTING_IRAM
static void __attribute__((noinline)) completeTrialState(unsigned state)
{
    if (state == 2)
    {
        restore(trial_token, PRG_TRIAL_FAILED, previous_slot, PM_FAILED);
        return;
    }
    unsigned active = 1;
    if (atomic_compare_exchange_strong(&trial_state, &active, 0))
    {
        trial = 0;
        emit(PM_TRIAL_OK, trial_token, ERR_OK, trial_slot, previous_slot);
    }
    else if (active == 2)
    {
        restore(trial_token, PRG_TRIAL_FAILED, previous_slot, PM_FAILED);
    }
}
#endif

ErrorCode program_manager_runtime_round(void)
{
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    scheduler_poll_async_services();
    if (runtime_services_publish_pending())
    {
        return ERR_OK;
    }
#endif
    LIGHT_SPAN(101);
    program_manual_round();
    LIGHT_SPAN(102);
    program_reconfigure_round();
    LIGHT_SPAN(103);
    if (pending)
    {
#if defined(SBB_EXPERIMENT_PREFIX_HEARTBEAT_COLD_SPLIT) &&                                         \
    SBB_EXPERIMENT_PREFIX_HEARTBEAT_COLD_SPLIT
        completePendingReplacement();
#else
#include "pending_body.inc"
#endif
    }
    LIGHT_SPAN(104);
#if defined(SBB_EXPERIMENT_ROUND_ACCOUNTING_IRAM) && SBB_EXPERIMENT_ROUND_ACCOUNTING_IRAM
    if (trial)
    {
        unsigned state = atomic_load(&trial_state);
        if (state == 2 || hal_time_us() - trial_start >= (uint64_t)D16_TRIAL_TIME_MS * 1000u)
        {
            completeTrialState(state);
        }
    }
#else
    if (trial)
    {
        unsigned state = atomic_load(&trial_state);
        if (state == 2)
        {
            restore(trial_token, PRG_TRIAL_FAILED, previous_slot, PM_FAILED);
        }
        else if (hal_time_us() - trial_start >= (uint64_t)D16_TRIAL_TIME_MS * 1000u)
        {
            unsigned active = 1;
            if (atomic_compare_exchange_strong(&trial_state, &active, 0))
            {
                trial = 0;
                emit(PM_TRIAL_OK, trial_token, ERR_OK, trial_slot, previous_slot);
            }
            else if (active == 2)
            {
                restore(trial_token, PRG_TRIAL_FAILED, previous_slot, PM_FAILED);
            }
        }
    }
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    LIGHT_SPAN(105);
#if defined(SBB_EXPERIMENT_VM_STATUS_REVISION) && SBB_EXPERIMENT_VM_STATUS_REVISION
    uint8_t count;
    uint32_t revision = interpreter_status_revision();
    if (!status_input_valid || revision != status_input_revision)
    {
        RuntimeStatusInput fresh = {0};
        (void)interpreter_count(&count);
        fresh.count = count;

        for (uint8_t pt = 0; pt < count; ++pt)
        {
            ProtothreadContext *ctx;
            (void)interpreter_context(pt, &ctx);
            if (ctx->state != PT_DONE && ctx->state != PT_ERROR)
            {
                fresh.alive_mask |= UINT32_C(1) << pt;
            }
            fresh.turn_max[pt] = ctx->turn_us_max;
        }
        status_input_cache = fresh;
        status_input_revision = revision;
        status_input_valid = 1;
        status_input_posted = 0;
    }
    count = status_input_cache.count;
#define input status_input_cache
#else
    RuntimeStatusInput input = {0};
    uint8_t count;
    (void)interpreter_count(&count);
    input.count = count;

    for (uint8_t pt = 0; pt < count; ++pt)
    {
        ProtothreadContext *ctx;
        (void)interpreter_context(pt, &ctx);
        if (ctx->state != PT_DONE && ctx->state != PT_ERROR)
        {
            input.alive_mask |= UINT32_C(1) << pt;
        }
        input.turn_max[pt] = ctx->turn_us_max;
    }
#endif
    uint8_t loaded = count != 0;
    uint8_t executing = loaded && scheduler_execution_enabled();
    uint32_t epoch = runtime_services_generation();
    LIGHT_SPAN(106);
    RuntimeStatusOutput output;
    uint8_t have = runtime_services_status_take(&output);
    uint8_t changed = !status_valid || status_generation != epoch ||
                      status_alive != input.alive_mask || status_loaded != loaded ||
                      status_executing != executing;
    LIGHT_SPAN(107);
#if defined(SBB_EXPERIMENT_VM_STATUS_REVISION) && SBB_EXPERIMENT_VM_STATUS_REVISION
    ErrorCode posted = ERR_OK;
    if (!status_input_posted || !status_valid || status_generation != epoch)
    {
        posted = runtime_services_status_submit(&input);
        status_input_posted = posted == ERR_OK;
    }
#else
    ErrorCode posted = runtime_services_status_submit(&input);
#endif
    LIGHT_SPAN(108);
    if (changed || posted == HAL_NOT_SUPPORTED)
    {
        /* Lifecycle publication is immediate, not held behind worker telemetry.
         * This bounded fallback also keeps standalone fixtures functional. */
        uint8_t n = 0;
        uint8_t running[16];
        uint32_t slowest = 0;

        for (uint8_t pt = 0; pt < count; ++pt)
        {
            if ((input.alive_mask & (UINT32_C(1) << pt)) && n < 16)
            {
                running[n++] = pt;
            }
            if (input.turn_max[pt] > slowest)
            {
                slowest = input.turn_max[pt];
            }
        }
        LIGHT_SPAN(109);
        hal_lock(manager.lock);
        LIGHT_SPAN(110);
        manager.loaded = loaded;
        manager.executing = executing;
        programIdentityStatusLocked();
        manager.running_count = n;
        memcpy(manager.running, running, n);
        manager.slowest = slowest;
        hal_unlock(manager.lock);
        status_valid = 1;
        status_generation = epoch;
        status_alive = input.alive_mask;
        status_loaded = loaded;
        status_executing = executing;
    }
    else if (have && output.alive_mask == input.alive_mask)
    {
        LIGHT_SPAN(111);
        hal_lock(manager.lock);
        LIGHT_SPAN(112);
        if (output.slowest > manager.slowest)
        {
            manager.slowest = output.slowest;
        }
        manager.running_count = output.count;
        memcpy(manager.running, output.running, output.count);
        hal_unlock(manager.lock);
    }
#if defined(SBB_EXPERIMENT_VM_STATUS_REVISION) && SBB_EXPERIMENT_VM_STATUS_REVISION
#undef input
#endif
#else
    uint8_t count;
    uint8_t n = 0;
    uint8_t running[16];
    uint32_t slowest = 0;
    (void)interpreter_count(&count);

    for (uint8_t pt = 0; pt < count; pt++)
    {
        ProtothreadContext *ctx;
        (void)interpreter_context(pt, &ctx);
        if (ctx->state != PT_DONE && ctx->state != PT_ERROR && n < 16)
        {
            running[n++] = pt;
        }
        if (ctx->turn_us_max > slowest)
        {
            slowest = ctx->turn_us_max;
        }
    }
    (void)hal_lock(manager.lock);
    manager.loaded = count != 0;
    manager.executing = count != 0 && scheduler_execution_enabled();
    programIdentityStatusLocked();
    manager.running_count = n;
    memcpy(manager.running, running, n);
    manager.slowest = slowest;
    (void)hal_unlock(manager.lock);
#endif
    LIGHT_SPAN(113);
    return ERR_OK;
}

uint8_t program_manager_runtime_idle(void)
{
    if (!manager.lock || pending || trial || atomic_load(&trial_state))
    {
        return 0;
    }
    hal_lock(manager.lock);
    uint8_t idle = manager.active == 255 && manager.state == PACKAGE_EMPTY &&
                   manager.baseState == PACKAGE_EMPTY && !manager.busy && !manager.ready &&
                   !manager.loaded && !manager.executing && !manager.factoryActive &&
                   program_manual_idle_locked() && program_reconfigure_idle_locked();
    hal_unlock(manager.lock);
    return idle;
}
