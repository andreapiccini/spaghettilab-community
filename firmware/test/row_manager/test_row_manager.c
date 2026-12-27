/** ROW-02: complete acquisition/safety/runtime transitions. */
#include <string.h>
#include "meter.h"
#include "settings.h"
#include "generator.h"
#include "reference_services_sbp.h"
#include "square_services_sbp.h"
#include "flow_channel.h"
#include "program_manager.h"
#include "measure_services_sbp.h"
#include "continuous_services_sbp.h"
#include "hal_pwm_capture.h"
#include "unity.h"
#include "test_support.h"
#include "row_manager.h"
#include "safety_supervisor.h"
#include "power.h"
#include "hal_platform_services.h"
#include "hal_pin.h"
#include "hal_storage.h"
#include "sim_control.h"
#include "internal_bus.h"
#include "system_tables.h"
#include "error_codes.h"
#include "interpreter.h"
#include "scheduler.h"
#include "runtime_services.h"
#include "health_supervisor.h"
#include "diagnostics.h"
#include "row_services_sbp.h"
#include "pin_services_sbp.h"
#include "pulse_services_sbp.h"
#include "io_access.h"
#include "hal_pulse.h"
static HalQueue *safetyQ;
static HalQueue *runtimeQ;
static uint8_t regs[16];
static HalCompletion result;
static unsigned results;
static uint8_t injectHalFailure;

static void admissionMatchesLockedResult(void)
{
    /* Read the snapshot FIRST: the old locked query republishes on unlock and
     * must not hide a missing publication in the code under test. */
    ErrorCode snapshot = row_manager_runtime_detach_status();
    ErrorCode locked = row_manager_detach_status();
    TEST_ASSERT_EQUAL(locked, snapshot);
}

static void pump(unsigned us)
{
    for (unsigned n = 0; n < us; n += 100)
    {
        simAdvanceUs(100);
        HalCompletion c;

        while (hal_queue_receive(safetyQ, &c, 0) == ERR_OK)
        {
            power_on_completion(&c);
            safety_supervisor_on_completion(&c);
        }
        power_round();
        safety_supervisor_round();

        while (hal_queue_receive(runtimeQ, &c, 0) == ERR_OK)
        {
            if (c.operation_id == HAL_OPERATION_WAKE)
            {
                continue;
            }
            if (c.operation_id & 0x8000)
            {
                if (injectHalFailure)
                {
                    c.status = HAL_IO;
                    if (injectHalFailure != 255)
                    {
                        --injectHalFailure;
                    }
                }
                row_manager_on_completion(&c);
            }
            else
            {
                result = c;
                results++;
                scheduler_operation_done(c.operation_id, c.status, c.length);
            }
        }
        io_access_round();
        generator_round();
        row_manager_round();
        admissionMatchesLockedResult();
    }
}

void setUp(void)
{
    test_reset_all();
    injectHalFailure = 0;
    results = 0;
    memset(&result, 0, sizeof result);
    memset(regs, 0, sizeof regs);
    diagnostics_init(0);
    internal_bus_init();
    interpreter_init();
    scheduler_init(NULL);
    hal_queue_create(32, sizeof(HalCompletion), &safetyQ);
    hal_queue_create(32, sizeof(HalCompletion), &runtimeQ);
    io_access_init(runtimeQ);
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    /* The integration fixture with a bound runtime queue must start the real
     * worker as Entry does. Do not bypass the production admission guard. */
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_init(runtimeQ));
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_service_register());
    TEST_ASSERT_EQUAL(
        ERR_OK, hal_context_create(runtime_services_round, CONTEXT_SERVICE, GROUP_SYSTEM, 2, 4096));
    simStep(CONTEXT_SERVICE);
#endif
    HalQueue *commQ;
    hal_queue_create(16, sizeof(UsbEvent), &commQ);
    flow_channel_init(commQ);
    meter_init(runtimeQ);
    generator_init();
    generator_bind_queue(runtimeQ);
    regs[4] = 0x0a;
    regs[5] = 0x50; /* 3.3 V */
    regs[8] = 0x06;
    regs[9] = 0x40; /* 100 mA */
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, regs, sizeof regs);
    TEST_ASSERT_EQUAL(ERR_OK, power_init(safetyQ));
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_init(safetyQ));
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_init());
    row_manager_set_queue(runtimeQ);
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_runtime_detach_status());
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_detach_status());
    pump(150000);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_status());
}

void tearDown(void)
{
}

static RowStatus status(unsigned row)
{
    RowStatus s;
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_row_state(row, &s));
    return s;
}

static void test_power_confirmation_event_and_settling(void)
{
    uint8_t sub;
    internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_FLOW, NULL, &sub);
    internal_bus_subscribe(TOPIC_ROW_CHANGED, sub, NULL);
    simSetRowMv(2, 3300);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_configure_row(2, ROW_MODE_POWER, OWNER_FLOW, 77));
    pump(500);
    TEST_ASSERT_EQUAL(ROW_STATE_CHANGING, status(2).state);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
    TEST_ASSERT_EQUAL(0, results);
    pump(10000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(2).state);
    TEST_ASSERT_EQUAL(GATES_VCC, simGetGates(2));
    TEST_ASSERT_EQUAL(77, result.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, result.status);
    TEST_ASSERT_EQUAL(1, results);
    Event e;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(sub, &e));
    TEST_ASSERT_EQUAL(6, e.len);
    TEST_ASSERT_EQUAL(2, e.data[0]);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, e.data[1]);
}

static void test_power_readback_uses_corrected_voltage_without_changing_existing_limits(void)
{
    float gain = 1.1f;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        settings_write(
            SETTING_CAL_ROW_ADC_GAIN, (const uint8_t *)&gain, 4, SETTINGS_FACTORY_OWNER));
    simSetRowMv(2, 2800);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_configure_row(2, ROW_MODE_POWER, OWNER_FLOW, 77));
    pump(12000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(2).state);
    TEST_ASSERT_EQUAL(ERR_OK, result.status);
    float volts;
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_voltage(2, &volts));
    TEST_ASSERT_FLOAT_WITHIN(.0001f, 3.08f, volts);
}

static void test_wrong_voltage_returns_to_hiz_and_fault(void)
{
    simSetRowMv(2, 0);
    row_manager_configure_row(2, ROW_MODE_POWER, OWNER_FLOW, 78);
    pump(10000);
    TEST_ASSERT_EQUAL(ROW_STATE_FAULT, status(2).state);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, status(2).mode);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
    TEST_ASSERT_EQUAL(ROW_CHANGE_FAILED, result.status);
}

static void test_ground_voltage_validation(void)
{
    simSetRowMv(3, 3300);
    row_manager_configure_row(3, ROW_MODE_GROUND, OWNER_FLOW, 0);
    pump(10000);
    TEST_ASSERT_EQUAL(ROW_STATE_FAULT, status(3).state);
    simSetRowMv(3, 0);
    row_manager_configure_row(3, ROW_MODE_GROUND, OWNER_FLOW, 0);
    pump(10000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(3).state);
    TEST_ASSERT_EQUAL(GATES_GND, simGetGates(3));
}

static void test_detach_cancels_active_request_and_blocks_new_configuration(void)
{
    simSetRowMv(2, 3300);
    row_manager_configure_row(2, ROW_MODE_POWER, OWNER_FLOW, 79);
    pump(1800);
    row_manager_detach_all();
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_detach_status());
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_configure_row(3, ROW_MODE_INPUT, OWNER_FLOW, 0));
    pump(150000);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_status());

    for (unsigned i = 0; i < 16; ++i)
    {
        TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(i));
    }
    TEST_ASSERT_EQUAL(ROW_CHANGE_FAILED, result.status);
    TEST_ASSERT_EQUAL(1, results);
}

static void test_fault_callback_is_runtime_deferred_and_locks(void)
{
    row_manager_configure_row(2, ROW_MODE_OUTPUT, OWNER_FLOW, 0);
    pump(10000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(2).state);
    uint8_t fault[8] = {
        1,
        2,
        4,
        0,
    };
    internal_bus_publish(TOPIC_SAFETY_FAULT, LOG_SOURCE_SAFETY_SUPERVISOR, fault, 8);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(2).state); /* publisher only latches */
    pump(10000);
    TEST_ASSERT_EQUAL(ROW_STATE_LOCKED, status(2).state);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
    TEST_ASSERT_EQUAL(ROW_LOCKED, row_manager_configure_row(2, ROW_MODE_INPUT, OWNER_FLOW, 0));
}

static void test_invalid_and_busy_requests(void)
{
    TEST_ASSERT_EQUAL(ROW_UNKNOWN, row_manager_configure_row(16, ROW_MODE_FREE, OWNER_FLOW, 0));
    TEST_ASSERT_EQUAL(ROW_FORBIDDEN, row_manager_configure_row(2, (RowMode)99, OWNER_FLOW, 0));
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_configure_row(2, ROW_MODE_INPUT, OWNER_FLOW, 0));
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_configure_row(2, ROW_MODE_OUTPUT, OWNER_FLOW, 0));
    pump(10000);
    TEST_ASSERT_EQUAL(ROW_MODE_INPUT, status(2).mode);
}

static void test_row_syscall_uses_one_result_and_checks_declaration(void)
{
    simSetRowMv(2, 3300);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(row_services_sbp, sizeof row_services_sbp));
    scheduler_round();
    pump(10000);
    scheduler_round();
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(PT_DONE, ctx->state);
    TEST_ASSERT_EQUAL(2, ctx->sp);
    TEST_ASSERT_EQUAL(ERR_OK, ctx->stack[0]);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, ctx->stack[1]);
    interpreter_context(1, &ctx);
    TEST_ASSERT_EQUAL(PT_ERROR, ctx->state);
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, ctx->error_code);
}

static void test_output_is_disabled_before_power_change(void)
{
    row_manager_configure_row(2, ROW_MODE_OUTPUT, OWNER_FLOW, 0);
    pump(10000);
    TEST_ASSERT_EQUAL(PIN_OUTPUT, simGetRowPinMode(2));
    hal_pin_write(2, 1);
    simSetRowMv(2, 3300);
    row_manager_configure_row(2, ROW_MODE_POWER, OWNER_FLOW, 0);
    TEST_ASSERT_EQUAL(PIN_INPUT, simGetRowPinMode(2));
    pump(10000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(2).state);
}

static void test_failed_isolation_is_not_reported_as_success(void)
{
    simOverrideGateReadback(2, GATES_VCC, 1);
    row_manager_detach_all();
    pump(150000);
    TEST_ASSERT_EQUAL(ROW_CHANGE_FAILED, row_manager_detach_status());
    TEST_ASSERT_EQUAL(ROW_STATE_FAULT, status(2).state);
    simOverrideGateReadback(2, GATES_HIZ, 0);
    row_manager_detach_all();
    pump(150000);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_status());
}

static void test_operation_timeout_pushes_only_one_result(void)
{
    scheduler_init(runtimeQ);
    interpreter_load(row_services_sbp, sizeof row_services_sbp);
    scheduler_round();
    simAdvanceUs(1000001);
    scheduler_round();
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(PT_READY, ctx->state);
    TEST_ASSERT_EQUAL(1, ctx->sp);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, ctx->stack[0]);
    pump(150000);
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_DONE, ctx->state);
    TEST_ASSERT_EQUAL(2, ctx->sp); /* late completion cannot push again */
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_status());
}

/* ROW-03: only the generator may drive a Y7 net. */
static void test_net_connection_excludes_other_drivers_and_detaches(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_configure_row(3, ROW_MODE_NET, OWNER_FLOW, 80));
    pump(20000);
    TEST_ASSERT_EQUAL(ERR_OK, result.status);
    TEST_ASSERT_EQUAL(1, status(3).net);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(3));
    TEST_ASSERT_EQUAL(1, simGetMatrix(3, 7));
    TEST_ASSERT_EQUAL(ROW_FORBIDDEN, row_manager_configure_row(3, ROW_MODE_POWER, OWNER_FLOW, 0));
    TEST_ASSERT_EQUAL(ROW_FORBIDDEN, row_manager_configure_row(3, ROW_MODE_GROUND, OWNER_FLOW, 0));
    TEST_ASSERT_EQUAL(ROW_FORBIDDEN, row_manager_configure_row(3, ROW_MODE_OUTPUT, OWNER_FLOW, 0));
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_configure_row(4, ROW_MODE_NET, OWNER_FLOW, 0));
    pump(20000);
    TEST_ASSERT_EQUAL(1, status(4).net);
    TEST_ASSERT_EQUAL(1, simGetMatrix(4, 7));
    row_manager_detach_all();
    pump(150000);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_status());

    for (unsigned row = 0; row < 16; ++row)
    {
        TEST_ASSERT_EQUAL(0, simGetMatrix(row, 7));
    }
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_configure_row(3, ROW_MODE_OUTPUT, OWNER_FLOW, 0));
    pump(20000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(3).state);
}

static void test_net_change_cancelled_in_flight_cannot_leave_matrix_connected(void)
{
    row_manager_configure_row(3, ROW_MODE_NET, OWNER_FLOW, 81);
    pump(5000);
    row_manager_detach(1u << 3);
    pump(20000);
    TEST_ASSERT_EQUAL(0, simGetMatrix(3, 7));
    TEST_ASSERT_EQUAL(0, status(3).net);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_status());
}

/* ROW-04: conservative 5 ms off + 5 ms selection + 10 ms verification. */
static void test_vport_sequence_and_comm_only_persistence(void)
{
    VportSource source;
    uint8_t enabled;
    uint8_t stored;
    uint16_t length;
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_set_vport(VPORT_5V, 1));
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_vport_state(&source, &enabled));
    TEST_ASSERT_EQUAL(0, enabled);
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_configure_row(2, ROW_MODE_INPUT, OWNER_FLOW, 0));
    pump(4000);
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_SEL));
    pump(1000);
    TEST_ASSERT_EQUAL(1, simGetSignal(SIGNAL_VPORT_SEL));
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));
    regs[4] = 0x0f;
    regs[5] = 0xa0; /* 5 V measured */
    pump(4000);
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));
    pump(1000);
    TEST_ASSERT_EQUAL(1, simGetSignal(SIGNAL_VPORT_EN));
    pump(10000);
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_vport_state(&source, &enabled));
    TEST_ASSERT_EQUAL(VPORT_5V, source);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_kv_get(0x10, &stored, 1, &length));
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_comm_round());
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_vport_state(&source, &enabled));
    TEST_ASSERT_EQUAL(1, enabled);
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(0x10, &stored, 1, &length));
    TEST_ASSERT_EQUAL(1, stored);
}

static void test_vport_wrong_voltage_and_commit_failure_disable(void)
{
    VportSource source;
    uint8_t enabled;
    row_manager_set_vport(VPORT_5V, 1);
    pump(20000);
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, row_manager_vport_state(&source, &enabled));
    TEST_ASSERT_EQUAL(0, enabled);
    row_manager_set_vport(VPORT_3V3, 1);
    pump(20000);
    simStorageFailNext(0, 0, 1);
    TEST_ASSERT_EQUAL(HAL_IO, row_manager_comm_round());
    TEST_ASSERT_EQUAL(HAL_IO, row_manager_vport_state(&source, &enabled));
    TEST_ASSERT_EQUAL(0, enabled);
}

static void test_vport_refuses_connected_row_and_detach_cancels_switch(void)
{
    row_manager_configure_row(2, ROW_MODE_OUTPUT, OWNER_FLOW, 0);
    pump(20000);
    TEST_ASSERT_EQUAL(ROW_FORBIDDEN, row_manager_set_vport(VPORT_5V, 1));
    row_manager_detach_all();
    pump(150000);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_set_vport(VPORT_5V, 1));
    pump(6000);
    row_manager_detach_all();
    pump(150000);
    VportSource source;
    uint8_t enabled;
    TEST_ASSERT_EQUAL(ROW_CHANGE_FAILED, row_manager_vport_state(&source, &enabled));
    TEST_ASSERT_EQUAL(0, enabled);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, row_manager_set_vport((VportSource)2, 1));
}

static void test_disabled_source_is_persisted_and_boot_stays_disabled(void)
{
    row_manager_set_vport(VPORT_5V, 0);
    pump(10000);
    row_manager_comm_round();
    VportSource source;
    uint8_t enabled;
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_vport_state(&source, &enabled));
    TEST_ASSERT_EQUAL(0, enabled);
    simRestart();
    diagnostics_init(0);
    settings_init();
    internal_bus_init();
    hal_queue_create(32, sizeof(HalCompletion), &safetyQ);
    hal_queue_create(32, sizeof(HalCompletion), &runtimeQ);
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, regs, sizeof regs);
    power_init(safetyQ);
    safety_supervisor_init(safetyQ);
    row_manager_init();
    row_manager_set_queue(runtimeQ);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_vport_state(&source, &enabled));
    TEST_ASSERT_EQUAL(VPORT_5V, source);
    TEST_ASSERT_EQUAL(0, enabled);
    TEST_ASSERT_EQUAL(1, simGetSignal(SIGNAL_VPORT_SEL));
}

static void test_shared_expander_failure_invalidates_other_active_rows(void)
{
    simSetRowMv(3, 3300);
    row_manager_configure_row(3, ROW_MODE_POWER, OWNER_FLOW, 0);
    pump(20000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(3).state);
    row_manager_configure_row(2, ROW_MODE_INPUT, OWNER_FLOW, 0);
    injectHalFailure = 1;
    pump(150000);
    TEST_ASSERT_EQUAL(ROW_STATE_LOCKED, status(3).state);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(3));
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_status());
}

static void test_persistent_hal_failure_finishes_barrier_with_error(void)
{
    row_manager_configure_row(2, ROW_MODE_INPUT, OWNER_FLOW, 0);
    injectHalFailure = 255;
    pump(150000);
    TEST_ASSERT_NOT_EQUAL(HAL_BUSY, row_manager_detach_status());
    TEST_ASSERT_NOT_EQUAL(ERR_OK, row_manager_detach_status());
    TEST_ASSERT_EQUAL(ROW_STATE_LOCKED, status(2).state);
}

static void test_recovery_restores_saved_mode_only_after_verified_isolation(void)
{
    simSetRowMv(2, 3300);
    row_manager_configure_row(2, ROW_MODE_POWER, OWNER_FLOW, 0);
    pump(20000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(2).state);
    simTriggerAlert();
    pump(150000);
    TEST_ASSERT_EQUAL(ROW_STATE_LOCKED, status(2).state);
    TEST_ASSERT_EQUAL(ROW_MODE_POWER, status(2).requested);
    simClearAlert();
    pump(3000);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_recover(OWNER_FLOW));
    pump(20000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(2).state);
    TEST_ASSERT_EQUAL(ROW_MODE_POWER, status(2).mode);
    TEST_ASSERT_EQUAL(OWNER_FLOW, status(2).owner);
    TEST_ASSERT_EQUAL(GATES_VCC, simGetGates(2));
}

static void test_recovery_hint_retries_busy_rows_and_observes_next_epoch(void)
{
    row_manager_configure_row(2, ROW_MODE_OUTPUT, OWNER_FLOW, 0);
    pump(20000);
    simTriggerAlert();
    pump(150000);
    simClearAlert();
    pump(3000);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_recover(OWNER_FLOW));
    /* A different row starts changing before Runtime sees the new epoch. */
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_configure_row(7, ROW_MODE_OUTPUT, OWNER_FLOW, 0));
    pump(20000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(2).state);
    TEST_ASSERT_EQUAL(ROW_MODE_OUTPUT, status(2).mode);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(7).state);
    pump(3000); /* Cache may now remember this completed recovery. */
    simTriggerAlert();
    pump(150000);
    simClearAlert();
    pump(3000);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_recover(OWNER_FLOW));
    pump(20000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(2).state);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(7).state);
    TEST_ASSERT_EQUAL(PIN_OUTPUT, simGetRowPinMode(2));
    TEST_ASSERT_EQUAL(PIN_OUTPUT, simGetRowPinMode(7));
}

static void test_user_detach_discards_old_restore_intent(void)
{
    row_manager_configure_row(2, ROW_MODE_OUTPUT, OWNER_FLOW, 0);
    pump(20000);
    simTriggerAlert();
    pump(150000);
    simClearAlert();
    row_manager_detach_all();
    pump(150000);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_recover(OWNER_FLOW));
    pump(20000);
    TEST_ASSERT_EQUAL(ROW_STATE_FREE, status(2).state);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
    TEST_ASSERT_EQUAL(PIN_INPUT, simGetRowPinMode(2));
}

static void test_recovery_rechecks_failed_isolation_after_hardware_recovers(void)
{
    row_manager_configure_row(2, ROW_MODE_OUTPUT, OWNER_FLOW, 0);
    pump(20000);
    simOverrideGateReadback(2, GATES_VCC, 1);
    simTriggerAlert();
    pump(150000);
    simClearAlert();
    TEST_ASSERT_EQUAL(SAF_RECOVER_REFUSED, safety_supervisor_recover(OWNER_FLOW));
    simOverrideGateReadback(2, GATES_HIZ, 0);
    pump(150000);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_recover(OWNER_FLOW));
    pump(20000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(2).state);
    TEST_ASSERT_EQUAL(PIN_OUTPUT, simGetRowPinMode(2));
}

static void test_limit_change_during_row_transition_waits_for_commit(void)
{
    simSetRowMv(2, 3300);
    row_manager_configure_row(2, ROW_MODE_POWER, OWNER_FLOW, 0);

    for (unsigned i = 0; i < 150 && simGetGates(2) != GATES_VCC; ++i)
    {
        pump(100);
    }
    TEST_ASSERT_EQUAL(GATES_VCC, simGetGates(2));
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_set_user_limit(500));
    pump(3000);
    TEST_ASSERT_NOT_EQUAL(ROW_STATE_FAULT, status(2).state);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_comm_round());
    pump(20000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(2).state);
}

static void test_pin_syscalls_use_actual_rows_and_trap_bad_access(void)
{
    row_manager_configure_row(2, ROW_MODE_INPUT, OWNER_FLOW, 0);
    pump(20000);
    row_manager_configure_row(3, ROW_MODE_OUTPUT, OWNER_FLOW, 0);
    pump(20000);
    simSetRowMv(4, 3300);
    row_manager_configure_row(4, ROW_MODE_POWER, OWNER_FLOW, 0);
    pump(20000);
    simSetRowMv(2, 2000);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(pin_services_sbp, sizeof pin_services_sbp));
    TurnResult turn;
    ProtothreadContext *ctx;
    interpreter_run_turn(0, &turn);
    TEST_ASSERT_EQUAL(TURN_FINISHED, turn);
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(2, ctx->sp);
    float volts;
    memcpy(&volts, &ctx->stack[0], 4);
    TEST_ASSERT_FLOAT_WITHIN(.03f, 2, volts);
    interpreter_run_turn(1, &turn);
    TEST_ASSERT_EQUAL(TURN_FINISHED, turn);
    interpreter_context(1, &ctx);
    TEST_ASSERT_EQUAL(1, ctx->sp);
    TEST_ASSERT_EQUAL(1, ctx->stack[0]);

    for (unsigned pt = 2; pt <= 4; ++pt)
    {
        interpreter_run_turn(pt, &turn);
        TEST_ASSERT_EQUAL(TURN_ERROR, turn);
        interpreter_context(pt, &ctx);
        UNITY_INT selectedExpected;
        if (pt == 3)
        {
            selectedExpected = IO_ROW_MODE;
        }
        else
        {
            selectedExpected = IO_NOT_DECLARED;
        }
        TEST_ASSERT_EQUAL(selectedExpected, ctx->error_code);
    }
}

static ProtothreadContext *pulseCtx(unsigned pt)
{
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context((uint8_t)pt, &ctx));
    return ctx;
}

static void pulsePackage(void)
{
    row_manager_configure_row(2, ROW_MODE_INPUT, OWNER_FLOW, 0);
    pump(20000);
    row_manager_configure_row(3, ROW_MODE_OUTPUT, OWNER_FLOW, 0);
    pump(20000);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(pulse_services_sbp, sizeof pulse_services_sbp));
}

static void test_pulse_syscalls_fifo_receive_shape_and_unaligned_buffers(void)
{
    pulsePackage();
    uint32_t wave[2] = {
        0x800003e8u,
        2000,
    };
    simSetPulseInput(2, wave, 2);
    scheduler_round();
    TEST_ASSERT_EQUAL(1, pulseCtx(1)->retry_pending);
    TEST_ASSERT_EQUAL(5, pulseCtx(1)->sp);
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, pulseCtx(3)->error_code);
    TEST_ASSERT_EQUAL(VM_INVALID_ARGUMENT, pulseCtx(6)->error_code);
    TEST_ASSERT_EQUAL(VM_INVALID_ARGUMENT, pulseCtx(7)->error_code);
    TEST_ASSERT_EQUAL(IO_SEQUENCE_TOO_LONG, pulseCtx(4)->locals[0]);
    TEST_ASSERT_EQUAL(IO_ROW_MODE, pulseCtx(5)->error_code);
    pump(1000);
    scheduler_round();
    TEST_ASSERT_EQUAL(ERR_OK, pulseCtx(0)->locals[0]);
    TEST_ASSERT_EQUAL(2, pulseCtx(0)->locals[1]);
    TEST_ASSERT_EQUAL(1000, pulseCtx(0)->locals[2]);
    TEST_ASSERT_EQUAL(ERR_OK, pulseCtx(2)->locals[0]);
    TEST_ASSERT_EQUAL(PIN_OUTPUT, simGetRowPinMode(3));
    pump(1000);
    scheduler_round();
    TEST_ASSERT_EQUAL(ERR_OK, pulseCtx(1)->locals[0]);
    TEST_ASSERT_EQUAL(2, pulseCtx(1)->locals[1]);
    TEST_ASSERT_EQUAL(0, pulseCtx(1)->sp);
}

static void test_pulse_timeout_while_queued_and_capture_waits_for_cleanup(void)
{
    pulsePackage();
    scheduler_round();
    pulseCtx(0)->wake_us = hal_time_us();
    pulseCtx(1)->wake_us = hal_time_us();
    scheduler_round();
    TEST_ASSERT_EQUAL(IO_TIMEOUT, pulseCtx(0)->locals[0]);
    TEST_ASSERT_EQUAL(0, pulseCtx(0)->locals[1]);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, pulseCtx(1)->locals[0]);
    TEST_ASSERT_EQUAL(0, pulseCtx(1)->locals[1]);
    pump(2000);
    TEST_ASSERT_EQUAL(ERR_OK, io_access_quiescent());
    TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_quiescent(2));
}

static void test_row_change_cancels_pulse_before_power_target_and_isolation(void)
{
    pulsePackage();
    uint32_t wave[2] = {
        0x800f4240u,
        1000000,
    };
    TEST_ASSERT_EQUAL(ERR_OK, io_access_pulse_send(0, 0, 3, wave, 2, 5000));
    simSetRowMv(3, 3300);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_configure_row(3, ROW_MODE_POWER, OWNER_FLOW, 0));
    pump(100);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(3));
    pump(20000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(3).state);
    TEST_ASSERT_EQUAL(GATES_VCC, simGetGates(3));
    TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_quiescent(3));
}

static void test_safety_fault_cancels_pulse(void)
{
    pulsePackage();
    uint32_t wave[2] = {
        0x800f4240u,
        1000000,
    };
    TEST_ASSERT_EQUAL(ERR_OK, io_access_pulse_send(0, 0, 3, wave, 2, 5000));
    simTriggerAlert();
    pump(150000);
    TEST_ASSERT_EQUAL(ROW_STATE_LOCKED, status(3).state);
    TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_quiescent(3));
    TEST_ASSERT_EQUAL(PIN_INPUT, simGetRowPinMode(3));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_quiescent());
}

static void test_stop_cancels_capture_and_waiter_without_late_resume(void)
{
    pulsePackage();
    scheduler_init(runtimeQ);
    scheduler_round();
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_stop_all());
    TEST_ASSERT_EQUAL(HAL_BUSY, io_access_quiescent());
    pump(150000);
    TEST_ASSERT_EQUAL(ERR_OK, io_access_quiescent());
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_status());
    TEST_ASSERT_EQUAL(PT_DONE, pulseCtx(0)->state);
    TEST_ASSERT_EQUAL(PT_DONE, pulseCtx(1)->state);
    TEST_ASSERT_EQUAL(ROW_STATE_FREE, status(2).state);
    TEST_ASSERT_EQUAL(PIN_INPUT, simGetRowPinMode(3));
}

static void checkMeasurementSyscallsPublishAndPreserveOperationalErrors(float gain)
{
    TEST_ASSERT_EQUAL(
        ERR_OK,
        settings_write(
            SETTING_CAL_ROW_ADC_GAIN, (const uint8_t *)&gain, 4, SETTINGS_FACTORY_OWNER));
    row_manager_configure_row(2, ROW_MODE_INPUT, OWNER_FLOW, 0);
    pump(20000);
    simSetRowMv(2, 1200);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(measure_services_sbp, sizeof measure_services_sbp));
    uint8_t local;
    internal_bus_declare(
        0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_REAL, 0, OWNER_PROTOTHREAD(0), 0, 0, &local);
    TurnResult turn;
    ProtothreadContext *ctx;
    interpreter_run_turn(0, &turn);
    TEST_ASSERT_EQUAL(TURN_FINISHED, turn);
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(ERR_OK, ctx->locals[0]);
    TEST_ASSERT_EQUAL(ERR_OK, ctx->locals[2]);
    float volts;
    memcpy(&volts, &ctx->locals[1], 4);
    TEST_ASSERT_FLOAT_WITHIN(.0001f, (1.2f * gain), volts);
    uint8_t bytes[8];
    uint8_t len;
    uint64_t when;
    Quality quality;
    internal_bus_read(0x200, bytes, &len, &when, &quality);
    memcpy(&volts, bytes, 4);
    TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
    TEST_ASSERT_FLOAT_WITHIN(.0001f, (1.2f * gain), volts);
    interpreter_run_turn(1, &turn);
    interpreter_context(1, &ctx);
    TEST_ASSERT_EQUAL(IO_ROW_MODE, ctx->error_code);
    interpreter_run_turn(2, &turn);
    interpreter_context(2, &ctx);
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, ctx->error_code);
    interpreter_run_turn(3, &turn);
    interpreter_context(3, &ctx);
    TEST_ASSERT_EQUAL(TURN_FINISHED, turn);
    TEST_ASSERT_EQUAL(MEAS_ROW_NOT_READY, ctx->locals[0]);
    TEST_ASSERT_EQUAL(0, ctx->locals[1]);
    TEST_ASSERT_EQUAL(ERR_OK, meter_reserve(0, METER_ADC));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_stop_all());
    TEST_ASSERT_EQUAL(ERR_OK, meter_reserve(1, METER_ADC));
    meter_cancel_pt(1);
}

static void test_measurement_syscalls_publish_and_preserve_operational_errors(void)
{
    checkMeasurementSyscallsPublishAndPreserveOperationalErrors(1);
}

static void test_calibrated_measurement_syscalls_publish_and_preserve_operational_errors(void)
{
    checkMeasurementSyscallsPublishAndPreserveOperationalErrors(.9f);
}

static unsigned measuredCount;

static void countMeasurement(uint8_t local, const Event *event)
{
    (void)local;
    (void)event;
    ++measuredCount;
}

static void test_continuous_and_frequency_services_from_real_edges(void)
{
    row_manager_configure_row(2, ROW_MODE_INPUT, OWNER_FLOW, 0);
    pump(20000);
    simSetRowMv(2, 1200);
    uint32_t position = 0;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        program_manager_verify(continuous_services_sbp, sizeof continuous_services_sbp, &position));
    TEST_ASSERT_EQUAL(ERR_OK,
                      interpreter_load(continuous_services_sbp, sizeof continuous_services_sbp));
    uint8_t local;
    uint8_t subscriber;
    internal_bus_declare(
        0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_REAL, 0, OWNER_PROTOTHREAD(0), 10, 0, &local);
    internal_bus_add_subscriber(
        OWNER_FLOW, SUBSCRIBER_SYSTEM_ACTION, countMeasurement, &subscriber);
    internal_bus_subscribe(0x200, subscriber, NULL);
    measuredCount = 0;
    TurnResult turn;
    ProtothreadContext *ctx;
    interpreter_run_turn(0, &turn);
    TEST_ASSERT_EQUAL(TURN_WAITING, turn);

    for (unsigned half = 1; half <= 200; ++half)
    {
        pump(500);
        simSetRowLevel(2, (uint8_t)(half % 2));
        meter_round();
    }
    interpreter_run_turn(0, &turn);
    TEST_ASSERT_EQUAL(TURN_WAITING, turn);
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(ERR_OK, ctx->locals[0]);
    TEST_ASSERT_EQUAL(ERR_OK, ctx->locals[1]);
    float hz;
    memcpy(&hz, &ctx->locals[2], 4);
    TEST_ASSERT_FLOAT_WITHIN(1.0f, 1000, hz);

    for (unsigned n = 0; n < 900; ++n)
    {
        pump(1000);
        meter_round();
    }
    TEST_ASSERT_EQUAL(100, measuredCount);
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_DONE, ctx->state);
    pump(20000);
    meter_round();
    TEST_ASSERT_EQUAL(100, measuredCount);
    TEST_ASSERT_EQUAL(ERR_OK, meter_quiescent());
}

static void test_capture_overflow_and_queue_pressure_are_not_lost(void)
{
    HalQueue *tiny;
    hal_queue_create(1, sizeof(HalCompletion), &tiny);
    HalCompletion dummy = {.operation_id = 777};
    hal_queue_send(tiny, &dummy);
    Edge edges[2];
    TEST_ASSERT_EQUAL(ERR_OK, hal_capture_edges(2, 2000, edges, 2, (Completion){tiny, 91}));

    for (unsigned i = 0; i < 3; ++i)
    {
        simAdvanceUs(200);
        simSetRowLevel(2, (uint8_t)(1 - i % 2));
    }
    simAdvanceUs(2000);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_capture_quiescent());
    HalCompletion done;
    hal_queue_receive(tiny, &done, 0);
    TEST_ASSERT_EQUAL(777, done.operation_id);
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(tiny, &done, 0));
    TEST_ASSERT_EQUAL(91, done.operation_id);
    TEST_ASSERT_EQUAL(HAL_IO, done.status);
    TEST_ASSERT_EQUAL(2, done.length);
    TEST_ASSERT_EQUAL(ERR_OK, hal_capture_quiescent());
    TEST_ASSERT_EQUAL(ERR_OK, hal_capture_edges(2, 2000, edges, 2, (Completion){tiny, 92}));
    TEST_ASSERT_EQUAL(ERR_OK, hal_capture_cancel());
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(tiny, &done, 0));
    TEST_ASSERT_EQUAL(92, done.operation_id);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, done.status);
    simAdvanceUs(3000);
    TEST_ASSERT_NOT_EQUAL(ERR_OK, hal_queue_receive(tiny, &done, 0));
}

static void test_frequency_timeout_stop_and_restart_wait_for_terminal_notice(void)
{
    row_manager_configure_row(2, ROW_MODE_INPUT, OWNER_FLOW, 0);
    pump(20000);
    TEST_ASSERT_EQUAL(ERR_OK,
                      interpreter_load(continuous_services_sbp, sizeof continuous_services_sbp));
    uint8_t local;
    internal_bus_declare(
        0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_REAL, 0, OWNER_PROTOTHREAD(0), 10, 0, &local);
    TurnResult turn;
    ProtothreadContext *ctx;
    interpreter_run_turn(0, &turn);
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(TURN_WAITING, turn);
    uint16_t old = ctx->operation_id;
    ctx->wake_us = hal_time_us();
    scheduler_round();
    TEST_ASSERT_EQUAL(IO_TIMEOUT, ctx->locals[1]);
    TEST_ASSERT_EQUAL(0, ctx->locals[2]);
    TEST_ASSERT_EQUAL(HAL_BUSY, meter_quiescent());
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_stop_all());
    TEST_ASSERT_EQUAL(HAL_BUSY, scheduler_start_all());
    pump(1000);
    TEST_ASSERT_EQUAL(ERR_OK, meter_quiescent());
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_start_all());
    interpreter_run_turn(0, &turn);
    TEST_ASSERT_EQUAL(TURN_WAITING, turn);
    TEST_ASSERT_NOT_EQUAL(old, ctx->operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_stop_all());
    pump(1000);
    TEST_ASSERT_EQUAL(ERR_OK, meter_quiescent());
}

static void checkReferenceServiceSettlesPublishesAndStops(float gain)
{
    TEST_ASSERT_EQUAL(
        ERR_OK,
        settings_write(
            SETTING_CAL_ROW_ADC_GAIN, (const uint8_t *)&gain, 4, SETTINGS_FACTORY_OWNER));
    row_manager_configure_row(4, ROW_MODE_NET, OWNER_FLOW, 0);
    pump(20000);
    simSetRowMv(4, 970);
    uint32_t position = 0;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        program_manager_verify(reference_services_sbp, sizeof reference_services_sbp, &position));
    TEST_ASSERT_EQUAL(ERR_OK,
                      interpreter_load(reference_services_sbp, sizeof reference_services_sbp));
    uint8_t local;
    internal_bus_declare(
        0x201, TOPIC_KIND_VALUE, TOPIC_FORMAT_REAL, 0, OWNER_PROTOTHREAD(0), 0, 0, &local);
    TurnResult turn;
    ProtothreadContext *ctx;
    interpreter_run_turn(0, &turn);
    TEST_ASSERT_EQUAL(TURN_WAITING, turn);
    TEST_ASSERT_EQUAL(1000, simGetReferenceMv());
    pump(4900);
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(PT_WAITING, ctx->state);
    pump(200);
    TEST_ASSERT_EQUAL(PT_READY, ctx->state);
    interpreter_run_turn(0, &turn);
    TEST_ASSERT_EQUAL(TURN_FINISHED, turn);
    TEST_ASSERT_EQUAL(ERR_OK, ctx->locals[0]);
    float volts;
    memcpy(&volts, &ctx->locals[1], 4);
    TEST_ASSERT_FLOAT_WITHIN(.0001f, (.970f * gain), volts);
    uint8_t bytes[8];
    uint8_t len;
    uint64_t when;
    Quality quality;
    internal_bus_read(0x201, bytes, &len, &when, &quality);
    memcpy(&volts, bytes, 4);
    TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
    TEST_ASSERT_FLOAT_WITHIN(.0001f, (.970f * gain), volts);
    TEST_ASSERT_EQUAL(0, simGetReferenceMv());
    interpreter_run_turn(1, &turn);
    interpreter_context(1, &ctx);
    TEST_ASSERT_EQUAL(IO_ROW_MODE, ctx->error_code);
    interpreter_run_turn(2, &turn);
    interpreter_context(2, &ctx);
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, ctx->error_code);
}

static void test_reference_service_settles_publishes_and_stops(void)
{
    checkReferenceServiceSettlesPublishesAndStops(1);
}

static void test_calibrated_reference_service_settles_publishes_and_stops(void)
{
    checkReferenceServiceSettlesPublishesAndStops(1.1f);
}

static void test_reference_stop_and_restart_barrier(void)
{
    row_manager_configure_row(4, ROW_MODE_NET, OWNER_FLOW, 0);
    pump(20000);
    simSetRowMv(4, 1000);
    TEST_ASSERT_EQUAL(ERR_OK,
                      interpreter_load(reference_services_sbp, sizeof reference_services_sbp));
    TurnResult turn;
    interpreter_run_turn(0, &turn);
    TEST_ASSERT_EQUAL(TURN_WAITING, turn);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_stop_all());
    TEST_ASSERT_EQUAL(0, simGetReferenceMv());
    TEST_ASSERT_EQUAL(HAL_BUSY, generator_quiescent());
    pump(2000);
    TEST_ASSERT_EQUAL(ERR_OK, generator_quiescent());
}

static void test_late_reference_completion_cannot_leave_source_active(void)
{
    row_manager_configure_row(4, ROW_MODE_NET, OWNER_FLOW, 0);
    pump(20000);
    simSetRowMv(4, 1000);
    TEST_ASSERT_EQUAL(ERR_OK,
                      interpreter_load(reference_services_sbp, sizeof reference_services_sbp));
    TurnResult turn;
    interpreter_run_turn(0, &turn);
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    ctx->wake_us = hal_time_us();
    pump(6000);
    TEST_ASSERT_EQUAL(0, simGetReferenceMv());
    TEST_ASSERT_EQUAL(ERR_OK, generator_quiescent());
    interpreter_run_turn(0, &turn);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, ctx->locals[0]);
}

static void test_square_service_uses_direct_pin_and_returns_actual(void)
{
    row_manager_configure_row(4, ROW_MODE_OUTPUT, OWNER_FLOW, 0);
    pump(20000);
    uint32_t position = 0;
    TEST_ASSERT_EQUAL(
        ERR_OK, program_manager_verify(square_services_sbp, sizeof square_services_sbp, &position));
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(square_services_sbp, sizeof square_services_sbp));
    uint8_t local;
    internal_bus_declare(
        0x203, TOPIC_KIND_VALUE, TOPIC_FORMAT_REAL, 0, OWNER_PROTOTHREAD(0), 0, 0, &local);
    TurnResult turn;
    interpreter_run_turn(0, &turn);
    TEST_ASSERT_EQUAL(TURN_WAITING, turn);
    uint32_t hz;
    uint16_t duty;
    TEST_ASSERT_EQUAL(ERR_OK, simGetPwm((PinRef){0, 4}, &hz, &duty));
    TEST_ASSERT_EQUAL(10000, hz);
    TEST_ASSERT_EQUAL(300, duty);
    TEST_ASSERT_EQUAL(0, simGetReferenceMv());
    pump(21000);
    scheduler_round();
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(PT_DONE, ctx->state);
    TEST_ASSERT_EQUAL(ERR_OK, ctx->locals[0]);
    TEST_ASSERT_EQUAL(MEAS_OUT_OF_RANGE, ctx->locals[2]);
    float actual;
    memcpy(&actual, &ctx->locals[1], 4);
    TEST_ASSERT_FLOAT_WITHIN(.01f, 10000, actual);
    TEST_ASSERT_EQUAL(HAL_EMPTY, simGetPwm((PinRef){0, 4}, &hz, &duty));
    TEST_ASSERT_EQUAL(ERR_OK, generator_quiescent());
}

static void test_idle_requires_free_verified_rows_and_fault_callback_posts_wake(void)
{
    TEST_ASSERT_TRUE(row_manager_runtime_idle());
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_configure_row(2, ROW_MODE_INPUT, OWNER_FLOW, 77));
    TEST_ASSERT_FALSE(row_manager_runtime_idle());
    pump(20000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(2).state);
    TEST_ASSERT_FALSE(row_manager_runtime_idle());
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_configure_row(2, ROW_MODE_FREE, OWNER_FLOW, 78));
    pump(20000);
    TEST_ASSERT_TRUE(row_manager_runtime_idle());
    HalCompletion event;

    while (hal_queue_receive(runtimeQ, &event, 0) == ERR_OK)
    {
    }
    uint8_t fault[8] = {
        0,
        0,
        4,
        0,
    };
    TEST_ASSERT_EQUAL(
        ERR_OK, internal_bus_publish(TOPIC_SAFETY_FAULT, LOG_SOURCE_SAFETY_SUPERVISOR, fault, 8));
    TEST_ASSERT_FALSE(row_manager_runtime_idle());
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(runtimeQ, &event, 0));
    TEST_ASSERT_EQUAL(HAL_OPERATION_WAKE, event.operation_id);
}

static void test_admission_snapshot_preserves_barrier_error_and_idempotent_detach(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_runtime_detach_status());
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach(1u << 2));
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_runtime_detach_status());
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach((1u << 2) | (1u << 3)));
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_runtime_detach_status());
    simOverrideGateReadback(2, GATES_VCC, 1);
    pump(150000);
    TEST_ASSERT_EQUAL(ROW_CHANGE_FAILED, row_manager_runtime_detach_status());
    admissionMatchesLockedResult();
    pump(10000);
    TEST_ASSERT_EQUAL(ROW_CHANGE_FAILED, row_manager_runtime_detach_status());
    simOverrideGateReadback(2, GATES_HIZ, 0);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_all());
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_runtime_detach_status());
    pump(150000);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_runtime_detach_status());
}

static void test_admission_snapshot_waits_for_comm_commit_and_preserves_failed_source_cut(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_set_vport(VPORT_5V, 0));
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_runtime_detach_status());
    pump(11000);
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_runtime_detach_status());
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_comm_round());
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_runtime_detach_status());
    admissionMatchesLockedResult();
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_set_vport(VPORT_3V3, 0));
    pump(11000);
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_runtime_detach_status());
    simStorageFailNext(0, 0, 1);
    TEST_ASSERT_EQUAL(HAL_IO, row_manager_comm_round());
    /* Original D85 result after failed VPORT commit is detach_error, while
     * vport_state reports HAL_IO and the actual source is inhibited. */
    admissionMatchesLockedResult();
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_runtime_detach_status());
    VportSource source;
    uint8_t enabled;
    TEST_ASSERT_EQUAL(HAL_IO, row_manager_vport_state(&source, &enabled));
    TEST_ASSERT_FALSE(enabled);
}

static void test_unbound_local_completions_preserve_row_transitions(void)
{
    /* Without a Runtime queue, HAL notices use the private local queue. */
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_init());
    pump(150000);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_status());
    simSetRowMv(3, 0);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_configure_row(3, ROW_MODE_GROUND, OWNER_FLOW, 0));
    pump(10000);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status(3).state);
    TEST_ASSERT_EQUAL(GATES_GND, simGetGates(3));
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_all());
    pump(150000);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_status());
    TEST_ASSERT_EQUAL(ROW_STATE_FREE, status(3).state);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(3));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_unbound_local_completions_preserve_row_transitions);
    RUN_TEST(test_admission_snapshot_preserves_barrier_error_and_idempotent_detach);
    RUN_TEST(test_admission_snapshot_waits_for_comm_commit_and_preserves_failed_source_cut);
    RUN_TEST(test_idle_requires_free_verified_rows_and_fault_callback_posts_wake);
    RUN_TEST(test_power_readback_uses_corrected_voltage_without_changing_existing_limits);
    RUN_TEST(test_calibrated_measurement_syscalls_publish_and_preserve_operational_errors);
    RUN_TEST(test_calibrated_reference_service_settles_publishes_and_stops);
    RUN_TEST(test_square_service_uses_direct_pin_and_returns_actual);
    RUN_TEST(test_reference_service_settles_publishes_and_stops);
    RUN_TEST(test_reference_stop_and_restart_barrier);
    RUN_TEST(test_late_reference_completion_cannot_leave_source_active);
    RUN_TEST(test_frequency_timeout_stop_and_restart_wait_for_terminal_notice);
    RUN_TEST(test_continuous_and_frequency_services_from_real_edges);
    RUN_TEST(test_capture_overflow_and_queue_pressure_are_not_lost);
    RUN_TEST(test_measurement_syscalls_publish_and_preserve_operational_errors);
    RUN_TEST(test_stop_cancels_capture_and_waiter_without_late_resume);
    RUN_TEST(test_pulse_syscalls_fifo_receive_shape_and_unaligned_buffers);
    RUN_TEST(test_pulse_timeout_while_queued_and_capture_waits_for_cleanup);
    RUN_TEST(test_row_change_cancels_pulse_before_power_target_and_isolation);
    RUN_TEST(test_safety_fault_cancels_pulse);
    RUN_TEST(test_pin_syscalls_use_actual_rows_and_trap_bad_access);
    RUN_TEST(test_power_confirmation_event_and_settling);
    RUN_TEST(test_wrong_voltage_returns_to_hiz_and_fault);
    RUN_TEST(test_ground_voltage_validation);
    RUN_TEST(test_detach_cancels_active_request_and_blocks_new_configuration);
    RUN_TEST(test_fault_callback_is_runtime_deferred_and_locks);
    RUN_TEST(test_invalid_and_busy_requests);
    RUN_TEST(test_row_syscall_uses_one_result_and_checks_declaration);
    RUN_TEST(test_output_is_disabled_before_power_change);
    RUN_TEST(test_failed_isolation_is_not_reported_as_success);
    RUN_TEST(test_operation_timeout_pushes_only_one_result);
    RUN_TEST(test_net_connection_excludes_other_drivers_and_detaches);
    RUN_TEST(test_net_change_cancelled_in_flight_cannot_leave_matrix_connected);
    RUN_TEST(test_vport_sequence_and_comm_only_persistence);
    RUN_TEST(test_vport_wrong_voltage_and_commit_failure_disable);
    RUN_TEST(test_vport_refuses_connected_row_and_detach_cancels_switch);
    RUN_TEST(test_disabled_source_is_persisted_and_boot_stays_disabled);
    RUN_TEST(test_shared_expander_failure_invalidates_other_active_rows);
    RUN_TEST(test_persistent_hal_failure_finishes_barrier_with_error);
    RUN_TEST(test_recovery_restores_saved_mode_only_after_verified_isolation);
    RUN_TEST(test_user_detach_discards_old_restore_intent);
    RUN_TEST(test_recovery_hint_retries_busy_rows_and_observes_next_epoch);
    RUN_TEST(test_recovery_rechecks_failed_isolation_after_hardware_recovers);
    RUN_TEST(test_limit_change_during_row_transition_waits_for_commit);
    return UNITY_END();
}
