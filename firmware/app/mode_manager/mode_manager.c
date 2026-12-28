/** SYS-01: canonical macchine_a_stati transition table, actual VM snapshots.
 * Do not infer a running program from successful enqueue of a boot command.
 */
#include <stddef.h>
#include <stdatomic.h>
#include "firmware_update.h"
#include "mode_manager.h"
#include "mode_manager_private.h"
#include "program_manager.h"
#include "scheduler.h"
#include "flow_channel.h"
#include "hal_system.h"
#include "safety_supervisor.h"
#include "led_manager.h"
#include "settings.h"
#include "health_supervisor.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "hal_platform_services.h"
#include "system_tables.h"
#include "error_codes.h"
#define MODES 7u
/* Canonical cap.11 table: STANDBY->UPDATING is absent there, despite the
 * broader cap.9 sketch. Firmware update must use a permitted predecessor. */
static const uint8_t allowed[MODES][MODES] = {
    [BOARD_MODE_BOOT] = {[BOARD_MODE_IDLE] = 1,
                         [BOARD_MODE_NORMAL] = 1,
                         [BOARD_MODE_SAFE] = 1,
                         [BOARD_MODE_RECOVERY] = 1},
    [BOARD_MODE_IDLE] = {[BOARD_MODE_NORMAL] = 1, [BOARD_MODE_UPDATING] = 1},
    [BOARD_MODE_NORMAL] = {[BOARD_MODE_STANDBY] = 1,
                           [BOARD_MODE_IDLE] = 1,
                           [BOARD_MODE_SAFE] = 1,
                           [BOARD_MODE_UPDATING] = 1,
                           [BOARD_MODE_BOOT] = 1},
    [BOARD_MODE_STANDBY] = {[BOARD_MODE_NORMAL] = 1, [BOARD_MODE_IDLE] = 1},
    [BOARD_MODE_SAFE] = {[BOARD_MODE_STANDBY] = 1, [BOARD_MODE_IDLE] = 1},
    [BOARD_MODE_UPDATING] = {[BOARD_MODE_BOOT] = 1},
};
static atomic_uint update_event;
static uint8_t update_stop;
static uint8_t update_transition;
static uint8_t firmware_confirmed;

static void firmwareRequested(uint8_t topic, const Event *event)
{
    (void)topic;
    (void)event;
    atomic_store(&update_event, 1);
}

static ErrorCode topology_boot_error;

void mode_manager_set_topology_error(ErrorCode error)
{
    topology_boot_error = error;
}

static HalLock *lock;
static BoardMode current;
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
/* Derived admission only, published while holding the authoritative mode lock.
 * Never expose NORMAL while the corresponding transition is still incomplete. */
static atomic_uint runtime_mode_admitted;
#endif
static uint8_t changing;
static uint8_t publish_pending;
static uint8_t boot_pending;
static uint8_t boot_started;
static uint64_t published_at;
static uint32_t safe_delete_epoch;
static uint8_t crash_count;
static uint8_t normal_tracking;
static uint8_t crash_safe;
static uint8_t safe_exit_waiting;
static uint8_t safe_exit_transition;

static struct
{
    uint32_t id;
    uint32_t epoch;
    FlowChannel channel;
    uint8_t pending;
} safe_exit;

static uint64_t normal_since;
static uint64_t crash_retry_at;
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
static void mode_unlock(void)
{
    atomic_store_explicit(
        &runtime_mode_admitted, current == BOARD_MODE_NORMAL && !changing, memory_order_release);
    hal_unlock(lock);
}
#else
#define mode_unlock() hal_unlock(lock)
#endif
static ErrorCode clearCrashes(void)
{
    uint8_t zero = 0;
    ErrorCode err = settings_write(SETTING_CRASH_COUNT, &zero, 1, LOG_SOURCE_MODE_MANAGER);
    if (err == ERR_OK)
    {
        crash_count = 0;
    }
    return err;
}

/* Comm keeps Safe's run guard closed while Runtime attaches saved code stopped.
 * A durable next-safe flag fences power loss between counter clear and reply. */
static void exitSafeRound(void)
{
    if (!safe_exit.pending)
    {
        return;
    }
    ErrorCode err = program_manager_boot_stopped_poll();
    if (err == HAL_BUSY)
    {
        return;
    }
    uint8_t one = 1;
    uint8_t zero = 0;
    if (err == ERR_OK)
    {
        err = settings_write(SETTING_NEXT_BOOT_SAFE, &one, 1, LOG_SOURCE_MODE_MANAGER);
    }
    if (err == ERR_OK)
    {
        err = clearCrashes();
    }
    if (err == ERR_OK)
    {
        err = mode_manager_request(BOARD_MODE_STANDBY);
    }
    if (err == ERR_OK)
    {
        err = settings_write(SETTING_NEXT_BOOT_SAFE, &zero, 1, LOG_SOURCE_MODE_MANAGER);
    }
    if (err == ERR_OK)
    {
        ProgramExecution execution;
        err = program_manager_execution(&execution);
        if (err == ERR_OK)
        {
            safe_delete_epoch = execution.delete_epoch;
            safe_exit_waiting = 1;
            crash_safe = 0;
        }
    }
    if (err != ERR_OK)
    {
        BoardMode mode = BOARD_MODE_BOOT;
        (void)mode_manager_current(&mode);
        if (mode != BOARD_MODE_SAFE)
        {
            safe_exit_transition = 1;
            ErrorCode rollback = mode_manager_request(BOARD_MODE_SAFE);
            safe_exit_transition = 0;
            if (rollback != ERR_OK)
            {
                (void)health_supervisor_force_restart(rollback, PART_COMM);
            }
        }
    }
    safe_exit.pending = 0;
    (void)safety_supervisor_loader_invalidate();
    if (safe_exit.epoch == flow_channel_epoch())
    {
        (void)flow_channel_reply_result(safe_exit.channel, safe_exit.id, err, 0);
    }
}

static void exitSafe(FlowChannel channel, const sbb_Frame *request)
{
    BoardMode mode;
    ErrorCode err = mode_manager_current(&mode);
    if (err == ERR_OK && (mode != BOARD_MODE_SAFE || !request->body.exit_safe_mode.confirm ||
                          health_supervisor_is_stopping() || safe_exit.pending))
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    if (err == ERR_OK)
    {
        err = program_manager_boot_stopped();
    }
    if (err == ERR_OK)
    {
        safe_exit.id = request->request_id;
        safe_exit.epoch = flow_channel_epoch();
        safe_exit.channel = channel;
        safe_exit.pending = 1;
        (void)safety_supervisor_loader_invalidate();
        exitSafeRound();
    }
    else
    {
        (void)flow_channel_reply_result(channel, request->request_id, err, 0);
    }
}

/* Startup owns persistence here; crash-time health code writes RTC only. */
static ErrorCode countBootCrash(void)
{
    ErrorCode err = settings_read_state(SETTING_CRASH_COUNT);
    if (err != ERR_OK)
    {
        return err;
    }
    uint16_t size = 0;
    err = settings_read(SETTING_CRASH_COUNT, &crash_count, 1, &size);
    if (err != ERR_OK)
    {
        return err;
    }
    ResetReason reason;
    err = hal_reset_reason(&reason);
    if (err != ERR_OK)
    {
        return err;
    }
    HealthResetCause capsule;
    uint8_t retained = health_supervisor_peek_reset(&capsule) == ERR_OK;
    uint8_t crash =
        reason == RESET_WATCHDOG || reason == RESET_CRASH || (reason == RESET_COMMAND && retained);
    if (crash)
    {
        uint8_t next;
        if (crash_count == 255)
        {
            next = 255;
        }
        else
        {
            next = (uint8_t)(crash_count + 1);
        }
        err = settings_write(SETTING_CRASH_COUNT, &next, 1, LOG_SOURCE_MODE_MANAGER);
        if (err != ERR_OK)
        {
            return err;
        }
        crash_count = next;
        if (retained)
        {
            diagnostics_log(LOG_ERROR,
                            LOG_SOURCE_MODE_MANAGER,
                            capsule.cause,
                            capsule.part,
                            capsule.cleanup_error);
        }
    }
    /* Consume once after a successful durable increment (or a clean boot).
     * A direct watchdog/panic with no capsule still counts via reset reason. */
    if (retained)
    {
        return health_supervisor_clear_reset();
    }
    return ERR_OK;
}

static ErrorCode startAllowed(void)
{
    if (health_supervisor_is_stopping() || firmware_update_active() || safe_exit.pending)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    BoardMode mode;
    ErrorCode err = mode_manager_current(&mode);
    if (err != ERR_OK)
    {
        return err;
    }
    if (mode == BOARD_MODE_NORMAL || mode == BOARD_MODE_IDLE || mode == BOARD_MODE_STANDBY)
    {
        return ERR_OK;
    }
    else
    {
        return PRG_STATE_NOT_ALLOWED;
    }
}

static uint8_t may_run(void)
{
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    return !health_supervisor_is_stopping() && !firmware_update_active() &&
           atomic_load_explicit(&runtime_mode_admitted, memory_order_acquire);
#else
    BoardMode mode;
    return !health_supervisor_is_stopping() && !firmware_update_active() &&
           mode_manager_current(&mode) == ERR_OK && mode == BOARD_MODE_NORMAL;
#endif
}

/* Same mutation context as requestAllowed, without constructing a Frame. */
static ErrorCode loaderContextAllowed(void)
{
    if (program_manager_reconfiguring() || firmware_update_active() || safe_exit.pending ||
        health_supervisor_is_stopping())
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    BoardMode mode;
    ErrorCode error = mode_manager_current(&mode);
    if (error == ERR_OK &&
        (mode == BOARD_MODE_RECOVERY || mode == BOARD_MODE_UPDATING || mode == BOARD_MODE_BOOT))
    {
        error = PRG_STATE_NOT_ALLOWED;
    }
    return error;
}

static ErrorCode requestAllowed(const sbb_Frame *request)
{
    if (program_manager_reconfiguring() || firmware_update_active() || safe_exit.pending)
    {
        switch (request->which_body)
        {
            case sbb_Frame_hello_tag:
            case sbb_Frame_ping_tag:
            case sbb_Frame_status_tag:
            case sbb_Frame_read_program_identity_tag:
            case sbb_Frame_read_loader_safety_tag:
            case sbb_Frame_boards_tag:
            case sbb_Frame_topology_diff_tag:
            case sbb_Frame_read_rows_tag:
            case sbb_Frame_read_setting_tag:
            case sbb_Frame_read_black_box_tag:
                break;
            case sbb_Frame_radio_control_tag:
                if (request->body.radio_control.action != sbb_RadioControl_Action_STATUS &&
                    request->body.radio_control.action != sbb_RadioControl_Action_STOP)
                {
                    return PRG_STATE_NOT_ALLOWED;
                }
                break;
            case sbb_Frame_firmware_chunk_tag:
            case sbb_Frame_firmware_end_tag:
                if (!firmware_update_active())
                {
                    return PRG_STATE_NOT_ALLOWED;
                }
                break;
            case sbb_Frame_topology_transfer_tag:
                if (request->body.topology_transfer.action != sbb_TopologyTransfer_Action_STATUS)
                {
                    return PRG_STATE_NOT_ALLOWED;
                }
                break;
            default:
                return PRG_STATE_NOT_ALLOWED;
        }
    }

    BoardMode mode;
    ErrorCode err = mode_manager_current(&mode);
    if (err != ERR_OK)
    {
        return err;
    }
    if (mode != BOARD_MODE_RECOVERY && !health_supervisor_is_stopping())
    {
        return ERR_OK;
    }
    switch (request->which_body)
    {
        case sbb_Frame_hello_tag:
        case sbb_Frame_ping_tag:
        case sbb_Frame_status_tag:
        case sbb_Frame_read_program_identity_tag:
        case sbb_Frame_read_loader_safety_tag:
        case sbb_Frame_boards_tag:
        case sbb_Frame_topology_diff_tag:
        case sbb_Frame_subscribe_tag:
        case sbb_Frame_read_setting_tag:
        case sbb_Frame_set_log_levels_tag:
        case sbb_Frame_read_black_box_tag:
        case sbb_Frame_restart_tag:
            return ERR_OK;
        case sbb_Frame_radio_control_tag:
            if (request->body.radio_control.action == sbb_RadioControl_Action_STATUS ||
                request->body.radio_control.action == sbb_RadioControl_Action_STOP ||
                (!health_supervisor_is_stopping() &&
                 request->body.radio_control.action == sbb_RadioControl_Action_REVOKE))
            {
                return ERR_OK;
            }
            else
            {
                return PRG_STATE_NOT_ALLOWED;
            }
        case sbb_Frame_write_setting_tag:
            if (request->body.write_setting.key == SETTING_VPORT_SOURCE ||
                request->body.write_setting.key == SETTING_USER_CURRENT_LIMIT_MA)
            {
                return PRG_STATE_NOT_ALLOWED;
            }
            else
            {
                return ERR_OK;
            }
        default:
            return PRG_STATE_NOT_ALLOWED;
    }
}

ErrorCode mode_manager_init(void)
{
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    atomic_init(&runtime_mode_admitted, 0);
#endif
    atomic_store(&update_event, 0);
    update_stop = update_transition = firmware_confirmed = 0;
    safe_exit.pending = safe_exit_waiting = safe_exit_transition = 0;
    topology_boot_error = ERR_OK;
    lock = NULL;
    current = BOARD_MODE_BOOT;
    changing = boot_pending = boot_started = 0;
    publish_pending = 1;
    published_at = 0;
    safe_delete_epoch = 0;
    crash_count = normal_tracking = crash_safe = 0;
    normal_since = crash_retry_at = 0;
    ErrorCode err = hal_lock_create(&lock);
    if (err == ERR_OK)
    {
        err = mode_manager_hardware_init();
    }
    if (err == ERR_OK)
    {
        program_manager_set_start_guard(startAllowed);
        program_manager_set_loader_context_guard(loaderContextAllowed);
        scheduler_set_run_guard(may_run);
        flow_channel_set_request_guard(requestAllowed);
        err = led_manager_show_mode(BOARD_MODE_BOOT, 0);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_exit_safe_mode_tag, exitSafe);
    }
    uint8_t subscriber;
    if (err == ERR_OK)
    {
        err = internal_bus_add_subscriber(
            LOG_SOURCE_MODE_MANAGER, SUBSCRIBER_SYSTEM_ACTION, firmwareRequested, &subscriber);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_subscribe(TOPIC_FIRMWARE_UPDATE_REQUEST, subscriber, NULL);
    }
    return err;
}

ErrorCode mode_manager_current(BoardMode *mode)
{
    if (!mode || !lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(lock);
    *mode = current;
    mode_unlock();
    return ERR_OK;
}

static ErrorCode publish(void)
{
    BoardMode mode = BOARD_MODE_BOOT;
    (void)mode_manager_current(&mode);
    uint32_t value = (uint32_t)mode;
    ErrorCode err =
        internal_bus_publish(TOPIC_BOARD_MODE, LOG_SOURCE_MODE_MANAGER, (const uint8_t *)&value, 4);
    hal_lock(lock);
    publish_pending = err != ERR_OK;
    if (err == ERR_OK)
    {
        published_at = hal_time_us();
    }
    mode_unlock();
    return err;
}

ErrorCode mode_manager_request(BoardMode mode)
{
    if ((unsigned)mode >= MODES || !lock)
    {
        return SYS_INVALID_VALUE;
    }
    /* Snapshot before the mode lock: Start's guard takes mode from inside
     * the program-manager lock, so never reverse that lock order here. */
    ProgramExecution execution;
    ErrorCode err = program_manager_execution(&execution);
    if (err != ERR_OK)
    {
        return err;
    }
    uint8_t updating =
        update_transition && mode == BOARD_MODE_UPDATING && program_manager_update_poll() == ERR_OK;
    hal_lock(lock);
    BoardMode previous = current;
    uint8_t updateEdge =
        update_transition &&
        ((updating && (previous == BOARD_MODE_STANDBY || previous == BOARD_MODE_SAFE)) ||
         (previous == BOARD_MODE_UPDATING &&
          (mode == BOARD_MODE_IDLE || mode == BOARD_MODE_STANDBY)));
    uint8_t safeRollback =
        safe_exit_transition && previous == BOARD_MODE_STANDBY && mode == BOARD_MODE_SAFE;
    if (changing || (!allowed[previous][mode] && !updateEdge && !safeRollback))
    {
        mode_unlock();
        if (changing)
        {
            return HAL_BUSY;
        }
        else
        {
            return PRG_STATE_NOT_ALLOWED;
        }
    }
    if ((mode == BOARD_MODE_NORMAL && !execution.executing) ||
        (mode != BOARD_MODE_NORMAL && (execution.executing || (execution.busy && !updating))) ||
        ((mode == BOARD_MODE_IDLE || mode == BOARD_MODE_RECOVERY || mode == BOARD_MODE_UPDATING) &&
         execution.loaded && !updating))
    {
        mode_unlock();
        return HAL_BUSY;
    }
    changing = 1;
    mode_unlock();
    err = led_manager_show_mode(mode, 0);
    if (err != ERR_OK)
    {
        hal_lock(lock);
        changing = 0;
        mode_unlock();
        return err;
    }
    hal_lock(lock);
    current = mode;
    if (previous == BOARD_MODE_BOOT || previous == BOARD_MODE_RECOVERY ||
        previous == BOARD_MODE_UPDATING || mode == BOARD_MODE_RECOVERY ||
        mode == BOARD_MODE_UPDATING)
    {
        (void)safety_supervisor_loader_invalidate();
    }
    if (mode != BOARD_MODE_STANDBY)
    {
        safe_exit_waiting = 0;
    }
    publish_pending = 1;
    normal_tracking = mode == BOARD_MODE_NORMAL;
    normal_since = hal_time_us();
    if (mode == BOARD_MODE_SAFE)
    {
        safe_delete_epoch = execution.delete_epoch;
    }
    mode_unlock();
    diagnostics_log(LOG_INFO, LOG_SOURCE_MODE_MANAGER, 0xf002, previous, mode);
    (void)publish();
    hal_lock(lock);
    changing = 0;
    mode_unlock();
    return ERR_OK;
}

static ErrorCode boot(uint8_t saved)
{
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
    BoardMode mode = BOARD_MODE_BOOT;
    (void)mode_manager_current(&mode);
    if (mode != BOARD_MODE_BOOT || boot_started)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    boot_started = 1;
    ErrorCode crashError = countBootCrash();
    if (crashError != ERR_OK)
    {
        diagnostics_log(LOG_ERROR, LOG_SOURCE_MODE_MANAGER, crashError, SETTING_CRASH_COUNT, 0);
    }
    uint8_t failed = 0;
    ErrorCode hardware = mode_manager_hardware_check(&failed);
    if (hardware != ERR_OK)
    {
        (void)hal_safety_output_inhibit();
        (void)safety_supervisor_startup_fault();
        diagnostics_log(LOG_ERROR, LOG_SOURCE_MODE_MANAGER, SYS_HARDWARE_CHECK, failed, hardware);
        return mode_manager_request(BOARD_MODE_RECOVERY);
    }
    uint8_t safe = 0;
    uint16_t size = 0;
    ErrorCode err = settings_read(SETTING_NEXT_BOOT_SAFE, &safe, 1, &size);
    if (err != ERR_OK)
    {
        return err;
    }
    if (topology_boot_error != ERR_OK)
    {
        diagnostics_log(LOG_ERROR, LOG_SOURCE_MODE_MANAGER, topology_boot_error, 21, 0);
        return mode_manager_request(BOARD_MODE_SAFE);
    }
    if (crash_count >= 3 || crashError != ERR_OK)
    {
        crash_safe = 1;
        diagnostics_log(
            LOG_ERROR, LOG_SOURCE_MODE_MANAGER, SYS_REPEATED_CRASHES, crash_count, crashError);
        return mode_manager_request(BOARD_MODE_SAFE);
    }
    if (safe)
    {
        uint8_t clear = 0;
        ErrorCode persisted =
            settings_write(SETTING_NEXT_BOOT_SAFE, &clear, 1, LOG_SOURCE_MODE_MANAGER);
        if (persisted != ERR_OK)
        {
            diagnostics_log(
                LOG_ERROR, LOG_SOURCE_MODE_MANAGER, persisted, SETTING_NEXT_BOOT_SAFE, 0);
        }
        return mode_manager_request(BOARD_MODE_SAFE);
    }
    if (saved)
    {
        err = program_manager_boot();
        if (err != ERR_OK)
        {
            diagnostics_log(LOG_ERROR, LOG_SOURCE_MODE_MANAGER, err, 0, 0);
            return mode_manager_request(BOARD_MODE_SAFE);
        }
    }
    ProgramExecution execution;
    err = program_manager_execution(&execution);
    if (err != ERR_OK)
    {
        return err;
    }
    if (execution.busy)
    {
        boot_pending = 1;
        return ERR_OK;
    }
    BoardMode selectedMode;
    if (execution.executing)
    {
        selectedMode = BOARD_MODE_NORMAL;
    }
    else
    {
        selectedMode = BOARD_MODE_IDLE;
    }
    return mode_manager_request(selectedMode);
}

ErrorCode mode_manager_boot(void)
{
    return boot(1);
}

ErrorCode mode_manager_boot_local(void)
{
    return boot(0);
}

/* FW-01: topic action only signals; Comm owns this asynchronous handshake.
 * Update-specific entry/abort edges retain an attached stopped package. */
static void firmwareRound(void)
{
    if (atomic_exchange(&update_event, 0) && firmware_update_waiting_stop() && !update_stop)
    {
        BoardMode mode = BOARD_MODE_BOOT;
        (void)mode_manager_current(&mode);
        ErrorCode err;
        if (mode == BOARD_MODE_IDLE || mode == BOARD_MODE_NORMAL || mode == BOARD_MODE_STANDBY ||
            mode == BOARD_MODE_SAFE)
        {
            err = program_manager_update_begin();
        }
        else
        {
            err = PRG_STATE_NOT_ALLOWED;
        }
        if (err == ERR_OK)
        {
            update_stop = 1;
        }
        else
        {
            firmware_update_stopped(err);
        }
    }
    if (update_stop == 1)
    {
        ErrorCode err = program_manager_update_poll();
        if (err != HAL_BUSY)
        {
            if (err == ERR_OK && firmware_update_waiting_stop())
            {
                update_transition = 1;
                err = mode_manager_request(BOARD_MODE_UPDATING);
                update_transition = 0;
                if (err == HAL_BUSY)
                {
                    return;
                }
            }
            firmware_update_stopped(err);
            update_stop = 2;
        }
    }
    if (firmware_update_releasing())
    {
        if (update_stop)
        {
            ErrorCode err = program_manager_update_end();
            if (err == HAL_BUSY)
            {
                return;
            }
            update_stop = 0;
        }
        BoardMode mode = BOARD_MODE_BOOT;
        (void)mode_manager_current(&mode);
        if (mode == BOARD_MODE_UPDATING)
        {
            ProgramExecution execution;
            if (program_manager_execution(&execution) != ERR_OK)
            {
                return;
            }
            update_transition = 1;
            BoardMode selectedMode2;
            if (execution.loaded)
            {
                selectedMode2 = BOARD_MODE_STANDBY;
            }
            else
            {
                selectedMode2 = BOARD_MODE_IDLE;
            }
            ErrorCode err = mode_manager_request(selectedMode2);
            update_transition = 0;
            if (err != ERR_OK)
            {
                return;
            }
        }
        firmware_update_released();
    }
}

ErrorCode mode_manager_round(void)
{
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
    firmwareRound();
    exitSafeRound();
    ProgramExecution execution;
    ErrorCode err = program_manager_execution(&execution);
    if (err != ERR_OK)
    {
        return err;
    }
    BoardMode mode = BOARD_MODE_BOOT;
    (void)mode_manager_current(&mode);
    if (mode == BOARD_MODE_BOOT && boot_pending && !execution.busy)
    {
        BoardMode selectedMode3;
        if (execution.executing)
        {
            selectedMode3 = BOARD_MODE_NORMAL;
        }
        else
        {
            if (execution.loaded)
            {
                selectedMode3 = BOARD_MODE_SAFE;
            }
            else
            {
                selectedMode3 = BOARD_MODE_IDLE;
            }
        }
        err = mode_manager_request(selectedMode3);
        if (err == ERR_OK)
        {
            boot_pending = 0;
        }
    }
    else if (mode == BOARD_MODE_IDLE || mode == BOARD_MODE_NORMAL || mode == BOARD_MODE_STANDBY)
    {
        uint8_t waiting = mode == BOARD_MODE_STANDBY && safe_exit_waiting &&
                          execution.delete_epoch == safe_delete_epoch;
        BoardMode target;
        if (execution.executing)
        {
            target = BOARD_MODE_NORMAL;
        }
        else
        {
            if (execution.loaded || waiting)
            {
                target = BOARD_MODE_STANDBY;
            }
            else
            {
                target = BOARD_MODE_IDLE;
            }
        }
        if (target != mode && (target == BOARD_MODE_NORMAL || !execution.busy))
        {
            err = mode_manager_request(target);
        }
    }
    else if (mode == BOARD_MODE_SAFE && !crash_safe && !execution.loaded &&
             execution.state == PACKAGE_EMPTY && !execution.busy &&
             execution.delete_epoch != safe_delete_epoch)
    {
        /* Only an explicit completed Delete can cause this transition. */
        err = mode_manager_request(BOARD_MODE_IDLE);
    }
    mode_manager_current(&mode);
    if (!firmware_confirmed && !health_supervisor_is_stopping() &&
        (mode == BOARD_MODE_IDLE || mode == BOARD_MODE_NORMAL || mode == BOARD_MODE_STANDBY ||
         mode == BOARD_MODE_SAFE))
    {
        ErrorCode confirmed = firmware_update_confirm();
        if (confirmed != HAL_BUSY)
        {
            firmware_confirmed = 1;
            if (confirmed != ERR_OK)
            {
                diagnostics_log(LOG_ERROR, LOG_SOURCE_MODE_MANAGER, confirmed, 0, 0);
            }
        }
    }
    uint64_t now = hal_time_us();
    if (mode == BOARD_MODE_NORMAL && normal_tracking && crash_count &&
        now - normal_since >= 60000000 && now >= crash_retry_at)
    {
        ErrorCode cleared = clearCrashes();
        if (cleared != ERR_OK)
        {
            crash_retry_at = now + 1000000;
            diagnostics_log(LOG_ERROR, LOG_SOURCE_MODE_MANAGER, cleared, SETTING_CRASH_COUNT, 0);
            if (err == ERR_OK)
            {
                err = cleared;
            }
        }
    }
    hal_lock(lock);
    uint8_t due = publish_pending || hal_time_us() - published_at >= 1000000;
    mode_unlock();
    if (due)
    {
        (void)publish();
    }
    return err;
}
