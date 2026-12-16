/**
 * @file hal_pin_sim.c
 * @brief Simulated HAL "pin" and "analog": one entry per row.
 * Backlog: HAL-02.
 */
#include <string.h>
#include <stdatomic.h>

#include "error_codes.h"
#include "hal_analog.h"
#include "hal_pin.h"
#include "sim_control.h"
#include "sim_private.h"

#define ROW_COUNT 16
#define SIGNAL_COUNT 5

static _Atomic PinMode modes[ROW_COUNT];
static _Atomic uint8_t out_level[ROW_COUNT];
static _Atomic uint8_t in_level[ROW_COUNT];
static _Atomic uint16_t row_mv[ROW_COUNT];
static _Atomic uint8_t signals[SIGNAL_COUNT];
static atomic_flag alert_guard=ATOMIC_FLAG_INIT;
static uint8_t alert_armed,alert_latched,output_inhibited;
static HalQueue *alert_queue;
static void alert_enter(void) {while(atomic_flag_test_and_set_explicit(&alert_guard,memory_order_acquire)) {}}
static void alert_leave(void) {atomic_flag_clear_explicit(&alert_guard,memory_order_release);}
static uint16_t signal_mv[SIGNAL_COUNT];

static _Atomic unsigned analog_busy;
uint8_t sim_analog_claim(void) {unsigned free=0;return atomic_compare_exchange_strong(&analog_busy,&free,1);}
void sim_analog_release(void) {atomic_store(&analog_busy,0);}

/* Backlog: HAL-02. */
void sim_pin_reset(void)
{
    atomic_store(&analog_busy,0);sim_analog_finite_reset();
    for(unsigned row=0;row<ROW_COUNT;++row)atomic_store(&modes[row],PIN_INPUT);
    for(unsigned row=0;row<ROW_COUNT;++row) {
        atomic_store(&out_level[row],0);atomic_store(&in_level[row],0);atomic_store(&row_mv[row],0);
    }
    for(unsigned i=0;i<SIGNAL_COUNT;++i)atomic_store(&signals[i],0);
    atomic_store(&signals[SIGNAL_CURRENT_ALERT],1);
    atomic_flag_clear(&alert_guard);alert_armed=alert_latched=output_inhibited=0;alert_queue=NULL;
    memset(signal_mv, 0, sizeof signal_mv);
}

uint8_t sim_pin_level(RowId row)
{
    return modes[row] == PIN_OUTPUT ? out_level[row] : in_level[row];
}

void sim_pin_set_input(RowId row, uint8_t level)
{
    sim_sampler_input(row,level);
    uint8_t next=level?1:0;
    if(in_level[row]!=next)sim_capture_edge(row,next);
    in_level[row]=next;
}

void sim_set_row_level(RowId row, uint8_t level)
{
    if (row < ROW_COUNT) {
        sim_pin_set_input(row, level);
    }
}

uint8_t sim_get_row_level(RowId row)
{
    return row < ROW_COUNT ? sim_pin_level(row) : 0;
}

void sim_set_row_mv(RowId row, uint16_t mv)
{
    sim_sampler_voltage(row,mv);sim_analog_finite_voltage(row,mv);
    if (row < ROW_COUNT) {
        row_mv[row] = mv;
    }
}

uint8_t sim_get_signal(SignalId signal)
{
    return (unsigned)signal < SIGNAL_COUNT ? signals[signal] : 0;
}

ErrorCode hal_pin_mode(RowId row, PinMode mode)
{
    if (row >= ROW_COUNT || (unsigned)mode > PIN_INPUT_PULLUP) {
        return HAL_UNKNOWN_ID;
    }
    alert_enter();
    if(mode==PIN_OUTPUT && output_inhibited) {alert_leave();return SAF_OVERCURRENT;}
    modes[row]=mode;alert_leave();return ERR_OK;
}

ErrorCode hal_pin_write(RowId row, uint8_t level)
{
    if (row >= ROW_COUNT) {
        return HAL_UNKNOWN_ID;
    }
    out_level[row] = level ? 1 : 0;
    return ERR_OK;
}

ErrorCode hal_pin_read(RowId row, uint8_t *level)
{
    if (row >= ROW_COUNT || level == NULL) {
        return HAL_UNKNOWN_ID;
    }
    *level = sim_pin_level(row);
    return ERR_OK;
}

ErrorCode hal_signal_write(SignalId signal, uint8_t level)
{
    if ((unsigned)signal >= SIGNAL_COUNT || signal == SIGNAL_CURRENT_ALERT) {
        return HAL_UNKNOWN_ID;
    }
    alert_enter();
    ErrorCode err=signal==SIGNAL_VPORT_EN && level && output_inhibited ? SAF_OVERCURRENT : ERR_OK;
    if(err==ERR_OK)signals[signal]=level ? 1 : 0;
    alert_leave();return err;
}

ErrorCode hal_signal_read(SignalId signal, uint8_t *level)
{
    if ((unsigned)signal >= SIGNAL_COUNT || level == NULL) {
        return HAL_UNKNOWN_ID;
    }
    *level = signals[signal];
    return ERR_OK;
}

ErrorCode hal_analog_read(RowId row, uint16_t *mv)
{
    if (row >= ROW_COUNT || mv == NULL) {
        return HAL_UNKNOWN_ID;
    }
    if(!sim_analog_claim())return HAL_BUSY;
    *mv = row_mv[row];sim_analog_release();
    return ERR_OK;
}

ErrorCode hal_analog_write(SignalId signal, uint16_t mv)
{
    if (signal != SIGNAL_GEN_PWM) {
        return HAL_UNKNOWN_ID;
    }
    alert_enter();
    if(mv && output_inhibited) {alert_leave();return SAF_OVERCURRENT;}
    signal_mv[signal] = mv;alert_leave();
    return ERR_OK;
}

/* ROW-02: inspect MCU direction separately from expander gates. */
uint8_t sim_get_row_pin_mode(RowId row) { return row < ROW_COUNT ? (uint8_t)modes[row] : 0xff; }

/* SAF-02: no context step/time advance is needed to cut EN. */
void sim_trigger_alert(void)
{
    alert_enter();signals[SIGNAL_CURRENT_ALERT]=0;
    uint8_t notify=alert_armed && !alert_latched;
    if(alert_armed) {signals[SIGNAL_VPORT_EN]=0;alert_latched=output_inhibited=1;}
    HalQueue *queue=alert_queue;alert_leave();
    if(notify && queue) {HalCompletion c={HAL_OPERATION_SAFETY_ALERT,ERR_OK,0};(void)hal_queue_send(queue,&c);}
}
void sim_clear_alert(void) {atomic_store(&signals[SIGNAL_CURRENT_ALERT],1);}
ErrorCode hal_safety_alert_arm(HalQueue *queue)
{
    if(!queue)return HAL_INVALID_PARAM;
    alert_enter();alert_queue=queue;alert_armed=1;uint8_t active=!signals[SIGNAL_CURRENT_ALERT];alert_leave();
    if(active)sim_trigger_alert();
    return ERR_OK;
}
ErrorCode hal_safety_alert_state(uint8_t *active,uint8_t *latched)
{
    if(!active || !latched)return HAL_INVALID_PARAM;
    alert_enter();*active=!signals[SIGNAL_CURRENT_ALERT];*latched=alert_latched;uint8_t armed=alert_armed;alert_leave();
    return armed ? ERR_OK : HAL_INVALID_PARAM;
}
ErrorCode hal_safety_output_inhibit(void)
{
    alert_enter();output_inhibited=1;signals[SIGNAL_VPORT_EN]=0;uint8_t armed=alert_armed;alert_leave();
    return armed ? ERR_OK : HAL_INVALID_PARAM;
}
ErrorCode hal_safety_alert_clear(void)
{
    alert_enter();ErrorCode err=!alert_armed || !signals[SIGNAL_CURRENT_ALERT] ? SAF_RECOVER_REFUSED : ERR_OK;
    if(err==ERR_OK)alert_latched=output_inhibited=0;
    alert_leave();return err;
}

ErrorCode hal_safety_output_state(uint8_t *inhibited)
{
    if(!inhibited)return HAL_INVALID_PARAM;
    alert_enter();*inhibited=output_inhibited;alert_leave();return ERR_OK;
}

uint16_t sim_get_reference_mv(void)
{
    alert_enter();uint16_t mv=signal_mv[SIGNAL_GEN_PWM];alert_leave();return mv;
}
