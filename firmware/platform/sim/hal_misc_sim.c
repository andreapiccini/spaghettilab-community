/**
 * @file hal_misc_sim.c
 * @brief Simulated HAL "pulse", "pwm_capture", "led_strip" and "radio".
 *        Long operations finish after their duration with ERR_OK.
 *        Backlog: HAL-02.
 */
#include <string.h>
#include <stdatomic.h>

#include "error_codes.h"
#include "hal_led_strip.h"
#include "hal_pulse.h"
#include "hal_pwm_capture.h"
#include "hal_system.h"
#include "sim_control.h"
#include "sim_private.h"

#define ROW_COUNT 16
#define LED_OP_US 500
#define PULSE_MAX_ITEMS 256

static uint8_t leds[16][3];
static uint8_t ledsPending[16][3];
static uint8_t ledActive;
static uint32_t ledWrites;
static uint8_t ledFail;
static atomic_flag ledGuard = ATOMIC_FLAG_INIT;

static void ledEnter(void)
{
    while (atomic_flag_test_and_set_explicit(&ledGuard, memory_order_acquire))
    {
    }
}

static void ledLeave(void)
{
    atomic_flag_clear_explicit(&ledGuard, memory_order_release);
}

static struct
{
    PinRef pin;
    uint8_t used;
    uint32_t hz;
    uint16_t duty;
} pwm[4];

static atomic_flag pwm_guard = ATOMIC_FLAG_INIT;
static PinRef pwmStopFaultPin;
static ErrorCode pwmStopFault;

static void pwmEnter(void)
{
    while (atomic_flag_test_and_set_explicit(&pwm_guard, memory_order_acquire))
    {
    }
}

static void pwmLeave(void)
{
    atomic_flag_clear_explicit(&pwm_guard, memory_order_release);
}

void simPulseReset(void);
void simCaptureReset(void);

void simMiscReset(void)
{
    simPulseReset();
    simCaptureReset();
    simSamplerReset();
    memset(pwm, 0, sizeof pwm);
    pwmStopFault = ERR_OK;
    atomic_flag_clear(&pwm_guard);
    ledActive = 0;
    ledWrites = 0;
    ledFail = 0;
    atomic_flag_clear(&ledGuard);
    memset(leds, 0, sizeof leds);
    memset(ledsPending, 0, sizeof ledsPending);
}

static uint8_t pwmValid(PinRef pin)
{
    int resultMatches;
    resultMatches = (pin.is_signal <= 1) != 0;
    if (resultMatches)
    {
        if (pin.is_signal)
        {
            resultMatches = (pin.id == SIGNAL_GEN_PWM) != 0;
        }
        else
        {
            resultMatches = (pin.id < 16) != 0;
        }
    }
    return resultMatches;
}

ErrorCode hal_pwm_start(PinRef pin, uint32_t hz, uint16_t duty, uint32_t *actual)
{
    if (!pwmValid(pin))
    {
        return HAL_UNKNOWN_ID;
    }
    if (!hz || hz > 40000000 || duty > 1000)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t inhibited;
    ErrorCode err = hal_safety_output_state(&inhibited);
    if (err != ERR_OK || inhibited)
    {
        if (err == ERR_OK)
        {
            return SAF_OVERCURRENT;
        }
        else
        {
            return err;
        }
    }
    pwmEnter();
    int slot = -1;

    for (unsigned i = 0; i < 4; ++i)
    {
        if (pwm[i].used && pwm[i].pin.is_signal == pin.is_signal && pwm[i].pin.id == pin.id)
        {
            slot = (int)i;
        }
    }

    for (unsigned i = 0; i < 4 && slot < 0; ++i)
    {
        if (!pwm[i].used)
        {
            slot = (int)i;
        }
    }
    if (slot < 0)
    {
        pwmLeave();
        return HAL_BUSY;
    }
    pwm[slot].pin = pin;
    pwm[slot].used = 1;
    pwm[slot].hz = hz;
    pwm[slot].duty = duty;
    if (actual)
    {
        *actual = hz;
    }
    pwmLeave();
    err = hal_safety_output_state(&inhibited);
    if (err != ERR_OK || inhibited)
    {
        (void)hal_pwm_stop(pin);
        if (err == ERR_OK)
        {
            return SAF_OVERCURRENT;
        }
        else
        {
            return err;
        }
    }
    return ERR_OK;
}

ErrorCode hal_pwm_stop(PinRef pin)
{
    if (!pwmValid(pin))
    {
        return HAL_UNKNOWN_ID;
    }
    pwmEnter();
    if (pwmStopFault && pin.is_signal == pwmStopFaultPin.is_signal && pin.id == pwmStopFaultPin.id)
    {
        ErrorCode err = pwmStopFault;
        pwmLeave();
        return err;
    }

    for (unsigned i = 0; i < 4; ++i)
    {
        if (pwm[i].pin.is_signal == pin.is_signal && pwm[i].pin.id == pin.id)
        {
            pwm[i].used = 0;
        }
    }
    pwmLeave();
    return ERR_OK;
}

void simPwmStopError(PinRef pin, ErrorCode error)
{
    pwmEnter();
    pwmStopFaultPin = pin;
    pwmStopFault = error;
    pwmLeave();
}

ErrorCode simGetPwm(PinRef pin, uint32_t *hz, uint16_t *duty)
{
    if (!hz || !duty)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = HAL_EMPTY;
    pwmEnter();

    for (unsigned i = 0; i < 4; ++i)
    {
        if (pwm[i].used && pwm[i].pin.is_signal == pin.is_signal && pwm[i].pin.id == pin.id)
        {
            *hz = pwm[i].hz;
            *duty = pwm[i].duty;
            err = ERR_OK;
        }
    }
    pwmLeave();
    return err;
}

static void ledFinish(void *arg)
{
    (void)arg;
    ledEnter();
    memcpy(leds, ledsPending, sizeof leds);
    ledActive = 0;
    ledLeave();
}

/* Backlog: HAL-02. The chain shows the colours after 500 us. */
ErrorCode hal_led_strip_write(const uint8_t colors[16][3], Completion done)
{
    if (colors == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    ledEnter();
    if (ledFail)
    {
        ledFail = 0;
        ledLeave();
        return HAL_IO;
    }
    if (ledActive)
    {
        ledLeave();
        return HAL_BUSY;
    }
    memcpy(ledsPending, colors, sizeof ledsPending);
    ErrorCode err = simOpSchedule(done, LED_OP_US, ERR_OK, 0, ledFinish, NULL);
    if (err == ERR_OK)
    {
        ledActive = 1;
        ledWrites++;
    }
    ledLeave();
    return err;
}

void simGetLeds(uint8_t colors[16][3])
{
    ledEnter();
    memcpy(colors, leds, sizeof leds);
    ledLeave();
}

/* LED-01: count accepted LED transactions for cadence/backpressure tests. */
uint32_t simLedWriteCount(void)
{
    ledEnter();
    uint32_t n = ledWrites;
    ledLeave();
    return n;
}

void simLedFailNext(void)
{
    ledEnter();
    ledFail = 1;
    ledLeave();
}
