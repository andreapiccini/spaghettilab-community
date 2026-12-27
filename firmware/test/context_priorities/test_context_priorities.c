/** Actual context startup with observed HAL creation arguments.
 * This verifies configuration/error paths, not FreeRTOS scheduling or timing.
 */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "hal_platform_services.h"
#include "error_codes.h"
#include "sim_control.h"
#include "diagnostics.h"
#include "internal_bus.h"
#include "interpreter.h"
static ErrorCode capture_create(ContextRound, ContextId, ContextGroup, uint8_t, uint32_t);
#define hal_context_create capture_create
#define contexts_start observed_contexts_start
#define queue_safety observed_queue_safety
#define queue_runtime observed_queue_runtime
#define queue_comm observed_queue_comm
#define queue_can observed_queue_can
#define queue_system observed_queue_system
#ifndef CONTEXTS_SOURCE
#define CONTEXTS_SOURCE "../../app/entry/contexts.c"
#endif
#include CONTEXTS_SOURCE
#undef hal_context_create
static unsigned calls;
static ContextId failedContext;
static uint8_t seen[CONTEXT_COUNT];
static uint8_t sensor[16];

static ErrorCode capture_create(ContextRound round, ContextId id, ContextGroup group,
                                uint8_t priority, uint32_t stack)
{
    TEST_ASSERT_NOT_NULL(round);
    TEST_ASSERT_LESS_THAN(CONTEXT_COUNT, id);
    TEST_ASSERT_FALSE(seen[id]);
    seen[id] = 1;
    ++calls;
    UNITY_INT selectedExpected;
    if (id == CONTEXT_RUNTIME)
    {
        selectedExpected = GROUP_USER;
    }
    else
    {
        selectedExpected = GROUP_SYSTEM;
    }
    TEST_ASSERT_EQUAL(selectedExpected, group);
    UNITY_INT selectedExpected2;
    if (id == CONTEXT_SAFETY)
    {
        selectedExpected2 = 5;
    }
    else
    {
        if (id == CONTEXT_RUNTIME)
        {
            selectedExpected2 = 1;
        }
        else
        {
            selectedExpected2 = 3;
        }
    }
    TEST_ASSERT_EQUAL(selectedExpected2, priority);
    UNITY_INT selectedExpected3;
    if (id == CONTEXT_RUNTIME)
    {
        selectedExpected3 = 16384;
    }
    else
    {
        selectedExpected3 = 8192;
    }
    TEST_ASSERT_EQUAL(selectedExpected3, stack);
    if (id == failedContext)
    {
        return SYS_OUT_OF_MEMORY;
    }
    return hal_context_create(round, id, group, priority, stack);
}

void setUp(void)
{
    test_reset_all();
    calls = 0;
    failedContext = (ContextId)255;
    memset(seen, 0, sizeof seen);
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_boot_init());
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_init());
    memset(sensor, 0, sizeof sensor);
    sensor[4] = 0x0a;
    sensor[5] = 0x50;
    sensor[8] = 6;
    sensor[9] = 0x40;
}

void tearDown(void)
{
}

static void board(uint8_t matrix)
{
    TEST_ASSERT_EQUAL(ERR_OK, simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, sensor, sizeof sensor));
    TEST_ASSERT_EQUAL(ERR_OK, simAddBackboneExpanders());
    if (!matrix)
    {
        simRemoveI2cDevice(BUS_I2C_INTERNAL, 0x21);
    }
}

static void test_healthy_start_keeps_five_contexts_and_approved_priorities(void)
{
    board(1);
    TEST_ASSERT_EQUAL(ERR_OK, observed_contexts_start(1, NULL, NULL));
    TEST_ASSERT_EQUAL(5, calls);

    for (unsigned i = 0; i < CONTEXT_COUNT; i++)
    {
        TEST_ASSERT_TRUE(seen[i]);
    }
}

static void test_no_matrix_preserves_the_same_context_configuration(void)
{
    board(0);
    TEST_ASSERT_EQUAL(ERR_OK, observed_contexts_start(1, NULL, NULL));
    TEST_ASSERT_EQUAL(5, calls);
}

static void test_recovery_keeps_system_priority_and_omits_user_and_can(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, observed_contexts_start(1, NULL, NULL));
    TEST_ASSERT_EQUAL(3, calls);
    TEST_ASSERT_TRUE(seen[CONTEXT_SAFETY]);
    TEST_ASSERT_TRUE(seen[CONTEXT_COMM]);
    TEST_ASSERT_TRUE(seen[CONTEXT_SYSTEM]);
    TEST_ASSERT_FALSE(seen[CONTEXT_RUNTIME]);
    TEST_ASSERT_FALSE(seen[CONTEXT_CAN]);
}

static void test_system_creation_failure_still_prevents_runtime_creation(void)
{
    board(1);
    failedContext = CONTEXT_SYSTEM;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, observed_contexts_start(1, NULL, NULL));
    TEST_ASSERT_EQUAL(4, calls);
    TEST_ASSERT_FALSE(seen[CONTEXT_RUNTIME]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_healthy_start_keeps_five_contexts_and_approved_priorities);
    RUN_TEST(test_no_matrix_preserves_the_same_context_configuration);
    RUN_TEST(test_recovery_keeps_system_priority_and_omits_user_and_can);
    RUN_TEST(test_system_creation_failure_still_prevents_runtime_creation);
    return UNITY_END();
}
