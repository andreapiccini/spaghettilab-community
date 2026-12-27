/** DEV-02: real VM caller/driver handoff, timeout and restart semantics. */
#include "unity.h"
#include "test_support.h"
#include "device_registry.h"
#include "interpreter.h"
#include "scheduler.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "sim_control.h"
#include "error_codes.h"
#include "device_commands_sbp.h"
#include "device_commands_slow_sbp.h"
static HalQueue *queue;

static ProtothreadContext *ctx(uint8_t pt)
{
    ProtothreadContext *c;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(pt, &c));
    return c;
}

static uint16_t u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t u32(const uint8_t *p)
{
    return p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void package(const uint8_t *bytes, uint32_t size)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(bytes, size));
    const uint8_t *index = bytes + 16 + 6 * 8;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_load_commands(bytes + u32(index), u16(index + 4)));
    DeviceDescription d = {.device_id = 7,
                           .class_id = 0x1234,
                           .driver_chapter = 1,
                           .bus = 0xff,
                           .address = 0xffff,
                           .rows = {0xff, 0xff, 0xff}};
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(&d, 1, 42));
    uint8_t pt;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_add_instance(1, 7, &pt));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_set_instance(7, pt));
    uint8_t local;
    internal_bus_declare(0x500, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_PROTOTHREAD(0), 0, 0,
                         &local);
}

static void drain(void)
{
    HalCompletion c;
    while (hal_queue_receive(queue, &c, 0) == ERR_OK)
    {
        if (c.operation_id)
        {
            TEST_ASSERT_EQUAL(ERR_OK, scheduler_operation_done(c.operation_id, c.status, c.length));
        }
    }
}

static void runtimeCycle(void)
{
    drain();
    device_registry_round();
    scheduler_round();
    device_registry_round();
}

static void pump(unsigned us)
{
    for (unsigned n = 0; n < us; n += 1000)
    {
        simAdvanceUs(1000);
        runtimeCycle();
    }
}

void setUp(void)
{
    test_reset_all();
    diagnostics_init(0);
    internal_bus_init();
    interpreter_init();
    scheduler_init(NULL);
    device_registry_init();
    hal_queue_create(32, sizeof(HalCompletion), &queue);
    device_registry_bind_queue(queue);
}

void tearDown(void)
{
    scheduler_stop_all();
    drain();
    device_registry_round();
    drain();
}

static void test_waiting_driver_receives_four_cells_and_returns_full_result(void)
{
    package(device_commands_sbp, sizeof device_commands_sbp);
    runtimeCycle();
    TEST_ASSERT_EQUAL(PT_WAITING, ctx(2)->state);
    TEST_ASSERT_EQUAL(WAIT_COMMAND, ctx(2)->wait_reason);
    TEST_ASSERT_EQUAL(4, ctx(2)->result_count);
    TEST_ASSERT_EQUAL(0, ctx(2)->sp);
    pump(20000);
    TEST_ASSERT_EQUAL(PT_DONE, ctx(0)->state);
    TEST_ASSERT_EQUAL(ERR_OK, ctx(0)->locals[0]);
    TEST_ASSERT_EQUAL(123456790, ctx(0)->locals[1]);
    TEST_ASSERT_EQUAL(0, ctx(0)->sp);
    TEST_ASSERT_EQUAL(DEV_COMMAND_REJECTED, ctx(1)->locals[0]);
    TEST_ASSERT_EQUAL(0, ctx(1)->locals[1]);
    TEST_ASSERT_EQUAL(ERR_OK, ctx(2)->locals[0]);
    TEST_ASSERT_EQUAL(123456789, ctx(2)->locals[2]);
    TEST_ASSERT_EQUAL(1, ctx(2)->locals[3]);
    TEST_ASSERT_EQUAL(0, ctx(2)->sp);
}

static void test_next_command_timeout_returns_four_cells_in_order(void)
{
    package(device_commands_sbp, sizeof device_commands_sbp);
    ctx(0)->state = ctx(1)->state = PT_DONE;
    runtimeCycle();
    pump(100000);
    TEST_ASSERT_EQUAL(PT_DONE, ctx(2)->state);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, ctx(2)->locals[0]);
    TEST_ASSERT_EQUAL(0, ctx(2)->locals[1]);
    TEST_ASSERT_EQUAL(0, ctx(2)->locals[2]);
    TEST_ASSERT_EQUAL(0, ctx(2)->locals[3]);
}

static void test_late_old_reply_does_not_complete_next_command(void)
{
    package(device_commands_slow_sbp, sizeof device_commands_slow_sbp);
    runtimeCycle();
    pump(180000);
    TEST_ASSERT_EQUAL(PT_DONE, ctx(0)->state);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, ctx(0)->locals[0]);
    TEST_ASSERT_EQUAL(0, ctx(0)->locals[1]);
    TEST_ASSERT_EQUAL(ERR_OK, ctx(0)->locals[2]);
    TEST_ASSERT_EQUAL(223, ctx(0)->locals[3]);
    TEST_ASSERT_NOT_EQUAL(ctx(1)->locals[1], ctx(1)->locals[5]);
    TEST_ASSERT_EQUAL(PT_DONE, ctx(1)->state);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
}

static void test_stop_removes_pending_commands_and_does_not_resume_later(void)
{
    package(device_commands_slow_sbp, sizeof device_commands_slow_sbp);
    runtimeCycle();
    pump(10000);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_stop_all());
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
    pump(300000);
    TEST_ASSERT_EQUAL(PT_DONE, ctx(0)->state);
    TEST_ASSERT_EQUAL(PT_DONE, ctx(1)->state);
    TEST_ASSERT_EQUAL(0, ctx(0)->sp);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_start_all());
    pump(180000);
    TEST_ASSERT_EQUAL(223, ctx(0)->locals[3]);
}

static void test_posted_reply_keeps_restart_blocked_until_old_notice_drains(void)
{
    package(device_commands_sbp, sizeof device_commands_sbp);
    runtimeCycle();
    simAdvanceUs(2000);
    runtimeCycle();
    runtimeCycle();
    TEST_ASSERT_EQUAL(PT_WAITING, ctx(0)->state);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_stop_all());
    TEST_ASSERT_EQUAL(HAL_BUSY, device_registry_quiescent());
    TEST_ASSERT_EQUAL(HAL_BUSY, scheduler_start_all());
    drain();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
    TEST_ASSERT_EQUAL(PT_DONE, ctx(0)->state);
    TEST_ASSERT_EQUAL(0, ctx(0)->sp);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_start_all());
    pump(20000);
    TEST_ASSERT_EQUAL(ERR_OK, ctx(0)->locals[0]);
    TEST_ASSERT_EQUAL(123456790, ctx(0)->locals[1]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_posted_reply_keeps_restart_blocked_until_old_notice_drains);
    RUN_TEST(test_waiting_driver_receives_four_cells_and_returns_full_result);
    RUN_TEST(test_next_command_timeout_returns_four_cells_in_order);
    RUN_TEST(test_late_old_reply_does_not_complete_next_command);
    RUN_TEST(test_stop_removes_pending_commands_and_does_not_resume_later);
    return UNITY_END();
}
