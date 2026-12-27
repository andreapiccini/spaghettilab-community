#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "runtime_services.h"
#include "sim_control.h"
#include "error_codes.h"
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
#include "device_registry.h"
#include "internal_bus.h"
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
static HalQueue *runtime;

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(HalCompletion), &runtime));
    TEST_ASSERT_EQUAL(ERR_OK, hal_runtime_bind(runtime));
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_init(runtime));
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_init());
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_bind_queue(runtime));
#endif
}

void tearDown(void)
{
}

static RuntimeStatusInput input(void)
{
    RuntimeStatusInput in = {0};
    in.count = 32;
    in.alive_mask = UINT32_MAX;

    for (unsigned i = 0; i < 32; ++i)
    {
        in.turn_max[i] = 10 + i;
    }
    return in;
}

static void test_worker_uses_copied_data_and_preserves_32_contexts(void)
{
    TEST_ASSERT_FALSE(runtime_services_worker_ready());
    RuntimeStatusInput in = input();
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_status_submit(&in));
    memset(&in, 0, sizeof in);
    RuntimeStatusOutput out;
    TEST_ASSERT_FALSE(runtime_services_status_take(&out));
    runtime_services_round();
    TEST_ASSERT_TRUE(runtime_services_status_take(&out));
    TEST_ASSERT_EQUAL(UINT32_MAX, out.alive_mask);
    TEST_ASSERT_EQUAL(16, out.count);
    TEST_ASSERT_TRUE(runtime_services_worker_ready());
    TEST_ASSERT_EQUAL(41, out.slowest);

    for (unsigned i = 0; i < 16; ++i)
    {
        TEST_ASSERT_EQUAL(i, out.running[i]);
    }
    TEST_ASSERT_TRUE(runtime_services_worker_idle());
}

static void test_backpressure_retains_inflight_buffers_and_retries_latest(void)
{
    RuntimeStatusInput in = input();
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_status_submit(&in));
    in.turn_max[31] = 100;
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_status_submit(&in));
    in.turn_max[31] = 200;
    TEST_ASSERT_EQUAL(HAL_BUSY, runtime_services_status_submit(&in));
    runtime_services_round();
    runtime_services_round();
    RuntimeStatusOutput out;
    TEST_ASSERT_TRUE(runtime_services_status_take(&out));
    TEST_ASSERT_EQUAL(100, out.slowest);
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_status_submit(&in));
    runtime_services_round();
    TEST_ASSERT_TRUE(runtime_services_status_take(&out));
    TEST_ASSERT_EQUAL(200, out.slowest);
    TEST_ASSERT_TRUE(runtime_services_worker_idle());
}

static void test_epoch_invalidation_retires_old_jobs_without_reusing_their_buffers(void)
{
    RuntimeStatusInput in = input();
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_status_submit(&in));
    runtime_services_invalidate();
    in.alive_mask = 3;
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_status_submit(&in));
    runtime_services_round();
    RuntimeStatusOutput out;
    TEST_ASSERT_FALSE(runtime_services_status_take(&out));
    runtime_services_round();
    TEST_ASSERT_TRUE(runtime_services_status_take(&out));
    TEST_ASSERT_EQUAL(3, out.alive_mask);
    TEST_ASSERT_EQUAL(2, out.count);
    TEST_ASSERT_EQUAL(runtime_services_generation(), out.epoch);
}

static void test_full_runtime_queue_does_not_lose_completion_or_reorder_data(void)
{
    for (unsigned i = 0; i < 32; ++i)
    {
        HalCompletion c = {(uint16_t)i, ERR_OK, 0};
        TEST_ASSERT_EQUAL(ERR_OK, hal_queue_send(runtime, &c));
    }
    RuntimeStatusInput in = input();
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_status_submit(&in));
    runtime_services_round();
    RuntimeStatusOutput out;
    TEST_ASSERT_TRUE(runtime_services_status_take(&out));

    for (unsigned i = 0; i < 32; ++i)
    {
        HalCompletion c;
        TEST_ASSERT_EQUAL(ERR_OK, hal_runtime_receive(runtime, &c, 0));
        TEST_ASSERT_EQUAL(i, c.operation_id);
    }
}

static void test_deadline_notice_persists_without_queue_data_and_bind_is_exclusive(void)
{
    HalQueue *other;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(1, sizeof(HalCompletion), &other));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_runtime_bind(other));
    TEST_ASSERT_EQUAL(0, hal_runtime_deadline_signal());
    HalCompletion c;
    TEST_ASSERT_EQUAL(HAL_EMPTY, hal_runtime_receive(runtime, &c, 0));
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_runtime_receive(runtime, &c, 0));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_runtime_receive(other, &c, 0));
}

static void test_identical_telemetry_coalesces_but_new_generation_republishes(void)
{
    RuntimeStatusInput in = input();
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_status_submit(&in));
    runtime_services_round();
    RuntimeStatusOutput a;
    RuntimeStatusOutput b;
    TEST_ASSERT_TRUE(runtime_services_status_take(&a));
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_status_submit(&in));
    TEST_ASSERT_TRUE(runtime_services_worker_idle());
    runtime_services_invalidate();
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_status_submit(&in));
    runtime_services_round();
    TEST_ASSERT_TRUE(runtime_services_status_take(&b));
    TEST_ASSERT_NOT_EQUAL(a.epoch, b.epoch);
}
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
static void test_registry_lease_spans_queued_round_and_gates_new_admissions(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_registry_request());
    TEST_ASSERT_FALSE(runtime_services_registry_idle());
    TEST_ASSERT_EQUAL(HAL_BUSY, runtime_services_registry_close());
    TEST_ASSERT_EQUAL(HAL_BUSY, runtime_services_registry_request());
    TEST_ASSERT_EQUAL(HAL_BUSY, runtime_services_registry_open());
    runtime_services_invalidate();
    TEST_ASSERT_FALSE(runtime_services_registry_idle());
    runtime_services_round();
    TEST_ASSERT_EQUAL(1, sbb_runtime_registry_round_count);
    TEST_ASSERT_TRUE(runtime_services_registry_idle());
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_registry_close());
    TEST_ASSERT_EQUAL(HAL_BUSY, runtime_services_registry_request());
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_registry_open());
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_registry_request());
    runtime_services_round();
    TEST_ASSERT_EQUAL(2, sbb_runtime_registry_round_count);
}

static void test_empty_registry_completion_never_creates_a_wake_feedback_loop(void)
{
    runtime_services_round();
    HalCompletion c;

    while (hal_runtime_receive(runtime, &c, 0) == ERR_OK)
    {
    }
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_registry_request());
    runtime_services_round();
    TEST_ASSERT_TRUE(runtime_services_worker_idle());
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_runtime_receive(runtime, &c, 0));
}

static void test_telemetry_reply_does_not_release_a_queued_registry_lease(void)
{
    RuntimeStatusInput in = input();
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_status_submit(&in));
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_registry_request());
    TEST_ASSERT_EQUAL(HAL_BUSY, runtime_services_registry_close());
    runtime_services_round();
    TEST_ASSERT_EQUAL(0, sbb_runtime_registry_round_count);
    TEST_ASSERT_FALSE(runtime_services_registry_idle());
    TEST_ASSERT_EQUAL(HAL_BUSY, runtime_services_registry_close());
    runtime_services_round();
    TEST_ASSERT_EQUAL(1, sbb_runtime_registry_round_count);
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_registry_close());
    RuntimeStatusOutput out;
    TEST_ASSERT_TRUE(runtime_services_status_take(&out));
    TEST_ASSERT_EQUAL(UINT32_MAX, out.alive_mask);
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    RUN_TEST(test_registry_lease_spans_queued_round_and_gates_new_admissions);
    RUN_TEST(test_empty_registry_completion_never_creates_a_wake_feedback_loop);
    RUN_TEST(test_telemetry_reply_does_not_release_a_queued_registry_lease);
#endif
    RUN_TEST(test_worker_uses_copied_data_and_preserves_32_contexts);
    RUN_TEST(test_backpressure_retains_inflight_buffers_and_retries_latest);
    RUN_TEST(test_epoch_invalidation_retires_old_jobs_without_reusing_their_buffers);
    RUN_TEST(test_full_runtime_queue_does_not_lose_completion_or_reorder_data);
    RUN_TEST(test_deadline_notice_persists_without_queue_data_and_bind_is_exclusive);
    RUN_TEST(test_identical_telemetry_coalesces_but_new_generation_republishes);
    return UNITY_END();
}
#else
void setUp(void)
{
}

void tearDown(void)
{
}

static void test_r2_is_not_enabled_by_default(void)
{
    TEST_ASSERT_EQUAL(5, CONTEXT_COUNT);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_r2_is_not_enabled_by_default);
    return UNITY_END();
}
#endif
