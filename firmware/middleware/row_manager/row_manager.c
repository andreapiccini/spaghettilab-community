/** Hi-Z -> settle -> target -> settle -> actual readback. Backlog: ROW-02.
 * Runtime owns all transitions. Publisher callbacks only latch atomic masks;
 * readers in other contexts copy RowStatus while holding the module lock.
 */
#include "row_adc.h"
#include <stdatomic.h>
#include <math.h>
#include "hal_storage.h"
#include "settings.h"
#include <string.h>
#include "row_manager.h"
#include "safety_supervisor.h"
#include "hal_platform_services.h"
#include "hal_pin.h"
#include "hal_pulse.h"
#include "hal_analog.h"
#include "internal_bus.h"
#include "power.h"
#include "system_tables.h"
#include "error_codes.h"
#include "diagnostics.h"

typedef enum
{
    IDLE,
    SEND_OFF,
    WAIT_OFF,
    SETTLE_OFF,
    SEND_TARGET,
    WAIT_TARGET,
    SETTLE_TARGET,
    SEND_MATRIX_OFF,
    WAIT_MATRIX_OFF,
    SEND_MATRIX_ON,
    WAIT_MATRIX_ON,
    SEND_READ,
    WAIT_READ,
    VERIFY,
    NOTIFY
} Stage;

typedef struct
{
    Stage stage;
    uint16_t operation;
    uint16_t caller;
    uint64_t deadline;
    GateState actual;
    ErrorCode error;
    uint8_t cancel;
    uint8_t locked;
    uint8_t retry;
    uint8_t event;
    uint8_t readValid;
    uint8_t matrixOff;
} Change;

typedef enum
{
    VP_IDLE,
    VP_OFF_DELAY,
    VP_SELECT_DELAY,
    VP_VERIFY,
    VP_COMMIT,
    VP_COMMITTING
} VportStage;

static struct
{
    HalLock *lock;
    HalQueue *queue;
    HalQueue *local;
    RowStatus rows[16];
    Change changes[16];
    float volts[16];
    uint64_t voltageAt[16];
    uint16_t barrier;
    uint16_t sequence;
    uint16_t lastCaller[16];
    ErrorCode detach_error;
    uint8_t hal_fault_latched;
    RowMode savedModes[16];
    OwnerId savedOwners[16];
    uint16_t restorePending;
    uint32_t recoverySeen;
    uint32_t recheckSeen;

    struct
    {
        uint8_t stage;
        uint8_t source;
        uint8_t flow;
        ErrorCode result;
    } setting;

    struct
    {
        VportStage stage;
        VportSource source;
        VportSource requested;
        uint8_t enable;
        uint32_t generation;
        uint64_t deadline;
        uint64_t enabledAt;
        ErrorCode error;
    } vport;
} rm;
#if defined(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT) && SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT
/* Only Runtime recovery_round owns this cache; init precedes all contexts. */
static uint32_t recoveryDoneEpoch;
#endif
#if defined(SBB_EXPERIMENT_ROW_RUNTIME_PENDING_HINT) && SBB_EXPERIMENT_ROW_RUNTIME_PENDING_HINT
enum
{
    ROW_SETTING_PENDING = 1u,
    ROW_PHYSICAL_PENDING = 2u
};

static atomic_uint row_runtime_pending;
_Static_assert(sizeof(row_runtime_pending) == sizeof(uint32_t), "Bounded private Runtime row hint");
#endif
/* Original result/precedence; caller owns rm.lock. */
static inline ErrorCode detachStatusLocked(void)
{
    if (rm.barrier || rm.vport.stage != VP_IDLE)
    {
        return HAL_BUSY;
    }

    return rm.detach_error;
}
#if defined(SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT) && SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT
static atomic_uint runtime_admission = ATOMIC_VAR_INIT(HAL_INVALID_PARAM);
_Static_assert(sizeof(atomic_uint) == sizeof(uint32_t) && _Alignof(atomic_uint) >= 4,
               "Admission snapshot requires aligned32bit loads/stores");

static inline void admissionBusy(void)
{
    atomic_store_explicit(&runtime_admission, HAL_BUSY, memory_order_release);
}
#endif
#if defined(SBB_EXPERIMENT_R2_VPORT_COMM_HINT) && SBB_EXPERIMENT_R2_VPORT_COMM_HINT
static atomic_uint comm_commit_pending;
#endif
/* Every existing unlock publishes the same composite result while its fields
 * are protected. Covers Runtime writers, Comm commit and future locked paths.
 * Readers can conservatively retain BUSY until the actual transition finishes. */
#if defined(SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT) && SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT
static inline void row_unlock(void)
{
#if defined(SBB_EXPERIMENT_ROW_RUNTIME_PENDING_HINT) && SBB_EXPERIMENT_ROW_RUNTIME_PENDING_HINT
    /* Hint only: never substitutes a physical/safety check. All publishers
     * own rm.lock; release precedes Give and every existing Runtime wake. */
    uint32_t pending;
    if ((rm.setting.stage == 1 || rm.setting.stage == 2))
    {
        pending = ROW_SETTING_PENDING;
    }
    else
    {
        pending = 0;
    }
    if (rm.vport.stage != VP_IDLE)
    {
        pending |= ROW_PHYSICAL_PENDING;
    }

    for (unsigned row = 0; !(pending & ROW_PHYSICAL_PENDING) && row < 16; ++row)
    {
        if (rm.changes[row].stage != IDLE || rm.changes[row].event)
        {
            pending |= ROW_PHYSICAL_PENDING;
        }
    }
    atomic_store_explicit(&row_runtime_pending, pending, memory_order_release);
#endif
    atomic_store_explicit(&runtime_admission, detachStatusLocked(), memory_order_release);
#if defined(SBB_EXPERIMENT_R2_VPORT_COMM_HINT) && SBB_EXPERIMENT_R2_VPORT_COMM_HINT
    atomic_store_explicit(&comm_commit_pending, rm.vport.stage == VP_COMMIT, memory_order_release);
#endif
    hal_unlock(rm.lock);
}
#else
#define row_unlock() hal_unlock(rm.lock)
#endif
static void wakeRuntime(void)
{
    if (rm.queue)
    {
        const HalCompletion event = {HAL_OPERATION_WAKE, ERR_OK, 0};
        (void)hal_queue_send(rm.queue, &event);
    }
}

static atomic_uint fault_rows;

static void fault(uint8_t topic, const Event *event)
{
    (void)topic;
    if (event->len >= 4)
    {
        atomic_fetch_or(&fault_rows, (unsigned)(event->data[2] | (event->data[3] << 8)));
    }
    wakeRuntime();
}

static atomic_uint source_changed;
static void settingVportRound(void);

static ErrorCode settingVportBegin(const uint8_t *value, uint16_t len)
{
    if (len != 1 || value[0] > 1 || !rm.lock)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(rm.lock);
    ErrorCode err;
    if (rm.setting.stage || rm.barrier || rm.vport.stage != VP_IDLE)
    {
        err = HAL_BUSY;
    }
    else
    {
        err = ERR_OK;
    }
    if (err == ERR_OK)
    {
        rm.setting.stage = 1;
        rm.setting.source = value[0];
        rm.setting.flow = 1;
        rm.setting.result = HAL_BUSY;
    }
    row_unlock();
    if (err == ERR_OK)
    {
        wakeRuntime();
    }
    return err;
}

static ErrorCode settingVportPoll(void)
{
    hal_lock(rm.lock);
    ErrorCode err;
    if (rm.setting.stage == 3)
    {
        err = rm.setting.result;
    }
    else
    {
        err = HAL_BUSY;
    }
    if (rm.setting.stage == 3)
    {
        rm.setting.stage = 0;
    }
    row_unlock();
    return err;
}

static void settingsChanged(uint8_t local, const Event *event)
{
    (void)local;
    if (event->len == 4 && event->data[0] == SETTING_VPORT_SOURCE && !event->data[1])
    {
        atomic_store(&source_changed, 1);
    }
    wakeRuntime();
}

ErrorCode row_manager_init(void)
{
#if defined(SBB_EXPERIMENT_ROW_RUNTIME_PENDING_HINT) && SBB_EXPERIMENT_ROW_RUNTIME_PENDING_HINT
    atomic_store_explicit(&row_runtime_pending, 0, memory_order_relaxed);
#endif
#if defined(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT) && SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT
    recoveryDoneEpoch = 0;
#endif
#if defined(SBB_EXPERIMENT_R2_VPORT_COMM_HINT) && SBB_EXPERIMENT_R2_VPORT_COMM_HINT
    atomic_store_explicit(&comm_commit_pending, 0, memory_order_relaxed);
#endif
#if defined(SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT) && SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT
    admissionBusy(); /* Startup only; no consumers until init is complete. */
#endif
    memset(&rm, 0, sizeof rm);
    atomic_store(&fault_rows, 0);
    atomic_store(&source_changed, 0);
    ErrorCode err = hal_lock_create(&rm.lock);
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    if (err == ERR_OK)
    {
        (void)hal_row_lock_trace_watch(
            rm.lock); /* Startup-only diagnostic; never changes init result. */
    }
#endif
    if (err == ERR_OK)
    {
        err = hal_queue_create(32, sizeof(HalCompletion), &rm.local);
    }
    uint8_t sub;
    if (err == ERR_OK)
    {
        err = internal_bus_add_subscriber(
            LOG_SOURCE_ROW_MANAGER, SUBSCRIBER_SYSTEM_ACTION, fault, &sub);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_subscribe(TOPIC_SAFETY_FAULT, sub, NULL);
    }
    /* Fault and settings callbacks use separate subscribers. */
    if (err == ERR_OK)
    {
        err = internal_bus_add_subscriber(
            LOG_SOURCE_ROW_MANAGER, SUBSCRIBER_SYSTEM_ACTION, settingsChanged, &sub);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_subscribe(TOPIC_SETTINGS_CHANGED, sub, NULL);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_subscribe(TOPIC_SAFETY_STATE, sub, NULL);
    }
    if (err == ERR_OK)
    {
        err = settings_register_apply(SETTING_VPORT_SOURCE, settingVportBegin, settingVportPoll);
    }
    if (err != ERR_OK)
    {
        return err;
    }
    uint8_t source = 0;
    uint16_t length = 0;
    if (settings_read(0x10, &source, 1, &length) != ERR_OK || length != 1 || source > VPORT_5V)
    {
        source = VPORT_3V3;
    }
    rm.vport.source = (VportSource)source;
    err = hal_signal_write(SIGNAL_VPORT_EN, 0);
    if (err == ERR_OK)
    {
        err = hal_signal_write(SIGNAL_VPORT_SEL, source);
    }
    if (err != ERR_OK)
    {
        return err;
    }
    /* External expanders may retain old latches across an MCU reset. */
    return row_manager_detach_all();
}

ErrorCode row_manager_set_queue(HalQueue *queue)
{
    if (!queue || !rm.lock)
    {
        return HAL_INVALID_PARAM;
    }
    rm.queue = queue;
    return ERR_OK;
}

ErrorCode row_manager_row_state(RowId row, RowStatus *out)
{
    if (row >= 16)
    {
        return ROW_UNKNOWN;
    }
    if (!out || !rm.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(rm.lock);
    *out = rm.rows[row];
    row_unlock();
    return ERR_OK;
}

ErrorCode row_manager_mode_supported(RowMode mode)
{
    if ((unsigned)mode > ROW_MODE_NET)
    {
        return ROW_FORBIDDEN;
    }
    if (mode == ROW_MODE_NET)
    {
        MatrixPresence presence;
        ErrorCode err = hal_matrix_presence(&presence);
        if (err != ERR_OK)
        {
            return err;
        }
        if (presence != MATRIX_PRESENT)
        {
            return HAL_NOT_SUPPORTED;
        }
    }
    return ERR_OK;
}

ErrorCode row_manager_configure_row(RowId row, RowMode mode, OwnerId who, uint16_t operation)
{
    if (row >= 16)
    {
        return ROW_UNKNOWN;
    }
    if ((unsigned)mode > ROW_MODE_NET)
    {
        return ROW_FORBIDDEN;
    }
    if (!rm.lock || (operation && !rm.queue))
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode supported = row_manager_mode_supported(mode);
    if (supported != ERR_OK)
    {
        return supported;
    }
    hal_lock(rm.lock);
    Change *c = &rm.changes[row];
    RowStatus *s = &rm.rows[row];
    ErrorCode err;
    if (s->state == ROW_STATE_LOCKED)
    {
        err = ROW_LOCKED;
    }
    else
    {
        if (rm.barrier || rm.vport.stage != VP_IDLE || c->stage != IDLE)
        {
            err = HAL_BUSY;
        }
        else
        {
            if (s->net &&
                (mode == ROW_MODE_POWER || mode == ROW_MODE_GROUND || mode == ROW_MODE_OUTPUT))
            {
                err = ROW_FORBIDDEN;
            }
            else
            {
                err = safety_supervisor_allow_change(row, mode);
            }
        }
    }
    if (err == ERR_OK)
    {
        err = hal_pulse_cancel(row, 0);
    }
    if (err == ERR_OK)
    {
        err = hal_pin_mode(row, PIN_INPUT);
    }
    if (err == ERR_OK)
    {
        *c = (Change){.stage = SEND_OFF, .caller = operation};
        rm.lastCaller[row] = 0;
        if (mode != ROW_MODE_FREE)
        {
            (void)safety_supervisor_note_row(row, 1);
        }
        rm.voltageAt[row] = 0;
        s->requested = mode;
        s->owner = who;
        s->state = ROW_STATE_CHANGING;
        s->last_error = ERR_OK;
    }
    row_unlock();
    return err;
}

static ErrorCode detachRows(uint16_t mask, uint8_t preserve)
{
    if (!rm.lock)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT) && SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT
    admissionBusy(); /* Publish refusal before a new detach is observable. */
#endif
    hal_lock(rm.lock);

    for (unsigned row = 0; row < 16; row++)
    {
        if (mask & (1u << row))
        {
            rm.voltageAt[row] = 0;
        }
    }
    if (!preserve)
    {
        rm.restorePending &= (uint16_t)~mask;

        for (unsigned row = 0; row < 16; ++row)
        {
            if (mask & (1u << row))
            {
                rm.savedModes[row] = ROW_MODE_FREE;
                rm.savedOwners[row] = 0;
            }
        }
    }
    if (!rm.barrier)
    {
        rm.detach_error = ERR_OK;
    }
    if (mask && rm.vport.stage != VP_IDLE)
    {
        (void)safety_supervisor_vport(0);
        ++rm.vport.generation;
        rm.vport.stage = VP_IDLE;
        rm.vport.error = ROW_CHANGE_FAILED;
    }

    for (unsigned row = 0; row < 16; ++row)
    {
        if (mask & (1u << row))
        {
            Change *c = &rm.changes[row];
            RowStatus *s = &rm.rows[row];
            /* An existing barrier is idempotent and must not restart its writes. */
            if (rm.barrier & (1u << row))
            {
                continue;
            }
            rm.barrier |= (uint16_t)(1u << row);
            (void)hal_pulse_cancel((RowId)row, 0);
            ErrorCode err = hal_pin_mode(row, PIN_INPUT);
            if (err != ERR_OK)
            {
                c->error = err;
            }
            c->cancel = 1;
            s->requested = ROW_MODE_FREE;
            if (c->caller)
            {
                c->error = ROW_CHANGE_FAILED;
            }
            if (!c->operation)
            {
                c->stage = SEND_OFF;
            }
            if (c->locked)
            {
                s->state = ROW_STATE_LOCKED;
            }
            else
            {
                s->state = ROW_STATE_CHANGING;
            }
        }
    }
    row_unlock();
    return ERR_OK;
}

ErrorCode row_manager_detach(uint16_t mask)
{
    return detachRows(mask, 0);
}

ErrorCode row_manager_detach_all(void)
{
    return row_manager_detach(0xffff);
}

ErrorCode row_manager_detach_status(void)
{
    if (!rm.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(rm.lock);
    ErrorCode err = detachStatusLocked();
    row_unlock();
    return err;
}

ErrorCode row_manager_runtime_detach_status(void)
{
#if defined(SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT) && SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT
    if (!rm.lock)
    {
        return HAL_INVALID_PARAM;
    }
    /* Runtime admission only, not permission to read the other row fields. */
    return (ErrorCode)atomic_load_explicit(&runtime_admission, memory_order_acquire);
#else
    return row_manager_detach_status();
#endif
}

static GateState wanted(RowMode mode)
{
    if (mode == ROW_MODE_POWER)
    {
        return GATES_VCC;
    }
    else
    {
        if (mode == ROW_MODE_GROUND)
        {
            return GATES_GND;
        }
        else
        {
            return GATES_HIZ;
        }
    }
}

static uint16_t next_operation(void)
{
    /* At most 16 live operations; never reuse an id that is still in flight. */
    for (;;)
    {
        uint16_t id = (uint16_t)(0x8000u | (LOG_SOURCE_ROW_MANAGER << 8) | (++rm.sequence & 255));
        uint8_t used = 0;

        for (unsigned i = 0; i < 16; ++i)
        {
            if (rm.changes[i].operation == id)
            {
                used = 1;
            }
        }
        if (!used)
        {
            return id;
        }
    }
}

static void fail(Change *c, ErrorCode error)
{
    c->readValid = 0;
    if (!c->error)
    {
        c->error = error;
    }
    c->cancel = 1;
    if (!c->retry)
    {
        c->retry = 1;
        c->stage = SEND_OFF;
    }
    else
    {
        c->stage = VERIFY; /* VERIFY will finish fault without claiming Hi-Z */
    }
}

ErrorCode row_manager_on_completion(const HalCompletion *done)
{
    if (!done || !rm.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(rm.lock);

    for (unsigned row = 0; row < 16; ++row)
    {
        Change *c = &rm.changes[row];
        if (!c->operation || c->operation != done->operation_id)
        {
            continue;
        }
        c->operation = 0;
        if (done->status != ERR_OK)
        {
            diagnostics_log(
                LOG_ERROR, LOG_SOURCE_ROW_MANAGER, done->status, row, done->operation_id);
            /* HAL recovery reinitializes shared expanders. Invalidate every
             * row before that can silently change another row's gates. */
            if ((done->status & 0xff00u) == 0x0f00u)
            {
                if (!rm.hal_fault_latched)
                {
                    rm.hal_fault_latched = 1;
                    atomic_fetch_or(&fault_rows, 0xffffu);
                }
            }
            else if (c->stage == WAIT_MATRIX_OFF || c->stage == WAIT_MATRIX_ON)
            {
                unsigned affected = 1u << row;

                for (unsigned i = 0; i < 16; ++i)
                {
                    if (rm.rows[i].net)
                    {
                        affected |= 1u << i;
                    }
                }
                atomic_fetch_or(&fault_rows, affected);
            }
            fail(c, done->status);
            break;
        }
        if (c->stage == WAIT_MATRIX_OFF)
        {
            c->matrixOff = 1;
            rm.rows[row].net = 0;
            if (c->cancel || rm.rows[row].requested == ROW_MODE_FREE)
            {
                c->stage = SEND_READ;
            }
            else
            {
                if (rm.rows[row].requested == ROW_MODE_NET)
                {
                    c->stage = SEND_MATRIX_ON;
                }
                else
                {
                    c->stage = SEND_TARGET;
                }
            }
            break;
        }
        if (c->stage == WAIT_MATRIX_ON)
        {
            c->matrixOff = 0;
        }
        if (c->stage == WAIT_READ)
        {
            c->readValid = 1;
            c->stage = VERIFY;
        }
        else if (c->cancel && c->stage != WAIT_OFF)
        {
            c->stage = SEND_OFF;
        }
        else
        {
            c->deadline = hal_time_us() + 1000;
            if (c->stage == WAIT_OFF)
            {
                c->stage = SETTLE_OFF;
            }
            else
            {
                c->stage = SETTLE_TARGET;
            }
        }
        break;
    }
    row_unlock();
    return ERR_OK;
}

static void finish(unsigned row, ErrorCode error, uint8_t isolated)
{
    Change *c = &rm.changes[row];
    RowStatus *s = &rm.rows[row];
    if (c->locked)
    {
        error = ROW_LOCKED;
    }
    s->last_error = error;
    if (isolated)
    {
        s->mode = ROW_MODE_FREE;
    }
    else
    {
        s->mode = s->requested;
    }
    if (isolated)
    {
        s->net = 0;
    }
    else if (!error && s->requested == ROW_MODE_NET)
    {
        s->net = 1;
    }
    if (c->locked)
    {
        s->state = ROW_STATE_LOCKED;
    }
    else
    {
        if (error)
        {
            s->state = ROW_STATE_FAULT;
        }
        else
        {
            if (s->mode == ROW_MODE_FREE)
            {
                s->state = ROW_STATE_FREE;
            }
            else
            {
                s->state = ROW_STATE_CONNECTED;
            }
        }
    }
    if (c->locked && isolated)
    {
        s->requested = rm.savedModes[row];
    }
    if (isolated)
    {
        s->owner = 0;
        (void)safety_supervisor_note_row(row, 0);
    }
    if (rm.barrier & (1u << row))
    {
        rm.barrier &= (uint16_t)~(1u << row);
        /* Cancellation of the old caller is not an isolation failure. */
        if (!isolated && !rm.detach_error)
        {
            if (error)
            {
                rm.detach_error = error;
            }
            else
            {
                rm.detach_error = ROW_CHANGE_FAILED;
            }
        }
    }
    c->event = 1;
    c->stage = NOTIFY;
}

static void vportRound(void);
static void recoveryRound(void);

#if defined(SBB_EXPERIMENT_ROW_EMPTY_PREFIX) && SBB_EXPERIMENT_ROW_EMPTY_PREFIX
static __attribute__((noinline)) ErrorCode rowManagerRoundActive(const HalCompletion *first);

ErrorCode row_manager_round(void)
{
    HalCompletion first;
    if (hal_queue_receive(rm.local, &first, 0) == ERR_OK)
    {
        return rowManagerRoundActive(&first);
    }
    uint32_t pending = atomic_load_explicit(&row_runtime_pending, memory_order_acquire);
    pending |= atomic_load(&source_changed);
    pending |= atomic_load(&fault_rows);
    if (rm.lock && !pending &&
        safety_supervisor_row_epochs_match(rm.recheckSeen, recoveryDoneEpoch))
    {
        return ERR_OK;
    }
    return rowManagerRoundActive(NULL);
}

static __attribute__((noinline)) ErrorCode rowManagerRoundActive(const HalCompletion *first)
#else
ErrorCode row_manager_round(void)
#endif
{
    if (!rm.lock)
    {
        return HAL_INVALID_PARAM;
    }
    settingVportRound();
    HalCompletion local;
    unsigned completed = 0;
#if defined(SBB_EXPERIMENT_ROW_EMPTY_PREFIX) && SBB_EXPERIMENT_ROW_EMPTY_PREFIX
    /* The copied first notice still follows setting changes, as before. */
    if (first)
    {
        (void)row_manager_on_completion(first);
        completed = 1;
    }
#endif

    for (unsigned i = completed; i < 32 && hal_queue_receive(rm.local, &local, 0) == ERR_OK; ++i)
    {
        (void)row_manager_on_completion(&local);
    }
    unsigned faults = atomic_exchange(&fault_rows, 0);
    if (faults)
    {
        (void)safety_supervisor_lock_rows((uint16_t)faults);
        hal_lock(rm.lock);

        for (unsigned row = 0; row < 16; ++row)
        {
            if (faults & (1u << row))
            {
                if (!rm.changes[row].locked)
                {
                    rm.savedModes[row] = rm.rows[row].requested;
                    rm.savedOwners[row] = rm.rows[row].owner;
                }
                rm.restorePending &= (uint16_t)~(1u << row);
                rm.changes[row].locked = 1;
                rm.changes[row].error = ROW_LOCKED;
            }
        }
        row_unlock();
        (void)detachRows((uint16_t)faults, 1);
    }
    uint32_t verify = safety_supervisor_recheck_epoch();
    if (verify != rm.recheckSeen)
    {
        rm.recheckSeen = verify;
        uint16_t locked = 0;
        safety_supervisor_locked_rows(&locked);
        if (locked)
        {
            (void)detachRows(locked, 1);
        }
    }
#if defined(SBB_EXPERIMENT_ROW_RUNTIME_PENDING_HINT) && SBB_EXPERIMENT_ROW_RUNTIME_PENDING_HINT
    if (!(atomic_load_explicit(&row_runtime_pending, memory_order_acquire) & ROW_PHYSICAL_PENDING))
    {
        goto runtimeRecovery;
    }
#endif
    uint8_t events[16][6];
    unsigned count = 0;
    hal_lock(rm.lock);
    vportRound();

    for (unsigned row = 0; row < 16; ++row)
    {
        Change *c = &rm.changes[row];
        RowStatus *s = &rm.rows[row];
        if (c->stage == SETTLE_OFF && hal_time_us() >= c->deadline)
        {
            c->stage = SEND_MATRIX_OFF;
        }
        if (c->stage == SETTLE_TARGET && hal_time_us() >= c->deadline)
        {
            c->stage = SEND_READ;
        }
        if ((c->stage == SEND_TARGET || c->stage == SEND_MATRIX_ON || c->stage == VERIFY) &&
            hal_pulse_quiescent((RowId)row) == HAL_BUSY)
        {
            continue;
        }
        if (c->stage == SEND_OFF || c->stage == SEND_TARGET || c->stage == SEND_READ ||
            c->stage == SEND_MATRIX_OFF || c->stage == SEND_MATRIX_ON)
        {
            uint16_t id = next_operation();
            HalQueue *selectedQueue;
            if (rm.queue)
            {
                selectedQueue = rm.queue;
            }
            else
            {
                selectedQueue = rm.local;
            }
            Completion done = {selectedQueue, id};
            ErrorCode err;
            if (c->stage == SEND_READ)
            {
                c->readValid = 0;
                err = safety_supervisor_request_read(row, &c->actual, done);
            }
            else
            {
                GateState state;
                if (c->stage == SEND_OFF)
                {
                    state = GATES_HIZ;
                }
                else
                {
                    state = wanted(s->requested);
                }
                uint8_t kind;
                if (c->stage == SEND_MATRIX_OFF || c->stage == SEND_MATRIX_ON)
                {
                    kind = GATE_REQUEST_MATRIX;
                }
                else
                {
                    kind = GATE_REQUEST_GATES;
                }
                uint8_t value;
                if (kind == GATE_REQUEST_MATRIX)
                {
                    value = c->stage == SEND_MATRIX_ON;
                }
                else
                {
                    value = state;
                }
                GateRequest request = {row, kind, value, done};
                err = safety_supervisor_request_gates(&request);
            }
            if (err == ERR_OK)
            {
                c->operation = id;
                if (c->stage == SEND_READ)
                {
                    c->stage = WAIT_READ;
                }
                else
                {
                    if (c->stage == SEND_OFF)
                    {
                        c->stage = WAIT_OFF;
                    }
                    else
                    {
                        if (c->stage == SEND_MATRIX_OFF)
                        {
                            c->stage = WAIT_MATRIX_OFF;
                        }
                        else
                        {
                            if (c->stage == SEND_MATRIX_ON)
                            {
                                c->stage = WAIT_MATRIX_ON;
                            }
                            else
                            {
                                c->stage = WAIT_TARGET;
                            }
                        }
                    }
                }
            }
            else if (err != HAL_BUSY && err != HAL_QUEUE_FULL)
            {
                fail(c, err);
            }
        }
        if (c->stage == VERIFY)
        {
            uint8_t off = c->cancel || s->requested == ROW_MODE_FREE;
            GateState expected;
            if (off)
            {
                expected = GATES_HIZ;
            }
            else
            {
                expected = wanted(s->requested);
            }
            ErrorCode err;
            if (c->readValid && c->actual == expected && (!off || c->matrixOff))
            {
                err = ERR_OK;
            }
            else
            {
                err = ROW_CHANGE_FAILED;
            }
            /* Isolation includes the MCU driver, not just the two gates. */
            if (off && err == ERR_OK)
            {
                err = hal_pin_mode(row, PIN_INPUT);
            }
            if (!off && err == ERR_OK &&
                (s->requested == ROW_MODE_POWER || s->requested == ROW_MODE_GROUND))
            {
                uint16_t mv;
                PowerReading reading;
                err = power_last_reading(&reading);
                float gain;
                float corrected;
                if (err == ERR_OK)
                {
                    err = row_adc_snapshot(&gain);
                }
                if (err == ERR_OK)
                {
                    err = hal_analog_read(row, &mv);
                }
                if (err == ERR_OK)
                {
                    err = row_adc_apply(mv, gain, 65535.0f, &corrected);
                }
                if (err == ERR_OK)
                {
                    rm.volts[row] = corrected / 1000.0f;
                    rm.voltageAt[row] = hal_time_us() + 1;
                }
                int conditionMatches;
                conditionMatches = (err == ERR_OK) != 0;
                if (conditionMatches)
                {
                    if (s->requested == ROW_MODE_POWER)
                    {
                        conditionMatches = (reading.volts < .1f) != 0;
                        if (!conditionMatches)
                        {
                            conditionMatches = (corrected < reading.volts * 900.0f) != 0;
                        }
                    }
                    else
                    {
                        conditionMatches = (corrected > reading.volts * 100.0f) != 0;
                    }
                }
                if (conditionMatches)
                {
                    err = ROW_CHANGE_FAILED;
                }
            }
            if (!off && err == ERR_OK)
            {
                err = safety_supervisor_allow_change(row, s->requested);
            }
            if (!off && err == ERR_OK && s->requested == ROW_MODE_OUTPUT)
            {
                err = hal_pin_write(row, 0);
            }
            if (!off && err == ERR_OK &&
                (s->requested == ROW_MODE_INPUT || s->requested == ROW_MODE_OUTPUT))
            {
                PinMode selectedMode;
                if (s->requested == ROW_MODE_OUTPUT)
                {
                    selectedMode = PIN_OUTPUT;
                }
                else
                {
                    selectedMode = PIN_INPUT;
                }
                err = hal_pin_mode(row, selectedMode);
            }
            if (err == HAL_BUSY)
            { /* configuration is pending; keep the verified transition alive */
            }
            else if (err != ERR_OK && !c->retry)
            {
                fail(c, err);
            }
            else
            {
                if (err != ERR_OK)
                {
                    (void)hal_signal_write(SIGNAL_VPORT_EN, 0);
                }
                ErrorCode selectedError;
                if (err != ERR_OK)
                {
                    selectedError = err;
                }
                else
                {
                    selectedError = c->error;
                }
                finish(row, selectedError, off && err == ERR_OK);
            }
        }
        if (c->event)
        {
            uint8_t *e = events[count++];
            e[0] = row;
            e[1] = s->state;
            e[2] = s->mode;
            e[3] = s->net;
            e[4] = (uint8_t)s->last_error;
            e[5] = (uint8_t)(s->last_error >> 8);
            c->event = 0;
        }
        if (c->stage == NOTIFY)
        {
            HalCompletion reply = {c->caller, s->last_error, 0};
            if (!c->caller || hal_queue_send(rm.queue, &reply) == ERR_OK)
            {
                rm.lastCaller[row] = c->caller;
                uint8_t locked = c->locked;
                *c = (Change){.locked = locked};
            }
        }
    }
    row_unlock();

    for (unsigned i = 0; i < count; ++i)
    {
        (void)internal_bus_publish(TOPIC_ROW_CHANGED, LOG_SOURCE_ROW_MANAGER, events[i], 6);
    }
#if defined(SBB_EXPERIMENT_ROW_RUNTIME_PENDING_HINT) && SBB_EXPERIMENT_ROW_RUNTIME_PENDING_HINT
runtimeRecovery:
#endif
    recoveryRound();
    return ERR_OK;
}

ErrorCode row_manager_cancel_operation(uint16_t id, uint8_t received)
{
    if (!rm.lock || !id)
    {
        return ERR_OK; /* operation may belong to another module */
    }
    uint16_t mask = 0;
    hal_lock(rm.lock);

    for (unsigned row = 0; row < 16; ++row)
    {
        Change *c = &rm.changes[row];
        if (c->caller == id || rm.lastCaller[row] == id)
        {
            mask |= (uint16_t)(1u << row);
            rm.lastCaller[row] = 0;
            if (received)
            {
                c->caller = 0; /* no duplicate terminal notice */
            }
        }
    }
    row_unlock();
    if (mask)
    {
        return row_manager_detach(mask);
    }
    else
    {
        return ERR_OK;
    }
}

void row_manager_complete_operation(uint16_t id)
{
    if (!rm.lock || !id)
    {
        return;
    }
    hal_lock(rm.lock);

    for (unsigned row = 0; row < 16; ++row)
    {
        if (rm.lastCaller[row] == id)
        {
            rm.lastCaller[row] = 0;
        }
    }
    row_unlock();
}

/* ROW-04: all source-changing operations run in runtime; flash only in comm. */
ErrorCode row_manager_set_vport(VportSource source, uint8_t enabled)
{
    if ((unsigned)source > VPORT_5V || enabled > 1 || !rm.lock)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT) && SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT
    admissionBusy(); /* Every return below republishes the actual result. */
#endif
    hal_lock(rm.lock);
    ErrorCode err;
    if (rm.barrier || rm.vport.stage != VP_IDLE)
    {
        err = HAL_BUSY;
    }
    else
    {
        err = ERR_OK;
    }

    for (unsigned row = 0; err == ERR_OK && row < 16; ++row)
    {
        if (rm.rows[row].state != ROW_STATE_FREE || rm.rows[row].net ||
            rm.changes[row].stage != IDLE)
        {
            err = ROW_FORBIDDEN;
        }
    }
    if (err == ERR_OK)
    {
        err = safety_supervisor_vport(0);
    }
    if (err == ERR_OK)
    {
        rm.vport.requested = source;
        rm.vport.enable = enabled;
        rm.vport.deadline = hal_time_us() + 5000;
        rm.vport.stage = VP_OFF_DELAY;
        ++rm.vport.generation;
        rm.vport.error = HAL_BUSY;
    }
    row_unlock();
    return err;
}

ErrorCode row_manager_vport_state(VportSource *source, uint8_t *enabled)
{
    if (!source || !enabled || !rm.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(rm.lock);
    *source = rm.vport.source;
    ErrorCode err = hal_signal_read(SIGNAL_VPORT_EN, enabled);
    if (err == ERR_OK)
    {
        if (rm.vport.stage != VP_IDLE)
        {
            err = HAL_BUSY;
        }
        else
        {
            err = rm.vport.error;
        }
    }
    row_unlock();
    return err;
}

static void vportFail(ErrorCode err)
{
    (void)safety_supervisor_vport(0);
    rm.vport.error = err;
    rm.vport.stage = VP_IDLE;
}

static void vportRound(void)
{
    if (rm.vport.stage == VP_IDLE || hal_time_us() < rm.vport.deadline)
    {
        return;
    }
    ErrorCode err = ERR_OK;
    if (rm.vport.stage == VP_OFF_DELAY)
    {
        err = hal_signal_write(SIGNAL_VPORT_SEL, rm.vport.requested);
        if (err == ERR_OK)
        {
            rm.vport.source = rm.vport.requested;
            rm.vport.stage = VP_SELECT_DELAY;
            rm.vport.deadline = hal_time_us() + 5000;
        }
    }
    else if (rm.vport.stage == VP_SELECT_DELAY)
    {
        if (!rm.vport.enable)
        {
            rm.vport.stage = VP_COMMIT;
        }
        else
        {
            err = safety_supervisor_vport(1);
            if (err == ERR_OK)
            {
                rm.vport.enabledAt = hal_time_us();
                rm.vport.deadline = hal_time_us() + 10000;
                rm.vport.stage = VP_VERIFY;
                err = power_request_refresh(rm.vport.enabledAt);
            }
        }
    }
    else if (rm.vport.stage == VP_VERIFY)
    {
        PowerReading reading;
        uint8_t enabled = 0;
        err = power_last_reading_after(rm.vport.enabledAt, &reading);
        if (err == ERR_OK)
        {
            err = hal_signal_read(SIGNAL_VPORT_EN, &enabled);
        }
        uint32_t target;
        if (rm.vport.source == VPORT_5V)
        {
            target = 5000;
        }
        else
        {
            target = 3300;
        }
        if (err == ERR_OK)
        {
            uint32_t mv = (uint32_t)lroundf(reading.volts * 1000.0f);
            if (!enabled || reading.timestamp_us <= rm.vport.enabledAt || mv * 100 < target * 95 ||
                mv * 100 > target * 105)
            {
                err = PWR_READING_FAILED;
            }
        }
        if (err == ERR_OK)
        {
            rm.vport.stage = VP_COMMIT;
        }
    }
    if (err != ERR_OK)
    {
        vportFail(err);
    }
}

ErrorCode row_manager_comm_round(void)
{
    if (!rm.lock)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_EXPERIMENT_R2_VPORT_COMM_HINT) && SBB_EXPERIMENT_R2_VPORT_COMM_HINT
    /* A hint is never permission: the original locked check remains below. */
    if (!atomic_load_explicit(&comm_commit_pending, memory_order_acquire))
    {
        return ERR_OK;
    }
#endif
    hal_lock(rm.lock);
    if (rm.vport.stage != VP_COMMIT)
    {
        row_unlock();
        return ERR_OK;
    }
    rm.vport.stage = VP_COMMITTING;
    uint8_t source = (uint8_t)rm.vport.source;
    uint32_t generation = rm.vport.generation;
    row_unlock();
    ErrorCode err = settings_write(0x10, &source, 1, LOG_SOURCE_ROW_MANAGER);
    hal_lock(rm.lock);
    if (rm.vport.stage == VP_COMMITTING && rm.vport.generation == generation)
    {
        if (err != ERR_OK)
        {
            vportFail(err);
        }
        else
        {
            rm.vport.error = ERR_OK;
            rm.vport.stage = VP_IDLE;
        }
    }
    row_unlock();
    return err;
}

/* SAF-04: only runtime clears local locks and replays the saved desired modes.
 * No old operation id is reused; each restored mode is a new async transition.
 */
static void recoveryRound(void)
{
#if defined(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT) && SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT
    if (safety_supervisor_recovery_epoch_hint() == recoveryDoneEpoch)
    {
        return;
    }
#endif
    uint32_t epoch;
    uint8_t ready;
    if (safety_supervisor_recovery_state(&epoch, &ready) != ERR_OK || !ready || !epoch)
    {
        return;
    }
    uint16_t unlocked = 0;
    hal_lock(rm.lock);
    uint8_t idle = rm.barrier == 0;

    for (unsigned row = 0; row < 16; ++row)
    {
        if (rm.changes[row].stage != IDLE)
        {
            idle = 0;
        }
    }
    if (epoch != rm.recoverySeen && idle)
    {
        rm.recoverySeen = epoch;
        rm.hal_fault_latched = 0;
        rm.detach_error = ERR_OK;

        for (unsigned row = 0; row < 16; ++row)
        {
            if (rm.changes[row].locked)
            {
                rm.changes[row].locked = 0;
                unlocked |= (uint16_t)(1u << row);
                rm.rows[row].state = ROW_STATE_FREE;
                rm.rows[row].requested = ROW_MODE_FREE;
                rm.rows[row].last_error = ERR_OK;
                if (rm.savedModes[row] != ROW_MODE_FREE)
                {
                    rm.restorePending |= (uint16_t)(1u << row);
                }
            }
        }
    }
    uint16_t pending;
    if (rm.recoverySeen == epoch)
    {
        pending = rm.restorePending;
    }
    else
    {
        pending = 0;
    }
#if defined(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT) && SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT
    if (rm.recoverySeen == epoch && !rm.restorePending)
    {
        recoveryDoneEpoch = epoch;
    }
#endif
    row_unlock();

    for (unsigned row = 0; row < 16; ++row)
    {
        if (unlocked & (1u << row))
        {
            uint8_t event[6] = {
                (uint8_t)row,
                ROW_STATE_FREE,
                ROW_MODE_FREE,
                0,
                0,
                0,
            };
            (void)internal_bus_publish(TOPIC_ROW_CHANGED, LOG_SOURCE_ROW_MANAGER, event, 6);
        }
        if (pending & (1u << row))
        {
            ErrorCode err =
                row_manager_configure_row(row, rm.savedModes[row], rm.savedOwners[row], 0);
            if (err == ERR_OK)
            {
                hal_lock(rm.lock);
                rm.restorePending &= (uint16_t)~(1u << row);
                row_unlock();
            }
        }
    }
}

/* Runtime owns all physical VPORT changes; Comm only supplies a copied request. */
static void settingVportRound(void)
{
#if defined(SBB_EXPERIMENT_ROW_RUNTIME_PENDING_HINT) && SBB_EXPERIMENT_ROW_RUNTIME_PENDING_HINT
    if (!(atomic_load_explicit(&row_runtime_pending, memory_order_acquire) & ROW_SETTING_PENDING) &&
        !atomic_load(&source_changed))
    {
        return;
    }
#endif
    if (atomic_load(&source_changed))
    {
        uint8_t source = 0;
        uint16_t len;
        ErrorCode read = settings_read(SETTING_VPORT_SOURCE, &source, 1, &len);
        hal_lock(rm.lock);
        if (read != ERR_OK || source == (uint8_t)rm.vport.source)
        {
            atomic_store(&source_changed, 0);
        }
        else if (!rm.setting.stage && rm.vport.stage == VP_IDLE)
        {
            rm.setting.stage = 1;
            rm.setting.source = source;
            rm.setting.flow = 0;
            rm.setting.result = HAL_BUSY;
            atomic_store(&source_changed, 0);
        }
        row_unlock();
    }
    hal_lock(rm.lock);
    uint8_t stage = rm.setting.stage;
    uint8_t source = rm.setting.source;
    row_unlock();
    ErrorCode err = HAL_BUSY;
    if (stage == 1)
    {
        uint8_t enabled = 0;
        err = hal_signal_read(SIGNAL_VPORT_EN, &enabled);
        if (err == ERR_OK)
        {
            err = row_manager_set_vport((VportSource)source, enabled);
        }
        if (err == ERR_OK)
        {
            hal_lock(rm.lock);
            rm.setting.stage = 2;
            row_unlock();
            return;
        }
        /* HAL_BUSY means no physical job accepted: keep the queued phase,
         * never infer success from another idle controller's state. */
    }
    else if (stage == 2)
    {
        VportSource current;
        uint8_t enabled;
        err = row_manager_vport_state(&current, &enabled);
    }
    else
    {
        return;
    }
    if (err != HAL_BUSY)
    {
        hal_lock(rm.lock);
        rm.setting.result = err;
        if (rm.setting.flow)
        {
            rm.setting.stage = 3;
        }
        else
        {
            rm.setting.stage = 0;
        }
        row_unlock();
    }
}

void row_manager_note_voltage(RowId row, float volts)
{
    if (row >= 16 || !rm.lock || !isfinite(volts) || volts < 0)
    {
        return;
    }
    hal_lock(rm.lock);
    rm.volts[row] = volts;
    rm.voltageAt[row] = hal_time_us() + 1;
    row_unlock();
}

ErrorCode row_manager_voltage(RowId row, float *volts)
{
    if (row >= 16 || !rm.lock || !volts)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(rm.lock);
    uint64_t at = rm.voltageAt[row];
    uint64_t now = hal_time_us();
    ErrorCode err = HAL_BUSY;
    if (at && now >= at - 1 && now - (at - 1) <= 100000)
    {
        *volts = rm.volts[row];
        err = ERR_OK;
    }
    row_unlock();
    return err;
}

uint8_t row_manager_runtime_idle(void)
{
    if (!rm.lock || !rm.queue || atomic_load(&fault_rows) || atomic_load(&source_changed))
    {
        return 0;
    }
    SafetyState state;
    uint32_t recovery;
    uint8_t ready;
    if (safety_supervisor_state(&state) != ERR_OK || state != SAFETY_NORMAL ||
        safety_supervisor_recovery_state(&recovery, &ready) != ERR_OK || !ready)
    {
        return 0;
    }
    uint32_t recheck = safety_supervisor_recheck_epoch();
    hal_lock(rm.lock);
    uint8_t idle = !rm.barrier && !rm.restorePending && !rm.setting.stage &&
                   rm.vport.stage == VP_IDLE && !rm.hal_fault_latched &&
                   rm.detach_error == ERR_OK && rm.recheckSeen == recheck &&
                   rm.recoverySeen == recovery;

    for (unsigned i = 0; idle && i < 16; ++i)
    {
        const RowStatus *row = &rm.rows[i];
        const Change *c = &rm.changes[i];
        if (c->stage != IDLE || c->locked || row->mode != ROW_MODE_FREE ||
            row->requested != ROW_MODE_FREE || row->state != ROW_STATE_FREE || row->owner ||
            row->last_error != ERR_OK)
        {
            idle = 0;
        }
    }
    row_unlock();
    return idle;
}
