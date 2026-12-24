/** INA226, 40 mOhm shunt, 62.5 uA current LSB. Backlog: PWR-01.
 * Register values: TI INA226 datasheet SBOS547B, sections 7.6.1 and 7.6.2.
 * Startup and acquisition never wait inside the Safety context. DEC-POWER-10HZ-20261219.
 */
#include <math.h>
#include <stdatomic.h>
#include <string.h>
#include "power.h"
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
#include "diagnostics.h"
#endif
#include "error_codes.h"
#include "hal_bus.h"
#include "hal_storage.h"
#include "settings.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "system_tables.h"

#define OP_BASE (0x8000u | (LOG_SOURCE_POWER << 8))
#define PERIOD_US 100000u
#define PAIR_MAX_US 3000u
#define CONVERSION_WAIT_US 1000u
#if defined(SBB_EXPERIMENT_POWER_PAIR_JOB) && SBB_EXPERIMENT_POWER_PAIR_JOB
#define PAIR_JOB 1
#else
#define PAIR_JOB 0
#endif
/* The bus driver has a 50 ms transaction timeout. Never reuse its buffers
 * on a software timeout: a late driver may still be writing into them. */
typedef enum { CONFIG, CALIBRATION, VOLTAGE, CURRENT } Phase;
static struct {
    HalQueue *queue;
    HalLock *lock;
    PowerReading reading;
    Phase phase;
    uint8_t pending, sequence, failures, configured;
    uint16_t operation;
    uint8_t tx[3], rx[2];
    uint16_t voltage;
    float current_gain, offset_ma, voltage_gain;
    uint64_t next_cycle, next_publish, cycle_started;
    /* Both refresh request fields and reading_started are protected by p.lock. */
    uint64_t refresh_not_before, reading_started;
    uint8_t refresh_pending;
#if PAIR_JOB
    HalBusRegisterPair pair;
#endif
} p;

#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
/* Power owner only. Debugger reads after the functional window, never a peer
 * firmware context. Observation must not replace any admission/time check. */
static struct {
    uint64_t last_round_us,max_round_at_us,last_sample_us,submitted_us,max_sample_at_us;
    uint32_t max_round_gap_us,max_queue_wait_us,max_callback_delay_us,max_sample_gap_us,max_due_lateness_us;
} sbb_power_freshness_diag;
_Static_assert(sizeof sbb_power_freshness_diag<=64,"Power freshness bench metadata");
static void freshness_max(uint32_t *maximum,uint64_t value)
{
    uint32_t bounded=value>UINT32_MAX?UINT32_MAX:(uint32_t)value;
    if(bounded>*maximum)*maximum=bounded;
}
#endif

#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
/* Same owner as p; no reader in another context and no new synchronization. */
static struct {uint64_t last;uint32_t sequence,pairs,errors,total_us,max_us;uint8_t overflow;} power_profile;
static void power_profile_report(uint64_t now)
{
    uint64_t span=now-power_profile.last;if(span<2000000u)return;
    power_profile.sequence=(power_profile.sequence+1u)&0x0fffffffu;
    diagnostics_log(LOG_INFO,LOG_SOURCE_POWER,LOG_MSG_CPU_PROFILE_WINDOW,
        (int32_t)(power_profile.sequence*4u+1u),span<=INT32_MAX?(int32_t)span:0);
    if(power_profile.overflow || span>INT32_MAX || power_profile.pairs>INT32_MAX || power_profile.errors>INT32_MAX || power_profile.total_us>INT32_MAX)
        diagnostics_log(LOG_INFO,LOG_SOURCE_POWER,LOG_MSG_CPU_PROFILE_OVERFLOW,HAL_IO,0);
    else {
        diagnostics_log(LOG_INFO,LOG_SOURCE_POWER,LOG_MSG_CPU_PROFILE_POWER_COUNTS,(int32_t)power_profile.pairs,(int32_t)power_profile.errors);
        diagnostics_log(LOG_INFO,LOG_SOURCE_POWER,LOG_MSG_CPU_PROFILE_POWER_WALL,(int32_t)power_profile.total_us,(int32_t)power_profile.max_us);
    }
    power_profile.last=now;power_profile.pairs=power_profile.errors=power_profile.total_us=power_profile.max_us=0;power_profile.overflow=0;
}
#endif
static atomic_uint calibration_changed;
static void settings_changed(uint8_t local,const Event *event)
{
    (void)local;if(event->len!=4)return;
    uint16_t key=(uint16_t)(event->data[0]|((uint16_t)event->data[1]<<8));
    if(key>=SETTING_CAL_CURRENT_GAIN && key<=SETTING_CAL_VOLTAGE_GAIN)atomic_store(&calibration_changed,1);
}
/* system.yaml encodes f32 metadata bounds in milli-units; NVS holds
 * actual f32 values: gain 0.9..1.1 and offset -10..10 mA. */
static float calibration(uint16_t key, float fallback, float low, float high)
{
    float value;
    uint16_t length = 0;
    if (settings_read(key, (uint8_t *)&value, sizeof value, &length) != ERR_OK ||
        length != sizeof value || !isfinite(value) || value < low || value > high)
        return fallback;
    return value;
}

ErrorCode power_init(HalQueue *queue)
{
    if (!queue) return HAL_INVALID_PARAM;
    memset(&p, 0, sizeof p);
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
    memset(&sbb_power_freshness_diag,0,sizeof sbb_power_freshness_diag);
#endif
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    power_profile.last=hal_time_us();power_profile.sequence=0;
    power_profile.pairs=power_profile.errors=power_profile.total_us=power_profile.max_us=0;power_profile.overflow=0;
#endif
    p.queue = queue;
    p.reading.status = PWR_READING_FAILED;
    p.current_gain = calibration(0x60, 1, .9f, 1.1f);
    p.offset_ma = calibration(0x61, 0, -10, 10);
    p.voltage_gain = calibration(0x62, 1, .9f, 1.1f);
    atomic_store(&calibration_changed,0);ErrorCode err=hal_lock_create(&p.lock);uint8_t sub;
    if(err==ERR_OK)err=internal_bus_add_subscriber(LOG_SOURCE_POWER,SUBSCRIBER_SYSTEM_ACTION,settings_changed,&sub);
    if(err==ERR_OK)err=internal_bus_subscribe(TOPIC_SETTINGS_CHANGED,sub,NULL);
    if(err==ERR_OK)err=power_quota_init();
    return err;
}

static ErrorCode reading_after(uint64_t not_before,PowerReading *reading)
{
    if (!reading) return HAL_INVALID_PARAM;
    if (!p.lock) { memset(reading, 0, sizeof *reading); return reading->status = PWR_READING_FAILED; }
    hal_lock(p.lock);
    *reading = p.reading;
    uint64_t started=p.reading_started;
    hal_unlock(p.lock);
    if (reading->status != ERR_OK || started < not_before ||
        hal_time_us() - reading->timestamp_us > POWER_READING_MAX_AGE_US)
        reading->status = PWR_READING_FAILED;
    return reading->status;
}

ErrorCode power_last_reading(PowerReading *reading) {return reading_after(0,reading);}
ErrorCode power_last_reading_after(uint64_t not_before,PowerReading *reading)
{return reading_after(not_before,reading);}
ErrorCode power_request_refresh(uint64_t not_before)
{
    if(!p.lock || not_before>hal_time_us())return HAL_INVALID_PARAM;
    hal_lock(p.lock);
    if(!p.refresh_pending || not_before>p.refresh_not_before)p.refresh_not_before=not_before;
    p.refresh_pending=1;
    hal_unlock(p.lock);
    /* A hint only: timer10ms is the fallback if the existing owner queue is full. */
    HalCompletion wake={HAL_OPERATION_WAKE,ERR_OK,0};
    (void)hal_queue_send(p.queue,&wake);
    return ERR_OK;
}

#if defined(SBB_EXPERIMENT_POWER_BOUNDED_RETRY) && SBB_EXPERIMENT_POWER_BOUNDED_RETRY
/* Diagnostic only in this experimental profile. Power owner writes, read
 * outside performance windows; no hot-path message, API or extra timer. */
static struct {
    uint32_t failures,fast_retries;uint64_t last_failure_us;
    uint32_t phase_status,pair_span_us,reading_age_us,previous_failures;
} sbb_power_retry_stats;
_Static_assert(sizeof sbb_power_retry_stats<=32,"Bounded recovery experiment metadata");
#endif
static void failure(ErrorCode cause)
{
    (void)cause;
#if defined(SBB_EXPERIMENT_POWER_BOUNDED_RETRY) && SBB_EXPERIMENT_POWER_BOUNDED_RETRY
    /* Post-fault metadata only: preserve the first failing SDK/completion
     * reason and actual span, without logging or changing retry/admission. */
    sbb_power_retry_stats.phase_status=((uint32_t)p.phase<<16)|(uint32_t)cause;
#if PAIR_JOB
    uint64_t span=p.pair.completed_us>=p.pair.started_us?p.pair.completed_us-p.pair.started_us:UINT64_MAX;
#else
    uint64_t span=hal_time_us()-p.cycle_started;
#endif
    uint64_t age=hal_time_us()-p.reading.timestamp_us;
    sbb_power_retry_stats.pair_span_us=span<=UINT32_MAX?(uint32_t)span:UINT32_MAX;
    sbb_power_retry_stats.reading_age_us=age<=UINT32_MAX?(uint32_t)age:UINT32_MAX;
    sbb_power_retry_stats.previous_failures=p.failures;
#endif
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    ++power_profile.errors;
#endif
    if (p.failures < 2) ++p.failures;
    if (p.failures >= 2) {
        hal_lock(p.lock);
        p.reading.status = PWR_READING_FAILED;
        hal_unlock(p.lock);
    }
    /* Retry configuration if startup did not complete, otherwise a new pair. */
    p.phase = p.configured ? VOLTAGE : CONFIG;
#if defined(SBB_EXPERIMENT_POWER_BOUNDED_RETRY) && SBB_EXPERIMENT_POWER_BOUNDED_RETRY
    uint64_t now=hal_time_us();uint8_t retry=p.configured && p.failures==1;
    p.next_cycle=now+(retry?20000u:PERIOD_US);
    if(sbb_power_retry_stats.failures<UINT32_MAX)++sbb_power_retry_stats.failures;
    if(retry && sbb_power_retry_stats.fast_retries<UINT32_MAX)++sbb_power_retry_stats.fast_retries;
    sbb_power_retry_stats.last_failure_us=now;
#else
    p.next_cycle = hal_time_us() + PERIOD_US;
#endif
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
#if defined(SBB_EXPERIMENT_POWER_BOUNDED_RETRY) && SBB_EXPERIMENT_POWER_BOUNDED_RETRY
    power_profile_report(now);
#else
    power_profile_report(p.next_cycle-PERIOD_US);
#endif
#endif
}

ErrorCode power_round(void)
{
    if (!p.queue) return HAL_INVALID_PARAM;
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
    uint64_t observed=hal_time_us(),previous=sbb_power_freshness_diag.last_round_us;
    if(previous && observed>=previous && observed-previous>sbb_power_freshness_diag.max_round_gap_us) {
        freshness_max(&sbb_power_freshness_diag.max_round_gap_us,observed-previous);
        sbb_power_freshness_diag.max_round_at_us=observed;
    }
    sbb_power_freshness_diag.last_round_us=observed;
    if(!p.pending && p.phase==VOLTAGE && observed>=p.next_cycle)
        freshness_max(&sbb_power_freshness_diag.max_due_lateness_us,observed-p.next_cycle);
#endif
    if(atomic_exchange(&calibration_changed,0)) {
        p.current_gain=calibration(0x60,1,.9f,1.1f);p.offset_ma=calibration(0x61,0,-10,10);p.voltage_gain=calibration(0x62,1,.9f,1.1f);
    }
    if (p.pending) return ERR_OK;
    uint8_t refresh=0;uint64_t now=hal_time_us();
    if(p.phase==VOLTAGE) {
        hal_lock(p.lock);
        if(p.refresh_pending && now>=p.refresh_not_before) {
            refresh=1;p.refresh_pending=0;
        }
        hal_unlock(p.lock);
    }
    if(!refresh && now<p.next_cycle)return ERR_OK;
    if(refresh)p.next_cycle=now; /* Both registers belong to this immediate pair. */
    uint16_t tx_len = 1, rx_len = 2;
    if (p.phase == CONFIG || p.phase == CALIBRATION) {
        uint16_t value = p.phase == CONFIG ? 0x4097u : 2048u;
        p.tx[0] = p.phase == CONFIG ? 0 : 5;
        p.tx[1] = (uint8_t)(value >> 8); p.tx[2] = (uint8_t)value;
        tx_len = 3; rx_len = 0;
    } else {
        p.tx[0] = p.phase == VOLTAGE ? 2 : 4;
        if (p.phase == VOLTAGE) p.cycle_started = hal_time_us();
    }
    p.operation = OP_BASE | ++p.sequence;
    Completion done = {p.queue, p.operation};
    p.pending = 1;
#if PAIR_JOB
    if(p.phase==VOLTAGE) {
        p.pair=(HalBusRegisterPair){.registers={2,4},.max_span_us=PAIR_MAX_US};
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
        sbb_power_freshness_diag.submitted_us=hal_time_us();
#endif
        ErrorCode err=hal_bus_read_register_pair(BUS_I2C_INTERNAL,0x40,&p.pair,done);
        if(err!=ERR_OK){p.pending=0;failure(err);}
        return err;
    }
#endif
    ErrorCode err = hal_bus_transfer(BUS_I2C_INTERNAL, 0x40, p.tx, tx_len,
                                      rx_len ? p.rx : NULL, rx_len, done);
    if (err != ERR_OK) { p.pending = 0; failure(err); }
    return err;
}

ErrorCode power_on_completion(const HalCompletion *item)
{
    if (!item) return HAL_INVALID_PARAM;
    if (!p.pending || item->operation_id != p.operation) return ERR_OK;
    p.pending = 0;
    uint16_t expected = p.phase <= CALIBRATION ? 0 : 2;
#if PAIR_JOB
    if(p.phase==VOLTAGE)expected=4;
#endif
    if (item->status != ERR_OK || item->length != expected) {
        failure(item->status != ERR_OK ? item->status : PWR_READING_FAILED);
        return item->status != ERR_OK ? item->status : PWR_READING_FAILED;
    }
    if (p.phase == CONFIG) p.phase = CALIBRATION;
    else if (p.phase == CALIBRATION) {
        p.configured = 1; p.phase = VOLTAGE;
        /* Allow a complete 332 + 332 us conversion after configuration. */
        p.next_cycle = hal_time_us() + CONVERSION_WAIT_US;
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
        power_profile_report(p.next_cycle-CONVERSION_WAIT_US);
#endif
    }
#if !PAIR_JOB
    else if (p.phase == VOLTAGE) {
        p.voltage = (uint16_t)((p.rx[0] << 8) | p.rx[1]);
        p.phase = CURRENT;
    } else {
        if (hal_time_us() - p.cycle_started > PAIR_MAX_US) {
            failure(PWR_READING_FAILED); return PWR_READING_FAILED;
        }
        uint16_t raw = (uint16_t)((p.rx[0] << 8) | p.rx[1]);
        uint64_t completed=hal_time_us();
#else
    else {
        p.cycle_started=p.pair.started_us;
        uint64_t completed=p.pair.completed_us;
        if(completed<p.cycle_started || completed>hal_time_us() ||
           completed-p.cycle_started>PAIR_MAX_US) {
            failure(PWR_READING_FAILED);return PWR_READING_FAILED;
        }
        p.voltage=(uint16_t)((p.pair.data[0]<<8)|p.pair.data[1]);
        uint16_t raw=(uint16_t)((p.pair.data[2]<<8)|p.pair.data[3]);
#endif
        /* Explicit sign extension, independent of unsigned-to-signed casts. */
        int32_t signed_raw = raw < 0x8000 ? raw : (int32_t)raw - 65536;
        PowerReading reading = {
            p.voltage * 0.00125f * p.voltage_gain,
            signed_raw * 0.0000625f * p.current_gain + p.offset_ma * 0.001f,
            completed, ERR_OK
        };
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
        uint64_t consumed=hal_time_us();
        if(consumed>=completed)freshness_max(&sbb_power_freshness_diag.max_callback_delay_us,consumed-completed);
        if(sbb_power_freshness_diag.last_sample_us && completed>=sbb_power_freshness_diag.last_sample_us &&
           completed-sbb_power_freshness_diag.last_sample_us>sbb_power_freshness_diag.max_sample_gap_us) {
            freshness_max(&sbb_power_freshness_diag.max_sample_gap_us,completed-sbb_power_freshness_diag.last_sample_us);
            sbb_power_freshness_diag.max_sample_at_us=completed;
        }
        sbb_power_freshness_diag.last_sample_us=completed;
#if PAIR_JOB
        if(p.pair.started_us>=sbb_power_freshness_diag.submitted_us)
            freshness_max(&sbb_power_freshness_diag.max_queue_wait_us,p.pair.started_us-sbb_power_freshness_diag.submitted_us);
#endif
#endif
        hal_lock(p.lock); p.reading = reading;p.reading_started=p.cycle_started;hal_unlock(p.lock);
        p.failures = 0;
        p.phase = VOLTAGE;
        p.next_cycle = p.cycle_started + PERIOD_US;
        if (reading.timestamp_us >= p.next_publish) {
            (void)internal_bus_publish(1, LOG_SOURCE_POWER, (uint8_t *)&reading.volts, 4);
            (void)internal_bus_publish(2, LOG_SOURCE_POWER, (uint8_t *)&reading.amps, 4);
            p.next_publish = reading.timestamp_us + 100000u;
        }
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
        uint64_t pair_us=reading.timestamp_us-p.cycle_started;++power_profile.pairs;
        if(pair_us>UINT32_MAX || pair_us>UINT32_MAX-power_profile.total_us)power_profile.overflow=1;
        else power_profile.total_us+=(uint32_t)pair_us;
        if(pair_us>power_profile.max_us)power_profile.max_us=pair_us<=INT32_MAX?(uint32_t)pair_us:INT32_MAX;
        power_profile_report(reading.timestamp_us);
#endif
    }
    /* Chaining the second register read avoids an extra 1 ms timer delay. */
    return power_round();
}
