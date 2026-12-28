/** TOP-02: non-erasing configuration barrier. Runtime exclusively owns the VM
 * and callbacks; Comm exclusively owns the reservation and durable decision. */
#include <string.h>
#include <stdatomic.h>
#include "manager_private.h"
#include "verify_devices.h"
#include "error_codes.h"
#include "health_supervisor.h"
#include "row_manager.h"
#include "io_access.h"
#include "device_registry.h"
#include "meter.h"
#include "generator.h"
#include "interpreter.h"
#include "runtime_services.h"
#include "safety_supervisor.h"

enum
{
    CONFIG_IDLE,
    CONFIG_RESERVED,
    CONFIG_REQUESTED,
    CONFIG_ISOLATING,
    CONFIG_PREPARED,
    CONFIG_DECIDED,
    CONFIG_DONE
};

static struct
{
    uint8_t phase;
    uint8_t commit;
    uint8_t installed;
    uint8_t isolated;
    uint8_t wasRunning;
    uint8_t wasPaused;
    uint8_t update;
    ErrorCode staged;
    ErrorCode result;
    ProgramReconfigureChange install;
    ProgramReconfigureChange rollback;
    void *context;
    void (*control)(uint8_t);
    const uint8_t *bytes;
    uint32_t size;
    uint64_t deadline;
} config;

/* Only a committed CONFIG_IDLE may skip the Runtime poll. All mutations stay
 * under manager.lock and publish before release, including Comm transitions. */
static atomic_uint config_phase_hint;
_Static_assert(sizeof(atomic_uint) == 4 && _Alignof(atomic_uint) >= 4, "bounded config hint");

static void configUnlock(void)
{
    atomic_store_explicit(&config_phase_hint, config.phase, memory_order_release);
    hal_unlock(manager.lock);
}

void program_reconfigure_init(void)
{
    memset(&config, 0, sizeof config);
    atomic_store_explicit(&config_phase_hint, CONFIG_IDLE, memory_order_release);
}

void program_manager_set_reconfigure_control(void (*control)(uint8_t))
{
    config.control = control;
}

uint8_t program_manager_reconfiguring(void)
{
    if (!manager.lock)
    {
        return 0;
    }
    hal_lock(manager.lock);
    uint8_t active = config.phase != CONFIG_IDLE;
    configUnlock();
    return active;
}

ErrorCode program_manager_reconfigure_reserve(void)
{
    if (!manager.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(manager.lock);
    ErrorCode err = ERR_OK;
    if (config.phase || manager.busy || manager.ready || manager.state == PACKAGE_RECEIVING ||
        manager.state == PACKAGE_VERIFYING || health_supervisor_is_stopping())
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    else
    {
        config.phase = CONFIG_RESERVED;
        config.staged = config.result = HAL_BUSY;
        config.installed = config.isolated = config.update = 0;
        manager.busy = 1;
        manager.token++;
    }
    configUnlock();
    if (err == ERR_OK)
    {
        (void)safety_supervisor_loader_invalidate();
    }
    return err;
}

ErrorCode program_manager_reconfigure_cancel(void)
{
    if (!manager.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(manager.lock);
    ErrorCode err = PRG_STATE_NOT_ALLOWED;
    if (config.phase == CONFIG_RESERVED)
    {
        config.phase = CONFIG_IDLE;
        manager.busy = 0;
        err = ERR_OK;
    }
    configUnlock();
    if (err == ERR_OK)
    {
        (void)safety_supervisor_loader_invalidate();
    }
    return err;
}

ErrorCode program_manager_reconfigure_begin(ProgramReconfigureChange install,
                                            ProgramReconfigureChange rollback, void *context)
{
    if (!manager.lock)
    {
        return HAL_INVALID_PARAM;
    }
    if (!install || !rollback)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(manager.lock);
    ErrorCode err = PRG_STATE_NOT_ALLOWED;
    if (config.phase == CONFIG_RESERVED)
    {
        config.install = install;
        config.rollback = rollback;
        config.context = context;
        config.phase = CONFIG_REQUESTED;
        err = ERR_OK;
    }
    configUnlock();
    if (err == ERR_OK)
    {
        scheduler_on_event(0);
    }
    return err;
}

ErrorCode program_manager_reconfigure_poll(void)
{
    if (!manager.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(manager.lock);
    ErrorCode err;
    if (config.phase == CONFIG_PREPARED)
    {
        err = config.staged;
    }
    else
    {
        if (config.phase >= CONFIG_REQUESTED && config.phase < CONFIG_PREPARED)
        {
            err = HAL_BUSY;
        }
        else
        {
            err = PRG_STATE_NOT_ALLOWED;
        }
    }
    configUnlock();
    return err;
}

ErrorCode program_manager_reconfigure_finish(uint8_t commit)
{
    if (!manager.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(manager.lock);
    ErrorCode err = PRG_STATE_NOT_ALLOWED;
    if (config.phase == CONFIG_PREPARED && (!commit || config.staged == ERR_OK))
    {
        config.commit = commit != 0;
        config.phase = CONFIG_DECIDED;
        err = ERR_OK;
    }
    configUnlock();
    if (err == ERR_OK)
    {
        scheduler_on_event(0);
    }
    return err;
}

ErrorCode program_manager_reconfigure_done(void)
{
    if (!manager.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(manager.lock);
    ErrorCode err = HAL_BUSY;
    uint8_t retired = 0;
    if (config.phase == CONFIG_IDLE || config.phase == CONFIG_RESERVED)
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    else if (config.phase == CONFIG_DONE)
    {
        err = config.result;
        config.phase = CONFIG_IDLE;
        retired = 1;
        manager.busy = 0;
    }
    configUnlock();
    if (retired)
    {
        (void)safety_supervisor_loader_invalidate();
    }
    return err;
}

static void prepared(ErrorCode error)
{
    hal_lock(manager.lock);
    config.staged = error;
    config.phase = CONFIG_PREPARED;
    configUnlock();
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    (void)runtime_services_registry_open();
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    (void)runtime_services_publish_open();
#endif
}

ErrorCode program_manager_update_begin(void)
{
    ErrorCode err = program_manager_reconfigure_reserve();
    if (err != ERR_OK)
    {
        return err;
    }
    hal_lock(manager.lock);
    config.update = 1;
    config.phase = CONFIG_REQUESTED;
    configUnlock();
    scheduler_on_event(0);
    return ERR_OK;
}

ErrorCode program_manager_update_poll(void)
{
    if (!manager.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(manager.lock);
    uint8_t update = config.update;
    configUnlock();
    if (update)
    {
        return program_manager_reconfigure_poll();
    }
    else
    {
        return PRG_STATE_NOT_ALLOWED;
    }
}

ErrorCode program_manager_update_end(void)
{
    if (!manager.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(manager.lock);
    uint8_t update = config.update;
    uint8_t phase = config.phase;
    configUnlock();
    if (!update)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (phase == CONFIG_PREPARED)
    {
        ErrorCode err = program_manager_reconfigure_finish(0);
        if (err != ERR_OK)
        {
            return err;
        }
        return HAL_BUSY;
    }
    return program_manager_reconfigure_done();
}

static ErrorCode quiet(void)
{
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
    if (err != ERR_OK)
    {
        return err;
    }
    if (io_access_quiescent() != ERR_OK || device_registry_quiescent() != ERR_OK ||
        meter_quiescent() != ERR_OK || generator_quiescent() != ERR_OK ||
        meter_recorder_quiescent() != ERR_OK)
    {
        return HAL_BUSY;
    }
    return ERR_OK;
}

void program_reconfigure_round(void)
{
    if (atomic_load_explicit(&config_phase_hint, memory_order_acquire) == CONFIG_IDLE)
    {
        return;
    }
    hal_lock(manager.lock);
    uint8_t phase = config.phase;
    configUnlock();
    if (phase == CONFIG_REQUESTED)
    {
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
        (void)runtime_services_registry_close();
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
        (void)runtime_services_publish_close();
#endif
        programIdentityMutating(sbb_ProgramIdentity_Transition_TRANSITION_STARTING);
        config.wasRunning = scheduler_execution_enabled();
        config.wasPaused = scheduler_globally_paused();
        program_runtime_attached(&config.bytes, &config.size);
        scheduler_configuration_hold(1);
        (void)scheduler_stop_all();

        for (unsigned pt = 0; pt < 32; pt++)
        {
            io_access_cancel_pt(pt);
            meter_cancel_pt(pt);
            generator_cancel_pt(pt);
        }
        device_registry_cancel_all();
        meter_capture_cancel();
        meter_recorder_cancel();

        for (unsigned row = 0; row < 16; row++)
        {
            (void)meter_stop((RowId)row);
            (void)generator_stop((RowId)row);
        }
        if (config.control)
        {
            config.control(1);
        }
        ErrorCode err = row_manager_detach_all();
        if (err != ERR_OK)
        {
            prepared(err);
            return;
        }
        config.deadline = hal_time_us() + 500000;
        hal_lock(manager.lock);
        config.phase = CONFIG_ISOLATING;
        configUnlock();
        return;
    }
    if (phase == CONFIG_ISOLATING)
    {
        ErrorCode err = quiet();
        if (err == HAL_BUSY && hal_time_us() < config.deadline)
        {
            return;
        }
        if (err == HAL_BUSY)
        {
            err = ROW_CHANGE_FAILED;
        }
        if (err == ERR_OK && health_supervisor_is_stopping())
        {
            err = SYS_WATCHDOG;
        }
        if (err != ERR_OK)
        {
            prepared(err);
            return;
        }
        config.isolated = 1;
        if (config.update)
        {
            prepared(ERR_OK);
            return;
        }
        err = program_runtime_detach();
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
        if (err == HAL_BUSY)
        {
            return;
        }
#endif
        if (err == ERR_OK)
        {
            config.installed = 1;
            err = config.install(config.context);
        }
        if (err == ERR_OK && config.bytes)
        {
            err = program_runtime_prepare(config.bytes, config.size);
        }
        prepared(err);
        return;
    }
    if (phase != CONFIG_DECIDED)
    {
        return;
    }
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    if (runtime_services_registry_close() != ERR_OK)
    {
        return;
    }
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    if (runtime_services_publish_close() != ERR_OK)
    {
        return;
    }
#endif
    ErrorCode err = ERR_OK;
    if (!config.update && !config.commit && config.installed)
    {
        err = program_runtime_detach();
        if (err == ERR_OK)
        {
            err = config.rollback(config.context);
        }
        if (err == ERR_OK && config.bytes)
        {
            err = program_runtime_prepare(config.bytes, config.size);
        }
    }
    /* Never re-energize after an unconfirmed physical stop or a health shutdown.
     * A rejected topology with confirmed isolation may restore the old program. */
    scheduler_configuration_hold(0);
    if (!config.update && err == ERR_OK && config.isolated && config.wasRunning && config.bytes)
    {
        if (health_supervisor_is_stopping())
        {
            err = SYS_WATCHDOG;
        }
        else if (manager.startGuard)
        {
            err = manager.startGuard();
        }
        if (err == ERR_OK)
        {
            err = scheduler_start_all();
        }
        if (err == ERR_OK && config.wasPaused)
        {
            err = scheduler_pause_all();
        }
    }
    if (config.control)
    {
        config.control(0);
    }
    /* The reservation excludes trial/load; persisted active is this same binding. */
    programIdentityComplete(254u, sbb_ProgramIdentity_Transition_TRANSITION_STABLE);
    hal_lock(manager.lock);
    if (config.update)
    {
        if (config.bytes)
        {
            manager.state = manager.baseState = PACKAGE_STOPPED;
        }
        else
        {
            manager.state = manager.baseState = PACKAGE_EMPTY;
        }
    }
    else if (err != ERR_OK || !config.isolated)
    {
        if (manager.active == 255)
        {
            manager.state = manager.baseState = PACKAGE_EMPTY;
        }
        else
        {
            manager.state = manager.baseState = PACKAGE_STOPPED;
        }
    }
    if (err != ERR_OK)
    {
        config.result = err;
    }
    else
    {
        config.result = config.staged;
    }
    config.phase = CONFIG_DONE;
    configUnlock();
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    (void)runtime_services_registry_open();
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    (void)runtime_services_publish_open();
#endif
}

ErrorCode program_manager_reconfigure_validate_devices(const uint16_t *ids, uint8_t count)
{
    if (!manager.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(manager.lock);
    uint8_t valid = config.phase == CONFIG_RESERVED;
    const uint8_t *bytes = manager.attached;
    uint32_t size = manager.attached_size;
    configUnlock();
    if (!valid)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (count > 32 || (count && !ids))
    {
        return SYS_INVALID_VALUE;
    }
    if (!bytes)
    {
        return ERR_OK;
    }
    uint32_t position;
    return program_package_check_devices(bytes, size, ids, count, &position);
}

uint8_t program_reconfigure_idle_locked(void)
{
    return config.phase == CONFIG_IDLE;
}
