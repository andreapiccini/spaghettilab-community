/** SAF-01..03: safety-owned current monitor policy, bounded I2C requests,
 * latched hardware/filtered software intervention and a 16-entry history.
 * GPIO ISR performs only the immediate EN inhibit; task-side work follows.
 * Explicit recovery and mutable limit policy are added by SAF-04.
 */
#include <math.h>
#include <stdatomic.h>
#include <string.h>
#include "safety_supervisor.h"
#include "power.h"
#include "hal_bus.h"
#include "hal_analog.h"
#include "hal_pwm_capture.h"
#include "diagnostics.h"
#include "hal_system.h"
#include "hal_platform_services.h"
#include "hal_storage.h"
#include "settings.h"
#include "hal_pin.h"
#include "internal_bus.h"
#include "system_tables.h"
#include "error_codes.h"

typedef struct
{
    GateRequest gates;
    GateState *readback;
    uint32_t epoch;
} InternalRequest;

typedef enum
{
    TX_NONE,
    TX_REQUEST,
    TX_CONFIG,
    TX_URGENT,
    TX_URGENT_MATRIX,
    TX_URGENT_VERIFY
} TxKind;

typedef enum
{
    LIMIT_IDLE,
    LIMIT_PENDING,
    LIMIT_APPLY,
    LIMIT_PERSIST,
    LIMIT_WRITING,
    LIMIT_ROLLBACK
} LimitStage;

static struct
{
    HalLock *lock;
    HalLock *io;
    HalQueue *queue;
    HalQueue *requests;
    uint16_t lockedRows;
    uint16_t matrixRows;
    uint16_t gateRows;
    uint16_t userRows;
    uint16_t operation;
    uint16_t urgentRows;
    uint16_t urgentMatrixRows;
    uint16_t knownRows;
    uint16_t isolatedRows;
    uint8_t urgentRow;
    uint8_t urgentRetry;
    uint8_t intervened;
    uint8_t shutdown;
    uint8_t verifyPending;
    uint16_t verifiedRows;
    GateState verifyGate;
    ErrorCode shutdownError;
    uint32_t epoch;
    uint32_t requestEpoch;
    TxKind tx;
    uint8_t configPhase;
    uint8_t configReady;
    uint8_t configTx[3];
    uint64_t configRetryAt;
    Intervention history[16];
    uint8_t historyHead;
    uint8_t historyCount;
    SafetyState publishedState;
    uint8_t sequence;
    uint8_t held;
    uint8_t active;
    uint8_t reply;
    GateRequest request;
    GateState *readback;
    HalCompletion result;
    ErrorCode deferredError;
    SafetyState state;
    uint16_t limitMa;
    uint16_t fixedMa;
    uint16_t configLimit;
    uint16_t limitOld;
    uint16_t limitTarget;
    LimitStage limitStage;
    ErrorCode limitError;
    uint32_t recoveryEpoch;
#if defined(SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC) && SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC
    atomic_uint recheckEpoch;
#else
    uint32_t recheckEpoch;
#endif
    uint64_t recoveries[3];
    uint8_t recoveryCount;
    uint8_t recoveryHead;
    uint8_t over;
    uint8_t published;
    uint64_t lastSample;
} safety;
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
/* Serialized by Safety's existing IO/lock ownership, read only by debugger
 * after the functional window. No control decision depends on these fields. */
static struct
{
    uint64_t at_us;
    uint64_t sampleUs;
    uint32_t ageUs;
    uint16_t code;
    uint16_t rows;
    uint16_t status;
    uint16_t reserved;
} sbb_safety_freshness_diag;

_Static_assert(sizeof sbb_safety_freshness_diag <= 32, "Safety freshness bench metadata");
#endif
static atomic_uint limit_changed;

enum
{
    LOADER_POWER_KNOWN = 1u,
    LOADER_CONFIGURING = 2u,
    LOADER_SHUTDOWN = 4u,
    LOADER_BENCH_INHIBITED = 8u,
    LOADER_EXHAUSTED = 16u,
    LOADER_IN_FLIGHT = 32u,
    LOADER_PREVIOUSLY_ALLOWED = 64u
};

/* Safety lock owns this record; no query mutates it. */
static struct
{
    uint64_t epoch;
    uint64_t powerSample;
    uint64_t flightEpoch;
    uint8_t flags;
} loaderSafety;

_Static_assert(sizeof loaderSafety <= 32u, "Loader Safety share of 128B extension cap");
static void loaderAdvanceLocked(void);
static void loaderSyncLocked(void);
static void loaderPowerLocked(ErrorCode error, const PowerReading *reading);

static ErrorCode settingLimitBegin(const uint8_t *value, uint16_t len)
{
    if (len != 2)
    {
        return SYS_INVALID_VALUE;
    }
    return safety_supervisor_set_user_limit((uint16_t)(value[0] | ((uint16_t)value[1] << 8)));
}

static ErrorCode settingLimitPoll(void)
{
    hal_lock(safety.io);
    ErrorCode err;
    if (safety.limitStage != LIMIT_IDLE)
    {
        err = HAL_BUSY;
    }
    else
    {
        err = safety.limitError;
    }
    hal_unlock(safety.io);
    return err;
}

static void settingsChanged(uint8_t local, const Event *event)
{
    (void)local;
    if (event->len == 4 && event->data[0] == SETTING_USER_CURRENT_LIMIT_MA && !event->data[1])
    {
        atomic_store(&limit_changed, 1);
    }
}
#if defined(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT) && SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT
static atomic_uint recoveryEpochHint;
_Static_assert(sizeof(atomic_uint) == 4 && _Alignof(atomic_uint) >= 4, "Aligned recovery hint");

uint32_t safety_supervisor_recovery_epoch_hint(void)
{
    return atomic_load_explicit(&recoveryEpochHint, memory_order_acquire);
}
#endif
ErrorCode safety_supervisor_init(HalQueue *queue)
{
    if (!queue)
    {
        return HAL_INVALID_PARAM;
    }
    memset(&safety, 0, sizeof safety);
    memset(&loaderSafety, 0, sizeof loaderSafety);
    loaderSafety.epoch = 1;
#if defined(SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC) && SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC
    _Static_assert(sizeof(atomic_uint) == sizeof(uint32_t) &&
                       _Alignof(atomic_uint) == _Alignof(uint32_t),
                   "same epoch representation");
    atomic_init(&safety.recheckEpoch, 0);
#endif
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
    memset(&sbb_safety_freshness_diag, 0, sizeof sbb_safety_freshness_diag);
#endif
#if defined(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT) && SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT
    atomic_store_explicit(&recoveryEpochHint, 0, memory_order_relaxed);
#endif
    uint16_t fixed;
    uint16_t matrix;
    uint16_t user = 300;
    uint16_t length = 0;
    ErrorCode err = hal_board_limits(&fixed, &matrix);
    if (err != ERR_OK)
    {
        return err;
    }
    uint16_t stored;
    if (settings_read(0x11, (uint8_t *)&stored, sizeof stored, &length) == ERR_OK &&
        length == sizeof stored && stored > 0)
    {
        user = stored;
    }
    safety.fixedMa = fixed;
    if (user < fixed)
    {
        safety.limitMa = safety.configLimit = user;
    }
    else
    {
        safety.limitMa = safety.configLimit = fixed;
    }
    if (!safety.limitMa)
    {
        return SYS_INVALID_VALUE;
    }
    err = hal_signal_write(SIGNAL_VPORT_EN, 0);
    if (err != ERR_OK)
    {
        return err;
    }
    err = hal_lock_create(&safety.io);
    if (err == ERR_OK)
    {
        err = hal_lock_create(&safety.lock);
    }
    if (err == ERR_OK)
    {
        err = hal_queue_create(16, sizeof(InternalRequest), &safety.requests);
    }
    if (err == ERR_OK)
    {
        safety.queue = queue;
        err = hal_safety_alert_arm(queue);
    }
    atomic_store(&limit_changed, 0);
    uint8_t sub;
    if (err == ERR_OK)
    {
        err = settings_register_apply(
            SETTING_USER_CURRENT_LIMIT_MA, settingLimitBegin, settingLimitPoll);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_add_subscriber(
            LOG_SOURCE_SAFETY_SUPERVISOR, SUBSCRIBER_SYSTEM_ACTION, settingsChanged, &sub);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_subscribe(TOPIC_SETTINGS_CHANGED, sub, NULL);
    }
    return err;
}

ErrorCode safety_supervisor_state(SafetyState *state)
{
    if (!state || !safety.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(safety.lock);
    *state = safety.state;
    hal_unlock(safety.lock);
    return ERR_OK;
}

/* Queue notices are hints, not ownership: a full wake queue leaves the
 * accepted request owned by Safety and the 10 ms timer guarantees retry. */
static void wakeRequests(void)
{
    HalCompletion wake = {HAL_OPERATION_WAKE, ERR_OK, 0};
    (void)hal_queue_send(safety.queue, &wake);
}

static ErrorCode enqueueRequest(const InternalRequest *item)
{
    ErrorCode err = hal_queue_send(safety.requests, item);
    if (err == ERR_OK)
    {
        wakeRequests();
    }
    return err;
}

static ErrorCode onAlert(void);
static void requestsRound(void);
static void intervene(ErrorCode code, const PowerReading *reading);

static void publishState(void)
{
    hal_lock(safety.lock);
    uint8_t changed = !safety.published || safety.publishedState != safety.state;
    uint32_t value = safety.state;
    safety.published = 1;
    safety.publishedState = safety.state;
    hal_unlock(safety.lock);
    if (changed)
    {
        (void)internal_bus_publish(
            TOPIC_SAFETY_STATE, LOG_SOURCE_SAFETY_SUPERVISOR, (uint8_t *)&value, 4);
    }
}

static ErrorCode safetyRound(void)
{
    if (!safety.lock)
    {
        return HAL_INVALID_PARAM;
    }
    PowerReading reading;
    uint8_t wasEnabled = 0;
    (void)hal_signal_read(SIGNAL_VPORT_EN, &wasEnabled);
    ErrorCode err = power_last_reading(&reading);
    hal_lock(safety.lock);

    loaderPowerLocked(err, &reading);
    if (err != ERR_OK)
    {
        safety.over = 0;
        (void)hal_signal_write(SIGNAL_VPORT_EN, 0);
    }
    else if (safety.state != SAFETY_TRIPPED && reading.timestamp_us != safety.lastSample)
    {
        /* DEC-POWER-10HZ: two distinct consecutive 100 ms samples, never
         * repeated evaluation of the same snapshot. A stale gap resets it. */
        if (reading.timestamp_us - safety.lastSample > POWER_READING_MAX_AGE_US)
        {
            safety.over = 0;
        }
        safety.lastSample = reading.timestamp_us;
        /* Round to 1 uA, well below the 62.5 uA ADC step; this preserves
         * exact 80% / 100% boundaries despite float conversion noise. */
        uint32_t ua = (uint32_t)lroundf(fabsf(reading.amps) * 1000000.0f);
        if (ua > (uint32_t)safety.limitMa * 1000u)
        {
            if (safety.over)
            {
                safety.state = SAFETY_TRIPPED;
            }
            else
            {
                safety.state = SAFETY_WARNING;
            }
            safety.over = 1;
        }
        else
        {
            safety.over = 0;
            if (ua > (uint32_t)safety.limitMa * 800u)
            {
                safety.state = SAFETY_WARNING;
            }
            else
            {
                safety.state = SAFETY_NORMAL;
            }
        }
    }
    loaderSyncLocked();
    SafetyState state = safety.state;
    uint8_t hasRows = (safety.userRows | safety.gateRows | safety.matrixRows) != 0;
    hal_unlock(safety.lock);
    uint8_t active = 0;
    uint8_t latched = 0;
    uint8_t en = 0;
    (void)hal_safety_alert_state(&active, &latched);
    (void)hal_signal_read(SIGNAL_VPORT_EN, &en);
    if (active || latched)
    {
        (void)onAlert();
    }
    else if (state == SAFETY_TRIPPED)
    {
        intervene(SAF_OVERCURRENT, &reading);
    }
    else if (err != ERR_OK && (hasRows || wasEnabled || en))
    {
        intervene(PWR_READING_FAILED, &reading);
    }
    publishState();
    requestsRound();
    if (err != ERR_OK)
    {
        return err;
    }
    (void)safety_supervisor_state(&state);
    if (state == SAFETY_TRIPPED)
    {
        return SAF_OVERCURRENT;
    }
    else
    {
        if (state == SAFETY_WARNING)
        {
            return SAF_WARNING;
        }
        else
        {
            return ERR_OK;
        }
    }
}

/* SAF-03: permission is a snapshot, not an authorization token. Dispatch
 * checks it again so a queued request cannot bypass a newer trip/lock. */
ErrorCode safety_supervisor_allow_change(RowId row, RowMode mode)
{
    if (row >= 16)
    {
        return ROW_UNKNOWN;
    }
    if ((unsigned)mode > ROW_MODE_NET)
    {
        return ROW_FORBIDDEN;
    }
    if (!safety.lock)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t active = 0;
    uint8_t latched = 0;
    if (hal_safety_alert_state(&active, &latched) == ERR_OK && (active || latched))
    {
        return SAF_OVERCURRENT;
    }
    hal_lock(safety.lock);
    ErrorCode err;
    if (safety.state == SAFETY_TRIPPED)
    {
        err = SAF_OVERCURRENT;
    }
    else
    {
        if ((safety.lockedRows & (1u << row)))
        {
            err = ROW_LOCKED;
        }
        else
        {
            if (!safety.configReady)
            {
                err = HAL_BUSY;
            }
            else
            {
                err = ERR_OK;
            }
        }
    }
    hal_unlock(safety.lock);
    if (err != ERR_OK)
    {
        return err;
    }
    PowerReading reading;
    /* A fresh measurement is required even if state still says NORMAL. */
    err = power_last_reading(&reading);
    if (err == ERR_OK && mode == ROW_MODE_POWER)
    {
        err = power_row_quota_check(row);
    }
    return err;
}

ErrorCode safety_supervisor_lock_rows(uint16_t rows)
{
    if (!safety.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(safety.lock);
    if (rows & (uint16_t)~safety.lockedRows)
    {
        ++safety.epoch;
    }
    safety.lockedRows |= rows;
    safety.isolatedRows &= (uint16_t)~rows;
    hal_unlock(safety.lock);
    return ERR_OK;
}

static ErrorCode gatePermission(const GateRequest *request)
{
    /* De-energizing must remain possible while tripped or measurement lost. */
    if (request->kind == GATE_REQUEST_MATRIX)
    {
        if (!request->value)
        {
            return ERR_OK;
        }
        else
        {
            return safety_supervisor_allow_change(request->row, ROW_MODE_NET);
        }
    }
    if (request->value != GATES_HIZ)
    {
        hal_lock(safety.lock);
        uint8_t connected = (safety.matrixRows & (1u << request->row)) != 0;
        hal_unlock(safety.lock);
        if (connected)
        {
            return ROW_FORBIDDEN;
        }
    }
    if (request->value == GATES_HIZ)
    {
        return ERR_OK;
    }
    else
    {
        RowMode selectedMode;
        if (request->value == GATES_VCC)
        {
            selectedMode = ROW_MODE_POWER;
        }
        else
        {
            selectedMode = ROW_MODE_GROUND;
        }
        return safety_supervisor_allow_change(request->row, selectedMode);
    }
}

ErrorCode safety_supervisor_request_gates(const GateRequest *request)
{
    if (!request || !safety.requests)
    {
        return HAL_INVALID_PARAM;
    }
    if (request->row >= 16)
    {
        return ROW_UNKNOWN;
    }
    int conditionMatches;
    conditionMatches = (request->kind > GATE_REQUEST_MATRIX) != 0;
    if (!conditionMatches)
    {
        if (request->kind == GATE_REQUEST_MATRIX)
        {
            conditionMatches = (request->value > (1)) != 0;
        }
        else
        {
            conditionMatches = (request->value > (GATES_GND)) != 0;
        }
    }
    if (conditionMatches)
    {
        return HAL_FORBIDDEN;
    }
    hal_lock(safety.lock);
    uint32_t epoch = safety.epoch;
    hal_unlock(safety.lock);
    ErrorCode err = gatePermission(request);
    if (err != ERR_OK)
    {
        return err;
    }
    InternalRequest item = {*request, NULL, epoch};
    return enqueueRequest(&item);
}

static ErrorCode onCompletion(const HalCompletion *completion)
{
    if (!completion)
    {
        return HAL_INVALID_PARAM;
    }
    if (completion->operation_id == HAL_OPERATION_SAFETY_ALERT)
    {
        uint8_t active = 0;
        uint8_t latched = 0;
        if (hal_safety_alert_state(&active, &latched) == ERR_OK && (active || latched))
        {
            return onAlert();
        }
        else
        {
            return ERR_OK;
        }
    }
    if (!safety.active || completion->operation_id != safety.operation)
    {
        return ERR_OK;
    }
    safety.active = 0;
    TxKind kind = safety.tx;
    safety.tx = TX_NONE;
    if (kind == TX_CONFIG)
    {
        if (completion->status == ERR_OK && completion->length == 0)
        {
            if (++safety.configPhase == 3)
            {
                hal_lock(safety.lock);
                if (safety.limitStage == LIMIT_APPLY)
                {
                    safety.limitStage = LIMIT_PERSIST;
                }
                else
                {
                    if (safety.limitStage == LIMIT_ROLLBACK)
                    {
                        safety.limitMa = safety.limitOld;
                        safety.limitStage = LIMIT_IDLE;
                    }
                    safety.configReady = 1;
                    loaderSafety.flags &= (uint8_t)~LOADER_CONFIGURING;
                    loaderSyncLocked();
                }
                hal_unlock(safety.lock);
            }
        }
        else
        {
            hal_lock(safety.lock);
            safety.configReady = 0;
            loaderSyncLocked();
            if (safety.limitStage == LIMIT_APPLY || safety.limitStage == LIMIT_ROLLBACK)
            {
                if (completion->status != ERR_OK)
                {
                    safety.limitError = completion->status;
                }
                else
                {
                    safety.limitError = HAL_IO;
                }
                safety.limitStage = LIMIT_ROLLBACK;
                safety.configLimit = safety.limitOld;
                safety.configPhase = 1;
            }
            else
            {
                safety.configPhase = 0;
            }
            hal_unlock(safety.lock);
            safety.configRetryAt = hal_time_us() + 1000;
            uint8_t en = 0;
            hal_signal_read(SIGNAL_VPORT_EN, &en);
            hal_lock(safety.lock);
            uint8_t driving = (safety.userRows | safety.gateRows | safety.matrixRows) != 0;
            hal_unlock(safety.lock);
            if (en || driving)
            {
                PowerReading reading;
                (void)power_last_reading(&reading);
                intervene(PWR_READING_FAILED, &reading);
            }
        }
        return completion->status;
    }
    if (kind == TX_URGENT_VERIFY)
    {
        ErrorCode err = completion->status;
        if (err == ERR_OK && safety.verifyGate != GATES_HIZ)
        {
            err = HAL_IO;
        }
        if (err == ERR_OK)
        {
            safety.verifiedRows |= (uint16_t)(1u << safety.urgentRow);
            power_row_quota_release(safety.urgentRow);
        }
        else if (safety.shutdownError == ERR_OK)
        {
            safety.shutdownError = err;
        }
        safety.verifyPending = 0;
        return err;
    }
    if (kind == TX_URGENT || kind == TX_URGENT_MATRIX)
    {
        uint16_t bit = (uint16_t)(1u << safety.urgentRow);
        if (safety.shutdown && completion->status != ERR_OK && safety.shutdownError == ERR_OK)
        {
            safety.shutdownError = completion->status;
        }
        if (safety.shutdown && kind == TX_URGENT && completion->status == ERR_OK)
        {
            safety.verifyPending = 1;
        }
        if (completion->status == ERR_OK)
        {
            hal_lock(safety.lock);
            if (kind == TX_URGENT)
            {
                safety.gateRows &= (uint16_t)~bit;
            }
            else
            {
                safety.matrixRows &= (uint16_t)~bit;
            }
            hal_unlock(safety.lock);
        }
        if (completion->status == ERR_OK || safety.urgentRetry++)
        {
            if (kind == TX_URGENT)
            {
                safety.urgentRows &= (uint16_t)~bit;
            }
            else
            {
                safety.urgentMatrixRows &= (uint16_t)~bit;
            }
            safety.urgentRetry = 0;
        }
        if (completion->status != ERR_OK)
        {
            diagnostics_log(
                LOG_ERROR, LOG_SOURCE_SAFETY_SUPERVISOR, completion->status, safety.urgentRow, 0);
        }
        return completion->status;
    }
    if (safety.readback && completion->status == ERR_OK && *safety.readback == GATES_HIZ)
    {
        power_row_quota_release(safety.request.row);
    }
    if (!safety.readback && completion->status == ERR_OK)
    {
        uint16_t bit = (uint16_t)(1u << safety.request.row);
        hal_lock(safety.lock);
        uint16_t *rows;
        if (safety.request.kind == GATE_REQUEST_MATRIX)
        {
            rows = &safety.matrixRows;
        }
        else
        {
            rows = &safety.gateRows;
        }
        if (safety.request.value)
        {
            *rows |= bit;
        }
        else
        {
            *rows &= (uint16_t)~bit;
        }
        hal_unlock(safety.lock);
    }
    if (!safety.readback && safety.request.value)
    {
        hal_lock(safety.lock);
        uint8_t stale = safety.requestEpoch != safety.epoch;
        hal_unlock(safety.lock);
        ErrorCode permission = gatePermission(&safety.request);
        if (stale && permission == ERR_OK)
        {
            permission = SAF_OVERCURRENT;
        }
        ErrorCode err;
        if (permission != ERR_OK)
        {
            err = permission;
        }
        else
        {
            err = completion->status;
        }
        if (err != ERR_OK)
        {
            safety.deferredError = err;
            safety.request.value = 0;
            return err;
        }
    }
    safety.reply = 1;
    ErrorCode selectedStatus;
    if (completion->status != ERR_OK)
    {
        selectedStatus = completion->status;
    }
    else
    {
        selectedStatus = safety.deferredError;
    }
    safety.result =
        (HalCompletion){safety.request.done.operation_id, selectedStatus, completion->length};
    return completion->status;
}

static uint16_t next_operation(void)
{
    return (uint16_t)(0x8000u | (LOG_SOURCE_SAFETY_SUPERVISOR << 8) | ++safety.sequence);
}

static void requestsRound(void)
{
    if (safety.active)
    {
        return;
    }
    if (safety.verifyPending)
    {
        safety.operation = next_operation();
        ErrorCode err = hal_row_read_gates(
            safety.urgentRow, &safety.verifyGate, (Completion){safety.queue, safety.operation});
        if (err == ERR_OK)
        {
            safety.active = 1;
            safety.tx = TX_URGENT_VERIFY;
        }
        else if (err != HAL_BUSY && err != HAL_QUEUE_FULL)
        {
            if (safety.shutdownError == ERR_OK)
            {
                safety.shutdownError = err;
            }
            safety.verifyPending = 0;
        }
        return;
    }
    if (safety.urgentRows || safety.urgentMatrixRows)
    {
        uint8_t matrix = safety.urgentRows == 0;
        uint16_t mask;
        if (matrix)
        {
            mask = safety.urgentMatrixRows;
        }
        else
        {
            mask = safety.urgentRows;
        }
        unsigned row = 0;

        while (!(mask & (1u << row)))
        {
            ++row;
        }
        safety.operation = next_operation();
        safety.urgentRow = row;
        Completion done = {safety.queue, safety.operation};
        ErrorCode err;
        if (matrix)
        {
            err = hal_matrix_connect(row, 7, 0, done);
        }
        else
        {
            err = hal_row_set_gates(row, GATES_HIZ, done);
        }
        if (err == ERR_OK)
        {
            safety.active = 1;
            if (matrix)
            {
                safety.tx = TX_URGENT_MATRIX;
            }
            else
            {
                safety.tx = TX_URGENT;
            }
        }
        else if (err != HAL_BUSY && err != HAL_QUEUE_FULL)
        {
            if (safety.shutdown && safety.shutdownError == ERR_OK)
            {
                safety.shutdownError = err;
            }
            if (matrix)
            {
                safety.urgentMatrixRows &= (uint16_t)~(1u << row);
            }
            else
            {
                safety.urgentRows &= (uint16_t)~(1u << row);
            }
            diagnostics_log(LOG_ERROR, LOG_SOURCE_SAFETY_SUPERVISOR, err, row, 0);
        }
        return;
    }
    if (safety.limitStage == LIMIT_PENDING)
    {
        hal_lock(safety.lock);
        safety.limitOld = safety.limitMa;
        safety.configLimit = safety.limitTarget;
        if (safety.limitTarget < safety.limitMa)
        {
            safety.limitMa = safety.limitTarget;
        }
        safety.configReady = 0;
        safety.configPhase = 1;
        safety.limitStage = LIMIT_APPLY;
        safety.configRetryAt = 0;
        hal_unlock(safety.lock);
    }
    if (safety.configPhase < 3 && hal_time_us() >= safety.configRetryAt)
    {
        /* Disable mask while changing threshold, then enable SOL. TI INA226
         * reg7 is shunt voltage at 2.5 uV/LSB, not the current register LSB.
         * 1.3 * mA * 40 mOhm / 2.5 uV = mA * 20.8 counts; clamp signed FS. */
        uint32_t counts = (uint32_t)safety.configLimit * 208 / 10;
        if (counts > 32767)
        {
            counts = 32767;
        }
        uint16_t value;
        if (safety.configPhase == 0)
        {
            value = 0;
        }
        else
        {
            if (safety.configPhase == 1)
            {
                value = (uint16_t)counts;
            }
            else
            {
                value = 0x8000;
            }
        }
        if (safety.configPhase == 1)
        {
            safety.configTx[0] = 7;
        }
        else
        {
            safety.configTx[0] = 6;
        }
        safety.configTx[1] = (uint8_t)(value >> 8);
        safety.configTx[2] = (uint8_t)value;
        safety.operation = next_operation();
        ErrorCode err = hal_bus_transfer(BUS_I2C_INTERNAL,
                                         0x40,
                                         safety.configTx,
                                         3,
                                         NULL,
                                         0,
                                         (Completion){safety.queue, safety.operation});
        if (err == ERR_OK)
        {
            safety.active = 1;
            safety.tx = TX_CONFIG;
        }
        else
        {
            safety.configRetryAt = hal_time_us() + 1000;
        }
        return;
    }
    if (safety.reply)
    {
        hal_lock(safety.lock);
        uint8_t stale = safety.requestEpoch != safety.epoch;
        hal_unlock(safety.lock);
        if (!safety.readback && safety.request.value && stale && safety.result.status == ERR_OK)
        {
            ErrorCode permission = gatePermission(&safety.request);
            if (permission == ERR_OK)
            {
                safety.result.status = SAF_OVERCURRENT;
            }
            else
            {
                safety.result.status = permission;
            }
        }
        if (safety.request.done.queue &&
            hal_queue_send(safety.request.done.queue, &safety.result) != ERR_OK)
        {
            return;
        }
        safety.reply = 0;
        safety.held = 0;
        safety.deferredError = ERR_OK;
        wakeRequests(); /* Continue the existing bounded queue without a timer gap. */
        return;         /* bounded work; no unbounded queue drain */
    }
    if (!safety.held)
    {
        InternalRequest item;
        if (hal_queue_receive(safety.requests, &item, 0) != ERR_OK)
        {
            return;
        }
        safety.request = item.gates;
        safety.readback = item.readback;
        safety.requestEpoch = item.epoch;
        safety.held = 1;
    }
    hal_lock(safety.lock);
    uint8_t stale = safety.requestEpoch != safety.epoch;
    hal_unlock(safety.lock);
    ErrorCode err;
    if (safety.readback)
    {
        err = ERR_OK;
    }
    else
    {
        err = gatePermission(&safety.request);
    }
    if (!safety.readback && stale && safety.request.value && err == ERR_OK)
    {
        err = SAF_OVERCURRENT;
    }
    if (err == HAL_BUSY)
    {
        return; /* wait for alert-limit configuration/persistence */
    }
    /* A preview cannot consume current: the same permission is checked at
     * enqueue and dispatch. Commit once, only for the actual VCC dispatch. */
    if (err == ERR_OK && !safety.readback && safety.request.kind == GATE_REQUEST_GATES &&
        safety.request.value == GATES_VCC)
    {
        err = power_row_quota_reserve(safety.request.row);
    }
    if (err == ERR_OK)
    {
        safety.operation = next_operation();
        Completion done = {safety.queue, safety.operation};
        if (safety.readback)
        {
            err = hal_row_read_gates(safety.request.row, safety.readback, done);
        }
        else
        {
            if (safety.request.kind == GATE_REQUEST_MATRIX)
            {
                err = hal_matrix_connect(safety.request.row, 7, safety.request.value, done);
            }
            else
            {
                err = hal_row_set_gates(safety.request.row, (GateState)safety.request.value, done);
            }
        }
        if (err == ERR_OK)
        {
            if (!safety.readback && safety.request.value)
            {
                hal_lock(safety.lock);
                safety.isolatedRows &= (uint16_t)~(1u << safety.request.row);
                if (safety.request.kind == GATE_REQUEST_MATRIX)
                {
                    safety.matrixRows |= (uint16_t)(1u << safety.request.row);
                }
                else
                {
                    safety.gateRows |= (uint16_t)(1u << safety.request.row);
                }
                hal_unlock(safety.lock);
            }
            safety.active = 1;
            safety.tx = TX_REQUEST;
            return;
        }
        if (err == HAL_BUSY)
        {
            return; /* retain request and recheck next round */
        }
    }
    safety.result = (HalCompletion){safety.request.done.operation_id, err, 0};
    safety.reply = 1;
}

ErrorCode safety_supervisor_request_read(RowId row, GateState *out, Completion done)
{
    if (!out || !safety.requests)
    {
        return HAL_INVALID_PARAM;
    }
    if (row >= 16)
    {
        return ROW_UNKNOWN;
    }
    hal_lock(safety.lock);
    uint32_t epoch = safety.epoch;
    hal_unlock(safety.lock);
    InternalRequest item = {{row, GATE_REQUEST_GATES, GATES_HIZ, done}, out, epoch};
    return enqueueRequest(&item);
}

ErrorCode safety_supervisor_vport(uint8_t enabled)
{
    if (enabled > 1 || !safety.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(safety.lock);
    ErrorCode err = ERR_OK;
    if (enabled)
    {
        PowerReading reading;
        if (safety.state == SAFETY_TRIPPED)
        {
            err = SAF_OVERCURRENT;
        }
        else
        {
            if (!safety.configReady)
            {
                err = HAL_BUSY;
            }
            else
            {
                err = power_last_reading(&reading);
            }
        }
    }
    if (err == ERR_OK)
    {
        err = hal_signal_write(SIGNAL_VPORT_EN, enabled);
    }
    hal_unlock(safety.lock);
    return err;
}

ErrorCode safety_supervisor_note_row(RowId row, uint8_t used)
{
    if (row >= 16 || !safety.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(safety.lock);
    if (used)
    {
        safety.userRows |= (uint16_t)(1u << row);
        safety.isolatedRows &= (uint16_t)~(1u << row);
    }
    else
    {
        safety.userRows &= (uint16_t)~(1u << row);
        safety.knownRows |= (uint16_t)(1u << row);
        safety.isolatedRows |= (uint16_t)(1u << row);
    }
    hal_unlock(safety.lock);
    return ERR_OK;
}

static void intervene(ErrorCode code, const PowerReading *reading)
{
    (void)hal_safety_output_inhibit();
    hal_lock(safety.lock);
    if (safety.intervened)
    {
        hal_unlock(safety.lock);
        return;
    }
    safety.intervened = 1;
    safety.state = SAFETY_TRIPPED;
    loaderAdvanceLocked();
    loaderSyncLocked();
    ++safety.epoch;
    uint16_t unknown = (uint16_t)~safety.knownRows;
    uint16_t rows =
        safety.userRows | safety.gateRows | safety.matrixRows | safety.lockedRows | unknown;
    safety.lockedRows |= rows;
    safety.isolatedRows &= (uint16_t)~rows;
    safety.urgentRows |= rows;
    safety.urgentMatrixRows |= safety.matrixRows | unknown;
    int32_t ma;
    if (reading && isfinite(reading->amps))
    {
        ma = (int32_t)lroundf(reading->amps * 1000.0f);
    }
    else
    {
        ma = 0;
    }
    Intervention record = {hal_time_us(), code, rows, ma};
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
    uint64_t sample;
    if (reading)
    {
        sample = reading->timestamp_us;
    }
    else
    {
        sample = 0;
    }
    uint64_t age;
    if (record.timestamp_us >= sample)
    {
        age = record.timestamp_us - sample;
    }
    else
    {
        age = UINT64_MAX;
    }
    sbb_safety_freshness_diag.at_us = record.timestamp_us;
    sbb_safety_freshness_diag.sampleUs = sample;
    if (age > UINT32_MAX)
    {
        sbb_safety_freshness_diag.ageUs = UINT32_MAX;
    }
    else
    {
        sbb_safety_freshness_diag.ageUs = (uint32_t)age;
    }
    sbb_safety_freshness_diag.code = code;
    sbb_safety_freshness_diag.rows = rows;
    if (reading)
    {
        sbb_safety_freshness_diag.status = reading->status;
    }
    else
    {
        sbb_safety_freshness_diag.status = PWR_READING_FAILED;
    }
#endif
    safety.history[safety.historyHead] = record;
    safety.historyHead = (safety.historyHead + 1) % 16;
    if (safety.historyCount < 16)
    {
        ++safety.historyCount;
    }
    hal_unlock(safety.lock);
    (void)hal_pwm_stop((PinRef){1, SIGNAL_GEN_PWM});
    (void)hal_analog_write(SIGNAL_GEN_PWM, 0);

    /* Immediate task-side pin override; publisher callbacks remain atomic-only. */
    for (unsigned row = 0; row < 16; ++row)
    {
        if (rows & (1u << row))
        {
            (void)hal_pin_mode(row, PIN_INPUT);
        }
    }
    uint8_t event[8] = {
        (uint8_t)code,
        (uint8_t)(code >> 8),
        (uint8_t)rows,
        (uint8_t)(rows >> 8),
        (uint8_t)ma,
        (uint8_t)((uint32_t)ma >> 8),
        (uint8_t)((uint32_t)ma >> 16),
        (uint8_t)((uint32_t)ma >> 24),
    };
    (void)internal_bus_publish(TOPIC_SAFETY_FAULT, LOG_SOURCE_SAFETY_SUPERVISOR, event, 8);
    diagnostics_log(LOG_ERROR, LOG_SOURCE_SAFETY_SUPERVISOR, 0xf008, code, ma);
}

static ErrorCode onAlert(void)
{
    if (!safety.lock)
    {
        return HAL_INVALID_PARAM;
    }
    PowerReading reading;
    (void)power_last_reading(&reading);
    intervene(SAF_SHORT_CIRCUIT, &reading);
    publishState();
    return SAF_SHORT_CIRCUIT;
}

ErrorCode safety_supervisor_locked_rows(uint16_t *mask)
{
    if (!mask || !safety.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(safety.lock);
    *mask = safety.lockedRows;
    hal_unlock(safety.lock);
    return ERR_OK;
}

ErrorCode safety_supervisor_history(Intervention *out, uint8_t capacity, uint8_t *count)
{
    if (!count || (capacity && !out) || !safety.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(safety.lock);
    uint8_t n;
    if (capacity < safety.historyCount)
    {
        n = capacity;
    }
    else
    {
        n = safety.historyCount;
    }
    uint8_t from = (safety.historyHead + 16 - n) % 16;

    for (unsigned i = 0; i < n; ++i)
    {
        out[i] = safety.history[(from + i) % 16];
    }
    *count = n;
    hal_unlock(safety.lock);
    return ERR_OK;
}

/* SAF-04: TX state is Safety-owned; the IO lock also serializes synchronous
 * recovery and comm persistence transitions without holding it during NVS. */
ErrorCode safety_supervisor_round(void)
{
    if (!safety.io)
    {
        return HAL_INVALID_PARAM;
    }
    if (atomic_load(&limit_changed))
    {
        uint8_t bytes[2] = {0};
        uint16_t len;
        uint16_t current = 0;
        ErrorCode read = settings_read(SETTING_USER_CURRENT_LIMIT_MA, bytes, 2, &len);
        uint16_t target = (uint16_t)(bytes[0] | ((uint16_t)bytes[1] << 8));
        ErrorCode state = safety_supervisor_limit_state(&current);
        if (read != ERR_OK ||
            (state != HAL_BUSY &&
             (target == current || safety_supervisor_set_user_limit(target) != HAL_BUSY)))
        {
            atomic_store(&limit_changed, 0);
        }
    }
    hal_lock(safety.io);
    ErrorCode err = safetyRound();
    hal_unlock(safety.io);
    return err;
}

ErrorCode safety_supervisor_on_completion(const HalCompletion *done)
{
    if (!safety.io)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(safety.io);
    ErrorCode err = onCompletion(done);
    hal_unlock(safety.io);
    return err;
}

ErrorCode safety_supervisor_on_alert(void)
{
    if (!safety.io)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(safety.io);
    ErrorCode err = onAlert();
    hal_unlock(safety.io);
    return err;
}

ErrorCode safety_supervisor_recover(OwnerId who)
{
    if (!safety.io)
    {
        return SAF_RECOVER_REFUSED;
    }
    hal_lock(safety.io);
    hal_lock(safety.lock);
    PowerReading reading;
    uint8_t active = 1;
    uint8_t latched = 1;
    ErrorCode err = power_last_reading(&reading);
    if (err == ERR_OK)
    {
        err = hal_safety_alert_state(&active, &latched);
    }
    uint64_t now = hal_time_us();
    unsigned recent = 0;

    for (unsigned i = 0; i < safety.recoveryCount; ++i)
    {
        if (now - safety.recoveries[i] < 60000000u)
        {
            recent++;
        }
    }
    if (err != ERR_OK || active || !safety.configReady || safety.limitStage != LIMIT_IDLE ||
        (!safety.intervened && !safety.lockedRows) || safety.isolatedRows != 0xffff ||
        safety.userRows || safety.gateRows || safety.matrixRows || safety.active || safety.held ||
        safety.urgentRows || safety.urgentMatrixRows ||
        (uint32_t)lroundf(fabsf(reading.amps) * 1000000.0f) > (uint32_t)safety.limitMa * 1000u ||
        (who != OWNER_FLOW && recent >= 3))
    {
        err = SAF_RECOVER_REFUSED;
    }
    if (err == SAF_RECOVER_REFUSED && !active && (safety.intervened || safety.lockedRows) &&
        safety.isolatedRows != 0xffff)
    {
#if defined(SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC) && SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC
        uint32_t next = atomic_load_explicit(&safety.recheckEpoch, memory_order_relaxed) + 1u;
        atomic_store_explicit(&safety.recheckEpoch, next, memory_order_release);
#else
        ++safety.recheckEpoch;
#endif
    }
    uint8_t attempted = err == ERR_OK;
    if (err == ERR_OK)
    {
        err = hal_safety_alert_clear();
    }
    if (err == ERR_OK)
    {
        err = hal_signal_write(SIGNAL_VPORT_EN, 1);
    }
    if (err == ERR_OK)
    {
        hal_safety_alert_state(&active, &latched);
        if (active || latched)
        {
            err = SAF_RECOVER_REFUSED;
        }
    }
    if (err == ERR_OK)
    {
        safety.lockedRows = 0;
        safety.state = SAFETY_NORMAL;
        safety.intervened = safety.over = 0;
        safety.recoveries[safety.recoveryHead] = now;
        safety.recoveryHead = (safety.recoveryHead + 1) % 3;
        if (safety.recoveryCount < 3)
        {
            safety.recoveryCount++;
        }
        loaderPowerLocked(ERR_OK, &reading);
        loaderAdvanceLocked();
        loaderSyncLocked();
        ++safety.recoveryEpoch;
#if defined(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT) && SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT
        atomic_store_explicit(&recoveryEpochHint, safety.recoveryEpoch, memory_order_release);
#endif
    }
    else if (attempted)
    {
        (void)hal_safety_output_inhibit();
    }
    hal_unlock(safety.lock);
    hal_unlock(safety.io);
    if (err == ERR_OK)
    {
        publishState();
    }
    if (err == ERR_OK)
    {
        return ERR_OK;
    }
    else
    {
        return SAF_RECOVER_REFUSED;
    }
}

ErrorCode safety_supervisor_recovery_state(uint32_t *epoch, uint8_t *ready)
{
    if (!epoch || !ready || !safety.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(safety.lock);
    uint8_t active = 0;
    uint8_t latched = 0;
    hal_safety_alert_state(&active, &latched);
    *epoch = safety.recoveryEpoch;
    *ready = safety.state != SAFETY_TRIPPED && !safety.lockedRows && safety.configReady &&
             !active && !latched;
    hal_unlock(safety.lock);
    return ERR_OK;
}

ErrorCode safety_supervisor_set_user_limit(uint16_t ma)
{
    if (!safety.io || ma < 50 || ma > safety.fixedMa)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(safety.io);
    hal_lock(safety.lock);
    ErrorCode err;
    if (safety.limitStage != LIMIT_IDLE || !safety.configReady)
    {
        err = HAL_BUSY;
    }
    else
    {
        err = ERR_OK;
    }
    if (err == ERR_OK)
    {
        safety.limitTarget = ma;
        safety.limitError = ERR_OK;
        safety.limitStage = LIMIT_PENDING;
        loaderSafety.flags |= LOADER_CONFIGURING;
        loaderAdvanceLocked();
        loaderSyncLocked();
    }
    hal_unlock(safety.lock);
    hal_unlock(safety.io);
    if (err == ERR_OK)
    {
        wakeRequests();
    }
    return err;
}

ErrorCode safety_supervisor_limit_state(uint16_t *effective)
{
    if (!effective || !safety.io)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(safety.io);
    *effective = safety.limitMa;
    ErrorCode err;
    if (safety.limitError)
    {
        err = safety.limitError;
    }
    else
    {
        if (safety.limitStage != LIMIT_IDLE)
        {
            err = HAL_BUSY;
        }
        else
        {
            err = ERR_OK;
        }
    }
    hal_unlock(safety.io);
    return err;
}

ErrorCode safety_supervisor_comm_round(void)
{
    if (!safety.io)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(safety.io);
    if (safety.limitStage != LIMIT_PERSIST)
    {
        hal_unlock(safety.io);
        return ERR_OK;
    }
    uint16_t target = safety.limitTarget;
    safety.limitStage = LIMIT_WRITING;
    hal_unlock(safety.io);
    ErrorCode err = settings_write(0x11, (uint8_t *)&target, 2, LOG_SOURCE_SAFETY_SUPERVISOR);
    hal_lock(safety.io);
    hal_lock(safety.lock);
    if (err == ERR_OK)
    {
        safety.limitMa = target;
        safety.configReady = 1;
        safety.limitStage = LIMIT_IDLE;
        loaderSafety.flags &= (uint8_t)~LOADER_CONFIGURING;
        loaderSyncLocked();
    }
    else
    {
        safety.limitError = err;
        safety.limitStage = LIMIT_ROLLBACK;
        safety.configLimit = safety.limitOld;
        safety.configPhase = 1;
        safety.configRetryAt = 0;
    }
    hal_unlock(safety.lock);
    hal_unlock(safety.io);
    if (err != ERR_OK)
    {
        wakeRequests(); /* Rollback configuration remains event-driven. */
    }
    return err;
}

uint32_t safety_supervisor_recheck_epoch(void)
{
    if (!safety.lock)
    {
        return 0;
    }
#if defined(SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC) && SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC
    return atomic_load_explicit(&safety.recheckEpoch, memory_order_acquire);
#else
    hal_lock(safety.lock);
    uint32_t epoch = safety.recheckEpoch;
    hal_unlock(safety.lock);
    return epoch;
#endif
}

ErrorCode safety_supervisor_startup_fault(void)
{
    if (!safety.io)
    {
        return HAL_INVALID_PARAM;
    }
    PowerReading reading = {0};
    (void)power_last_reading(&reading);
    hal_lock(safety.io);
    intervene(SYS_HARDWARE_CHECK, &reading);
    publishState();
    hal_unlock(safety.io);
    return ERR_OK;
}

/* Safety-context only: System uses an atomic acknowledgement in entry instead
 * of taking these locks when Safety itself may be the stalled context. */
ErrorCode safety_supervisor_shutdown_begin(void)
{
    PowerReading reading = {0};
    hal_lock(safety.io);
    intervene(SYS_WATCHDOG, &reading);
    safety.shutdown = 1;
    safety.verifiedRows = 0;
    safety.shutdownError = ERR_OK;
    hal_lock(safety.lock);
    loaderSafety.flags |= LOADER_SHUTDOWN;
    loaderAdvanceLocked();
    loaderSyncLocked();
    safety.lockedRows = 0xffff;
    safety.urgentRows = 0xffff;
    safety.urgentMatrixRows = 0xffff;
    hal_unlock(safety.lock);
    hal_unlock(safety.io);
    return ERR_OK;
}

ErrorCode safety_supervisor_shutdown_poll(void)
{
    hal_lock(safety.io);
    ErrorCode err;
    if (!safety.shutdown)
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    else
    {
        if ((safety.active || safety.verifyPending || safety.urgentRows || safety.urgentMatrixRows))
        {
            err = HAL_BUSY;
        }
        else
        {
            if (safety.shutdownError != ERR_OK)
            {
                err = safety.shutdownError;
            }
            else
            {
                if (safety.verifiedRows == 0xffff)
                {
                    err = ERR_OK;
                }
                else
                {
                    err = HAL_IO;
                }
            }
        }
    }
    hal_unlock(safety.io);
    return err;
}

#if defined(SBB_EXPERIMENT_ROW_EMPTY_PREFIX) && SBB_EXPERIMENT_ROW_EMPTY_PREFIX
uint8_t safety_supervisor_row_epochs_match(uint32_t recheck, uint32_t recovery)
{
    /* Both are independent hints; neither read admits a physical operation. */
    uint32_t changed = atomic_load_explicit(&safety.recheckEpoch, memory_order_acquire) ^ recheck;
    changed |= atomic_load_explicit(&recoveryEpochHint, memory_order_acquire) ^ recovery;
    return changed == 0;
}
#endif

static void loaderPolicyLocked(SafetyLoaderSnapshot *snapshot, uint8_t ignoreBench)
{
    memset(snapshot, 0, sizeof *snapshot);
    snapshot->epoch = loaderSafety.epoch;
    snapshot->reason = SAFETY_LOADER_REASON_INITIALIZING;
    snapshot->inFlight = (loaderSafety.flags & LOADER_IN_FLIGHT) != 0;
    if (!loaderSafety.epoch || (loaderSafety.flags & LOADER_EXHAUSTED))
    {
        snapshot->reason = SAFETY_LOADER_REASON_EPOCH_EXHAUSTED;
        return;
    }
    uint8_t active = 0;
    uint8_t latched = 0;
    if (hal_safety_alert_state(&active, &latched) != ERR_OK)
    {
        return;
    }
    snapshot->decision = SAFETY_LOADER_DENIED;
    if (loaderSafety.flags & LOADER_SHUTDOWN)
    {
        snapshot->reason = SAFETY_LOADER_REASON_SHUTDOWN;
    }
    else if (active || latched)
    {
        snapshot->reason = SAFETY_LOADER_REASON_ALERT;
    }
    else if (safety.state == SAFETY_TRIPPED || safety.intervened)
    {
        snapshot->reason = SAFETY_LOADER_REASON_TRIPPED;
    }
    else if (loaderSafety.flags & LOADER_CONFIGURING)
    {
        snapshot->reason = SAFETY_LOADER_REASON_CONFIGURING;
    }
    else if (!safety.configReady)
    {
        snapshot->decision = SAFETY_LOADER_UNKNOWN;
        snapshot->reason = SAFETY_LOADER_REASON_INITIALIZING;
    }
    else if (!ignoreBench && (loaderSafety.flags & LOADER_BENCH_INHIBITED))
    {
        snapshot->reason = SAFETY_LOADER_REASON_BENCH_INTERLOCK;
    }
    else
    {
        uint64_t now = hal_time_us();
        if (!(loaderSafety.flags & LOADER_POWER_KNOWN) || now < loaderSafety.powerSample ||
            now - loaderSafety.powerSample > POWER_READING_MAX_AGE_US)
        {
            snapshot->decision = SAFETY_LOADER_UNKNOWN;
            snapshot->reason = SAFETY_LOADER_REASON_POWER_UNKNOWN;
        }
        else
        {
            snapshot->decision = SAFETY_LOADER_ALLOWED;
            snapshot->reason = SAFETY_LOADER_REASON_READY;
        }
    }
}

static void loaderAdvanceLocked(void)
{
    if (loaderSafety.flags & LOADER_EXHAUSTED)
    {
        return;
    }
    if (loaderSafety.epoch == UINT64_MAX)
    {
        loaderSafety.epoch = 0;
        loaderSafety.flags |= LOADER_EXHAUSTED;
    }
    else
    {
        loaderSafety.epoch++;
    }
}

static void loaderSyncLocked(void)
{
    SafetyLoaderSnapshot snapshot;
    loaderPolicyLocked(&snapshot, 0);
    uint8_t allowed = snapshot.decision == SAFETY_LOADER_ALLOWED;
    uint8_t previous = (loaderSafety.flags & LOADER_PREVIOUSLY_ALLOWED) != 0;
    if (allowed != previous)
    {
        loaderAdvanceLocked();
        if (allowed)
        {
            loaderSafety.flags |= LOADER_PREVIOUSLY_ALLOWED;
        }
        else
        {
            loaderSafety.flags &= (uint8_t)~LOADER_PREVIOUSLY_ALLOWED;
        }
    }
}

static void loaderPowerLocked(ErrorCode error, const PowerReading *reading)
{
    if (error != ERR_OK)
    {
        loaderSafety.flags &= (uint8_t)~LOADER_POWER_KNOWN;
        return;
    }
    if ((loaderSafety.flags & LOADER_POWER_KNOWN) &&
        reading->timestamp_us > loaderSafety.powerSample &&
        reading->timestamp_us - loaderSafety.powerSample > POWER_READING_MAX_AGE_US)
    {
        /* A missed freshness interval cannot silently resurrect the old permit. */
        loaderAdvanceLocked();
    }
    loaderSafety.powerSample = reading->timestamp_us;
    loaderSafety.flags |= LOADER_POWER_KNOWN;
}

ErrorCode safety_supervisor_loader_snapshot(SafetyLoaderSnapshot *snapshot)
{
    if (!snapshot)
    {
        return HAL_INVALID_PARAM;
    }
    memset(snapshot, 0, sizeof *snapshot);
    snapshot->reason = SAFETY_LOADER_REASON_INITIALIZING;
    if (!safety.lock)
    {
        return ERR_OK;
    }
    ErrorCode error = hal_lock(safety.lock);
    if (error == ERR_OK)
    {
        loaderPolicyLocked(snapshot, 0);
        hal_unlock(safety.lock);
    }
    return error;
}

ErrorCode safety_supervisor_loader_invalidate(void)
{
    if (!safety.lock)
    {
        return HAL_NOT_SUPPORTED;
    }
    ErrorCode error = hal_lock(safety.lock);
    if (error == ERR_OK)
    {
        loaderAdvanceLocked();
        loaderSyncLocked();
        hal_unlock(safety.lock);
    }
    return error;
}

ErrorCode safety_supervisor_loader_admit(uint64_t expectedEpoch)
{
    if (!safety.lock || !expectedEpoch)
    {
        return HAL_FORBIDDEN;
    }
    ErrorCode error = hal_lock(safety.lock);
    if (error != ERR_OK)
    {
        return error;
    }
    loaderSyncLocked();
    SafetyLoaderSnapshot snapshot;
    loaderPolicyLocked(&snapshot, 0);
    if (snapshot.decision != SAFETY_LOADER_ALLOWED || snapshot.epoch != expectedEpoch)
    {
        error = HAL_FORBIDDEN;
    }
    else if (loaderSafety.flags & LOADER_IN_FLIGHT)
    {
        error = HAL_BUSY;
    }
    else
    {
        loaderSafety.flightEpoch = expectedEpoch;
        loaderSafety.flags |= LOADER_IN_FLIGHT;
    }
    hal_unlock(safety.lock);
    return error;
}

void safety_supervisor_loader_complete(uint64_t admittedEpoch)
{
    if (safety.lock && hal_lock(safety.lock) == ERR_OK)
    {
        if (loaderSafety.flightEpoch == admittedEpoch)
        {
            loaderSafety.flags &= (uint8_t)~LOADER_IN_FLIGHT;
        }
        hal_unlock(safety.lock);
    }
}

ErrorCode safety_supervisor_loader_interlock(uint8_t inhibit)
{
#if defined(SBB_LOADER_SAFETY_BENCH) && SBB_LOADER_SAFETY_BENCH
    if (!safety.lock || inhibit > 1u)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode error = hal_lock(safety.lock);
    if (error != ERR_OK)
    {
        return error;
    }
    if (inhibit)
    {
        loaderSafety.flags |= LOADER_BENCH_INHIBITED;
    }
    else
    {
        SafetyLoaderSnapshot snapshot;
        loaderPolicyLocked(&snapshot, 1);
        if (snapshot.decision != SAFETY_LOADER_ALLOWED)
        {
            hal_unlock(safety.lock);
            return SAF_RECOVER_REFUSED;
        }
        loaderSafety.flags &= (uint8_t)~LOADER_BENCH_INHIBITED;
    }
    loaderAdvanceLocked();
    loaderSyncLocked();
    hal_unlock(safety.lock);
    return ERR_OK;
#else
    (void)inhibit;
    return HAL_NOT_SUPPORTED;
#endif
}
