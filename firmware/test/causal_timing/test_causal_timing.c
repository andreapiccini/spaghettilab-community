/** Counter/correlation integrity only, NOT simulated performance evidence. */
#include "unity.h"
#include "hal_platform_services.h"
static uint64_t fake;

uint64_t hal_time_us(void)
{
    return fake;
}

#include "../../platform/causal_timing_trace.inc"

void setUp(void)
{
    hal_causal_registry_mode(0);
    hal_causal_request(0);
    hal_causal_poll();
    hal_causal_request(1);
    hal_causal_poll();
    fake = 0;
    hal_causal_phase(0);
}

void tearDown(void)
{
}

static void finish(uint32_t due, uint8_t irq)
{
    hal_causal_wait(due);
    causalArm(due, UINT64_C(0x100000005));
    fake = due + 5;
    if (irq)
    {
        causalIrq(UINT64_C(0x100000005), (uint32_t)fake);
    }
    hal_causal_receive(due - 10, due + 15);
    fake = due + 20;
    hal_causal_ready();
    fake = due + 25;
    hal_causal_phase(4);
    fake = due + 30;
    hal_causal_entry();
    fake = due + 40;
    hal_causal_value(fake);
}

static void test_exact_partition_fresh_irq_and_receive_span(void)
{
    finish(1000, 1);
    TEST_ASSERT_EQUAL(1, sbb_causal_timing.count);
    TEST_ASSERT_EQUAL(1, sbb_causal_timing.matched);
    TEST_ASSERT_EQUAL(40, sbb_causal_timing.total_us);
    TEST_ASSERT_EQUAL(5, sbb_causal_timing.stage_us[0]);
    TEST_ASSERT_EQUAL(15, sbb_causal_timing.stage_us[1]);
    TEST_ASSERT_EQUAL(10, sbb_causal_timing.stage_us[2]);
    TEST_ASSERT_EQUAL(10, sbb_causal_timing.stage_us[3]);
    TEST_ASSERT_EQUAL(1, sbb_causal_timing.receive_span);
    TEST_ASSERT_EQUAL(10, sbb_causal_timing.receive_us[0]);
    TEST_ASSERT_EQUAL(5, sbb_causal_timing.receive_us[1]);
    TEST_ASSERT_EQUAL(25, sbb_causal_timing.phase_us[0]);
    TEST_ASSERT_EQUAL(15, sbb_causal_timing.phase_us[4]);
    TEST_ASSERT_EQUAL(0, sbb_causal_timing.phase_mismatch);
    fake = 1500;
    hal_causal_phase(0);
    finish(2000, 1);
    TEST_ASSERT_EQUAL(2, sbb_causal_timing.matched);
    TEST_ASSERT_EQUAL(80, sbb_causal_timing.total_us);
}

static void test_stale_irq_is_not_reused_for_another_wait(void)
{
    finish(1000, 1);
    fake = 1500;
    finish(2000, 0);
    TEST_ASSERT_EQUAL(2, sbb_causal_timing.count);
    TEST_ASSERT_EQUAL(1, sbb_causal_timing.matched);
    TEST_ASSERT_EQUAL(1, sbb_causal_timing.no_irq);
}

static void test_wrong_alarm_high_word_or_target_rejected(void)
{
    hal_causal_wait(1000);
    causalArm(1000, UINT64_C(0x100000005));
    causalIrq(5, 1005);
    fake = 1020;
    hal_causal_ready();
    fake = 1030;
    hal_causal_entry();
    hal_causal_value(1040);
    TEST_ASSERT_EQUAL(0, sbb_causal_timing.matched);
    TEST_ASSERT_EQUAL(1, sbb_causal_timing.no_irq);
    hal_causal_request(0);
    TEST_ASSERT_TRUE(hal_causal_poll());
    TEST_ASSERT_EQUAL(1, sbb_causal_timing.irq_rejected);
}

static void test_off_freezes_on_resets_and_incomplete_is_counted(void)
{
    finish(1000, 1);
    fake = 1500;
    hal_causal_wait(2000);
    hal_causal_request(0);
    TEST_ASSERT_TRUE(hal_causal_poll());
    TEST_ASSERT_EQUAL(1, sbb_causal_timing.count);
    TEST_ASSERT_EQUAL(1, sbb_causal_timing.canceled);
    hal_causal_wait(2100);
    hal_causal_ready();
    hal_causal_entry();
    hal_causal_value(2140);
    TEST_ASSERT_EQUAL(1, sbb_causal_timing.count);
    hal_causal_request(1);
    hal_causal_poll();
    TEST_ASSERT_EQUAL(0, sbb_causal_timing.count);
    TEST_ASSERT_EQUAL(0, sbb_causal_timing.canceled);
}

static void test_invalid_ready_order_never_enters_totals(void)
{
    hal_causal_wait(1000);
    fake = 999;
    hal_causal_ready();
    hal_causal_entry();
    hal_causal_value(1040);
    TEST_ASSERT_EQUAL(1, sbb_causal_timing.invalid);
    TEST_ASSERT_EQUAL(0, sbb_causal_timing.count);
}

static void test_exclusion_is_latched_only_on_new_enable_and_off_restores_calls(void)
{
#if defined(SBB_DIAG_R2_CAUSAL_REGISTRY_ABLATION) && SBB_DIAG_R2_CAUSAL_REGISTRY_ABLATION

    TEST_ASSERT_FALSE(hal_causal_registry_excluded());
    hal_causal_registry_mode(1);
    TEST_ASSERT_FALSE(hal_causal_registry_excluded());
    hal_causal_request(0);
    hal_causal_poll();
    hal_causal_request(1);
    hal_causal_poll();
    TEST_ASSERT_TRUE(hal_causal_registry_excluded());
    hal_causal_registry_mode(0);
    TEST_ASSERT_TRUE(hal_causal_registry_excluded());
    hal_causal_request(0);
    hal_causal_poll();
    TEST_ASSERT_FALSE(hal_causal_registry_excluded());
    hal_causal_request(1);
    hal_causal_poll();
    TEST_ASSERT_FALSE(hal_causal_registry_excluded());
#else
    hal_causal_registry_mode(1);
    hal_causal_request(0);
    hal_causal_poll();
    hal_causal_request(1);
    hal_causal_poll();
    TEST_ASSERT_FALSE(hal_causal_registry_excluded());
    TEST_ASSERT_EQUAL(0, sbb_causal_timing.mode);
#endif
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_exclusion_is_latched_only_on_new_enable_and_off_restores_calls);
    RUN_TEST(test_exact_partition_fresh_irq_and_receive_span);
    RUN_TEST(test_stale_irq_is_not_reused_for_another_wait);
    RUN_TEST(test_wrong_alarm_high_word_or_target_rejected);
    RUN_TEST(test_off_freezes_on_resets_and_incomplete_is_counted);
    RUN_TEST(test_invalid_ready_order_never_enters_totals);
    return UNITY_END();
}
