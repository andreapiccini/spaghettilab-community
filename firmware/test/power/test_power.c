/** INA226 configuration, conversion and failure checks. Backlog: PWR-01. */
#include <math.h>
#include <string.h>
#include "unity.h"
#include "settings.h"
#include "test_support.h"
#include "power.h"
#include "sim_control.h"
#include "hal_platform_services.h"
#include "hal_storage.h"
#include "hal_bus.h"
#include "internal_bus.h"
#include "error_codes.h"
static HalQueue *queue;
static uint8_t regs[16];

static void word(unsigned reg, uint16_t value)
{
    regs[reg * 2] = value >> 8;
    regs[reg * 2 + 1] = value;
}

void setUp(void)
{
    test_reset_all();
    memset(regs, 0, sizeof regs);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(16, sizeof(HalCompletion), &queue));
}

void tearDown(void)
{
}

static void step(unsigned us)
{
    power_round();
    simAdvanceUs(us);
    HalCompletion c;

    while (hal_queue_receive(queue, &c, 0) == ERR_OK)
    {
        power_on_completion(&c);
    }
    power_round();
}

static void start(void)
{
    settings_init();
    TEST_ASSERT_EQUAL(ERR_OK, simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, regs, sizeof regs));
    word(2, 2640);
    word(4, 1600);
    TEST_ASSERT_EQUAL(ERR_OK, power_init(queue));

    for (unsigned i = 0; i < 20; i++)
    {
        step(100);
    }
}

static void test_configuration_and_signed_reading(void)
{
    start();
    PowerReading p;
    TEST_ASSERT_EQUAL_HEX16(0x4097, (regs[0] << 8) | regs[1]);
    TEST_ASSERT_EQUAL_HEX16(2048, (regs[10] << 8) | regs[11]);
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&p));
    TEST_ASSERT_FLOAT_WITHIN(.0001, 3.3, p.volts);
    TEST_ASSERT_FLOAT_WITHIN(.0001, .1, p.amps);
    word(4, (uint16_t)-1600);
    step(100000);
    step(100);
    step(100);
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&p));
    TEST_ASSERT_FLOAT_WITHIN(.0001, -.1, p.amps);
}

static void test_factory_calibration(void)
{
    float gain = 1.05f;
    float offset = -3;
    float voltage = .95f;
    hal_kv_set(0x60, (uint8_t *)&gain, 4);
    hal_kv_set(0x61, (uint8_t *)&offset, 4);
    hal_kv_set(0x62, (uint8_t *)&voltage, 4);
    start();
    PowerReading p;
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&p));
    TEST_ASSERT_FLOAT_WITHIN(.0001, .102, p.amps);
    TEST_ASSERT_FLOAT_WITHIN(.0001, 3.135, p.volts);
}

static void test_invalid_calibration_defaults(void)
{
    float gain = NAN;
    float voltage = 2;
    hal_kv_set(0x60, (uint8_t *)&gain, 4);
    hal_kv_set(0x62, (uint8_t *)&voltage, 4);
    start();
    PowerReading p;
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&p));
    TEST_ASSERT_FLOAT_WITHIN(.0001, .1, p.amps);
    TEST_ASSERT_FLOAT_WITHIN(.0001, 3.3, p.volts);
}

static void test_missing_sensor_and_stale_sample(void)
{
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, power_init(NULL));
    TEST_ASSERT_EQUAL(ERR_OK, power_init(queue));
    PowerReading p;
    step(100);
    step(1000);
    step(100);
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, power_last_reading(&p));
    start();
    simAdvanceUs(POWER_READING_MAX_AGE_US + 1);
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, power_last_reading(&p));
}

static void test_failed_pairs_and_recovery(void)
{
    start();
    PowerReading p;
    TEST_ASSERT_EQUAL(ERR_OK, simRemoveI2cDevice(BUS_I2C_INTERNAL, 0x40));

    for (unsigned n = 0; n < 2; n++)
    {
        unsigned selectedUs;
        if (n)
        {
            selectedUs = 50000;
        }
        else
        {
            selectedUs = 100000;
        }
        step(selectedUs);
        step(100);
        /* First failure retains a recent snapshot; expiry then fails closed. */
        UNITY_INT selectedExpected;
        if (n)
        {
            selectedExpected = PWR_READING_FAILED;
        }
        else
        {
            selectedExpected = ERR_OK;
        }
        TEST_ASSERT_EQUAL(selectedExpected, power_last_reading(&p));
    }
    TEST_ASSERT_EQUAL(ERR_OK, simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, regs, sizeof regs));
    step(100000);
    step(100);
    step(100);
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&p));
}

static void test_delayed_pair_is_not_fresh_data(void)
{
#if defined(SBB_EXPERIMENT_POWER_PAIR_JOB) && SBB_EXPERIMENT_POWER_PAIR_JOB
    start();
    PowerReading before;
    PowerReading p;
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&before));
    step(100000);
    uint64_t submitted = hal_time_us();
    simAdvanceUs(4000);
    HalCompletion c;

    while (hal_queue_receive(queue, &c, 0) == ERR_OK)
    {
        power_on_completion(&c);
    }
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&p));
    /* Both physical reads took200us; delivery after4ms must not restamp them. */
    TEST_ASSERT_EQUAL_UINT64(submitted + 200, p.timestamp_us);
    TEST_ASSERT_TRUE(p.timestamp_us < hal_time_us());
    simAdvanceUs(p.timestamp_us + POWER_READING_MAX_AGE_US + 1 - hal_time_us());
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, power_last_reading(&p));
#else

    start();
    PowerReading before;
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&before));
    step(100000); /* voltage pending */
    simAdvanceUs(4000);
    HalCompletion c;

    while (hal_queue_receive(queue, &c, 0) == ERR_OK)
    {
        power_on_completion(&c);
    }
    simAdvanceUs(100);

    while (hal_queue_receive(queue, &c, 0) == ERR_OK)
    {
        power_on_completion(&c);
    }
    PowerReading p;
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&p));
    TEST_ASSERT_EQUAL_UINT64(before.timestamp_us, p.timestamp_us);
    simAdvanceUs(POWER_READING_MAX_AGE_US);
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, power_last_reading(&p));
#endif
}
#if defined(SBB_EXPERIMENT_POWER_PAIR_JOB) && SBB_EXPERIMENT_POWER_PAIR_JOB
static void test_physically_slow_pair_is_rejected_without_new_snapshot(void)
{
    start();
    PowerReading before;
    PowerReading p;
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&before));
    TEST_ASSERT_EQUAL(ERR_OK, simSetBusLatency(BUS_I2C_INTERNAL, 2000));
    step(100000);
    step(4000);
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&p));
    TEST_ASSERT_EQUAL_UINT64(before.timestamp_us, p.timestamp_us);
    step(100000);
    step(4000);
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, power_last_reading(&p));
    TEST_ASSERT_EQUAL_UINT64(before.timestamp_us, p.timestamp_us);
}
#endif
static void test_topic_publication_throttle(void)
{
    start();
    uint8_t data[8];
    uint8_t len;
    uint64_t before;
    uint64_t after;
    Quality quality;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_read(1, data, &len, &before, &quality));
    TEST_ASSERT_EQUAL(4, len);

    for (unsigned i = 0; i < 30; i++)
    {
        step(1000);
    }
    internal_bus_read(1, data, &len, &after, &quality);
    TEST_ASSERT_EQUAL_UINT64(before, after);

    for (unsigned i = 0; i < 120; i++)
    {
        step(1000);
    }
    internal_bus_read(1, data, &len, &after, &quality);
    TEST_ASSERT_TRUE(after > before);
}

static void test_overlapping_bus_buffers(void)
{
    uint8_t bytes[] = {
        11,
        22,
        33,
    };
    uint8_t a = 0;
    uint8_t b = 0;
    uint8_t ra = 0;
    uint8_t rb = 1;
    simAddI2cDevice(BUS_I2C_USER, 0x50, bytes, sizeof bytes);
    TEST_ASSERT_EQUAL(ERR_OK,
                      hal_bus_transfer(BUS_I2C_USER, 0x50, &ra, 1, &a, 1, (Completion){queue, 1}));
    TEST_ASSERT_EQUAL(ERR_OK,
                      hal_bus_transfer(BUS_I2C_USER, 0x50, &rb, 1, &b, 1, (Completion){queue, 2}));
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL(11, a);
    TEST_ASSERT_EQUAL(22, b);
}

static void test_ten_hz_retains_snapshot_without_catchup_burst(void)
{
    start();
    PowerReading first;
    PowerReading next;
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&first));

    for (unsigned i = 0; i < 900; i++)
    {
        step(100);
    }
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&next));
    TEST_ASSERT_EQUAL_UINT64(first.timestamp_us, next.timestamp_us);

    for (unsigned i = 0; i < 150; i++)
    {
        step(100);
    }
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&next));
    TEST_ASSERT_UINT64_WITHIN(200, 100000, next.timestamp_us - first.timestamp_us);
    /* A delayed scheduler starts one new cycle, not a backlog of samples. */
    simAdvanceUs(500000);
    step(100);
    step(100);
    step(100);
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&first));

    for (unsigned i = 0; i < 20; i++)
    {
        step(1000);
    }
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&next));
    TEST_ASSERT_EQUAL_UINT64(first.timestamp_us, next.timestamp_us);
}

static void test_snapshot_age_boundary_is_independent_of_pair_deadline(void)
{
    start();
    PowerReading p;
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&p));
    simAdvanceUs(POWER_READING_MAX_AGE_US - (hal_time_us() - p.timestamp_us));
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&p));
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, power_last_reading(&p));
}

static void test_refresh_is_coalesced_and_never_promotes_a_prechange_voltage(void)
{
    start();
    PowerReading p;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, power_request_refresh(hal_time_us() + 1));
    TEST_ASSERT_EQUAL(ERR_OK, power_request_refresh(hal_time_us()));
    step(100); /* Voltage read has started before the simulated change. */
    uint64_t changed = hal_time_us();
    word(2, 4000);

    for (unsigned n = 0; n < 8; n++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, power_request_refresh(changed));
    }
    step(100); /* Old-voltage pair completes AFTER change: still not proof. */
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, power_last_reading_after(changed, &p));
    step(100);
    step(100); /* The coalesced postchange pair really completes. */
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading_after(changed, &p));
    TEST_ASSERT_FLOAT_WITHIN(.0001, 5.0, p.volts);
    uint64_t stamp = p.timestamp_us;

    for (unsigned n = 0; n < 100; n++)
    {
        step(100);
    }
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading_after(changed, &p));
    TEST_ASSERT_EQUAL_UINT64(stamp, p.timestamp_us); /* No backlog/burst. */
}

static void test_failed_refresh_does_not_create_a_retry_burst(void)
{
    start();
    PowerReading before;
    PowerReading after;
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&before));
    TEST_ASSERT_EQUAL(ERR_OK, simRemoveI2cDevice(BUS_I2C_INTERNAL, 0x40));
    uint64_t changed = hal_time_us();
    TEST_ASSERT_EQUAL(ERR_OK, power_request_refresh(changed));

    for (unsigned n = 0; n < 10; n++)
    {
        step(100);
    }
    TEST_ASSERT_EQUAL(ERR_OK, simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, regs, sizeof regs));

    for (unsigned n = 0; n < 100; n++)
    {
        step(100);
    }
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&after));
    TEST_ASSERT_EQUAL_UINT64(before.timestamp_us, after.timestamp_us);
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, power_last_reading_after(changed, &after));

    for (unsigned n = 0; n < 1000; n++)
    {
        step(100);
    }
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading_after(changed, &after));
}
#if (defined(SBB_EXPERIMENT_POWER_BOUNDED_RETRY) && SBB_EXPERIMENT_POWER_BOUNDED_RETRY) ||         \
    defined(SBB_TEST_POWER_RETRY_EXPECT)
static void failOnePairAfterGoodSample(PowerReading *before)
{
    start();
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(before));
#if defined(SBB_EXPERIMENT_POWER_PAIR_JOB) && SBB_EXPERIMENT_POWER_PAIR_JOB
    /* A delayed completion is not a physically slow PAIR_JOB. Inject the
     * actual per-register bus time before submitting the pair instead. */
    TEST_ASSERT_EQUAL(ERR_OK, simSetBusLatency(BUS_I2C_INTERNAL, 2000));
#endif
    step(100000);
    simAdvanceUs(4000);
    HalCompletion item;

    while (hal_queue_receive(queue, &item, 0) == ERR_OK)
    {
        power_on_completion(&item);
    }
    simAdvanceUs(100);

    while (hal_queue_receive(queue, &item, 0) == ERR_OK)
    {
        power_on_completion(&item);
    }
#if defined(SBB_EXPERIMENT_POWER_PAIR_JOB) && SBB_EXPERIMENT_POWER_PAIR_JOB
    TEST_ASSERT_EQUAL(ERR_OK, simSetBusLatency(BUS_I2C_INTERNAL, 0));
#endif
    PowerReading retained;
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&retained));
    TEST_ASSERT_EQUAL_UINT64(before->timestamp_us, retained.timestamp_us);
}

static void test_one_failed_pair_recovers_before_unchanged_freshness_limit(void)
{
    PowerReading before;
    PowerReading reading;
    failOnePairAfterGoodSample(&before);

    for (unsigned i = 0; i < 600; ++i)
    {
        step(100);
    }
    TEST_ASSERT_TRUE(hal_time_us() - before.timestamp_us > POWER_READING_MAX_AGE_US);
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&reading));
    TEST_ASSERT_TRUE(reading.timestamp_us > before.timestamp_us);
    uint64_t recovered = reading.timestamp_us;

    while (hal_time_us() - recovered < 90000u)
    {
        step(100);
    }
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&reading));
    TEST_ASSERT_EQUAL_UINT64(recovered, reading.timestamp_us);

    for (unsigned i = 0; i < 200; ++i)
    {
        step(100);
    }
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&reading));
    TEST_ASSERT_UINT64_WITHIN(200, 100000, reading.timestamp_us - recovered);
}

static void test_fast_retry_does_not_run_before_twenty_ms(void)
{
    PowerReading before;
    PowerReading reading;
    failOnePairAfterGoodSample(&before);

    for (unsigned i = 0; i < 190; ++i)
    {
        step(100);
    }
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&reading));
    TEST_ASSERT_EQUAL_UINT64(before.timestamp_us, reading.timestamp_us);

    for (unsigned i = 0; i < 30; ++i)
    {
        step(100);
    }
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&reading));
    TEST_ASSERT_TRUE(reading.timestamp_us > before.timestamp_us);
}

static void test_two_failed_reads_still_fail_closed_before_expiry(void)
{
    start();
    PowerReading before;
    PowerReading reading;
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&before));
    TEST_ASSERT_EQUAL(ERR_OK, simRemoveI2cDevice(BUS_I2C_INTERNAL, 0x40));

    for (unsigned i = 0; i < 1300; ++i)
    {
        step(100);
    }
    TEST_ASSERT_TRUE(hal_time_us() - before.timestamp_us < POWER_READING_MAX_AGE_US);
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, power_last_reading(&reading));
}

static void test_fifty_ms_delayed_failure_still_rejects_stale_data(void)
{
    start();
    PowerReading before;
    PowerReading reading;
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&before));
#if defined(SBB_EXPERIMENT_POWER_PAIR_JOB) && SBB_EXPERIMENT_POWER_PAIR_JOB
    TEST_ASSERT_EQUAL(ERR_OK, simSetBusLatency(BUS_I2C_INTERNAL, 25000));
#endif
    step(100000);
    simAdvanceUs(50000);
    HalCompletion item;

    while (hal_queue_receive(queue, &item, 0) == ERR_OK)
    {
        power_on_completion(&item);
    }
    simAdvanceUs(100);

    while (hal_queue_receive(queue, &item, 0) == ERR_OK)
    {
        power_on_completion(&item);
    }
    TEST_ASSERT_TRUE(hal_time_us() - before.timestamp_us > POWER_READING_MAX_AGE_US);
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, power_last_reading(&reading));
}

static void test_separate_error_episode_gets_one_new_bounded_retry(void)
{
    PowerReading before;
    PowerReading reading;
    failOnePairAfterGoodSample(&before);

    for (unsigned i = 0; i < 600; ++i)
    {
        step(100);
    }
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&reading));
    uint64_t recovered = reading.timestamp_us;
    uint64_t due = recovered + 100000u;
    TEST_ASSERT_TRUE(due > hal_time_us());
    step((unsigned)(due - hal_time_us()));
    simAdvanceUs(4000);
    HalCompletion item;

    while (hal_queue_receive(queue, &item, 0) == ERR_OK)
    {
        power_on_completion(&item);
    }
    simAdvanceUs(100);

    while (hal_queue_receive(queue, &item, 0) == ERR_OK)
    {
        power_on_completion(&item);
    }

    for (unsigned i = 0; i < 600; ++i)
    {
        step(100);
    }
    TEST_ASSERT_EQUAL(ERR_OK, power_last_reading(&reading));
    TEST_ASSERT_TRUE(reading.timestamp_us > recovered);
}

#endif
int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_failed_refresh_does_not_create_a_retry_burst);
    RUN_TEST(test_refresh_is_coalesced_and_never_promotes_a_prechange_voltage);
    RUN_TEST(test_ten_hz_retains_snapshot_without_catchup_burst);
    RUN_TEST(test_snapshot_age_boundary_is_independent_of_pair_deadline);
    RUN_TEST(test_configuration_and_signed_reading);
    RUN_TEST(test_factory_calibration);
    RUN_TEST(test_invalid_calibration_defaults);
    RUN_TEST(test_missing_sensor_and_stale_sample);
    RUN_TEST(test_failed_pairs_and_recovery);
    RUN_TEST(test_delayed_pair_is_not_fresh_data);
#if defined(SBB_EXPERIMENT_POWER_PAIR_JOB) && SBB_EXPERIMENT_POWER_PAIR_JOB
    RUN_TEST(test_physically_slow_pair_is_rejected_without_new_snapshot);
#endif
    RUN_TEST(test_topic_publication_throttle);
    RUN_TEST(test_overlapping_bus_buffers);
#if (defined(SBB_EXPERIMENT_POWER_BOUNDED_RETRY) && SBB_EXPERIMENT_POWER_BOUNDED_RETRY) ||         \
    defined(SBB_TEST_POWER_RETRY_EXPECT)
    RUN_TEST(test_one_failed_pair_recovers_before_unchanged_freshness_limit);
    RUN_TEST(test_fast_retry_does_not_run_before_twenty_ms);
    RUN_TEST(test_two_failed_reads_still_fail_closed_before_expiry);
    RUN_TEST(test_fifty_ms_delayed_failure_still_rejects_stale_data);
    RUN_TEST(test_separate_error_episode_gets_one_new_bounded_retry);
#endif
    return UNITY_END();
}
