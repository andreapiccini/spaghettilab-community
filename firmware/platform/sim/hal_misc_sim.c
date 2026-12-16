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
static uint8_t leds_pending[16][3],led_active;
static uint32_t led_writes;
static uint8_t led_fail;
static atomic_flag led_guard=ATOMIC_FLAG_INIT;
static void led_enter(void) { while(atomic_flag_test_and_set_explicit(&led_guard,memory_order_acquire)) {} }
static void led_leave(void) { atomic_flag_clear_explicit(&led_guard,memory_order_release); }

static struct {PinRef pin;uint8_t used;uint32_t hz;uint16_t duty;} pwm[4];
static atomic_flag pwm_guard=ATOMIC_FLAG_INIT;
static PinRef pwm_stop_fault_pin;static ErrorCode pwm_stop_fault;
static void pwm_enter(void) {while(atomic_flag_test_and_set_explicit(&pwm_guard,memory_order_acquire)) {}}
static void pwm_leave(void) {atomic_flag_clear_explicit(&pwm_guard,memory_order_release);}
void sim_pulse_reset(void);
void sim_capture_reset(void);
void sim_misc_reset(void)
{
    sim_pulse_reset();sim_capture_reset();sim_sampler_reset();
    memset(pwm,0,sizeof pwm);pwm_stop_fault=ERR_OK;atomic_flag_clear(&pwm_guard);
    led_active=0;led_writes=0;led_fail=0;atomic_flag_clear(&led_guard);
    memset(leds, 0, sizeof leds);
    memset(leds_pending, 0, sizeof leds_pending);
}

static uint8_t pwm_valid(PinRef pin) {return pin.is_signal<=1 && (pin.is_signal?pin.id==SIGNAL_GEN_PWM:pin.id<16);}
ErrorCode hal_pwm_start(PinRef pin,uint32_t hz,uint16_t duty,uint32_t *actual)
{
    if(!pwm_valid(pin))return HAL_UNKNOWN_ID;
    if(!hz || hz>40000000 || duty>1000)return HAL_INVALID_PARAM;
    uint8_t inhibited;ErrorCode err=hal_safety_output_state(&inhibited);
    if(err!=ERR_OK || inhibited)return err==ERR_OK?SAF_OVERCURRENT:err;
    pwm_enter();int slot=-1;
    for(unsigned i=0;i<4;++i)if(pwm[i].used && pwm[i].pin.is_signal==pin.is_signal && pwm[i].pin.id==pin.id)slot=(int)i;
    for(unsigned i=0;i<4 && slot<0;++i)if(!pwm[i].used)slot=(int)i;
    if(slot<0) {pwm_leave();return HAL_BUSY;}
    pwm[slot].pin=pin;pwm[slot].used=1;pwm[slot].hz=hz;pwm[slot].duty=duty;
    if(actual)*actual=hz;
    pwm_leave();err=hal_safety_output_state(&inhibited);
    if(err!=ERR_OK || inhibited) {(void)hal_pwm_stop(pin);return err==ERR_OK?SAF_OVERCURRENT:err;}
    return ERR_OK;
}
ErrorCode hal_pwm_stop(PinRef pin)
{
    if(!pwm_valid(pin))return HAL_UNKNOWN_ID;
    pwm_enter();
    if(pwm_stop_fault && pin.is_signal==pwm_stop_fault_pin.is_signal && pin.id==pwm_stop_fault_pin.id) {ErrorCode err=pwm_stop_fault;pwm_leave();return err;}
    for(unsigned i=0;i<4;++i)if(pwm[i].pin.is_signal==pin.is_signal && pwm[i].pin.id==pin.id)pwm[i].used=0;
    pwm_leave();return ERR_OK;
}
void sim_pwm_stop_error(PinRef pin,ErrorCode error)
{pwm_enter();pwm_stop_fault_pin=pin;pwm_stop_fault=error;pwm_leave();}
ErrorCode sim_get_pwm(PinRef pin,uint32_t *hz,uint16_t *duty)
{
    if(!hz || !duty)return HAL_INVALID_PARAM;
    ErrorCode err=HAL_EMPTY;pwm_enter();
    for(unsigned i=0;i<4;++i)if(pwm[i].used && pwm[i].pin.is_signal==pin.is_signal && pwm[i].pin.id==pin.id) {*hz=pwm[i].hz;*duty=pwm[i].duty;err=ERR_OK;}
    pwm_leave();return err;
}

static void led_finish(void *arg)
{
    (void)arg;
    led_enter();memcpy(leds, leds_pending, sizeof leds);led_active=0;led_leave();
}

/* Backlog: HAL-02. The chain shows the colours after 500 us. */
ErrorCode hal_led_strip_write(const uint8_t colors[16][3], Completion done)
{
    if (colors == NULL) {
        return HAL_INVALID_PARAM;
    }
    led_enter();
    if(led_fail) {led_fail=0;led_leave();return HAL_IO;}
    if(led_active) {led_leave();return HAL_BUSY;}
    memcpy(leds_pending, colors, sizeof leds_pending);
    ErrorCode err=sim_op_schedule(done,LED_OP_US,ERR_OK,0,led_finish,NULL);
    if(err==ERR_OK) {led_active=1;led_writes++;}
    led_leave();return err;
}

void sim_get_leds(uint8_t colors[16][3])
{
    led_enter();memcpy(colors, leds, sizeof leds);led_leave();
}

/* LED-01: count accepted LED transactions for cadence/backpressure tests. */
uint32_t sim_led_write_count(void) {led_enter();uint32_t n=led_writes;led_leave();return n;}

void sim_led_fail_next(void) {led_enter();led_fail=1;led_leave();}
