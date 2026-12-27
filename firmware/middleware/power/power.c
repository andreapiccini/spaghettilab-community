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
typedef enum
{
    CONFIG,
    CALIBRATION,
    VOLTAGE,
    CURRENT
} Phase;

static struct
{
    HalQueue *queue;
    HalLock *lock;
    PowerReading reading;
    Phase phase;
    uint8_t pending;
    uint8_t sequence;
    uint8_t failures;
    uint8_t configured;
    uint16_t operation;
    uint8_t tx[3];
    uint8_t rx[2];
    uint16_t voltage;
    float currentGain;
    float offsetMa;
    float voltageGain;
    uint64_t nextCycle;
    uint64_t nextPublish;
    uint64_t cycleStarted;
    /* Both refresh request fields and reading_started are protected by p.lock. */
    uint64_t refreshNotBefore;
    uint64_t readingStarted;
    uint8_t refreshPending;
#if PAIR_JOB
    HalBusRegisterPair pair;
#endif
} p;

#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
/* Power owner only. Debugger reads after the functional window, never a peer
 * firmware context. Observation must not replace any admission/time check. */
static struct
{
    uint64_t lastRoundUs;
    uint64_t maxRoundAtUs;
    uint64_t lastSampleUs;
    uint64_t submittedUs;
    uint64_t maxSampleAtUs;
    uint32_t maxRoundGapUs;
    uint32_t maxQueueWaitUs;
    uint32_t maxCallbackDelayUs;
    uint32_t maxSampleGapUs;
    uint32_t maxDueLatenessUs;
} sbb_power_freshness_diag;

_Static_assert(sizeof sbb_power_freshness_diag <= 64, "Power freshness bench metadata");

static void freshnessMax(uint32_t *maximum, uint64_t value)
{
    uint32_t bounded;
    if (value > UINT32_MAX)
    {
        bounded = UINT32_MAX;
    }
    else
    {
        bounded = (uint32_t)value;
    }
    if (bounded > *maximum)
    {
        *maximum = bounded;
    }
}
#endif

#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
/* Same owner as p; no reader in another context and no new synchronization. */
static struct
{
    uint64_t last;
    uint32_t sequence;
    uint32_t pairs;
    uint32_t errors;
    uint32_t total_us;
    uint32_t max_us;
    uint8_t overflow;
} powerProfile;

static void powerProfileReport(uint64_t now)
{
    uint64_t span = now - powerProfile.last;
    if (span < 2000000u)
    {
        return;
    }
    powerProfile.sequence = (powerProfile.sequence + 1u) & 0x0fffffffu;
    int32_t selectedArg1;
    if (span <= INT32_MAX)
    {
        selectedArg1 = (int32_t)span;
    }
    else
    {
        selectedArg1 = 0;
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_POWER,
                    LOG_MSG_CPU_PROFILE_WINDOW,
                    (int32_t)(powerProfile.sequence * 4u + 1u),
                    selectedArg1);
    if (powerProfile.overflow || span > INT32_MAX || powerProfile.pairs > INT32_MAX ||
        powerProfile.errors > INT32_MAX || powerProfile.total_us > INT32_MAX)
    {
        diagnostics_log(LOG_INFO, LOG_SOURCE_POWER, LOG_MSG_CPU_PROFILE_OVERFLOW, HAL_IO, 0);
    }
    else
    {
        diagnostics_log(LOG_INFO,
                        LOG_SOURCE_POWER,
                        LOG_MSG_CPU_PROFILE_POWER_COUNTS,
                        (int32_t)powerProfile.pairs,
                        (int32_t)powerProfile.errors);
        diagnostics_log(LOG_INFO,
                        LOG_SOURCE_POWER,
                        LOG_MSG_CPU_PROFILE_POWER_WALL,
                        (int32_t)powerProfile.total_us,
                        (int32_t)powerProfile.max_us);
    }
    powerProfile.last = now;
    powerProfile.pairs = powerProfile.errors = powerProfile.total_us = powerProfile.max_us = 0;
    powerProfile.overflow = 0;
}
#endif
static atomic_uint calibration_changed;

static void settingsChanged(uint8_t local, const Event *event)
{
    (void)local;
    if (event->len != 4)
    {
        return;
    }
    uint16_t key = (uint16_t)(event->data[0] | ((uint16_t)event->data[1] << 8));
    if (key >= SETTING_CAL_CURRENT_GAIN && key <= SETTING_CAL_VOLTAGE_GAIN)
    {
        atomic_store(&calibration_changed, 1);
    }
}

/* system.yaml encodes f32 metadata bounds in milli-units; NVS holds
 * actual f32 values: gain 0.9..1.1 and offset -10..10 mA. */
static float calibration(uint16_t key, float fallback, float low, float high)
{
    float value;
    uint16_t length = 0;
    if (settings_read(key, (uint8_t *)&value, sizeof value, &length) != ERR_OK ||
        length != sizeof value || !isfinite(value) || value < low || value > high)
    {
        return fallback;
    }
    return value;
}

ErrorCode power_init(HalQueue *queue)
{
    if (!queue)
    {
        return HAL_INVALID_PARAM;
    }
    memset(&p, 0, sizeof p);
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
    memset(&sbb_power_freshness_diag, 0, sizeof sbb_power_freshness_diag);
#endif
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    powerProfile.last = hal_time_us();
    powerProfile.sequence = 0;
    powerProfile.pairs = powerProfile.errors = powerProfile.total_us = powerProfile.max_us = 0;
    powerProfile.overflow = 0;
#endif
    p.queue = queue;
    p.reading.status = PWR_READING_FAILED;
    p.currentGain = calibration(0x60, 1, .9f, 1.1f);
    p.offsetMa = calibration(0x61, 0, -10, 10);
    p.voltageGain = calibration(0x62, 1, .9f, 1.1f);
    atomic_store(&calibration_changed, 0);
    ErrorCode err = hal_lock_create(&p.lock);
    uint8_t sub;
    if (err == ERR_OK)
    {
        err = internal_bus_add_subscriber(
            LOG_SOURCE_POWER, SUBSCRIBER_SYSTEM_ACTION, settingsChanged, &sub);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_subscribe(TOPIC_SETTINGS_CHANGED, sub, NULL);
    }
    if (err == ERR_OK)
    {
        err = power_quota_init();
    }
    return err;
}

static ErrorCode readingAfter(uint64_t not_before, PowerReading *reading)
{
    if (!reading)
    {
        return HAL_INVALID_PARAM;
    }
    if (!p.lock)
    {
        memset(reading, 0, sizeof *reading);
        return reading->status = PWR_READING_FAILED;
    }
    hal_lock(p.lock);
    *reading = p.reading;
    uint64_t started = p.readingStarted;
    hal_unlock(p.lock);
    if (reading->status != ERR_OK || started < not_before ||
        hal_time_us() - reading->timestamp_us > POWER_READING_MAX_AGE_US)
    {
        reading->status = PWR_READING_FAILED;
    }
    return reading->status;
}

ErrorCode power_last_reading(PowerReading *reading)
{
    return readingAfter(0, reading);
}

ErrorCode power_last_reading_after(uint64_t not_before, PowerReading *reading)
{
    return readingAfter(not_before, reading);
}

ErrorCode power_request_refresh(uint64_t not_before)
{
    if (!p.lock || not_before > hal_time_us())
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(p.lock);
    if (!p.refreshPending || not_before > p.refreshNotBefore)
    {
        p.refreshNotBefore = not_before;
    }
    p.refreshPending = 1;
    hal_unlock(p.lock);
    /* A hint only: timer10ms is the fallback if the existing owner queue is full. */
    HalCompletion wake = {HAL_OPERATION_WAKE, ERR_OK, 0};
    (void)hal_queue_send(p.queue, &wake);
    return ERR_OK;
}

#if defined(SBB_EXPERIMENT_POWER_BOUNDED_RETRY) && SBB_EXPERIMENT_POWER_BOUNDED_RETRY
/* Diagnostic only in this experimental profile. Power owner writes, read
 * outside performance windows; no hot-path message, API or extra timer. */
static struct
{
    uint32_t failures;
    uint32_t fastRetries;
    uint64_t lastFailureUs;
    uint32_t phaseStatus;
    uint32_t pairSpanUs;
    uint32_t readingAgeUs;
    uint32_t previousFailures;
} sbb_power_retry_stats;

_Static_assert(sizeof sbb_power_retry_stats <= 32, "Bounded recovery experiment metadata");
#endif
static void failure(ErrorCode cause)
{
    (void)cause;
#if defined(SBB_EXPERIMENT_POWER_BOUNDED_RETRY) && SBB_EXPERIMENT_POWER_BOUNDED_RETRY
    /* Post-fault metadata only: preserve the first failing SDK/completion
     * reason and actual span, without logging or changing retry/admission. */
    sbb_power_retry_stats.phaseStatus = ((uint32_t)p.phase << 16) | (uint32_t)cause;
#if PAIR_JOB
    uint64_t span;
    if (p.pair.completed_us >= p.pair.started_us)
    {
        span = p.pair.completed_us - p.pair.started_us;
    }
    else
    {
        span = UINT64_MAX;
    }
#else
    uint64_t span = hal_time_us() - p.cycleStarted;
#endif
    uint64_t age = hal_time_us() - p.reading.timestamp_us;
    if (span <= UINT32_MAX)
    {
        sbb_power_retry_stats.pairSpanUs = (uint32_t)span;
    }
    else
    {
        sbb_power_retry_stats.pairSpanUs = UINT32_MAX;
    }
    if (age <= UINT32_MAX)
    {
        sbb_power_retry_stats.readingAgeUs = (uint32_t)age;
    }
    else
    {
        sbb_power_retry_stats.readingAgeUs = UINT32_MAX;
    }
    sbb_power_retry_stats.previousFailures = p.failures;
#endif
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    ++powerProfile.errors;
#endif
    if (p.failures < 2)
    {
        ++p.failures;
    }
    if (p.failures >= 2)
    {
        hal_lock(p.lock);
        p.reading.status = PWR_READING_FAILED;
        hal_unlock(p.lock);
    }
    /* Retry configuration if startup did not complete, otherwise a new pair. */
    if (p.configured)
    {
        p.phase = VOLTAGE;
    }
    else
    {
        p.phase = CONFIG;
    }
#if defined(SBB_EXPERIMENT_POWER_BOUNDED_RETRY) && SBB_EXPERIMENT_POWER_BOUNDED_RETRY
    uint64_t now = hal_time_us();
    uint8_t retry = p.configured && p.failures == 1;
    uint32_t cyclePeriodUs = PERIOD_US;
    if (retry)
    {
        cyclePeriodUs = 20000u;
    }
    p.nextCycle = now + cyclePeriodUs;
    if (sbb_power_retry_stats.failures < UINT32_MAX)
    {
        ++sbb_power_retry_stats.failures;
    }
    if (retry && sbb_power_retry_stats.fastRetries < UINT32_MAX)
    {
        ++sbb_power_retry_stats.fastRetries;
    }
    sbb_power_retry_stats.lastFailureUs = now;
#else
    p.nextCycle = hal_time_us() + PERIOD_US;
#endif
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
#if defined(SBB_EXPERIMENT_POWER_BOUNDED_RETRY) && SBB_EXPERIMENT_POWER_BOUNDED_RETRY
    powerProfileReport(now);
#else
    powerProfileReport(p.nextCycle - PERIOD_US);
#endif
#endif
}

ErrorCode power_round(void)
{
    if (!p.queue)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
    uint64_t observed = hal_time_us();
    uint64_t previous = sbb_power_freshness_diag.lastRoundUs;
    if (previous && observed >= previous &&
        observed - previous > sbb_power_freshness_diag.maxRoundGapUs)
    {
        freshnessMax(&sbb_power_freshness_diag.maxRoundGapUs, observed - previous);
        sbb_power_freshness_diag.maxRoundAtUs = observed;
    }
    sbb_power_freshness_diag.lastRoundUs = observed;
    if (!p.pending && p.phase == VOLTAGE && observed >= p.nextCycle)
    {
        freshnessMax(&sbb_power_freshness_diag.maxDueLatenessUs, observed - p.nextCycle);
    }
#endif
    if (atomic_exchange(&calibration_changed, 0))
    {
        p.currentGain = calibration(0x60, 1, .9f, 1.1f);
        p.offsetMa = calibration(0x61, 0, -10, 10);
        p.voltageGain = calibration(0x62, 1, .9f, 1.1f);
    }
    if (p.pending)
    {
        return ERR_OK;
    }
    uint8_t refresh = 0;
    uint64_t now = hal_time_us();
    if (p.phase == VOLTAGE)
    {
        hal_lock(p.lock);
        if (p.refreshPending && now >= p.refreshNotBefore)
        {
            refresh = 1;
            p.refreshPending = 0;
        }
        hal_unlock(p.lock);
    }
    if (!refresh && now < p.nextCycle)
    {
        return ERR_OK;
    }
    if (refresh)
    {
        p.nextCycle = now; /* Both registers belong to this immediate pair. */
    }
    uint16_t tx_len = 1;
    uint16_t rx_len = 2;
    if (p.phase == CONFIG || p.phase == CALIBRATION)
    {
        uint16_t value;
        if (p.phase == CONFIG)
        {
            value = 0x4097u;
        }
        else
        {
            value = 2048u;
        }
        if (p.phase == CONFIG)
        {
            p.tx[0] = 0;
        }
        else
        {
            p.tx[0] = 5;
        }
        p.tx[1] = (uint8_t)(value >> 8);
        p.tx[2] = (uint8_t)value;
        tx_len = 3;
        rx_len = 0;
    }
    else
    {
        if (p.phase == VOLTAGE)
        {
            p.tx[0] = 2;
        }
        else
        {
            p.tx[0] = 4;
        }
        if (p.phase == VOLTAGE)
        {
            p.cycleStarted = hal_time_us();
        }
    }
    p.operation = OP_BASE | ++p.sequence;
    Completion done = {p.queue, p.operation};
    p.pending = 1;
#if PAIR_JOB
    if (p.phase == VOLTAGE)
    {
        p.pair = (HalBusRegisterPair){.registers = {2, 4}, .max_span_us = PAIR_MAX_US};
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
        sbb_power_freshness_diag.submittedUs = hal_time_us();
#endif
        ErrorCode err = hal_bus_read_register_pair(BUS_I2C_INTERNAL, 0x40, &p.pair, done);
        if (err != ERR_OK)
        {
            p.pending = 0;
            failure(err);
        }
        return err;
    }
#endif
    uint8_t *selectedRx;
    if (rx_len)
    {
        selectedRx = p.rx;
    }
    else
    {
        selectedRx = NULL;
    }
    ErrorCode err =
        hal_bus_transfer(BUS_I2C_INTERNAL, 0x40, p.tx, tx_len, selectedRx, rx_len, done);
    if (err != ERR_OK)
    {
        p.pending = 0;
        failure(err);
    }
    return err;
}

ErrorCode power_on_completion(const HalCompletion *item)
{
    if (!item)
    {
        return HAL_INVALID_PARAM;
    }
    if (!p.pending || item->operation_id != p.operation)
    {
        return ERR_OK;
    }
    p.pending = 0;
    uint16_t expected;
    if (p.phase <= CALIBRATION)
    {
        expected = 0;
    }
    else
    {
        expected = 2;
    }
#if PAIR_JOB
    if (p.phase == VOLTAGE)
    {
        expected = 4;
    }
#endif
    if (item->status != ERR_OK || item->length != expected)
    {
        ErrorCode selectedCause;
        if (item->status != ERR_OK)
        {
            selectedCause = item->status;
        }
        else
        {
            selectedCause = PWR_READING_FAILED;
        }
        failure(selectedCause);
        if (item->status != ERR_OK)
        {
            return item->status;
        }
        else
        {
            return PWR_READING_FAILED;
        }
    }
    if (p.phase == CONFIG)
    {
        p.phase = CALIBRATION;
    }
    else if (p.phase == CALIBRATION)
    {
        p.configured = 1;
        p.phase = VOLTAGE;
        /* Allow a complete 332 + 332 us conversion after configuration. */
        p.nextCycle = hal_time_us() + CONVERSION_WAIT_US;
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
        powerProfileReport(p.nextCycle - CONVERSION_WAIT_US);
#endif
    }
#if !PAIR_JOB
    else if (p.phase == VOLTAGE)
    {
        p.voltage = (uint16_t)((p.rx[0] << 8) | p.rx[1]);
        p.phase = CURRENT;
    }
    else
    {
        if (hal_time_us() - p.cycleStarted > PAIR_MAX_US)
        {
            failure(PWR_READING_FAILED);
            return PWR_READING_FAILED;
        }
        uint16_t raw = (uint16_t)((p.rx[0] << 8) | p.rx[1]);
        uint64_t completed = hal_time_us();
#else
    else
    {
        p.cycleStarted = p.pair.started_us;
        uint64_t completed = p.pair.completed_us;
        if (completed < p.cycleStarted || completed > hal_time_us() ||
            completed - p.cycleStarted > PAIR_MAX_US)
        {
            failure(PWR_READING_FAILED);
            return PWR_READING_FAILED;
        }
        p.voltage = (uint16_t)((p.pair.data[0] << 8) | p.pair.data[1]);
        uint16_t raw = (uint16_t)((p.pair.data[2] << 8) | p.pair.data[3]);
#endif
        /* Explicit sign extension, independent of unsigned-to-signed casts. */
        int32_t signedRaw;
        if (raw < 0x8000)
        {
            signedRaw = raw;
        }
        else
        {
            signedRaw = (int32_t)raw - 65536;
        }
        PowerReading reading = {p.voltage * 0.00125f * p.voltageGain,
                                signedRaw * 0.0000625f * p.currentGain + p.offsetMa * 0.001f,
                                completed,
                                ERR_OK};
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
        uint64_t consumed = hal_time_us();
        if (consumed >= completed)
        {
            freshnessMax(&sbb_power_freshness_diag.maxCallbackDelayUs, consumed - completed);
        }
        if (sbb_power_freshness_diag.lastSampleUs &&
            completed >= sbb_power_freshness_diag.lastSampleUs &&
            completed - sbb_power_freshness_diag.lastSampleUs >
                sbb_power_freshness_diag.maxSampleGapUs)
        {
            freshnessMax(&sbb_power_freshness_diag.maxSampleGapUs,
                         completed - sbb_power_freshness_diag.lastSampleUs);
            sbb_power_freshness_diag.maxSampleAtUs = completed;
        }
        sbb_power_freshness_diag.lastSampleUs = completed;
#if PAIR_JOB
        if (p.pair.started_us >= sbb_power_freshness_diag.submittedUs)
        {
            freshnessMax(&sbb_power_freshness_diag.maxQueueWaitUs,
                         p.pair.started_us - sbb_power_freshness_diag.submittedUs);
        }
#endif
#endif
        hal_lock(p.lock);
        p.reading = reading;
        p.readingStarted = p.cycleStarted;
        hal_unlock(p.lock);
        p.failures = 0;
        p.phase = VOLTAGE;
        p.nextCycle = p.cycleStarted + PERIOD_US;
        if (reading.timestamp_us >= p.nextPublish)
        {
            (void)internal_bus_publish(1, LOG_SOURCE_POWER, (uint8_t *)&reading.volts, 4);
            (void)internal_bus_publish(2, LOG_SOURCE_POWER, (uint8_t *)&reading.amps, 4);
            p.nextPublish = reading.timestamp_us + 100000u;
        }
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
        uint64_t pairUs = reading.timestamp_us - p.cycleStarted;
        ++powerProfile.pairs;
        if (pairUs > UINT32_MAX || pairUs > UINT32_MAX - powerProfile.total_us)
        {
            powerProfile.overflow = 1;
        }
        else
        {
            powerProfile.total_us += (uint32_t)pairUs;
        }
        if (pairUs > powerProfile.max_us)
        {
            if (pairUs <= INT32_MAX)
            {
                powerProfile.max_us = (uint32_t)pairUs;
            }
            else
            {
                powerProfile.max_us = INT32_MAX;
            }
        }
        powerProfileReport(reading.timestamp_us);
#endif
    }
    /* Chaining the second register read avoids an extra 1 ms timer delay. */
    return power_round();
}
