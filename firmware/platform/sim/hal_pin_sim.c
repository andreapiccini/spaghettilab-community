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
static _Atomic uint8_t inLevel[ROW_COUNT];
static _Atomic uint16_t rowMv[ROW_COUNT];
static _Atomic uint8_t signals[SIGNAL_COUNT];
static atomic_flag alertGuard = ATOMIC_FLAG_INIT;
static uint8_t alertArmed;
static uint8_t alertLatched;
static uint8_t outputInhibited;
static HalQueue *alertQueue;

static void alertEnter(void)
{
    while (atomic_flag_test_and_set_explicit(&alertGuard, memory_order_acquire))
    {
    }
}

static void alertLeave(void)
{
    atomic_flag_clear_explicit(&alertGuard, memory_order_release);
}

static uint16_t signalMv[SIGNAL_COUNT];

static _Atomic unsigned analog_busy;

uint8_t simAnalogClaim(void)
{
    unsigned free = 0;
    return atomic_compare_exchange_strong(&analog_busy, &free, 1);
}

void simAnalogRelease(void)
{
    atomic_store(&analog_busy, 0);
}

/* Backlog: HAL-02. */
void simPinReset(void)
{
    atomic_store(&analog_busy, 0);
    simAnalogFiniteReset();

    for (unsigned row = 0; row < ROW_COUNT; ++row)
    {
        atomic_store(&modes[row], PIN_INPUT);
    }

    for (unsigned row = 0; row < ROW_COUNT; ++row)
    {
        atomic_store(&out_level[row], 0);
        atomic_store(&inLevel[row], 0);
        atomic_store(&rowMv[row], 0);
    }

    for (unsigned i = 0; i < SIGNAL_COUNT; ++i)
    {
        atomic_store(&signals[i], 0);
    }
    atomic_store(&signals[SIGNAL_CURRENT_ALERT], 1);
    atomic_flag_clear(&alertGuard);
    alertArmed = alertLatched = outputInhibited = 0;
    alertQueue = NULL;
    memset(signalMv, 0, sizeof signalMv);
}

uint8_t simPinLevel(RowId row)
{
    if (modes[row] == PIN_OUTPUT)
    {
        return out_level[row];
    }
    else
    {
        return inLevel[row];
    }
}

void simPinSetInput(RowId row, uint8_t level)
{
    simSamplerInput(row, level);
    uint8_t next;
    if (level)
    {
        next = 1;
    }
    else
    {
        next = 0;
    }
    if (inLevel[row] != next)
    {
        simCaptureEdge(row, next);
    }
    inLevel[row] = next;
}

void simSetRowLevel(RowId row, uint8_t level)
{
    if (row < ROW_COUNT)
    {
        simPinSetInput(row, level);
    }
}

uint8_t simGetRowLevel(RowId row)
{
    if (row < ROW_COUNT)
    {
        return simPinLevel(row);
    }
    else
    {
        return 0;
    }
}

void simSetRowMv(RowId row, uint16_t mv)
{
    simSamplerVoltage(row, mv);
    simAnalogFiniteVoltage(row, mv);
    if (row < ROW_COUNT)
    {
        rowMv[row] = mv;
    }
}

uint8_t simGetSignal(SignalId signal)
{
    if ((unsigned)signal < SIGNAL_COUNT)
    {
        return signals[signal];
    }
    else
    {
        return 0;
    }
}

ErrorCode hal_pin_mode(RowId row, PinMode mode)
{
    if (row >= ROW_COUNT || (unsigned)mode > PIN_INPUT_PULLUP)
    {
        return HAL_UNKNOWN_ID;
    }
    alertEnter();
    if (mode == PIN_OUTPUT && outputInhibited)
    {
        alertLeave();
        return SAF_OVERCURRENT;
    }
    modes[row] = mode;
    alertLeave();
    return ERR_OK;
}

ErrorCode hal_pin_write(RowId row, uint8_t level)
{
    if (row >= ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    if (level)
    {
        out_level[row] = 1;
    }
    else
    {
        out_level[row] = 0;
    }
    return ERR_OK;
}

ErrorCode hal_pin_read(RowId row, uint8_t *level)
{
    if (row >= ROW_COUNT || level == NULL)
    {
        return HAL_UNKNOWN_ID;
    }
    *level = simPinLevel(row);
    return ERR_OK;
}

ErrorCode hal_signal_write(SignalId signal, uint8_t level)
{
    if ((unsigned)signal >= SIGNAL_COUNT || signal == SIGNAL_CURRENT_ALERT)
    {
        return HAL_UNKNOWN_ID;
    }
    alertEnter();
    ErrorCode err;
    if (signal == SIGNAL_VPORT_EN && level && outputInhibited)
    {
        err = SAF_OVERCURRENT;
    }
    else
    {
        err = ERR_OK;
    }
    if (err == ERR_OK)
    {
        if (level)
        {
            signals[signal] = 1;
        }
        else
        {
            signals[signal] = 0;
        }
    }
    alertLeave();
    return err;
}

ErrorCode hal_signal_read(SignalId signal, uint8_t *level)
{
    if ((unsigned)signal >= SIGNAL_COUNT || level == NULL)
    {
        return HAL_UNKNOWN_ID;
    }
    *level = signals[signal];
    return ERR_OK;
}

ErrorCode hal_analog_read(RowId row, uint16_t *mv)
{
    if (row >= ROW_COUNT || mv == NULL)
    {
        return HAL_UNKNOWN_ID;
    }
    if (!simAnalogClaim())
    {
        return HAL_BUSY;
    }
    *mv = rowMv[row];
    simAnalogRelease();
    return ERR_OK;
}

ErrorCode hal_analog_write(SignalId signal, uint16_t mv)
{
    if (signal != SIGNAL_GEN_PWM)
    {
        return HAL_UNKNOWN_ID;
    }
    alertEnter();
    if (mv && outputInhibited)
    {
        alertLeave();
        return SAF_OVERCURRENT;
    }
    signalMv[signal] = mv;
    alertLeave();
    return ERR_OK;
}

/* ROW-02: inspect MCU direction separately from expander gates. */
uint8_t simGetRowPinMode(RowId row)
{
    if (row < ROW_COUNT)
    {
        return (uint8_t)modes[row];
    }
    else
    {
        return 0xff;
    }
}

/* SAF-02: no context step/time advance is needed to cut EN. */
void simTriggerAlert(void)
{
    alertEnter();
    signals[SIGNAL_CURRENT_ALERT] = 0;
    uint8_t notify = alertArmed && !alertLatched;
    if (alertArmed)
    {
        signals[SIGNAL_VPORT_EN] = 0;
        alertLatched = outputInhibited = 1;
    }
    HalQueue *queue = alertQueue;
    alertLeave();
    if (notify && queue)
    {
        HalCompletion c = {HAL_OPERATION_SAFETY_ALERT, ERR_OK, 0};
        (void)hal_queue_send(queue, &c);
    }
}

void simClearAlert(void)
{
    atomic_store(&signals[SIGNAL_CURRENT_ALERT], 1);
}

ErrorCode hal_safety_alert_arm(HalQueue *queue)
{
    if (!queue)
    {
        return HAL_INVALID_PARAM;
    }
    alertEnter();
    alertQueue = queue;
    alertArmed = 1;
    uint8_t active = !signals[SIGNAL_CURRENT_ALERT];
    alertLeave();
    if (active)
    {
        simTriggerAlert();
    }
    return ERR_OK;
}

ErrorCode hal_safety_alert_state(uint8_t *active, uint8_t *latched)
{
    if (!active || !latched)
    {
        return HAL_INVALID_PARAM;
    }
    alertEnter();
    *active = !signals[SIGNAL_CURRENT_ALERT];
    *latched = alertLatched;
    uint8_t armed = alertArmed;
    alertLeave();
    if (armed)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_INVALID_PARAM;
    }
}

ErrorCode hal_safety_output_inhibit(void)
{
    alertEnter();
    outputInhibited = 1;
    signals[SIGNAL_VPORT_EN] = 0;
    uint8_t armed = alertArmed;
    alertLeave();
    if (armed)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_INVALID_PARAM;
    }
}

ErrorCode hal_safety_alert_clear(void)
{
    alertEnter();
    ErrorCode err;
    if (!alertArmed || !signals[SIGNAL_CURRENT_ALERT])
    {
        err = SAF_RECOVER_REFUSED;
    }
    else
    {
        err = ERR_OK;
    }
    if (err == ERR_OK)
    {
        alertLatched = outputInhibited = 0;
    }
    alertLeave();
    return err;
}

ErrorCode hal_safety_output_state(uint8_t *inhibited)
{
    if (!inhibited)
    {
        return HAL_INVALID_PARAM;
    }
    alertEnter();
    *inhibited = outputInhibited;
    alertLeave();
    return ERR_OK;
}

uint16_t simGetReferenceMv(void)
{
    alertEnter();
    uint16_t mv = signalMv[SIGNAL_GEN_PWM];
    alertLeave();
    return mv;
}
