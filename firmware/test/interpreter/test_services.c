/**
 * @file test_services.c
 * @brief Tests of SYSCALL services (time, internal bus, buffers).
 *        Backlog: VM-05 (acceptance rows + one test per service family).
 */
#include <string.h>

#include "unity.h"
#include "test_support.h"
#include "sim_control.h"
#include "diagnostics.h"
#include "error_codes.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "interpreter.h"
#include "services_sbp.h"
#include "binding_traps_sbp.h"
#include "health_traps_sbp.h"
#include "device_registry.h"

static uint8_t big_zone[64];

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_init(0));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK,device_registry_init());
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_init());
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_set_big_zone(big_zone, sizeof big_zone));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_load(services_sbp, sizeof services_sbp));
    /* The program manager declares the package topics (PRG-03); by hand here.
     * Owner = protothread 4 (chapter "publisher"). */
    uint8_t local;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_declare(0x0200, TOPIC_KIND_VALUE,
                                                          TOPIC_FORMAT_INT, 0,
                                                          OWNER_PROTOTHREAD(4), 100, 0,
                                                          &local));
}

void tearDown(void)
{
}

static ProtothreadContext *run(uint8_t pt, TurnResult expected)
{
    TurnResult r = TURN_READY;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_run_turn(pt, &r));
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_context(pt, &ctx));
    if (r != expected) {
        TEST_FAIL_MESSAGE("unexpected turn result");
    }
    return ctx;
}

/* Row 1: SYSCALL time_now -> time in µs on the stack. */
static void test_time_now(void)
{
    sim_advance_us(123456);
    ProtothreadContext *ctx = run(0, TURN_FINISHED);
    TEST_ASSERT_EQUAL_UINT8(1, ctx->sp);
    TEST_ASSERT_EQUAL_UINT32(123456, ctx->stack[0]);
}

/* Row 2: unknown id -> VM_UNKNOWN_SERVICE. */
static void test_unknown_service(void)
{
    ProtothreadContext *ctx = run(1, TURN_ERROR);
    TEST_ASSERT_EQUAL_HEX16(VM_UNKNOWN_SERVICE, ctx->error_code);
}

/* Row 3: PUSH_I8 10, wait_ms -> waiting, wake = now + 10 ms. */
static void test_wait_ms(void)
{
    sim_advance_us(5000);
    ProtothreadContext *ctx = run(2, TURN_WAITING);
    TEST_ASSERT_EQUAL_UINT8(PT_WAITING, ctx->state);
    TEST_ASSERT_EQUAL_UINT8(WAIT_TIME, ctx->wait_reason);
    TEST_ASSERT_EQUAL_UINT64(15000, ctx->wake_us);
    TEST_ASSERT_EQUAL_UINT8(0, ctx->sp);
}

/* Row 4: publish on a topic not declared in the package -> IO_NOT_DECLARED. */
static void test_publish_not_declared(void)
{
    ProtothreadContext *ctx = run(3, TURN_ERROR);
    TEST_ASSERT_EQUAL_HEX16(IO_NOT_DECLARED, ctx->error_code);
    TEST_ASSERT_EQUAL_UINT8(2, ctx->sp); /* arguments left for the trap report */
}

static void test_publish_and_read(void)
{
    ProtothreadContext *ctx = run(4, TURN_FINISHED);
    TEST_ASSERT_EQUAL_UINT8(2, ctx->sp);
    TEST_ASSERT_EQUAL_UINT32(42, ctx->stack[0]);
    TEST_ASSERT_EQUAL_UINT32(QUALITY_GOOD, ctx->stack[1]);
}

static void test_wait_topic(void)
{
    sim_advance_us(1000);
    ProtothreadContext *ctx = run(5, TURN_WAITING);
    uint8_t local;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_find(0x0200, &local));
    TEST_ASSERT_EQUAL_UINT8(WAIT_TOPIC, ctx->wait_reason);
    TEST_ASSERT_EQUAL_UINT8(local, ctx->wait_topic);
    TEST_ASSERT_EQUAL_UINT64(501000, ctx->wake_us);
    TEST_ASSERT_EQUAL_UINT8(2, ctx->result_count);
    /* the waiter is now subscribed: a publish marks it changed */
    run(4, TURN_FINISHED);
}

static void test_buffer_services(void)
{
    ProtothreadContext *ctx = run(6, TURN_ERROR);
    TEST_ASSERT_EQUAL_HEX32(0xEFBE, ctx->locals[0]);
    TEST_ASSERT_EQUAL_HEX32(0x13, ctx->locals[1]); /* CRC-8 poly 0x31 of BE EF */
    TEST_ASSERT_EQUAL_HEX32(0xEF55, ctx->locals[2]);
    TEST_ASSERT_EQUAL_HEX16(VM_OUT_OF_BOUNDS, ctx->error_code);
}

static void test_binding_is_driver_only_and_validates_field_and_instance(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,interpreter_load(binding_traps_sbp,sizeof binding_traps_sbp));
    uint8_t pt;TEST_ASSERT_EQUAL(ERR_OK,interpreter_add_instance(1,11,&pt));
    TEST_ASSERT_EQUAL(1,pt);TEST_ASSERT_EQUAL(ERR_OK,interpreter_add_instance(2,12,&pt));
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED,run(0,TURN_ERROR)->error_code);
    TEST_ASSERT_EQUAL(VM_INVALID_ARGUMENT,run(1,TURN_ERROR)->error_code);
    TEST_ASSERT_EQUAL(DEV_UNKNOWN,run(2,TURN_ERROR)->error_code);
}
static void test_report_error_requires_a_driver_and_driver_code_range(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,interpreter_load(health_traps_sbp,sizeof health_traps_sbp));
    uint8_t pt;for(unsigned chapter=1;chapter<=3;++chapter)
        TEST_ASSERT_EQUAL(ERR_OK,interpreter_add_instance((uint16_t)chapter,(uint16_t)(10+chapter),&pt));
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED,run(0,TURN_ERROR)->error_code);
    TEST_ASSERT_EQUAL(VM_INVALID_ARGUMENT,run(1,TURN_ERROR)->error_code);
    TEST_ASSERT_EQUAL(VM_INVALID_ARGUMENT,run(2,TURN_ERROR)->error_code);
    TEST_ASSERT_EQUAL(DEV_UNKNOWN,run(3,TURN_ERROR)->error_code);
}
int main(void)
{
    UNITY_BEGIN();RUN_TEST(test_report_error_requires_a_driver_and_driver_code_range);RUN_TEST(test_binding_is_driver_only_and_validates_field_and_instance);
    RUN_TEST(test_time_now);
    RUN_TEST(test_unknown_service);
    RUN_TEST(test_wait_ms);
    RUN_TEST(test_publish_not_declared);
    RUN_TEST(test_publish_and_read);
    RUN_TEST(test_wait_topic);
    RUN_TEST(test_buffer_services);
    return UNITY_END();
}
