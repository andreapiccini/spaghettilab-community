/** HLT-01: actual entry rounds, failed contexts and verified shutdown. */
#include "unity.h"
#include "test_support.h"
#include "entry.h"
#include "health_supervisor.h"
#include "mode_manager.h"
#include "hal_pin.h"
#include "hal_system.h"
#include "generator.h"
#include "row_manager.h"
#include "sim_control.h"
#include "error_codes.h"
static uint8_t power[16];

void setUp(void)
{
    test_reset_all();

    for (unsigned i = 0; i < sizeof power; ++i)
    {
        power[i] = 0;
    }
    power[8] = 6;
    power[9] = 0x40;
    TEST_ASSERT_EQUAL(ERR_OK, simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, power, sizeof power));
    TEST_ASSERT_EQUAL(ERR_OK, simAddBackboneExpanders());
}

void tearDown(void)
{
}

static void drive(unsigned ms, ContextId missing)
{
    for (unsigned n = 0; n < ms * 10 && !simRestartRequested(); ++n)
    {
        simAdvanceUs(100);
        const ContextId ids[] = {
            CONTEXT_SAFETY,
            CONTEXT_RUNTIME,
            CONTEXT_COMM,
            CONTEXT_CAN,
            CONTEXT_SYSTEM
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
            ,
            CONTEXT_SERVICE /* Exercise the real R2 worker, not a fake heartbeat. */
#endif,
        };

        for (unsigned i = 0; i < sizeof ids / sizeof ids[0]; ++i)
        {
            if (ids[i] != missing)
            {
                simStep(ids[i]);
            }
        }
    }
}

static void test_runtime_stall_cuts_outputs_and_confirms_gate_readback(void)
{
    firmware_start();
    drive(100, (ContextId)255);
    TEST_ASSERT_EQUAL(ERR_OK, hal_pin_mode(3, PIN_OUTPUT));
    TEST_ASSERT_EQUAL(ERR_OK, hal_pin_write(3, 1));
    drive(1200, CONTEXT_RUNTIME);
    TEST_ASSERT_TRUE(simRestartRequested());
    HealthResetCause cause;
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_peek_reset(&cause));
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, cause.cause);
    TEST_ASSERT_EQUAL(PART_RUNTIME, cause.part);
    TEST_ASSERT_TRUE(cause.isolated);
    TEST_ASSERT_EQUAL(ERR_OK, cause.cleanup_error);
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));

    for (unsigned row = 0; row < 16; ++row)
    {
        TEST_ASSERT_EQUAL(PIN_INPUT, simGetRowPinMode(row));
        TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(row));

        for (unsigned col = 0; col < 8; ++col)
        {
            TEST_ASSERT_FALSE(simGetMatrix(row, col));
        }
    }
}

static void test_stalled_safety_cannot_claim_isolation(void)
{
    firmware_start();
    drive(100, (ContextId)255);
    drive(1000, CONTEXT_SAFETY);
    HealthResetCause cause;
    TEST_ASSERT_TRUE(simRestartRequested());
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_peek_reset(&cause));
    TEST_ASSERT_EQUAL(PART_SAFETY, cause.part);
    TEST_ASSERT_FALSE(cause.isolated);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, cause.cleanup_error);
}

static void test_gate_failure_prevents_confirmed_shutdown(void)
{
    firmware_start();
    drive(100, (ContextId)255);
    simOverrideGateReadback(7, GATES_VCC, 1);
    drive(1200, CONTEXT_RUNTIME);
    HealthResetCause cause;
    TEST_ASSERT_TRUE(simRestartRequested());
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_peek_reset(&cause));
    TEST_ASSERT_FALSE(cause.isolated);
    TEST_ASSERT_EQUAL(HAL_IO, cause.cleanup_error);
}

static void test_busy_generator_stop_trips_health_while_all_contexts_are_alive(void)
{
    firmware_start();
    drive(100, (ContextId)255);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_configure_row(4, ROW_MODE_OUTPUT, OWNER_FLOW, 0));
    drive(100, (ContextId)255);
    RowStatus state;
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_row_state(4, &state));
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, state.state);
    float actual;
    TEST_ASSERT_EQUAL(ERR_OK, generator_square_wave(0, 4, 10000, 30, &actual));
    simPwmStopError((PinRef){0, 4}, HAL_BUSY);
    TEST_ASSERT_EQUAL(HAL_BUSY, generator_stop(4));
    drive(499, (ContextId)255);
    TEST_ASSERT_FALSE(simRestartRequested());
    drive(2, (ContextId)255);
    TEST_ASSERT_TRUE(simRestartRequested());
    TEST_ASSERT_TRUE(health_supervisor_is_stopping());
    HealthResetCause cause;
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_peek_reset(&cause));
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, cause.cause);
    TEST_ASSERT_EQUAL(PART_RUNTIME, cause.part);
    TEST_ASSERT_FALSE(cause.isolated); /* Forced restart is not verified cleanup. */
    uint8_t inhibited;
    TEST_ASSERT_EQUAL(ERR_OK, hal_safety_output_state(&inhibited));
    TEST_ASSERT_TRUE(inhibited);
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));

    for (unsigned row = 0; row < 16; ++row)
    {
        TEST_ASSERT_EQUAL(PIN_INPUT, simGetRowPinMode(row));
    }
    TEST_ASSERT_EQUAL(HAL_BUSY, generator_quiescent());
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, generator_square_wave(0, 4, 10000, 30, &actual));
}

static void test_system_stall_expires_real_watchdog(void)
{
    firmware_start();
    drive(100, (ContextId)255);
    drive(1200, CONTEXT_SYSTEM);
    TEST_ASSERT_TRUE(simWatchdogFired());
    TEST_ASSERT_FALSE(simRestartRequested());
}

static void test_healthy_and_recovery_only_register_created_contexts(void)
{
    firmware_start();
    drive(3000, (ContextId)255);
    TEST_ASSERT_FALSE(simRestartRequested());
    TEST_ASSERT_FALSE(simWatchdogFired());
    test_reset_all();
    firmware_start(); /* no chips: Recovery, no Runtime/CAN */
    BoardMode mode;
    TEST_ASSERT_EQUAL(ERR_OK, mode_manager_current(&mode));
    TEST_ASSERT_EQUAL(BOARD_MODE_RECOVERY, mode);
    drive(3000, (ContextId)255);
    TEST_ASSERT_FALSE(simRestartRequested());
    TEST_ASSERT_FALSE(simWatchdogFired());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_busy_generator_stop_trips_health_while_all_contexts_are_alive);
    RUN_TEST(test_runtime_stall_cuts_outputs_and_confirms_gate_readback);
    RUN_TEST(test_stalled_safety_cannot_claim_isolation);
    RUN_TEST(test_gate_failure_prevents_confirmed_shutdown);
    RUN_TEST(test_system_stall_expires_real_watchdog);
    RUN_TEST(test_healthy_and_recovery_only_register_created_contexts);
    return UNITY_END();
}
