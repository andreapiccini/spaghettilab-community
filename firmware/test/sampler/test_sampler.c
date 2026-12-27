/** MEAS-03: acquired samples follow input history, including trigger timing. */
#include "unity.h"
#include "test_support.h"
#include "hal_sampler.h"
#include "hal_analog.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "sim_private.h"
#include "capture_ring.h"
#include "error_codes.h"
static HalQueue *queue;

void setUp(void)
{
    test_reset_all();
    hal_queue_create(1, sizeof(HalCompletion), &queue);
}

void tearDown(void)
{
    hal_sampler_stop();
}

static void test_digital_samples_follow_two_row_history(void)
{
    HalSamplerConfig cfg = {.rows = 12, .rate_hz = 1000};
    uint16_t values[16];
    uint16_t count;
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_start(&cfg, (Completion){queue, 77}));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_sampler_start(&cfg, (Completion){queue, 78}));
    simAdvanceUs(3000);
    simSetRowLevel(2, 1);
    simAdvanceUs(2000);
    simSetRowLevel(3, 1);
    simAdvanceUs(3000);
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_read(values, 16, &count));
    TEST_ASSERT_EQUAL(8, count);

    for (unsigned i = 0; i < 8; ++i)
    {
        UNITY_INT selectedExpected;
        if (i < 3)
        {
            selectedExpected = 0;
        }
        else
        {
            if (i < 5)
            {
                selectedExpected = 4;
            }
            else
            {
                selectedExpected = 12;
            }
        }
        TEST_ASSERT_EQUAL(selectedExpected, values[i]);
    }
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_sampler_read(values, 16, &count));
    TEST_ASSERT_EQUAL(0, count);
    hal_sampler_stop();
    HalCompletion notice;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &notice, 0));
    TEST_ASSERT_EQUAL(77, notice.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, notice.status);
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_quiescent());
}

static void test_analog_values_are_acquired_at_each_time_not_at_end(void)
{
    HalSamplerConfig cfg = {.rows = 4, .analog = 1, .rate_hz = 1000};
    uint16_t values[8];
    uint16_t count;
    simSetRowMv(2, 1200);
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_start(&cfg, (Completion){queue, 79}));
    simAdvanceUs(2000);
    simSetRowMv(2, 2400);
    simAdvanceUs(2000);
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_read(values, 8, &count));
    TEST_ASSERT_EQUAL(4, count);
    TEST_ASSERT_EQUAL(1200, values[0]);
    TEST_ASSERT_EQUAL(1200, values[1]);
    TEST_ASSERT_EQUAL(2400, values[2]);
    TEST_ASSERT_EQUAL(2400, values[3]);
}

static void test_fifo_overrun_reports_error_and_retains_notice(void)
{
    HalSamplerConfig cfg = {.rows = 4, .rate_hz = 1000000};
    HalCompletion filler = {.operation_id = 99};
    hal_queue_send(queue, &filler);
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_start(&cfg, (Completion){queue, 80}));
    simAdvanceUs(10000);
    uint16_t value;
    uint16_t count;
    TEST_ASSERT_EQUAL(HAL_IO, hal_sampler_read(&value, 1, &count));
    TEST_ASSERT_EQUAL(0, count);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_sampler_quiescent());
    HalCompletion notice;
    hal_queue_receive(queue, &notice, 0);
    TEST_ASSERT_EQUAL(99, notice.operation_id);
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &notice, 0));
    TEST_ASSERT_EQUAL(80, notice.operation_id);
    TEST_ASSERT_EQUAL(HAL_IO, notice.status);
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_quiescent());
    simAdvanceUs(10000);
    TEST_ASSERT_NOT_EQUAL(ERR_OK, hal_queue_receive(queue, &notice, 0));
}

static void test_full_pipeline_positions_true_edge_at_twenty_percent(void)
{
    HalSamplerConfig cfg = {.rows = 4, .rate_hz = 1000};
    uint16_t storage[32];
    uint16_t values[8];
    uint16_t count;
    uint16_t sample;
    CaptureRing ring;
    capture_ring_init(&ring, storage, 32, 10, 20, 0, 1, 4, 0);
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_start(&cfg, (Completion){queue, 81}));

    for (unsigned ms = 1; ms <= 20 && !ring.complete; ++ms)
    {
        simAdvanceUs(1000);
        if (ms == 5)
        {
            simSetRowLevel(2, 1);
        }
        if (hal_sampler_read(values, 8, &count) == ERR_OK)
        {
            for (unsigned i = 0; i < count && !ring.complete; ++i)
            {
                capture_ring_push(&ring, values[i]);
            }
        }
    }
    TEST_ASSERT_TRUE(ring.complete);
    TEST_ASSERT_EQUAL(2, ring.pre);

    for (unsigned i = 0; i < 10; ++i)
    {
        capture_ring_get(&ring, i, &sample);
        UNITY_INT selectedExpected2;
        if (i < 2)
        {
            selectedExpected2 = 0;
        }
        else
        {
            selectedExpected2 = 4;
        }
        TEST_ASSERT_EQUAL(selectedExpected2, sample);
    }
}

static void test_late_clock_observation_does_not_create_false_overrun(void)
{
    HalSamplerConfig cfg = {.rows = 4, .rate_hz = 1000};
    uint16_t values[16];
    uint16_t count;
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_start(&cfg, (Completion){queue, 82}));
    simAdvanceUs(10000);
    simSamplerTick(1000); /* another CPU observed this time before taking the lock */
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_read(values, 16, &count));
    TEST_ASSERT_EQUAL(10, count);
}

static void test_legacy_adc_stream_shares_resource_and_keeps_history(void)
{
    uint16_t recorded[4];
    uint16_t other[4];
    uint16_t mv;
    simSetRowMv(2, 1200);
    TEST_ASSERT_EQUAL(ERR_OK, hal_analog_stream(2, 1000, recorded, 4, (Completion){queue, 83}));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_analog_stream(2, 1000, other, 4, (Completion){queue, 84}));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_analog_read(2, &mv));
    HalSamplerConfig cfg = {.rows = 4, .analog = 1, .rate_hz = 1000};
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_sampler_start(&cfg, (Completion){queue, 85}));
    simAdvanceUs(2000);
    simSetRowMv(2, 2400);
    simAdvanceUs(2000);
    HalCompletion event;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &event, 0));
    TEST_ASSERT_EQUAL(83, event.operation_id);
    TEST_ASSERT_EQUAL(4, event.length);

    for (unsigned i = 0; i < 4; ++i)
    {
        UNITY_INT selectedExpected3;
        if (i < 2)
        {
            selectedExpected3 = 1200;
        }
        else
        {
            selectedExpected3 = 2400;
        }
        TEST_ASSERT_EQUAL(selectedExpected3, recorded[i]);
    }
    TEST_ASSERT_EQUAL(ERR_OK, hal_analog_read(2, &mv));
    TEST_ASSERT_EQUAL(2400, mv);
}
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
static uint8_t loanMemory[HAL_SAMPLER_DIGITAL_WORKSPACE_BYTES];

static void test_optional_workspace_rejects_bad_span_without_claiming_sampler(void)
{
    uint32_t bytes;
    uint32_t alignment;
    HalSamplerConfig cfg = {.rows = 4, .rate_hz = 1000};
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_sampler_workspace_requirements(NULL, &alignment));
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_workspace_requirements(&bytes, &alignment));
    TEST_ASSERT_EQUAL(32320, bytes);
    TEST_ASSERT_EQUAL(64, alignment);
    HalSamplerWorkspace bad = {loanMemory, bytes - 1};
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      hal_sampler_start_with_workspace(&cfg, (Completion){queue, 86}, &bad));
    bad = (HalSamplerWorkspace){NULL, bytes};
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      hal_sampler_start_with_workspace(&cfg, (Completion){queue, 86}, &bad));
    bad = (HalSamplerWorkspace){(void *)(UINTPTR_MAX - 8u), bytes};
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      hal_sampler_start_with_workspace(&cfg, (Completion){queue, 86}, &bad));
    HalSamplerWorkspace good = {loanMemory, bytes};
    cfg.analog = 1;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      hal_sampler_start_with_workspace(&cfg, (Completion){queue, 86}, &good));
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_quiescent());
    cfg.analog = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_start(&cfg, (Completion){queue, 87}));
}

static void test_optional_workspace_waits_for_terminal_notice_before_quiescent(void)
{
    HalSamplerConfig cfg = {.rows = 4, .rate_hz = 1000};
    HalSamplerWorkspace loan = {loanMemory, sizeof loanMemory};
    HalCompletion filler = {.operation_id = 99};
    HalCompletion notice;
    hal_queue_send(queue, &filler);
    TEST_ASSERT_EQUAL(ERR_OK,
                      hal_sampler_start_with_workspace(&cfg, (Completion){queue, 88}, &loan));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_sampler_start(&cfg, (Completion){queue, 89}));
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_stop());
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_sampler_quiescent());
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &notice, 0));
    TEST_ASSERT_EQUAL(99, notice.operation_id);
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &notice, 0));
    TEST_ASSERT_EQUAL(88, notice.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, hal_sampler_quiescent());
    TEST_ASSERT_EQUAL(ERR_OK,
                      hal_sampler_start_with_workspace(&cfg, (Completion){queue, 90}, NULL));
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    RUN_TEST(test_optional_workspace_rejects_bad_span_without_claiming_sampler);
    RUN_TEST(test_optional_workspace_waits_for_terminal_notice_before_quiescent);
#endif
    RUN_TEST(test_legacy_adc_stream_shares_resource_and_keeps_history);
    RUN_TEST(test_late_clock_observation_does_not_create_false_overrun);
    RUN_TEST(test_digital_samples_follow_two_row_history);
    RUN_TEST(test_analog_values_are_acquired_at_each_time_not_at_end);
    RUN_TEST(test_fifo_overrun_reports_error_and_retains_notice);
    RUN_TEST(test_full_pipeline_positions_true_edge_at_twenty_percent);
    return UNITY_END();
}
