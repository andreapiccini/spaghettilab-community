/** IO-03: actual SYSCALL retry, deadlines, stop/restart and stale results. */
#include "unity.h"
#include "test_support.h"
#include "io_access.h"
#include "interpreter.h"
#include "scheduler.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "sim_control.h"
#include "error_codes.h"
#include "bus_services_sbp.h"
static HalQueue *queue;
static uint8_t regs[4];

static ProtothreadContext *ctx(unsigned pt)
{
    ProtothreadContext *c = NULL;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(pt, &c));
    return c;
}

static void drain(void)
{
    HalCompletion c;

    while (hal_queue_receive(queue, &c, 0) == ERR_OK)
    {
        if (c.operation_id && c.operation_id < 0x8000)
        {
            TEST_ASSERT_EQUAL(ERR_OK, scheduler_operation_done(c.operation_id, c.status, c.length));
        }
    }
    io_access_round();
}

void setUp(void)
{
    test_reset_all();
    diagnostics_init(0);
    internal_bus_init();
    interpreter_init();
    scheduler_init(NULL);
    hal_queue_create(32, sizeof(HalCompletion), &queue);
    io_access_init(queue);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(bus_services_sbp, sizeof bus_services_sbp));
    regs[0] = 0x12;
    regs[1] = 0x34;
    regs[2] = 0x56;
    regs[3] = 0x78;
    TEST_ASSERT_EQUAL(ERR_OK, simAddI2cDevice(BUS_I2C_USER, 0x48, regs, sizeof regs));
}

void tearDown(void)
{
    scheduler_stop_all();
    simAdvanceUs(1000);
    drain();
}

static void test_fifo_syscall_retry_preserves_arguments_and_one_status(void)
{
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_WAITING, ctx(0)->state);
    TEST_ASSERT_EQUAL(PT_WAITING, ctx(1)->state);
    TEST_ASSERT_EQUAL(7, ctx(1)->sp);
    TEST_ASSERT_EQUAL(1, ctx(1)->retry_pending);
    TEST_ASSERT_EQUAL(PT_ERROR, ctx(2)->state);
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, ctx(2)->error_code);
    simAdvanceUs(100);
    drain();
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_DONE, ctx(0)->state);
    TEST_ASSERT_EQUAL(ERR_OK, ctx(0)->locals[0]);
    TEST_ASSERT_EQUAL_HEX16(0x3412, ctx(0)->locals[1]);
    TEST_ASSERT_EQUAL(PT_WAITING, ctx(1)->state);
    TEST_ASSERT_EQUAL(0, ctx(1)->sp);
    TEST_ASSERT_EQUAL(0, ctx(1)->retry_pending);
    simAdvanceUs(100);
    drain();
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_DONE, ctx(1)->state);
    TEST_ASSERT_EQUAL(ERR_OK, ctx(1)->locals[0]);
    TEST_ASSERT_EQUAL_HEX16(0x3412, ctx(1)->locals[1]);
    TEST_ASSERT_EQUAL(0, ctx(1)->sp);
}

static void test_timeout_before_hal_completion_and_while_queued(void)
{
    scheduler_round();
    uint16_t old = ctx(0)->operation_id;
    /* Do not advance HAL time; expire just the VM's deadlines. */
    ctx(0)->wake_us = hal_time_us();
    ctx(1)->wake_us = hal_time_us();
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_DONE, ctx(0)->state);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, ctx(0)->locals[0]);
    TEST_ASSERT_EQUAL(PT_DONE, ctx(1)->state);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, ctx(1)->locals[0]);
    TEST_ASSERT_EQUAL(0, ctx(0)->locals[1]);
    TEST_ASSERT_EQUAL(0, ctx(1)->locals[1]);
    simAdvanceUs(100);
    drain();
    TEST_ASSERT_EQUAL(PT_DONE, ctx(0)->state);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, ctx(0)->locals[0]);
    TEST_ASSERT_NOT_EQUAL(old, ctx(0)->operation_id);
}

static void test_grant_after_deadline_does_not_retry_hardware(void)
{
    scheduler_round();
    simAdvanceUs(1000);
    drain();
    scheduler_round();
    TEST_ASSERT_EQUAL(IO_TIMEOUT, ctx(0)->locals[0]);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, ctx(1)->locals[0]);
    TEST_ASSERT_EQUAL(0, ctx(0)->locals[1]);
    TEST_ASSERT_EQUAL(0, ctx(1)->locals[1]);
}

static void test_stop_restart_and_unload_detach_accepted_operations(void)
{
    scheduler_round();
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_stop_all());
    interpreter_unload();
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(bus_services_sbp, sizeof bus_services_sbp));
    scheduler_program_changed();
    TEST_ASSERT_EQUAL(HAL_BUSY, scheduler_start_all());
    TEST_ASSERT_EQUAL(HAL_BUSY, io_access_quiescent());
    simAdvanceUs(100);
    drain();
    TEST_ASSERT_EQUAL(ERR_OK, io_access_quiescent());
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_start_all());
    regs[0] = 0xab;
    regs[1] = 0xcd;
    scheduler_round();
    simAdvanceUs(100);
    drain();
    scheduler_round();
    TEST_ASSERT_EQUAL(ERR_OK, ctx(0)->locals[0]);
    TEST_ASSERT_EQUAL_HEX16(0xcdab, ctx(0)->locals[1]);
    simAdvanceUs(100);
    drain();
    scheduler_round();
    TEST_ASSERT_EQUAL(ERR_OK, ctx(1)->locals[0]);
    TEST_ASSERT_EQUAL_HEX16(0xcdab, ctx(1)->locals[1]);
}

static void test_grant_delivered_before_deadline_but_retry_runs_late(void)
{
    scheduler_round();
    simAdvanceUs(100);
    drain();
    TEST_ASSERT_EQUAL(PT_READY, ctx(1)->state);
    TEST_ASSERT_EQUAL(1, ctx(1)->retry_pending);
    simAdvanceUs(1000);
    scheduler_round();
    TEST_ASSERT_EQUAL(ERR_OK, ctx(0)->locals[0]);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, ctx(1)->locals[0]);
    TEST_ASSERT_EQUAL(0, ctx(1)->locals[1]);
    TEST_ASSERT_EQUAL(ERR_OK, io_access_quiescent());
    TEST_ASSERT_EQUAL(ERR_OK, io_access_acquire(4, 0, RES_BUS, BUS_I2C_USER, 0x48, 500));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_grant_delivered_before_deadline_but_retry_runs_late);
    RUN_TEST(test_fifo_syscall_retry_preserves_arguments_and_one_status);
    RUN_TEST(test_timeout_before_hal_completion_and_while_queued);
    RUN_TEST(test_grant_after_deadline_does_not_retry_hardware);
    RUN_TEST(test_stop_restart_and_unload_detach_accepted_operations);
    return UNITY_END();
}
