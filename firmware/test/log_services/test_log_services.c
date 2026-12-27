/** LOG-03: actual dispatch and bytecode trap isolation, source and raw values. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "diagnostics.h"
#include "internal_bus.h"
#include "interpreter_private.h"
#include "services.h"
#include "log_traps_sbp.h"
static LogRecord records[8];
static uint16_t count;
static uint32_t next;

void setUp(void)
{
    test_reset_all();
    diagnostics_init(0);
    internal_bus_init();
    interpreter_init();
}

void tearDown(void)
{
}

static void readLog(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read(0, records, 8, &count, &next));
}

static ErrorCode call(unsigned pt, uint16_t service, uint32_t level, uint32_t message, uint32_t a,
                      uint32_t b)
{
    ProtothreadContext *ctx = &contexts[pt];
    if (service == SERVICE_LOG1)
    {
        ctx->sp = 3;
    }
    else
    {
        ctx->sp = 4;
    }
    ctx->stack[0] = level;
    ctx->stack[1] = message;
    ctx->stack[2] = a;
    ctx->stack[3] = b;
    TurnResult result = TURN_READY;
    return run_service(ctx, service, &result);
}

static void test_log1_and_log2_keep_source_message_and_value_bits(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, call(7, SERVICE_LOG1, LOG_INFO, 0x8000, 0x80000001, 0));
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_set_level(0x87, LOG_DEBUG));
    TEST_ASSERT_EQUAL(ERR_OK, call(7, SERVICE_LOG2, LOG_DEBUG, 0xefff, 0xc0a80000, 0xffffffff));
    readLog();
    TEST_ASSERT_EQUAL(2, count);
    TEST_ASSERT_EQUAL(0, contexts[7].sp);
    TEST_ASSERT_EQUAL(0x87, records[0].source);
    TEST_ASSERT_EQUAL(0x8000, records[0].message_id);
    TEST_ASSERT_EQUAL_HEX32(0x80000001, (uint32_t)records[0].arg0);
    TEST_ASSERT_EQUAL(0, records[0].arg1);
    TEST_ASSERT_EQUAL(LOG_DEBUG, records[1].level_boot & 3);
    TEST_ASSERT_EQUAL(0xefff, records[1].message_id);
    TEST_ASSERT_EQUAL_HEX32(0xc0a80000, (uint32_t)records[1].arg0);
    TEST_ASSERT_EQUAL(-1, records[1].arg1);
}

static void test_filter_is_honored_without_keeping_stack_arguments(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, call(0, SERVICE_LOG1, LOG_DEBUG, 0x8001, 3, 0));
    readLog();
    TEST_ASSERT_EQUAL(0, count);
    TEST_ASSERT_EQUAL(0, contexts[0].sp);
}

static void test_invalid_ids_levels_and_underflow_do_not_write_or_pop(void)
{
    const uint32_t invalid[] = {
        0x7fff,
        0xf000,
        0x18000,
        0xffffffff,
    };

    for (unsigned i = 0; i < 4; ++i)
    {
        TEST_ASSERT_EQUAL(VM_INVALID_ARGUMENT, call(0, SERVICE_LOG1, LOG_INFO, invalid[i], 3, 0));
        TEST_ASSERT_EQUAL(3, contexts[0].sp);
    }
    TEST_ASSERT_EQUAL(VM_INVALID_ARGUMENT, call(0, SERVICE_LOG2, 4, 0x8001, 3, 4));
    TEST_ASSERT_EQUAL(4, contexts[0].sp);
    contexts[0].sp = 2;
    TurnResult result = TURN_READY;
    TEST_ASSERT_EQUAL(VM_STACK, run_service(&contexts[0], SERVICE_LOG1, &result));
    readLog();
    TEST_ASSERT_EQUAL(0, count);
}

static void test_bad_system_id_traps_only_the_issuing_protothread(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(log_traps_sbp, sizeof log_traps_sbp));
    TurnResult result;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(0, &result));
    TEST_ASSERT_EQUAL(TURN_ERROR, result);
    TEST_ASSERT_EQUAL(VM_INVALID_ARGUMENT, contexts[0].error_code);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(1, &result));
    TEST_ASSERT_EQUAL(TURN_FINISHED, result);
    readLog();
    uint8_t found = 0;

    for (unsigned i = 0; i < count; ++i)
    {
        TEST_ASSERT_FALSE(records[i].source == 0x80 && records[i].message_id == 0xf001);
        if (records[i].source == 0x81 && records[i].message_id == 0x8001)
        {
            found = 1;
            TEST_ASSERT_EQUAL(0x1234, records[i].arg0);
        }
    }
    TEST_ASSERT_TRUE(found);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_log1_and_log2_keep_source_message_and_value_bits);
    RUN_TEST(test_filter_is_honored_without_keeping_stack_arguments);
    RUN_TEST(test_invalid_ids_levels_and_underflow_do_not_write_or_pop);
    RUN_TEST(test_bad_system_id_traps_only_the_issuing_protothread);
    return UNITY_END();
}
