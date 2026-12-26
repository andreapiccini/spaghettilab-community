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
typedef struct { GateRequest gates; GateState *readback;uint32_t epoch; } InternalRequest;
typedef enum { TX_NONE,TX_REQUEST,TX_CONFIG,TX_URGENT,TX_URGENT_MATRIX,TX_URGENT_VERIFY } TxKind;
typedef enum { LIMIT_IDLE,LIMIT_PENDING,LIMIT_APPLY,LIMIT_PERSIST,LIMIT_WRITING,LIMIT_ROLLBACK } LimitStage;
static struct {
    HalLock *lock,*io;
    HalQueue *queue, *requests;
    uint16_t locked_rows,matrix_rows,gate_rows,user_rows,operation;
    uint16_t urgent_rows,urgent_matrix_rows,known_rows,isolated_rows;
    uint8_t urgent_row,urgent_retry,intervened;
    uint8_t shutdown,verify_pending;
    uint16_t verified_rows;
    GateState verify_gate;
    ErrorCode shutdown_error;
    uint32_t epoch,request_epoch;
    TxKind tx;
    uint8_t config_phase,config_ready,config_tx[3];
    uint64_t config_retry_at;
    Intervention history[16];uint8_t history_head,history_count;
    SafetyState published_state;
    uint8_t sequence, held, active, reply;
    GateRequest request;
    GateState *readback;
    HalCompletion result;
    ErrorCode deferred_error;
    SafetyState state;
    uint16_t limit_ma,fixed_ma,config_limit,limit_old,limit_target;
    LimitStage limit_stage;ErrorCode limit_error;
    uint32_t recovery_epoch;
#if defined(SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC) && SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC
    atomic_uint recheck_epoch;
#else
    uint32_t recheck_epoch;
#endif
    uint64_t recoveries[3];uint8_t recovery_count,recovery_head;
    uint8_t over, published;
    uint64_t last_sample;
} safety;
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
/* Serialized by Safety's existing IO/lock ownership, read only by debugger
 * after the functional window. No control decision depends on these fields. */
static struct {
    uint64_t at_us,sample_us;
    uint32_t age_us;
    uint16_t code,rows,status,reserved;
} sbb_safety_freshness_diag;
_Static_assert(sizeof sbb_safety_freshness_diag<=32,"Safety freshness bench metadata");
#endif
static atomic_uint limit_changed;
static ErrorCode setting_limit_begin(const uint8_t *value,uint16_t len)
{
    if(len!=2)return SYS_INVALID_VALUE;
    return safety_supervisor_set_user_limit((uint16_t)(value[0]|((uint16_t)value[1]<<8)));
}
static ErrorCode setting_limit_poll(void)
{
    hal_lock(safety.io);ErrorCode err=safety.limit_stage!=LIMIT_IDLE?HAL_BUSY:safety.limit_error;
    hal_unlock(safety.io);return err;
}
static void settings_changed(uint8_t local,const Event *event)
{
    (void)local;if(event->len==4 && event->data[0]==SETTING_USER_CURRENT_LIMIT_MA && !event->data[1])atomic_store(&limit_changed,1);
}
#if defined(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT) && SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT
static atomic_uint recovery_epoch_hint;
_Static_assert(sizeof(atomic_uint)==4 && _Alignof(atomic_uint)>=4,"Aligned recovery hint");
uint32_t safety_supervisor_recovery_epoch_hint(void)
{return atomic_load_explicit(&recovery_epoch_hint,memory_order_acquire);}
#endif
ErrorCode safety_supervisor_init(HalQueue *queue)
{
    if (!queue) return HAL_INVALID_PARAM;
    memset(&safety, 0, sizeof safety);
#if defined(SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC) && SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC
    _Static_assert(sizeof(atomic_uint)==sizeof(uint32_t)&&_Alignof(atomic_uint)==_Alignof(uint32_t),"same epoch representation");
    atomic_init(&safety.recheck_epoch,0);
#endif
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
    memset(&sbb_safety_freshness_diag,0,sizeof sbb_safety_freshness_diag);
#endif
#if defined(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT) && SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT
    atomic_store_explicit(&recovery_epoch_hint,0,memory_order_relaxed);
#endif
    uint16_t fixed, matrix, user = 300, length = 0;
    ErrorCode err = hal_board_limits(&fixed, &matrix);
    if (err != ERR_OK) return err;
    uint16_t stored;
    if (settings_read(0x11,(uint8_t *)&stored,sizeof stored,&length) == ERR_OK &&
        length == sizeof stored && stored > 0) user = stored;
    safety.fixed_ma=fixed;
    safety.limit_ma = safety.config_limit = user < fixed ? user : fixed;
    if (!safety.limit_ma) return SYS_INVALID_VALUE;
    err = hal_signal_write(SIGNAL_VPORT_EN, 0);
    if (err != ERR_OK) return err;
    err=hal_lock_create(&safety.io);
    if(err==ERR_OK)err=hal_lock_create(&safety.lock);
    if (err == ERR_OK) err=hal_queue_create(16,sizeof(InternalRequest),&safety.requests);
    if (err == ERR_OK) { safety.queue=queue;err=hal_safety_alert_arm(queue); }
    atomic_store(&limit_changed,0);uint8_t sub;
    if(err==ERR_OK)err=settings_register_apply(SETTING_USER_CURRENT_LIMIT_MA,setting_limit_begin,setting_limit_poll);
    if(err==ERR_OK)err=internal_bus_add_subscriber(LOG_SOURCE_SAFETY_SUPERVISOR,SUBSCRIBER_SYSTEM_ACTION,settings_changed,&sub);
    if(err==ERR_OK)err=internal_bus_subscribe(TOPIC_SETTINGS_CHANGED,sub,NULL);
    return err;
}
ErrorCode safety_supervisor_state(SafetyState *state)
{
    if (!state || !safety.lock) return HAL_INVALID_PARAM;
    hal_lock(safety.lock); *state = safety.state; hal_unlock(safety.lock);
    return ERR_OK;
}
/* Queue notices are hints, not ownership: a full wake queue leaves the
 * accepted request owned by Safety and the 10 ms timer guarantees retry. */
static void wake_requests(void)
{
    HalCompletion wake={HAL_OPERATION_WAKE,ERR_OK,0};
    (void)hal_queue_send(safety.queue,&wake);
}
static ErrorCode enqueue_request(const InternalRequest *item)
{
    ErrorCode err=hal_queue_send(safety.requests,item);
    if(err==ERR_OK)wake_requests();
    return err;
}
static ErrorCode on_alert(void);
static void requests_round(void);
static void intervene(ErrorCode code,const PowerReading *reading);
static void publish_state(void)
{
    hal_lock(safety.lock);
    uint8_t changed=!safety.published || safety.published_state != safety.state;
    uint32_t value=safety.state;safety.published=1;safety.published_state=safety.state;
    hal_unlock(safety.lock);
    if(changed)(void)internal_bus_publish(TOPIC_SAFETY_STATE,LOG_SOURCE_SAFETY_SUPERVISOR,(uint8_t *)&value,4);
}

static ErrorCode safety_round(void)
{
    if (!safety.lock) return HAL_INVALID_PARAM;
    PowerReading reading;
    uint8_t was_enabled=0;(void)hal_signal_read(SIGNAL_VPORT_EN,&was_enabled);
    ErrorCode err = power_last_reading(&reading);
    hal_lock(safety.lock);

    if (err != ERR_OK) {
        safety.over = 0;
        (void)hal_signal_write(SIGNAL_VPORT_EN, 0);
    } else if (safety.state != SAFETY_TRIPPED && reading.timestamp_us != safety.last_sample) {
        /* DEC-POWER-10HZ: two distinct consecutive 100 ms samples, never
         * repeated evaluation of the same snapshot. A stale gap resets it. */
        if (reading.timestamp_us - safety.last_sample > POWER_READING_MAX_AGE_US) safety.over = 0;
        safety.last_sample = reading.timestamp_us;
        /* Round to 1 uA, well below the 62.5 uA ADC step; this preserves
         * exact 80% / 100% boundaries despite float conversion noise. */
        uint32_t ua = (uint32_t)lroundf(fabsf(reading.amps) * 1000000.0f);
        if (ua > (uint32_t)safety.limit_ma * 1000u) {
            safety.state = safety.over ? SAFETY_TRIPPED : SAFETY_WARNING;
            safety.over = 1;
        } else {
            safety.over = 0;
            safety.state = ua > (uint32_t)safety.limit_ma * 800u ? SAFETY_WARNING : SAFETY_NORMAL;
        }
    }
    SafetyState state = safety.state;
    uint8_t has_rows=(safety.user_rows | safety.gate_rows | safety.matrix_rows)!=0;
    hal_unlock(safety.lock);
    uint8_t active=0,latched=0,en=0;
    (void)hal_safety_alert_state(&active,&latched);
    (void)hal_signal_read(SIGNAL_VPORT_EN,&en);
    if(active || latched)(void)on_alert();
    else if(state == SAFETY_TRIPPED)intervene(SAF_OVERCURRENT,&reading);
    else if(err != ERR_OK && (has_rows || was_enabled || en))intervene(PWR_READING_FAILED,&reading);
    publish_state();
    requests_round();
    if (err != ERR_OK) return err;
    (void)safety_supervisor_state(&state);
    return state == SAFETY_TRIPPED ? SAF_OVERCURRENT :
           state == SAFETY_WARNING ? SAF_WARNING : ERR_OK;
}

/* SAF-03: permission is a snapshot, not an authorization token. Dispatch
 * checks it again so a queued request cannot bypass a newer trip/lock. */
ErrorCode safety_supervisor_allow_change(RowId row, RowMode mode)
{
    if (row >= 16) return ROW_UNKNOWN;
    if ((unsigned)mode > ROW_MODE_NET) return ROW_FORBIDDEN;
    if (!safety.lock) return HAL_INVALID_PARAM;
    uint8_t active=0,latched=0;
    if(hal_safety_alert_state(&active,&latched)==ERR_OK && (active || latched))return SAF_OVERCURRENT;
    hal_lock(safety.lock);
    ErrorCode err = safety.state == SAFETY_TRIPPED ? SAF_OVERCURRENT :
                    (safety.locked_rows & (1u << row)) ? ROW_LOCKED :
                    !safety.config_ready ? HAL_BUSY : ERR_OK;
    hal_unlock(safety.lock);
    if (err != ERR_OK) return err;
    PowerReading reading;
    /* A fresh measurement is required even if state still says NORMAL. */
    err=power_last_reading(&reading);
    if(err==ERR_OK&&mode==ROW_MODE_POWER)err=power_row_quota_check(row);
    return err;
}
ErrorCode safety_supervisor_lock_rows(uint16_t rows)
{
    if (!safety.lock) return HAL_INVALID_PARAM;
    hal_lock(safety.lock);
    if(rows & (uint16_t)~safety.locked_rows)++safety.epoch;
    safety.locked_rows |= rows;safety.isolated_rows &= (uint16_t)~rows;
    hal_unlock(safety.lock);
    return ERR_OK;
}
static ErrorCode gate_permission(const GateRequest *request)
{
    /* De-energizing must remain possible while tripped or measurement lost. */
    if(request->kind == GATE_REQUEST_MATRIX)
        return !request->value ? ERR_OK : safety_supervisor_allow_change(request->row,ROW_MODE_NET);
    if(request->value != GATES_HIZ) {
        hal_lock(safety.lock);uint8_t connected=(safety.matrix_rows & (1u<<request->row)) != 0;hal_unlock(safety.lock);
        if(connected)return ROW_FORBIDDEN;
    }
    return request->value == GATES_HIZ ? ERR_OK :
        safety_supervisor_allow_change(request->row,
            request->value == GATES_VCC ? ROW_MODE_POWER : ROW_MODE_GROUND);
}
ErrorCode safety_supervisor_request_gates(const GateRequest *request)
{
    if (!request || !safety.requests) return HAL_INVALID_PARAM;
    if (request->row >= 16) return ROW_UNKNOWN;
    if(request->kind > GATE_REQUEST_MATRIX ||
       request->value > (request->kind == GATE_REQUEST_MATRIX ? 1 : GATES_GND))return HAL_FORBIDDEN;
    hal_lock(safety.lock);uint32_t epoch=safety.epoch;hal_unlock(safety.lock);
    ErrorCode err=gate_permission(request);
    if (err != ERR_OK) return err;
    InternalRequest item={*request,NULL,epoch};
    return enqueue_request(&item);
}
static ErrorCode on_completion(const HalCompletion *completion)
{
    if(!completion)return HAL_INVALID_PARAM;
    if(completion->operation_id == HAL_OPERATION_SAFETY_ALERT) {
        uint8_t active=0,latched=0;
        return hal_safety_alert_state(&active,&latched)==ERR_OK && (active || latched) ? on_alert() : ERR_OK;
    }
    if(!safety.active || completion->operation_id != safety.operation)return ERR_OK;
    safety.active=0;
    TxKind kind=safety.tx;safety.tx=TX_NONE;
    if(kind == TX_CONFIG) {
        if(completion->status == ERR_OK && completion->length == 0) {
            if(++safety.config_phase == 3) {
                hal_lock(safety.lock);
                if(safety.limit_stage == LIMIT_APPLY)safety.limit_stage=LIMIT_PERSIST;
                else {
                    if(safety.limit_stage == LIMIT_ROLLBACK) {
                        safety.limit_ma=safety.limit_old;safety.limit_stage=LIMIT_IDLE;
                    }
                    safety.config_ready=1;
                }
                hal_unlock(safety.lock);
            }
        } else {
            hal_lock(safety.lock);
            safety.config_ready=0;
            if(safety.limit_stage == LIMIT_APPLY || safety.limit_stage == LIMIT_ROLLBACK) {
                safety.limit_error=completion->status != ERR_OK ? completion->status : HAL_IO;
                safety.limit_stage=LIMIT_ROLLBACK;safety.config_limit=safety.limit_old;safety.config_phase=1;
            } else safety.config_phase=0;
            hal_unlock(safety.lock);
            safety.config_retry_at=hal_time_us()+1000;
            uint8_t en=0;hal_signal_read(SIGNAL_VPORT_EN,&en);
            hal_lock(safety.lock);uint8_t driving=(safety.user_rows | safety.gate_rows | safety.matrix_rows)!=0;hal_unlock(safety.lock);
            if(en || driving) {
                PowerReading reading;(void)power_last_reading(&reading);intervene(PWR_READING_FAILED,&reading);
            }
        }
        return completion->status;
    }
    if(kind == TX_URGENT_VERIFY) {
        ErrorCode err=completion->status;
        if(err==ERR_OK && safety.verify_gate!=GATES_HIZ)err=HAL_IO;
        if(err==ERR_OK){safety.verified_rows |= (uint16_t)(1u<<safety.urgent_row);power_row_quota_release(safety.urgent_row);}
        else if(safety.shutdown_error==ERR_OK)safety.shutdown_error=err;
        safety.verify_pending=0;
        return err;
    }
    if(kind == TX_URGENT || kind == TX_URGENT_MATRIX) {
        uint16_t bit=(uint16_t)(1u<<safety.urgent_row);
        if(safety.shutdown && completion->status!=ERR_OK && safety.shutdown_error==ERR_OK)
            safety.shutdown_error=completion->status;
        if(safety.shutdown && kind==TX_URGENT && completion->status==ERR_OK)safety.verify_pending=1;
        if(completion->status == ERR_OK) {
            hal_lock(safety.lock);if(kind == TX_URGENT)safety.gate_rows &= (uint16_t)~bit;
            else safety.matrix_rows &= (uint16_t)~bit;
            hal_unlock(safety.lock);
        }
        if(completion->status == ERR_OK || safety.urgent_retry++) {
            if(kind == TX_URGENT)safety.urgent_rows &= (uint16_t)~bit;
            else safety.urgent_matrix_rows &= (uint16_t)~bit;
            safety.urgent_retry=0;
        }
        if(completion->status != ERR_OK)diagnostics_log(LOG_ERROR,LOG_SOURCE_SAFETY_SUPERVISOR,completion->status,safety.urgent_row,0);
        return completion->status;
    }
    if(safety.readback&&completion->status==ERR_OK&&*safety.readback==GATES_HIZ)
        power_row_quota_release(safety.request.row);
    if(!safety.readback && completion->status == ERR_OK) {
        uint16_t bit=(uint16_t)(1u<<safety.request.row);
        hal_lock(safety.lock);
        uint16_t *rows=safety.request.kind == GATE_REQUEST_MATRIX ? &safety.matrix_rows : &safety.gate_rows;
        if(safety.request.value)*rows |= bit;else *rows &= (uint16_t)~bit;
        hal_unlock(safety.lock);
    }
    if(!safety.readback && safety.request.value) {
        hal_lock(safety.lock);uint8_t stale=safety.request_epoch != safety.epoch;hal_unlock(safety.lock);
        ErrorCode permission=gate_permission(&safety.request);
        if(stale && permission==ERR_OK)permission=SAF_OVERCURRENT;
        ErrorCode err=permission != ERR_OK ? permission : completion->status;
        if(err != ERR_OK) {
            safety.deferred_error=err;safety.request.value=0;return err;
        }
    }
    safety.reply=1;
    safety.result=(HalCompletion){safety.request.done.operation_id,
        completion->status != ERR_OK ? completion->status : safety.deferred_error,completion->length};
    return completion->status;
}
static uint16_t next_operation(void)
{
    return (uint16_t)(0x8000u | (LOG_SOURCE_SAFETY_SUPERVISOR<<8) | ++safety.sequence);
}
static void requests_round(void)
{
    if (safety.active) return;
    if(safety.verify_pending) {
        safety.operation=next_operation();
        ErrorCode err=hal_row_read_gates(safety.urgent_row,&safety.verify_gate,(Completion){safety.queue,safety.operation});
        if(err==ERR_OK) {safety.active=1;safety.tx=TX_URGENT_VERIFY;}
        else if(err!=HAL_BUSY && err!=HAL_QUEUE_FULL) {
            if(safety.shutdown_error==ERR_OK)safety.shutdown_error=err;
            safety.verify_pending=0;
        }
        return;
    }
    if(safety.urgent_rows || safety.urgent_matrix_rows) {
        uint8_t matrix=safety.urgent_rows == 0;
        uint16_t mask=matrix ? safety.urgent_matrix_rows : safety.urgent_rows;
        unsigned row=0;while(!(mask & (1u<<row)))++row;
        safety.operation=next_operation();safety.urgent_row=row;
        Completion done={safety.queue,safety.operation};
        ErrorCode err=matrix ? hal_matrix_connect(row,7,0,done) : hal_row_set_gates(row,GATES_HIZ,done);
        if(err == ERR_OK) {safety.active=1;safety.tx=matrix ? TX_URGENT_MATRIX : TX_URGENT;}
        else if(err != HAL_BUSY && err != HAL_QUEUE_FULL) {
            if(safety.shutdown && safety.shutdown_error==ERR_OK)safety.shutdown_error=err;
            if(matrix)safety.urgent_matrix_rows &= (uint16_t)~(1u<<row);
            else safety.urgent_rows &= (uint16_t)~(1u<<row);
            diagnostics_log(LOG_ERROR,LOG_SOURCE_SAFETY_SUPERVISOR,err,row,0);
        }
        return;
    }
    if(safety.limit_stage==LIMIT_PENDING) {
        hal_lock(safety.lock);
        safety.limit_old=safety.limit_ma;safety.config_limit=safety.limit_target;
        if(safety.limit_target < safety.limit_ma)safety.limit_ma=safety.limit_target;
        safety.config_ready=0;safety.config_phase=1;safety.limit_stage=LIMIT_APPLY;
        safety.config_retry_at=0;
        hal_unlock(safety.lock);
    }
    if(safety.config_phase < 3 && hal_time_us() >= safety.config_retry_at) {
        /* Disable mask while changing threshold, then enable SOL. TI INA226
         * reg7 is shunt voltage at 2.5 uV/LSB, not the current register LSB.
         * 1.3 * mA * 40 mOhm / 2.5 uV = mA * 20.8 counts; clamp signed FS. */
        uint32_t counts=(uint32_t)safety.config_limit*208/10;
        if(counts>32767)counts=32767;
        uint16_t value=safety.config_phase == 0 ? 0 : safety.config_phase == 1 ? (uint16_t)counts : 0x8000;
        safety.config_tx[0]=safety.config_phase == 1 ? 7 : 6;
        safety.config_tx[1]=(uint8_t)(value>>8);safety.config_tx[2]=(uint8_t)value;
        safety.operation=next_operation();
        ErrorCode err=hal_bus_transfer(BUS_I2C_INTERNAL,0x40,safety.config_tx,3,NULL,0,(Completion){safety.queue,safety.operation});
        if(err == ERR_OK) {safety.active=1;safety.tx=TX_CONFIG;}
        else safety.config_retry_at=hal_time_us()+1000;
        return;
    }
    if (safety.reply) {
        hal_lock(safety.lock);uint8_t stale=safety.request_epoch != safety.epoch;hal_unlock(safety.lock);
        if(!safety.readback && safety.request.value && stale && safety.result.status == ERR_OK) {
            ErrorCode permission=gate_permission(&safety.request);
            safety.result.status=permission==ERR_OK ? SAF_OVERCURRENT : permission;
        }
        if (safety.request.done.queue &&
            hal_queue_send(safety.request.done.queue,&safety.result) != ERR_OK) return;
        safety.reply=0;safety.held=0;safety.deferred_error=ERR_OK;
        wake_requests(); /* Continue the existing bounded queue without a timer gap. */
        return; /* bounded work; no unbounded queue drain */
    }
    if (!safety.held) {
        InternalRequest item;
        if (hal_queue_receive(safety.requests,&item,0) != ERR_OK) return;
        safety.request=item.gates;safety.readback=item.readback;safety.request_epoch=item.epoch;
        safety.held=1;
    }
    hal_lock(safety.lock);uint8_t stale=safety.request_epoch != safety.epoch;hal_unlock(safety.lock);
    ErrorCode err=safety.readback ? ERR_OK : gate_permission(&safety.request);
    if(!safety.readback && stale && safety.request.value && err==ERR_OK)err=SAF_OVERCURRENT;
    if(err==HAL_BUSY)return; /* wait for alert-limit configuration/persistence */
    /* A preview cannot consume current: the same permission is checked at
     * enqueue and dispatch. Commit once, only for the actual VCC dispatch. */
    if(err==ERR_OK&&!safety.readback&&safety.request.kind==GATE_REQUEST_GATES&&safety.request.value==GATES_VCC)
        err=power_row_quota_reserve(safety.request.row);
    if (err == ERR_OK) {
        safety.operation=next_operation();
        Completion done={safety.queue,safety.operation};
        err=safety.readback ? hal_row_read_gates(safety.request.row,safety.readback,done) :
            safety.request.kind == GATE_REQUEST_MATRIX ? hal_matrix_connect(safety.request.row,7,safety.request.value,done) :
            hal_row_set_gates(safety.request.row,(GateState)safety.request.value,done);
        if (err == ERR_OK) {
            if(!safety.readback && safety.request.value) {
                hal_lock(safety.lock);
                safety.isolated_rows &= (uint16_t)~(1u<<safety.request.row);
                if(safety.request.kind == GATE_REQUEST_MATRIX)safety.matrix_rows |= (uint16_t)(1u<<safety.request.row);
                else safety.gate_rows |= (uint16_t)(1u<<safety.request.row);
                hal_unlock(safety.lock);
            }
            safety.active=1;safety.tx=TX_REQUEST;return;
        }
        if (err == HAL_BUSY) return; /* retain request and recheck next round */
    }
    safety.result=(HalCompletion){safety.request.done.operation_id,err,0};
    safety.reply=1;
}

ErrorCode safety_supervisor_request_read(RowId row, GateState *out, Completion done)
{
    if (!out || !safety.requests) return HAL_INVALID_PARAM;
    if (row >= 16) return ROW_UNKNOWN;
    hal_lock(safety.lock);uint32_t epoch=safety.epoch;hal_unlock(safety.lock);
    InternalRequest item={{row,GATE_REQUEST_GATES,GATES_HIZ,done},out,epoch};
    return enqueue_request(&item);
}

ErrorCode safety_supervisor_vport(uint8_t enabled)
{
    if(enabled > 1 || !safety.lock)return HAL_INVALID_PARAM;
    hal_lock(safety.lock);
    ErrorCode err=ERR_OK;
    if(enabled) {
        PowerReading reading;
        err=safety.state == SAFETY_TRIPPED ? SAF_OVERCURRENT : !safety.config_ready ? HAL_BUSY : power_last_reading(&reading);
    }
    if(err == ERR_OK)err=hal_signal_write(SIGNAL_VPORT_EN,enabled);
    hal_unlock(safety.lock);return err;
}

ErrorCode safety_supervisor_note_row(RowId row,uint8_t used)
{
    if(row>=16 || !safety.lock)return HAL_INVALID_PARAM;
    hal_lock(safety.lock);
    if(used) {safety.user_rows |= (uint16_t)(1u<<row);safety.isolated_rows &= (uint16_t)~(1u<<row);}
    else {safety.user_rows &= (uint16_t)~(1u<<row);safety.known_rows |= (uint16_t)(1u<<row);safety.isolated_rows |= (uint16_t)(1u<<row);}
    hal_unlock(safety.lock);return ERR_OK;
}
static void intervene(ErrorCode code,const PowerReading *reading)
{
    (void)hal_safety_output_inhibit();
    hal_lock(safety.lock);
    if(safety.intervened) {hal_unlock(safety.lock);return;}
    safety.intervened=1;safety.state=SAFETY_TRIPPED;++safety.epoch;
    uint16_t unknown=(uint16_t)~safety.known_rows;
    uint16_t rows=safety.user_rows | safety.gate_rows | safety.matrix_rows | safety.locked_rows | unknown;
    safety.locked_rows |= rows;safety.isolated_rows &= (uint16_t)~rows;safety.urgent_rows |= rows;
    safety.urgent_matrix_rows |= safety.matrix_rows | unknown;
    int32_t ma=reading && isfinite(reading->amps) ? (int32_t)lroundf(reading->amps*1000.0f) : 0;
    Intervention record={hal_time_us(),code,rows,ma};
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
    uint64_t sample=reading?reading->timestamp_us:0;
    uint64_t age=record.timestamp_us>=sample?record.timestamp_us-sample:UINT64_MAX;
    sbb_safety_freshness_diag.at_us=record.timestamp_us;
    sbb_safety_freshness_diag.sample_us=sample;
    sbb_safety_freshness_diag.age_us=age>UINT32_MAX?UINT32_MAX:(uint32_t)age;
    sbb_safety_freshness_diag.code=code;sbb_safety_freshness_diag.rows=rows;
    sbb_safety_freshness_diag.status=reading?reading->status:PWR_READING_FAILED;
#endif
    safety.history[safety.history_head]=record;safety.history_head=(safety.history_head+1)%16;
    if(safety.history_count<16)++safety.history_count;
    hal_unlock(safety.lock);
    (void)hal_pwm_stop((PinRef){1,SIGNAL_GEN_PWM});
    (void)hal_analog_write(SIGNAL_GEN_PWM,0);
    /* Immediate task-side pin override; publisher callbacks remain atomic-only. */
    for(unsigned row=0;row<16;++row)if(rows & (1u<<row))(void)hal_pin_mode(row,PIN_INPUT);
    uint8_t event[8]={(uint8_t)code,(uint8_t)(code>>8),(uint8_t)rows,(uint8_t)(rows>>8),
        (uint8_t)ma,(uint8_t)((uint32_t)ma>>8),(uint8_t)((uint32_t)ma>>16),(uint8_t)((uint32_t)ma>>24)};
    (void)internal_bus_publish(TOPIC_SAFETY_FAULT,LOG_SOURCE_SAFETY_SUPERVISOR,event,8);
    diagnostics_log(LOG_ERROR,LOG_SOURCE_SAFETY_SUPERVISOR,0xf008,code,ma);
}
static ErrorCode on_alert(void)
{
    if(!safety.lock)return HAL_INVALID_PARAM;
    PowerReading reading;(void)power_last_reading(&reading);
    intervene(SAF_SHORT_CIRCUIT,&reading);publish_state();return SAF_SHORT_CIRCUIT;
}
ErrorCode safety_supervisor_locked_rows(uint16_t *mask)
{
    if(!mask || !safety.lock)return HAL_INVALID_PARAM;
    hal_lock(safety.lock);*mask=safety.locked_rows;hal_unlock(safety.lock);return ERR_OK;
}
ErrorCode safety_supervisor_history(Intervention *out,uint8_t capacity,uint8_t *count)
{
    if(!count || (capacity && !out) || !safety.lock)return HAL_INVALID_PARAM;
    hal_lock(safety.lock);uint8_t n=capacity < safety.history_count ? capacity : safety.history_count;
    uint8_t from=(safety.history_head+16-n)%16;
    for(unsigned i=0;i<n;++i)out[i]=safety.history[(from+i)%16];
    *count=n;hal_unlock(safety.lock);return ERR_OK;
}

/* SAF-04: TX state is Safety-owned; the IO lock also serializes synchronous
 * recovery and comm persistence transitions without holding it during NVS. */
ErrorCode safety_supervisor_round(void)
{
    if(!safety.io)return HAL_INVALID_PARAM;
    if(atomic_load(&limit_changed)) {
        uint8_t bytes[2]={0};uint16_t len,current=0;
        ErrorCode read=settings_read(SETTING_USER_CURRENT_LIMIT_MA,bytes,2,&len);
        uint16_t target=(uint16_t)(bytes[0]|((uint16_t)bytes[1]<<8));
        ErrorCode state=safety_supervisor_limit_state(&current);
        if(read!=ERR_OK || (state!=HAL_BUSY && (target==current || safety_supervisor_set_user_limit(target)!=HAL_BUSY)))atomic_store(&limit_changed,0);
    }
    hal_lock(safety.io);ErrorCode err=safety_round();hal_unlock(safety.io);return err;
}
ErrorCode safety_supervisor_on_completion(const HalCompletion *done)
{
    if(!safety.io)return HAL_INVALID_PARAM;
    hal_lock(safety.io);ErrorCode err=on_completion(done);hal_unlock(safety.io);return err;
}
ErrorCode safety_supervisor_on_alert(void)
{
    if(!safety.io)return HAL_INVALID_PARAM;
    hal_lock(safety.io);ErrorCode err=on_alert();hal_unlock(safety.io);return err;
}
ErrorCode safety_supervisor_recover(OwnerId who)
{
    if(!safety.io)return SAF_RECOVER_REFUSED;
    hal_lock(safety.io);hal_lock(safety.lock);
    PowerReading reading;uint8_t active=1,latched=1;
    ErrorCode err=power_last_reading(&reading);
    if(err==ERR_OK)err=hal_safety_alert_state(&active,&latched);
    uint64_t now=hal_time_us();unsigned recent=0;
    for(unsigned i=0;i<safety.recovery_count;++i)if(now-safety.recoveries[i]<60000000u)recent++;
    if(err!=ERR_OK || active || !safety.config_ready || safety.limit_stage!=LIMIT_IDLE ||
       (!safety.intervened && !safety.locked_rows) || safety.isolated_rows!=0xffff ||
       safety.user_rows || safety.gate_rows || safety.matrix_rows || safety.active || safety.held ||
       safety.urgent_rows || safety.urgent_matrix_rows ||
       (uint32_t)lroundf(fabsf(reading.amps)*1000000.0f) > (uint32_t)safety.limit_ma*1000u ||
       (who!=OWNER_FLOW && recent>=3))err=SAF_RECOVER_REFUSED;
    if(err==SAF_RECOVER_REFUSED && !active && (safety.intervened || safety.locked_rows) && safety.isolated_rows!=0xffff)
    {
#if defined(SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC) && SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC
        uint32_t next=atomic_load_explicit(&safety.recheck_epoch,memory_order_relaxed)+1u;
        atomic_store_explicit(&safety.recheck_epoch,next,memory_order_release);
#else
        ++safety.recheck_epoch;
#endif
    }
    uint8_t attempted=err==ERR_OK;
    if(err==ERR_OK)err=hal_safety_alert_clear();
    if(err==ERR_OK)err=hal_signal_write(SIGNAL_VPORT_EN,1);
    if(err==ERR_OK) {
        hal_safety_alert_state(&active,&latched);
        if(active || latched)err=SAF_RECOVER_REFUSED;
    }
    if(err==ERR_OK) {
        safety.locked_rows=0;safety.state=SAFETY_NORMAL;safety.intervened=safety.over=0;
        safety.recoveries[safety.recovery_head]=now;safety.recovery_head=(safety.recovery_head+1)%3;
        if(safety.recovery_count<3)safety.recovery_count++;
        ++safety.recovery_epoch;
#if defined(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT) && SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT
        atomic_store_explicit(&recovery_epoch_hint,safety.recovery_epoch,memory_order_release);
#endif
    } else if(attempted)(void)hal_safety_output_inhibit();
    hal_unlock(safety.lock);hal_unlock(safety.io);
    if(err==ERR_OK)publish_state();
    return err==ERR_OK ? ERR_OK : SAF_RECOVER_REFUSED;
}
ErrorCode safety_supervisor_recovery_state(uint32_t *epoch,uint8_t *ready)
{
    if(!epoch || !ready || !safety.lock)return HAL_INVALID_PARAM;
    hal_lock(safety.lock);uint8_t active=0,latched=0;
    hal_safety_alert_state(&active,&latched);
    *epoch=safety.recovery_epoch;*ready=safety.state!=SAFETY_TRIPPED && !safety.locked_rows &&
        safety.config_ready && !active && !latched;
    hal_unlock(safety.lock);return ERR_OK;
}
ErrorCode safety_supervisor_set_user_limit(uint16_t ma)
{
    if(!safety.io || ma<50 || ma>safety.fixed_ma)return SYS_INVALID_VALUE;
    hal_lock(safety.io);hal_lock(safety.lock);
    ErrorCode err=safety.limit_stage!=LIMIT_IDLE || !safety.config_ready ? HAL_BUSY : ERR_OK;
    if(err==ERR_OK) {safety.limit_target=ma;safety.limit_error=ERR_OK;safety.limit_stage=LIMIT_PENDING;}
    hal_unlock(safety.lock);hal_unlock(safety.io);
    if(err==ERR_OK)wake_requests();
    return err;
}
ErrorCode safety_supervisor_limit_state(uint16_t *effective)
{
    if(!effective || !safety.io)return HAL_INVALID_PARAM;
    hal_lock(safety.io);*effective=safety.limit_ma;
    ErrorCode err=safety.limit_error ? safety.limit_error : safety.limit_stage!=LIMIT_IDLE ? HAL_BUSY : ERR_OK;
    hal_unlock(safety.io);return err;
}
ErrorCode safety_supervisor_comm_round(void)
{
    if(!safety.io)return HAL_INVALID_PARAM;
    hal_lock(safety.io);
    if(safety.limit_stage!=LIMIT_PERSIST) {hal_unlock(safety.io);return ERR_OK;}
    uint16_t target=safety.limit_target;safety.limit_stage=LIMIT_WRITING;
    hal_unlock(safety.io);
    ErrorCode err=settings_write(0x11,(uint8_t *)&target,2,LOG_SOURCE_SAFETY_SUPERVISOR);
    hal_lock(safety.io);hal_lock(safety.lock);
    if(err==ERR_OK) {safety.limit_ma=target;safety.config_ready=1;safety.limit_stage=LIMIT_IDLE;}
    else {
        safety.limit_error=err;safety.limit_stage=LIMIT_ROLLBACK;
        safety.config_limit=safety.limit_old;safety.config_phase=1;safety.config_retry_at=0;
    }
    hal_unlock(safety.lock);hal_unlock(safety.io);
    if(err!=ERR_OK)wake_requests(); /* Rollback configuration remains event-driven. */
    return err;
}

uint32_t safety_supervisor_recheck_epoch(void)
{
    if(!safety.lock)return 0;
#if defined(SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC) && SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC
    return atomic_load_explicit(&safety.recheck_epoch,memory_order_acquire);
#else
    hal_lock(safety.lock);uint32_t epoch=safety.recheck_epoch;hal_unlock(safety.lock);return epoch;
#endif
}

ErrorCode safety_supervisor_startup_fault(void)
{
    if(!safety.io)return HAL_INVALID_PARAM;
    PowerReading reading={0};(void)power_last_reading(&reading);
    hal_lock(safety.io);intervene(SYS_HARDWARE_CHECK,&reading);publish_state();hal_unlock(safety.io);return ERR_OK;
}

/* Safety-context only: System uses an atomic acknowledgement in entry instead
 * of taking these locks when Safety itself may be the stalled context. */
ErrorCode safety_supervisor_shutdown_begin(void)
{
    PowerReading reading={0};
    hal_lock(safety.io);
    intervene(SYS_WATCHDOG,&reading);
    safety.shutdown=1;safety.verified_rows=0;safety.shutdown_error=ERR_OK;
    hal_lock(safety.lock);
    safety.locked_rows=0xffff;safety.urgent_rows=0xffff;safety.urgent_matrix_rows=0xffff;
    hal_unlock(safety.lock);
    hal_unlock(safety.io);return ERR_OK;
}
ErrorCode safety_supervisor_shutdown_poll(void)
{
    hal_lock(safety.io);
    ErrorCode err=!safety.shutdown?PRG_STATE_NOT_ALLOWED:
        (safety.active || safety.verify_pending || safety.urgent_rows || safety.urgent_matrix_rows)?HAL_BUSY:
        safety.shutdown_error!=ERR_OK?safety.shutdown_error:
        safety.verified_rows==0xffff?ERR_OK:HAL_IO;
    hal_unlock(safety.io);return err;
}
