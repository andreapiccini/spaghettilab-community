#define _POSIX_C_SOURCE 200809L
#include <time.h>
#include <stdatomic.h>
#include <string.h>
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
#include "device_registry.h"
#endif
#if (defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER) ||           \
    (defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER)
#include "internal_bus.h"
#endif
#include "unity.h"
#include "test_support.h"
#include "runtime_services.h"
#include "health_supervisor.h"
#include "error_codes.h"
#include "sim_control.h"
static HalQueue *runtime;
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
static atomic_uint resolverEntered, resolverRelease;
#endif
void setUp(void)
{
    test_reset_all();
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    atomic_init(&resolverEntered, 0);
    atomic_init(&resolverRelease, 0);
#endif
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(HalCompletion), &runtime));
    TEST_ASSERT_EQUAL(ERR_OK, hal_runtime_bind(runtime));
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_init(runtime));
}

void tearDown(void)
{
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    atomic_store_explicit(&resolverRelease, 1, memory_order_release);
#endif
    simReset();
}

static void test_real_worker_cancellation_and_buffer_reuse_are_correlated(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_service_register());
    TEST_ASSERT_EQUAL(
        ERR_OK, hal_context_create(runtime_services_round, CONTEXT_SERVICE, GROUP_SYSTEM, 2, 8192));
    RuntimeStatusInput in = {.count = 32, .alive_mask = UINT32_MAX};
    unsigned submitted = 0;
    uint32_t last = 0;
    uint64_t end = hal_time_us() + 6000000;
    while ((submitted < 2000 || !runtime_services_worker_idle()) && hal_time_us() < end)
    {
        if (submitted < 2000)
        {
            in.turn_max[31] = 100 + submitted;
            ErrorCode err = runtime_services_status_submit(&in);
            TEST_ASSERT_TRUE(err == ERR_OK || err == HAL_BUSY);
            if (err == ERR_OK)
            {
                ++submitted;
                if (submitted % 127 == 0)
                {
                    runtime_services_invalidate();
                }
            }
        }
        RuntimeStatusOutput out;
        if (runtime_services_status_take(&out))
        {
            TEST_ASSERT_EQUAL(runtime_services_generation(), out.epoch);
            TEST_ASSERT_GREATER_THAN(last, out.sequence);
            TEST_ASSERT_EQUAL(99 + out.sequence, out.slowest);
            last = out.sequence;
        }
        HalCompletion c;
        while (hal_runtime_receive(runtime, &c, 0) == ERR_OK)
        {
        }
        struct timespec nap = {0, 100000};
        nanosleep(&nap, NULL);
    }
    TEST_ASSERT_EQUAL(2000, submitted);
    TEST_ASSERT_TRUE(runtime_services_worker_idle());
    TEST_ASSERT_EQUAL(2000, last);
}

static void test_deadline_notification_wakes_wait_without_an_enqueued_event(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_service_register());
    TEST_ASSERT_EQUAL(
        ERR_OK, hal_context_create(runtime_services_round, CONTEXT_SERVICE, GROUP_SYSTEM, 2, 8192));
    HalCompletion startup;
    TEST_ASSERT_EQUAL(ERR_OK, hal_runtime_receive(runtime, &startup, 200000));
    TEST_ASSERT_EQUAL(HAL_OPERATION_WAKE, startup.operation_id);
    TEST_ASSERT_TRUE(runtime_services_worker_ready());
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_init(runtime));
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(hal_time_us() + 20000));
    HalCompletion c;
    TEST_ASSERT_EQUAL(HAL_EMPTY, hal_runtime_receive(runtime, &c, 200000));
    TEST_ASSERT_TRUE(hal_deadline_pending());
    hal_deadline_cancel();
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive(runtime, &c, 0));
}
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
static ErrorCode heldResolver(uint64_t uid, uint8_t node, DeviceRemotePeer *peer)
{
    (void)node;
    atomic_store_explicit(&resolverEntered, 1, memory_order_release);
    while (!atomic_load_explicit(&resolverRelease, memory_order_acquire))
    {
        struct timespec n = {0, 100000};
        nanosleep(&n, NULL);
    }
    peer->board = uid;
    peer->node = 7;
    peer->lifetime = 1;
    return ERR_OK;
}

static void test_registry_lease_includes_resolver_outside_its_mutex(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_init());
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_bind_queue(runtime));
    DeviceDescription device = {.device_id = 9,
                                .class_id = 5,
                                .board = 22,
                                .driver_chapter = 0,
                                .bus = 0xff,
                                .address = 0xffff,
                                .rows = {0xff, 0xff, 0xff},
                                .first_topic_network = 0x300,
                                .topic_count = 0};
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(&device, 1, 11));
    device_registry_bind_remote(heldResolver);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_set_board_reachable(22, 1));
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_service_register());
    TEST_ASSERT_EQUAL(
        ERR_OK, hal_context_create(runtime_services_round, CONTEXT_SERVICE, GROUP_SYSTEM, 2, 8192));
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_registry_request());
    uint64_t end = hal_time_us() + 1000000;
    while (!atomic_load_explicit(&resolverEntered, memory_order_acquire) && hal_time_us() < end)
    {
        struct timespec n = {0, 100000};
        nanosleep(&n, NULL);
    }
    TEST_ASSERT_TRUE(atomic_load_explicit(&resolverEntered, memory_order_acquire));
    /* No mutex is held and no command is queued, yet freeing the package is unsafe. */
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
    TEST_ASSERT_EQUAL(HAL_BUSY, runtime_services_registry_close());
    TEST_ASSERT_EQUAL(HAL_BUSY, runtime_services_registry_open());
    TEST_ASSERT_EQUAL(HAL_BUSY, runtime_services_registry_request());
    atomic_store_explicit(&resolverRelease, 1, memory_order_release);
    end = hal_time_us() + 1000000;
    while (!runtime_services_registry_idle() && hal_time_us() < end)
    {
        struct timespec n = {0, 100000};
        nanosleep(&n, NULL);
    }
    TEST_ASSERT_TRUE(runtime_services_registry_idle());
    TEST_ASSERT_EQUAL(1, sbb_runtime_registry_round_count);
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_registry_close());
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_registry_open());
}
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
static unsigned publicationCallbacks;

static void publicationAction(uint8_t local, const Event *event)
{
    (void)local;
    TEST_ASSERT_EQUAL(4, event->len);
    ++publicationCallbacks;
}

static void test_publication_copy_full_delivery_retirement_and_lease(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    uint8_t local, sub;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_declare(0x5d00, TOPIC_KIND_EVENT, TOPIC_FORMAT_INT, 0,
                                                   OWNER_PROTOTHREAD(0), 0, 0, &local));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_SYSTEM_ACTION,
                                                          publicationAction, &sub));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x5d00, sub, NULL));
    publicationCallbacks = 0;
    runtime_services_round();
    TEST_ASSERT_TRUE(runtime_services_worker_ready());
    uint32_t value = 42;
    TEST_ASSERT_EQUAL(ERR_OK,
                      runtime_services_publish_submit(0, 17, 10, 0x5d00, (uint8_t *)&value, 4, 2));
    value = 99;
    TEST_ASSERT_EQUAL(0, publicationCallbacks);
    TEST_ASSERT_TRUE(runtime_services_publish_pending());
    TEST_ASSERT_EQUAL(HAL_BUSY, runtime_services_publish_close());
    runtime_services_round();
    TEST_ASSERT_EQUAL(1, publicationCallbacks);
    TEST_ASSERT_EQUAL(HAL_BUSY, runtime_services_publish_close());
    RuntimePublishOutput output;
    TEST_ASSERT_TRUE(runtime_services_publish_take(&output));
    TEST_ASSERT_EQUAL(ERR_OK, output.result);
    TEST_ASSERT_EQUAL(17, output.epoch);
    TEST_ASSERT_EQUAL(10, output.continuation_pc);
    TEST_ASSERT_FALSE(output.retired);
    TEST_ASSERT_FALSE(runtime_services_publish_pending());
    uint8_t bytes[8], len;
    uint64_t at;
    Quality quality;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_read(0x5d00, bytes, &len, &at, &quality));
    memcpy(&value, bytes, 4);
    TEST_ASSERT_EQUAL(42, value);
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_publish_open());
    TEST_ASSERT_EQUAL(HAL_BUSY,
                      runtime_services_publish_submit(0, 18, 10, 0x5d00, (uint8_t *)&value, 4, 2));
    runtime_services_publish_round_end();
    runtime_services_publish_round_end();
    TEST_ASSERT_EQUAL(ERR_OK,
                      runtime_services_publish_submit(0, 18, 10, 0x5d00, (uint8_t *)&value, 4, 2));
    runtime_services_publish_retire(255);
    TEST_ASSERT_EQUAL(HAL_BUSY, runtime_services_publish_close());
    runtime_services_round();
    TEST_ASSERT_TRUE(runtime_services_publish_take(&output));
    TEST_ASSERT_TRUE(output.retired);
    TEST_ASSERT_EQUAL(1, publicationCallbacks);
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_publish_open());
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    RUN_TEST(test_publication_copy_full_delivery_retirement_and_lease);
#endif

#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    RUN_TEST(test_registry_lease_includes_resolver_outside_its_mutex);
#endif
    RUN_TEST(test_real_worker_cancellation_and_buffer_reuse_are_correlated);
    RUN_TEST(test_deadline_notification_wakes_wait_without_an_enqueued_event);
    return UNITY_END();
}
