#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "diagnostics.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "error_codes.h"
#include "internal_bus.h"
#include "system_tables.h"
#if defined(SBB_SIM_THREADS) && SBB_SIM_THREADS
#include <pthread.h>
#include <stdatomic.h>
#endif
#define OWNER_A OWNER_PROTOTHREAD(1)
static HalQueue *queue;

static void enable(void)
{
    hal_deadline_trace_request(0);
    hal_deadline_trace_request(1);
    hal_deadline_trace_poll();
    hal_critical_window_program(7);
}

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(0));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(4, sizeof(HalCompletion), &queue));
    TEST_ASSERT_EQUAL(ERR_OK, hal_runtime_bind(queue));
    HalCompletion event;
    (void)hal_runtime_receive(queue, &event, 0);
    TEST_ASSERT_TRUE(hal_runtime_trace_owner());
    enable();
}

void tearDown(void)
{
    simReset();
}

static void topic(uint16_t net)
{
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_declare(net, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_A, 100, 0, NULL));
}
#if defined(SBB_SIM_THREADS) && SBB_SIM_THREADS
static atomic_uint done;
static atomic_uint workerErrors;
static atomic_uint workerCalls;

static void *worker(void *arg)
{
    (void)arg;
    uint8_t value[4] = {1};

    while (!atomic_load(&done))
    {
        if (hal_runtime_trace_owner())
        {
            atomic_fetch_add(&workerErrors, 1);
        }
        hal_publish_trace_bus_begin();
        hal_publish_trace_phase(99);
        hal_publish_trace_bus_end();
        if (internal_bus_publish(0x501, OWNER_A, value, 4) != ERR_OK)
        {
            atomic_fetch_add(&workerErrors, 1);
        }
        atomic_fetch_add(&workerCalls, 1);
    }
    return NULL;
}

static void test_runtime_and_worker_publish_concurrently_without_mixing_trace_state(void)
{
    topic(0x500);
    topic(0x501);
    atomic_store(&done, 0);
    atomic_store(&workerErrors, 0);
    atomic_store(&workerCalls, 0);
    pthread_t other;
    TEST_ASSERT_EQUAL(0, pthread_create(&other, NULL, worker, NULL));
    uint8_t value[4] = {2};
    unsigned bad = 0;

    for (unsigned i = 0; i < 100; ++i)
    {
        hal_deadline_trace_wait(hal_time_us() + 100);
        simAdvanceUs(200);
        hal_deadline_trace_ready();
        hal_deadline_syscall_enter(2, 226, 0x400);
        simAdvanceUs(20);
        if (internal_bus_publish(0x500, OWNER_A, value, 4) != ERR_OK)
        {
            ++bad;
        }
        hal_deadline_syscall_exit();
        hal_deadline_trace_resume();
    }
    atomic_store(&done, 1);
    TEST_ASSERT_EQUAL(0, pthread_join(other, NULL));
    TEST_ASSERT_EQUAL(0, bad);
    TEST_ASSERT_EQUAL(0, atomic_load(&workerErrors));
    TEST_ASSERT_GREATER_THAN(0, atomic_load(&workerCalls));
    TEST_ASSERT_EQUAL(0, sbb_publish_cost_trace.invalid);
    TEST_ASSERT_EQUAL(1, sbb_publish_cost_trace.worst.flags);
    TEST_ASSERT_EQUAL(sbb_critical_window_trace.worst.id, sbb_publish_cost_trace.worst.wait_id);
    TEST_ASSERT_EQUAL((3u << 16) | 0x400, sbb_publish_cost_trace.worst.context_meta);
}
#else
static void test_clipped_disjoint_phases_include_nested_bus_in_the_outer_callback(void)
{
    hal_deadline_trace_wait(100);
    simAdvanceUs(90);
    hal_deadline_syscall_enter(2, 226, 0x400);
    simAdvanceUs(20);
    hal_publish_trace_bus_begin();
    simAdvanceUs(10);
    hal_publish_trace_phase(2);
    hal_deadline_trace_ready();
    simAdvanceUs(20);
    hal_publish_trace_phase(3);
    simAdvanceUs(7);
    hal_publish_trace_bus_begin();
    hal_publish_trace_phase(2);
    simAdvanceUs(3);
    hal_publish_trace_bus_end();
    simAdvanceUs(5);
    hal_publish_trace_phase(4);
    simAdvanceUs(6);
    hal_publish_trace_phase(5);
    simAdvanceUs(4);
    hal_publish_trace_bus_end();
    simAdvanceUs(5);
    hal_deadline_syscall_exit();
    simAdvanceUs(10);
    hal_deadline_trace_resume();
    const volatile HalPublishCostSample *s = &sbb_publish_cost_trace.worst;
    uint16_t expected[8] = {
        10,
        10,
        20,
        15,
        6,
        4,
        5,
        0,
    };
    TEST_ASSERT_EQUAL(1, sbb_publish_cost_trace.version);
    TEST_ASSERT_EQUAL(sbb_critical_window_trace.worst.id, s->wait_id);
    TEST_ASSERT_EQUAL(7, s->program_epoch);
    TEST_ASSERT_EQUAL(100, s->begin_us);
    TEST_ASSERT_EQUAL(170, s->end_us);

    for (unsigned i = 0; i < 8; ++i)
    {
        TEST_ASSERT_EQUAL(expected[i], s->phase_us[i]);
    }
    TEST_ASSERT_EQUAL(3, s->flags);
    TEST_ASSERT_EQUAL((3u << 16) | 0x400, s->context_meta);
    TEST_ASSERT_EQUAL(226, s->vm_pc);
}

static unsigned nestedCalls;

static void nested(uint8_t local, const Event *event)
{
    (void)local;
    (void)event;
    uint8_t value[4] = {9};
    ++nestedCalls;
    simAdvanceUs(10);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_publish(0x501, OWNER_A, value, 4));
}

static void test_real_bus_nested_callback_and_owner_errors_keep_original_results(void)
{
    topic(0x500);
    topic(0x501);
    uint8_t subscriber;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_add_subscriber(OWNER_A, SUBSCRIBER_SYSTEM_ACTION, nested, &subscriber));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x500, subscriber, NULL));
    nestedCalls = 0;
    hal_deadline_trace_wait(hal_time_us() + 1);
    simAdvanceUs(2);
    hal_deadline_trace_ready();
    hal_deadline_syscall_enter(2, 42, 0x400);
    uint8_t value[4] = {3};
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_publish(0x500, OWNER_A, value, 4));
    hal_deadline_syscall_exit();
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(1, nestedCalls);
    TEST_ASSERT_EQUAL(3, sbb_publish_cost_trace.worst.flags);
    TEST_ASSERT_EQUAL(10, sbb_publish_cost_trace.worst.phase_us[3]);
    uint8_t actual[8];
    uint8_t len;
    uint64_t time;
    Quality quality;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_read(0x501, actual, &len, &time, &quality));
    TEST_ASSERT_EQUAL(9, actual[0]);
    enable();
    hal_deadline_trace_wait(hal_time_us() + 1);
    simAdvanceUs(2);
    hal_deadline_trace_ready();
    hal_deadline_syscall_enter(2, 43, 0x400);
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(BUS_NOT_OWNER, internal_bus_publish(0x500, OWNER_PROTOTHREAD(2), value, 4));
    TEST_ASSERT_EQUAL(BUS_UNKNOWN_TOPIC, internal_bus_publish(0x599, OWNER_A, value, 4));
    hal_deadline_syscall_exit();
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(1, sbb_publish_cost_trace.worst.flags);
    TEST_ASSERT_EQUAL(1, nestedCalls);
}

static void complete(unsigned delay, uint16_t service)
{
    hal_deadline_trace_wait(hal_time_us() + 1);
    simAdvanceUs(2);
    hal_deadline_trace_ready();
    hal_deadline_syscall_enter(2, 4, service);
    simAdvanceUs(delay);
    hal_deadline_syscall_exit();
    hal_deadline_trace_resume();
}

static void test_absent_publish_replaces_previous_window_and_epoch_never_reuses_it(void)
{
    complete(5, 0x400);
    uint32_t first = sbb_publish_cost_trace.worst.wait_id;
    TEST_ASSERT_EQUAL(1, sbb_publish_cost_trace.worst.flags);
    complete(1, 0x400);
    TEST_ASSERT_EQUAL(first, sbb_publish_cost_trace.worst.wait_id);
    complete(20, 0x401);
    TEST_ASSERT_NOT_EQUAL(first, sbb_publish_cost_trace.worst.wait_id);
    TEST_ASSERT_EQUAL(0, sbb_publish_cost_trace.worst.flags);
    uint32_t previous = sbb_publish_cost_trace.worst.wait_id;
    hal_critical_window_program(8);
    complete(1, 0x400);
    TEST_ASSERT_EQUAL(8, sbb_publish_cost_trace.worst.program_epoch);
    TEST_ASSERT_NOT_EQUAL(previous, sbb_publish_cost_trace.worst.wait_id);
    TEST_ASSERT_EQUAL(1, sbb_publish_cost_trace.worst.flags);
}

static void test_wrap_saturation_invalid_phase_and_cancel_are_explicit(void)
{
    simAdvanceUs(0xfffffff0u);
    hal_deadline_trace_wait(hal_time_us() + 32);
    simAdvanceUs(16);
    hal_deadline_syscall_enter(2, 4, 0x400);
    simAdvanceUs(32);
    hal_deadline_trace_ready();
    hal_deadline_syscall_exit();
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(16,
                      sbb_publish_cost_trace.worst.end_us - sbb_publish_cost_trace.worst.begin_us);
    enable();
    hal_deadline_trace_wait(hal_time_us() + 1);
    hal_deadline_syscall_enter(2, 4, 0x400);
    simAdvanceUs(70000);
    hal_deadline_trace_ready();
    hal_deadline_syscall_exit();
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(65535, sbb_publish_cost_trace.worst.phase_us[0]);
    TEST_ASSERT_TRUE(sbb_publish_cost_trace.worst.flags & 4u);
    enable();
    hal_deadline_trace_wait(hal_time_us() + 1);
    simAdvanceUs(2);
    hal_deadline_trace_ready();
    hal_deadline_syscall_enter(2, 4, 0x400);
    hal_publish_trace_bus_begin();
    hal_publish_trace_phase(99);
    simAdvanceUs(3);
    hal_publish_trace_bus_end();
    hal_deadline_syscall_exit();
    hal_deadline_trace_resume();
    TEST_ASSERT_TRUE(sbb_publish_cost_trace.worst.flags & 8u);
    TEST_ASSERT_GREATER_THAN(0, sbb_publish_cost_trace.invalid);
    enable();
    hal_deadline_trace_wait(hal_time_us() + 1);
    hal_deadline_syscall_enter(2, 4, 0x400);
    hal_deadline_trace_cancel();
    hal_deadline_syscall_exit();
    TEST_ASSERT_EQUAL(1, sbb_publish_cost_trace.canceled);
    TEST_ASSERT_EQUAL(0, sbb_publish_cost_trace.worst.wait_id);
}

static void otherContext(void)
{
    TEST_ASSERT_FALSE(hal_runtime_trace_owner());
    hal_publish_trace_bus_begin();
    hal_publish_trace_phase(99);
    simAdvanceUs(10);
    hal_publish_trace_bus_end();
}

static void test_wrong_sim_context_is_excluded_before_observer_state_is_accessed(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,
                      hal_context_create(otherContext, CONTEXT_COMM, GROUP_SYSTEM, 2, 1024));
    hal_deadline_trace_wait(hal_time_us() + 1);
    simAdvanceUs(2);
    hal_deadline_trace_ready();
    hal_deadline_syscall_enter(2, 4, 0x400);
    simStep(CONTEXT_COMM);
    hal_deadline_syscall_exit();
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(1, sbb_publish_cost_trace.worst.flags);
    TEST_ASSERT_EQUAL(10, sbb_publish_cost_trace.worst.phase_us[0]);
    TEST_ASSERT_EQUAL(0, sbb_publish_cost_trace.invalid);
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_SIM_THREADS) && SBB_SIM_THREADS
    RUN_TEST(test_runtime_and_worker_publish_concurrently_without_mixing_trace_state);
#else
    RUN_TEST(test_clipped_disjoint_phases_include_nested_bus_in_the_outer_callback);
    RUN_TEST(test_real_bus_nested_callback_and_owner_errors_keep_original_results);
    RUN_TEST(test_absent_publish_replaces_previous_window_and_epoch_never_reuses_it);
    RUN_TEST(test_wrap_saturation_invalid_phase_and_cancel_are_explicit);
    RUN_TEST(test_wrong_sim_context_is_excluded_before_observer_state_is_accessed);
#endif
    return UNITY_END();
}
