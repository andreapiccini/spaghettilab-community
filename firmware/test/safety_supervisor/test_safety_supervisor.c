/** Thresholds with real simulated acquisition. Backlog: SAF-01. */
#include "unity.h"
#include "settings.h"
#include "test_support.h"
#include "safety_supervisor.h"
#include "power.h"
#include "hal_platform_services.h"
#include "hal_storage.h"
#include "hal_pin.h"
#include "hal_analog.h"
#include "internal_bus.h"
#include "sim_control.h"
#include "error_codes.h"
#include "diagnostics.h"
#include "system_tables.h"
static HalQueue *queue;
static uint8_t regs[16];

static void current(int ma)
{
    uint16_t raw = ma * 16;
    regs[8] = raw >> 8;
    regs[9] = raw;
}

void setUp(void)
{
    test_reset_all();
    diagnostics_init(0);

    for (unsigned i = 0; i < 16; i++)
    {
        regs[i] = 0;
    }
    internal_bus_init();
    hal_queue_create(16, sizeof(HalCompletion), &queue);
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, regs, sizeof regs);
    TEST_ASSERT_EQUAL(ERR_OK, power_init(queue));
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_init(queue));

    for (unsigned row = 0; row < 16; ++row)
    {
        safety_supervisor_note_row(row, 0);
    }
}

void tearDown(void)
{
}

static void run(unsigned ms)
{
    for (unsigned n = 0; n < ms * 10; n++)
    {
        power_round();
        simAdvanceUs(100);
        HalCompletion c;

        while (hal_queue_receive(queue, &c, 0) == ERR_OK)
        {
            power_on_completion(&c);
            safety_supervisor_on_completion(&c);
        }
        safety_supervisor_round();
    }
}

static void state(SafetyState expected)
{
    SafetyState value;
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_state(&value));
    TEST_ASSERT_EQUAL(expected, value);
}

static void test_warning_and_short_pulse(void)
{
    current(100);
    run(3);
    state(SAFETY_NORMAL);
    current(250);
    run(100);
    state(SAFETY_WARNING);
    current(400);
    run(100);
    state(SAFETY_WARNING);
    current(100);
    run(100);
    state(SAFETY_NORMAL);
}

static void test_pulse_between_samples_is_not_claimed_detected(void)
{
    current(100);
    run(3);
    state(SAFETY_NORMAL);
    current(400);
    run(10);
    state(SAFETY_NORMAL);
    current(100);
    run(100);
    state(SAFETY_NORMAL);
}

static void test_exact_350ma_warns_on_first_sample_and_trips_on_second(void)
{
    current(100);
    run(3);
    state(SAFETY_NORMAL);
    TEST_ASSERT_EQUAL(ERR_OK, hal_signal_write(SIGNAL_VPORT_EN, 1));
    current(350);
    run(100);
    state(SAFETY_WARNING);
    TEST_ASSERT_EQUAL(1, simGetSignal(SIGNAL_VPORT_EN));
    run(100);
    state(SAFETY_TRIPPED);
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));
}

static void test_sustained_overload_latches_and_disables(void)
{
    current(100);
    run(3);
    current(400);
    hal_signal_write(SIGNAL_VPORT_EN, 1);
    run(100);
    state(SAFETY_WARNING);
    run(100);
    state(SAFETY_TRIPPED);
    uint8_t enabled;
    hal_signal_read(SIGNAL_VPORT_EN, &enabled);
    TEST_ASSERT_EQUAL(0, enabled);
    current(0);
    run(20);
    state(SAFETY_TRIPPED);
}

static void test_user_limit_and_fixed_cap(void)
{
    uint16_t ma = 100;
    hal_kv_set(0x11, (uint8_t *)&ma, 2);
    settings_init();
    safety_supervisor_init(queue);
    current(90);
    run(3);
    state(SAFETY_WARNING);
    ma = 1700;
    hal_kv_set(0x11, (uint8_t *)&ma, 2);
    settings_init();
    safety_supervisor_init(queue);
    current(1500);
    run(100);
    state(SAFETY_WARNING);
    current(1800);
    run(200);
    state(SAFETY_TRIPPED);
}

static void test_stale_data_cannot_trip_or_remain_enabled(void)
{
    current(400);
    run(5);
    state(SAFETY_WARNING);
    hal_signal_write(SIGNAL_VPORT_EN, 1);
    simAdvanceUs(POWER_READING_MAX_AGE_US + 1);
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, safety_supervisor_round());
    uint8_t enabled;
    hal_signal_read(SIGNAL_VPORT_EN, &enabled);
    TEST_ASSERT_EQUAL(0, enabled);
    state(SAFETY_TRIPPED);
    Intervention h;
    uint8_t n;
    safety_supervisor_history(&h, 1, &n);
    TEST_ASSERT_EQUAL(1, n);
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, h.code);
}

static void test_disconnected_sensor_reports_read_failure_and_informs_safety(void)
{
    current(100);
    run(3);
    state(SAFETY_NORMAL);
    uint8_t subscriber;
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_FLOW, NULL, &subscriber));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(TOPIC_SAFETY_FAULT, subscriber, NULL));
    TEST_ASSERT_EQUAL(ERR_OK, hal_signal_write(SIGNAL_VPORT_EN, 1));
    TEST_ASSERT_EQUAL(ERR_OK, simRemoveI2cDevice(BUS_I2C_INTERNAL, 0x40));
    run(160);
    PowerReading reading;
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, power_last_reading(&reading));
    state(SAFETY_TRIPPED);
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));
    Intervention history;
    uint8_t count;
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_history(&history, 1, &count));
    TEST_ASSERT_EQUAL(1, count);
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, history.code);
    Event event;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(subscriber, &event));
    TEST_ASSERT_EQUAL(8, event.len);
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, event.data[0] | ((uint16_t)event.data[1] << 8));
}

static void test_sample_gap_breaks_overload_sequence(void)
{
    current(400);
    run(3);
    state(SAFETY_WARNING);
    simAdvanceUs(POWER_READING_MAX_AGE_US + 1);
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, safety_supervisor_round());
    run(3);
    state(SAFETY_WARNING); /* New first high sample after a gap. */
    run(100);
    state(SAFETY_TRIPPED);
}

static void test_repeated_sample_not_continuous_evidence(void)
{
    current(400);
    run(2);

    for (unsigned n = 0; n < 200; n++)
    {
        safety_supervisor_round();
    }
    state(SAFETY_WARNING);
}

static void test_exact_boundaries_and_negative_current(void)
{
    current(240);
    run(3);
    state(SAFETY_NORMAL);
    current(300);
    run(100);
    state(SAFETY_WARNING);
    current(-400);
    run(200);
    state(SAFETY_TRIPPED);
}

static void test_topic_state_changes(void)
{
    current(100);
    run(3);
    uint8_t data[8];
    uint8_t len;
    uint64_t t;
    Quality q;
    internal_bus_read(3, data, &len, &t, &q);
    TEST_ASSERT_EQUAL(4, len);
    TEST_ASSERT_EQUAL(SAFETY_NORMAL, data[0]);
    current(250);
    run(100);
    internal_bus_read(3, data, &len, &t, &q);
    TEST_ASSERT_EQUAL(SAFETY_WARNING, data[0]);
}

/* SAF-03 queue, dispatch and completion acceptance checks. */
static HalQueue *replies(unsigned capacity)
{
    HalQueue *q;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(capacity, sizeof(HalCompletion), &q));
    return q;
}

static void test_request_wakes_owner_and_full_wake_queue_preserves_admission(void)
{
    current(100);
    run(3);
    HalQueue *q = replies(4);
    HalCompletion c;

    while (hal_queue_receive(queue, &c, 0) == ERR_OK)
    {
    }
    GateRequest r = {2, GATE_REQUEST_GATES, GATES_VCC, {q, 601}};
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&r));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(HAL_OPERATION_WAKE, c.operation_id);
    run(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(601, c.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, c.status);

    while (hal_queue_receive(queue, &c, 0) == ERR_OK)
    {
    }
    c = (HalCompletion){999, ERR_OK, 0};

    for (unsigned n = 0; n < 16; n++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_queue_send(queue, &c));
    }
    r.value = GATES_HIZ;
    r.done.operation_id = 602;
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&r));
    run(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(602, c.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
}

static void test_gate_request_copy_and_completion(void)
{
    current(100);
    run(3);
    HalQueue *q = replies(4);
    GateRequest r = {2, GATE_REQUEST_GATES, GATES_VCC, {q, 123}};
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&r));
    r.value = GATES_GND; /* accepted request owns a copy */
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
    run(1);
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(123, c.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
    TEST_ASSERT_EQUAL(GATES_VCC, simGetGates(2));
}

static void test_request_queue_full_and_invalid_requests(void)
{
    current(100);
    run(3);
    GateRequest r = {0, GATE_REQUEST_GATES, GATES_VCC, {0}};

    for (unsigned i = 0; i < 16; ++i)
    {
        TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&r));
    }
    TEST_ASSERT_EQUAL(HAL_QUEUE_FULL, safety_supervisor_request_gates(&r));
    r.row = 16;
    TEST_ASSERT_EQUAL(ROW_UNKNOWN, safety_supervisor_request_gates(&r));
    r.row = 0;
    r.value = (GateState)3;
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, safety_supervisor_request_gates(&r));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, safety_supervisor_request_gates(NULL));
    TEST_ASSERT_EQUAL(ROW_FORBIDDEN, safety_supervisor_allow_change(0, (RowMode)99));
}

static void test_queued_request_rechecks_lock(void)
{
    current(100);
    run(3);
    HalQueue *q = replies(4);
    GateRequest r = {2, GATE_REQUEST_GATES, GATES_VCC, {q, 7}};
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&r));
    safety_supervisor_lock_rows(1u << 2);
    TEST_ASSERT_EQUAL(ROW_LOCKED, safety_supervisor_allow_change(2, ROW_MODE_POWER));
    run(1);
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(ROW_LOCKED, c.status);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
    r.value = GATES_HIZ;
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&r));
    run(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
}

static void test_queued_request_rechecks_stale_measurement(void)
{
    current(100);
    run(3);
    HalQueue *q = replies(4);
    GateRequest r = {2, GATE_REQUEST_GATES, GATES_VCC, {q, 8}};
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&r));
    simAdvanceUs(POWER_READING_MAX_AGE_US + 1);
    safety_supervisor_round();
    safety_supervisor_round();
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(PWR_READING_FAILED, c.status);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
}

static void test_tripped_forbids_enable_but_allows_isolation(void)
{
    current(400);
    run(205);
    state(SAFETY_TRIPPED);
    GateRequest r = {2, GATE_REQUEST_GATES, GATES_VCC, {0}};
    TEST_ASSERT_EQUAL(SAF_OVERCURRENT, safety_supervisor_allow_change(2, ROW_MODE_FREE));
    TEST_ASSERT_EQUAL(SAF_OVERCURRENT, safety_supervisor_request_gates(&r));
    r.value = GATES_HIZ;
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&r));
    run(1);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
}

static void test_inflight_request_reisolates_on_lock(void)
{
    current(100);
    run(3);
    HalQueue *q = replies(4);
    GateRequest r = {2, GATE_REQUEST_GATES, GATES_VCC, {q, 9}};
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&r));
    safety_supervisor_round(); /* HAL transaction started */
    safety_supervisor_lock_rows(1u << 2);
    run(1);
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(ROW_LOCKED, c.status);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
}

static void test_completion_backpressure_retains_result(void)
{
    current(100);
    run(3);
    HalQueue *q = replies(1);
    HalCompletion sentinel = {99, ERR_OK, 0};
    hal_queue_send(q, &sentinel);
    GateRequest r = {2, GATE_REQUEST_GATES, GATES_VCC, {q, 100}};
    safety_supervisor_request_gates(&r);
    run(1);
    r.value = GATES_GND;
    r.done.operation_id = 101;
    safety_supervisor_request_gates(&r);
    run(1);
    TEST_ASSERT_EQUAL(GATES_VCC, simGetGates(2));
    HalCompletion c;
    hal_queue_receive(q, &c, 0);
    TEST_ASSERT_EQUAL(99, c.operation_id);
    run(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(100, c.operation_id);
    run(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(101, c.operation_id);
    TEST_ASSERT_EQUAL(GATES_GND, simGetGates(2));
}

static void test_matrix_request_prevents_raw_second_driver(void)
{
    current(100);
    run(3);
    HalQueue *q = replies(4);
    GateRequest r = {2, GATE_REQUEST_MATRIX, 1, {q, 111}};
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&r));
    run(4);
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
    TEST_ASSERT_EQUAL(1, simGetMatrix(2, 7));
    r.kind = GATE_REQUEST_GATES;
    r.value = GATES_VCC;
    TEST_ASSERT_EQUAL(ROW_FORBIDDEN, safety_supervisor_request_gates(&r));
    r.kind = GATE_REQUEST_MATRIX;
    r.value = 0;
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&r));
    run(4);
    TEST_ASSERT_EQUAL(0, simGetMatrix(2, 7));
    r.kind = GATE_REQUEST_GATES;
    r.value = GATES_VCC;
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&r));
    run(1);
    TEST_ASSERT_EQUAL(GATES_VCC, simGetGates(2));
}

/* SAF-02: ISR behavior is observable before any context/time step. */
static void test_alert_cuts_immediately_then_locks_and_records(void)
{
    current(100);
    run(3);
    HalQueue *q = replies(4);
    GateRequest r = {2, GATE_REQUEST_GATES, GATES_VCC, {q, 120}};
    safety_supervisor_request_gates(&r);
    run(1);
    TEST_ASSERT_EQUAL(GATES_VCC, simGetGates(2));
    safety_supervisor_note_row(3, 1);
    hal_pin_mode(3, PIN_OUTPUT);
    TEST_ASSERT_EQUAL(ERR_OK, hal_signal_write(SIGNAL_VPORT_EN, 1));
    uint8_t subscriber;
    internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_FLOW, NULL, &subscriber);
    internal_bus_subscribe(TOPIC_SAFETY_FAULT, subscriber, NULL);
    TEST_ASSERT_EQUAL(ERR_OK, hal_analog_write(SIGNAL_GEN_PWM, 1000));
    uint64_t before = hal_time_us();
    simTriggerAlert();
    TEST_ASSERT_EQUAL_UINT64(before, hal_time_us());
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));
    TEST_ASSERT_EQUAL(SAF_OVERCURRENT, hal_signal_write(SIGNAL_VPORT_EN, 1));
    TEST_ASSERT_EQUAL(SAF_OVERCURRENT, safety_supervisor_allow_change(2, ROW_MODE_POWER));
    run(1);
    state(SAFETY_TRIPPED);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
    TEST_ASSERT_EQUAL(PIN_INPUT, simGetRowPinMode(3));
    TEST_ASSERT_EQUAL(0, simGetReferenceMv());
    TEST_ASSERT_EQUAL(SAF_OVERCURRENT, hal_analog_write(SIGNAL_GEN_PWM, 1000));
    uint16_t mask;
    safety_supervisor_locked_rows(&mask);
    TEST_ASSERT_EQUAL_HEX16(12, mask);
    Intervention history[16];
    uint8_t count;
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_history(history, 16, &count));
    TEST_ASSERT_EQUAL(1, count);
    TEST_ASSERT_EQUAL(SAF_SHORT_CIRCUIT, history[0].code);
    TEST_ASSERT_EQUAL(12, history[0].rows);
    TEST_ASSERT_EQUAL(100, history[0].current_ma);
    Event e;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(subscriber, &e));
    TEST_ASSERT_EQUAL(8, e.len);
    TEST_ASSERT_EQUAL(SAF_SHORT_CIRCUIT, e.data[0] | (e.data[1] << 8));
    simClearAlert();
    TEST_ASSERT_EQUAL(SAF_OVERCURRENT, hal_signal_write(SIGNAL_VPORT_EN, 1));
    safety_supervisor_on_alert();
    safety_supervisor_history(history, 16, &count);
    TEST_ASSERT_EQUAL(1, count);
    LogRecord records[8];
    uint16_t n;
    uint32_t next;
    diagnostics_read(0, records, 8, &n, &next);
    uint8_t found = 0;

    for (unsigned i = 0; i < n; ++i)
    {
        if (records[i].message_id == 0xf008 && records[i].arg0 == SAF_SHORT_CIRCUIT)
        {
            found = 1;
        }
    }
    TEST_ASSERT_TRUE(found);
}

static void test_lost_alert_notice_is_recovered_by_latched_poll(void)
{
    current(100);
    run(3);
    HalCompletion c = {123, ERR_OK, 0};

    for (unsigned i = 0; i < 16; ++i)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_queue_send(queue, &c));
    }
    hal_signal_write(SIGNAL_VPORT_EN, 1);
    simTriggerAlert();
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));

    while (hal_queue_receive(queue, &c, 0) == ERR_OK)
    {
    }
    run(1);
    Intervention h;
    uint8_t n;
    safety_supervisor_history(&h, 1, &n);
    TEST_ASSERT_EQUAL(1, n);
    TEST_ASSERT_EQUAL(SAF_SHORT_CIRCUIT, h.code);
}

static void test_emergency_isolation_precedes_blocked_normal_reply(void)
{
    current(100);
    run(3);
    HalQueue *q = replies(1);
    HalCompletion c = {99, ERR_OK, 0};
    hal_queue_send(q, &c);
    GateRequest r = {2, GATE_REQUEST_GATES, GATES_VCC, {q, 121}};
    safety_supervisor_request_gates(&r);
    run(1);
    TEST_ASSERT_EQUAL(GATES_VCC, simGetGates(2));
    simTriggerAlert();
    run(1);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(99, c.operation_id);
    run(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(SAF_OVERCURRENT, c.status);
}

static void test_alert_registers_and_full_scale_clamp(void)
{
    current(100);
    run(3);
    TEST_ASSERT_EQUAL_HEX16(0x8000, (regs[12] << 8) | regs[13]);
    TEST_ASSERT_EQUAL(6240, (regs[14] << 8) | regs[15]);
    uint16_t limit = 1700;
    hal_kv_set(0x11, (uint8_t *)&limit, 2);
    settings_init();
    safety_supervisor_init(queue);
    run(3);
    TEST_ASSERT_EQUAL(32767, (regs[14] << 8) | regs[15]);
}

static void test_matrix_isolation_does_not_wait_for_runtime_or_full_caller_queue(void)
{
    current(100);
    run(3);
    HalQueue *q = replies(1);
    HalCompletion c = {99, ERR_OK, 0};
    hal_queue_send(q, &c);
    GateRequest r = {2, GATE_REQUEST_MATRIX, 1, {q, 122}};
    safety_supervisor_request_gates(&r);
    run(4);
    TEST_ASSERT_EQUAL(1, simGetMatrix(2, 7));
    simTriggerAlert();
    run(4);
    TEST_ASSERT_EQUAL(0, simGetMatrix(2, 7));
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(99, c.operation_id);
}

static void test_software_trip_isolates_active_row_and_reports_overcurrent(void)
{
    current(100);
    run(3);
    HalQueue *q = replies(4);
    GateRequest r = {2, GATE_REQUEST_GATES, GATES_VCC, {q, 123}};
    safety_supervisor_request_gates(&r);
    run(1);
    current(400);
    run(205);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
    Intervention history;
    uint8_t n;
    safety_supervisor_history(&history, 1, &n);
    TEST_ASSERT_EQUAL(1, n);
    TEST_ASSERT_EQUAL(SAF_OVERCURRENT, history.code);
    TEST_ASSERT_EQUAL(4, history.rows);
    TEST_ASSERT_EQUAL(SAF_OVERCURRENT, hal_signal_write(SIGNAL_VPORT_EN, 1));
}

/* SAF-04: this unit supplies the runtime's verified-isolation acknowledgement. */
static void acknowledgeIsolation(void)
{
    uint16_t mask;
    safety_supervisor_locked_rows(&mask);

    for (unsigned row = 0; row < 16; ++row)
    {
        if (mask & (1u << row))
        {
            TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(row));
            TEST_ASSERT_EQUAL(0, simGetMatrix(row, 7));
            TEST_ASSERT_EQUAL(PIN_INPUT, simGetRowPinMode(row));
            safety_supervisor_note_row(row, 0);
        }
    }
}

static void faultAndSettle(void)
{
    current(100);
    run(3);
    simTriggerAlert();
    run(5);
    simClearAlert();
    run(3);
    acknowledgeIsolation();
}

static void test_recovery_checks_cause_and_needs_physical_confirmation(void)
{
#if defined(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT) && SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT
    TEST_ASSERT_EQUAL_UINT32(0, safety_supervisor_recovery_epoch_hint());
#endif
    current(100);
    run(3);
    HalQueue *q = replies(4);
    GateRequest r = {2, GATE_REQUEST_GATES, GATES_VCC, {q, 130}};
    safety_supervisor_request_gates(&r);
    run(1);
    simTriggerAlert();
    run(5);
    TEST_ASSERT_EQUAL(SAF_RECOVER_REFUSED,
                      safety_supervisor_recover(OWNER_FLOW)); /* alert still low */
    simClearAlert();
    run(3);
    TEST_ASSERT_EQUAL(SAF_RECOVER_REFUSED,
                      safety_supervisor_recover(OWNER_FLOW)); /* no runtime proof yet */
    acknowledgeIsolation();
    current(400);
    run(100);
    TEST_ASSERT_EQUAL(SAF_RECOVER_REFUSED,
                      safety_supervisor_recover(OWNER_FLOW)); /* current still high */
#if defined(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT) && SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT
    TEST_ASSERT_EQUAL_UINT32(0, safety_supervisor_recovery_epoch_hint());
#endif
    current(100);
    run(100);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_recover(OWNER_FLOW));
#if defined(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT) && SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT
    TEST_ASSERT_EQUAL_UINT32(1, safety_supervisor_recovery_epoch_hint());
    TEST_ASSERT_EQUAL(SAF_RECOVER_REFUSED, safety_supervisor_recover(OWNER_FLOW));
    TEST_ASSERT_EQUAL_UINT32(1, safety_supervisor_recovery_epoch_hint());
#endif
    uint16_t mask;
    safety_supervisor_locked_rows(&mask);
    TEST_ASSERT_EQUAL(0, mask);
    state(SAFETY_NORMAL);
    TEST_ASSERT_EQUAL(1, simGetSignal(SIGNAL_VPORT_EN));
}

static void test_recovery_limit_flow_override_and_window_expiry(void)
{
    for (unsigned i = 0; i < 3; ++i)
    {
        faultAndSettle();
        TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_recover(OWNER_PROTOTHREAD(0)));
    }
    faultAndSettle();
    TEST_ASSERT_EQUAL(SAF_RECOVER_REFUSED, safety_supervisor_recover(OWNER_PROTOTHREAD(0)));
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_recover(OWNER_FLOW));
    faultAndSettle();
    TEST_ASSERT_EQUAL(SAF_RECOVER_REFUSED, safety_supervisor_recover(OWNER_PROTOTHREAD(0)));
    simAdvanceUs(60000000);
    run(3);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_recover(OWNER_PROTOTHREAD(0)));
}

static void test_history_wrap_keeps_last_sixteen_in_order(void)
{
    uint64_t times[20];

    for (unsigned i = 0; i < 20; ++i)
    {
        faultAndSettle();
        Intervention latest;
        uint8_t n;
        safety_supervisor_history(&latest, 1, &n);
        times[i] = latest.timestamp_us;
        TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_recover(OWNER_FLOW));
    }
    Intervention history[16];
    uint8_t n;
    safety_supervisor_history(history, 16, &n);
    TEST_ASSERT_EQUAL(16, n);

    for (unsigned i = 1; i < n; ++i)
    {
        TEST_ASSERT_TRUE(history[i].timestamp_us > history[i - 1].timestamp_us);
    }

    for (unsigned i = 0; i < n; ++i)
    {
        TEST_ASSERT_EQUAL(SAF_SHORT_CIRCUIT, history[i].code);
        TEST_ASSERT_EQUAL_UINT64(times[i + 4], history[i].timestamp_us);
    }
}

static void test_limit_hardware_then_comm_persistence_and_validation(void)
{
    current(100);
    run(3);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, safety_supervisor_set_user_limit(0));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, safety_supervisor_set_user_limit(49));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, safety_supervisor_set_user_limit(3000));
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_set_user_limit(500));
    TEST_ASSERT_EQUAL(HAL_BUSY, safety_supervisor_set_user_limit(600));
    run(3);
    TEST_ASSERT_EQUAL(10400, (regs[14] << 8) | regs[15]);
    uint16_t effective;
    uint16_t stored;
    uint16_t length;
    TEST_ASSERT_EQUAL(HAL_BUSY, safety_supervisor_limit_state(&effective));
    TEST_ASSERT_EQUAL(300, effective);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_kv_get(0x11, (uint8_t *)&stored, 2, &length));
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_comm_round());
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_limit_state(&effective));
    TEST_ASSERT_EQUAL(500, effective);
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(0x11, (uint8_t *)&stored, 2, &length));
    TEST_ASSERT_EQUAL(500, stored);
}

static void test_limit_persistence_failure_restores_old_threshold(void)
{
    current(100);
    run(3);
    safety_supervisor_set_user_limit(500);
    run(3);
    simStorageFailNext(0, 0, 1);
    TEST_ASSERT_EQUAL(HAL_IO, safety_supervisor_comm_round());
    run(3);
    uint16_t effective;
    TEST_ASSERT_EQUAL(HAL_IO, safety_supervisor_limit_state(&effective));
    TEST_ASSERT_EQUAL(300, effective);
    TEST_ASSERT_EQUAL(6240, (regs[14] << 8) | regs[15]);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_set_user_limit(400));
    run(3);
    safety_supervisor_comm_round();
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_limit_state(&effective));
    TEST_ASSERT_EQUAL(400, effective);
}

static void test_healthy_recover_refusal_does_not_inhibit_existing_power(void)
{
    current(100);
    run(3);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_vport(1));
    TEST_ASSERT_EQUAL(SAF_RECOVER_REFUSED, safety_supervisor_recover(OWNER_FLOW));
    TEST_ASSERT_EQUAL(1, simGetSignal(SIGNAL_VPORT_EN));
    TEST_ASSERT_EQUAL(ERR_OK, hal_analog_write(SIGNAL_GEN_PWM, 100));
}

static void test_old_energizer_and_old_alert_notice_cannot_replay_after_recovery(void)
{
    current(100);
    run(3);
    HalQueue *q = replies(4);
    GateRequest r = {4, GATE_REQUEST_GATES, GATES_VCC, {q, 140}};
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&r));
    simTriggerAlert();
    TEST_ASSERT_EQUAL(SAF_SHORT_CIRCUIT, safety_supervisor_on_alert());
    simClearAlert();
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_recover(OWNER_FLOW));
    run(3);
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(SAF_OVERCURRENT, c.status);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(4));
    state(SAFETY_NORMAL);
    Intervention h[2];
    uint8_t n;
    safety_supervisor_history(h, 2, &n);
    TEST_ASSERT_EQUAL(1, n);
}

static void test_failed_limit_i2c_rolls_back_without_persisting_new_value(void)
{
    current(100);
    run(3);
    safety_supervisor_set_user_limit(500);
    simRemoveI2cDevice(BUS_I2C_INTERNAL, 0x40);
    run(2);
    uint16_t effective;
    uint16_t stored;
    uint16_t length;
    TEST_ASSERT_EQUAL(HAL_NO_ACK, safety_supervisor_limit_state(&effective));
    TEST_ASSERT_EQUAL(300, effective);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_kv_get(0x11, (uint8_t *)&stored, 2, &length));
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, regs, sizeof regs);
    run(5);
    TEST_ASSERT_EQUAL(6240, (regs[14] << 8) | regs[15]);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_set_user_limit(400));
    run(3);
    safety_supervisor_comm_round();
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_limit_state(&effective));
    TEST_ASSERT_EQUAL(400, effective);
}

static void test_shutdown_verifies_every_gate_and_disconnects_matrix(void)
{
    current(100);
    run(3);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_shutdown_begin());
    TEST_ASSERT_EQUAL(HAL_BUSY, safety_supervisor_shutdown_poll());
    run(200);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_shutdown_poll());
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));

    for (unsigned row = 0; row < 16; ++row)
    {
        TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(row));
    }
}

static void test_shutdown_does_not_wait_for_full_caller_queue(void)
{
    current(100);
    run(3);
    HalQueue *q = replies(1);
    HalCompletion occupied = {99, ERR_OK, 0};
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_send(q, &occupied));
    GateRequest request = {2, GATE_REQUEST_MATRIX, 1, {q, 122}};
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&request));
    run(4);
    TEST_ASSERT_EQUAL(1, simGetMatrix(2, 7));
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_shutdown_begin());
    run(200);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_shutdown_poll());
    TEST_ASSERT_EQUAL(0, simGetMatrix(2, 7));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &occupied, 0));
    TEST_ASSERT_EQUAL(99, occupied.operation_id);
}

static void test_shutdown_readback_failure_is_not_confirmed(void)
{
    current(100);
    run(3);
    simOverrideGateReadback(12, GATES_VCC, 1);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_shutdown_begin());
    run(200);
    TEST_ASSERT_EQUAL(HAL_IO, safety_supervisor_shutdown_poll());
}

static void test_quota_commits_at_dispatch_and_releases_only_after_hiz_readback(void)
{
    current(100);
    run(5);
    HalQueue *client;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(8, sizeof(HalCompletion), &client));
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(1200));

    for (unsigned n = 0; n < 10; n++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_allow_change(2, ROW_MODE_POWER));
    }
    uint16_t reserved;
    uint16_t available;
    power_quota_snapshot(&reserved, &available);
    TEST_ASSERT_EQUAL(1200, reserved);
    GateRequest request = {2, GATE_REQUEST_GATES, GATES_VCC, {client, 501}};
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&request));
    /* Another claimant consumes the remainder after enqueue, before dispatch. */
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(300));
    run(5);
    HalCompletion reply;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(client, &reply, 0));
    TEST_ASSERT_EQUAL(501, reply.operation_id);
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, reply.status);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
    TEST_ASSERT_EQUAL(ERR_OK, power_release_quota(300));
    request.done.operation_id = 502;
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&request));
    run(5);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(client, &reply, 0));
    TEST_ASSERT_EQUAL(ERR_OK, reply.status);
    TEST_ASSERT_EQUAL(GATES_VCC, simGetGates(2));
    power_quota_snapshot(&reserved, &available);
    TEST_ASSERT_EQUAL(1500, reserved);

    for (unsigned n = 0; n < 10; n++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_allow_change(2, ROW_MODE_POWER));
    }
    power_quota_snapshot(&reserved, &available);
    TEST_ASSERT_EQUAL(1500, reserved);
    request.value = GATES_HIZ;
    request.done.operation_id = 503;
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_request_gates(&request));
    run(5);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(client, &reply, 0));
    TEST_ASSERT_EQUAL(ERR_OK, reply.status);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));
    power_quota_snapshot(&reserved, &available);
    TEST_ASSERT_EQUAL(1500, reserved);
    GateState readback = GATES_VCC;
    TEST_ASSERT_EQUAL(ERR_OK,
                      safety_supervisor_request_read(2, &readback, (Completion){client, 504}));
    run(5);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(client, &reply, 0));
    TEST_ASSERT_EQUAL(ERR_OK, reply.status);
    TEST_ASSERT_EQUAL(GATES_HIZ, readback);
    power_quota_snapshot(&reserved, &available);
    TEST_ASSERT_EQUAL(1200, reserved);
}

static void test_loader_snapshot_does_not_refresh_or_admit(void)
{
    SafetyLoaderSnapshot before;
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_snapshot(&before));
    TEST_ASSERT_EQUAL(SAFETY_LOADER_UNKNOWN, before.decision);
    current(100);
    run(3);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_snapshot(&before));
    TEST_ASSERT_EQUAL(SAFETY_LOADER_ALLOWED, before.decision);
    SafetyLoaderSnapshot after;
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_snapshot(&after));
    TEST_ASSERT_EQUAL_UINT64(before.epoch, after.epoch);
    TEST_ASSERT_FALSE(after.inFlight);
    simAdvanceUs(POWER_READING_MAX_AGE_US + 1);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_snapshot(&after));
    TEST_ASSERT_EQUAL(SAFETY_LOADER_UNKNOWN, after.decision);
    TEST_ASSERT_EQUAL_UINT64(before.epoch, after.epoch);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, safety_supervisor_loader_admit(before.epoch));
}

static void test_loader_lease_cannot_restart_after_revocation(void)
{
    current(100);
    run(3);
    SafetyLoaderSnapshot admitted;
    safety_supervisor_loader_snapshot(&admitted);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_admit(admitted.epoch));
    SafetyLoaderSnapshot next;
    safety_supervisor_loader_snapshot(&next);
    TEST_ASSERT_TRUE(next.inFlight);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_invalidate());
    safety_supervisor_loader_snapshot(&next);
    TEST_ASSERT_TRUE(next.inFlight);
    TEST_ASSERT_NOT_EQUAL(admitted.epoch, next.epoch);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, safety_supervisor_loader_admit(admitted.epoch));
    TEST_ASSERT_EQUAL(HAL_BUSY, safety_supervisor_loader_admit(next.epoch));
    safety_supervisor_loader_complete(admitted.epoch);
    safety_supervisor_loader_snapshot(&next);
    TEST_ASSERT_FALSE(next.inFlight);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_admit(next.epoch));
    safety_supervisor_loader_complete(admitted.epoch);
    safety_supervisor_loader_snapshot(&next);
    TEST_ASSERT_TRUE(next.inFlight);
    safety_supervisor_loader_complete(next.epoch);
}

static void test_loader_alert_denies_without_waiting_for_safety_round(void)
{
    current(100);
    run(3);
    SafetyLoaderSnapshot before;
    safety_supervisor_loader_snapshot(&before);
    TEST_ASSERT_EQUAL(SAFETY_LOADER_ALLOWED, before.decision);
    simTriggerAlert();
    SafetyLoaderSnapshot after;
    safety_supervisor_loader_snapshot(&after);
    TEST_ASSERT_EQUAL(SAFETY_LOADER_DENIED, after.decision);
    TEST_ASSERT_EQUAL(SAFETY_LOADER_REASON_ALERT, after.reason);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, safety_supervisor_loader_admit(before.epoch));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_loader_snapshot_does_not_refresh_or_admit);
    RUN_TEST(test_loader_lease_cannot_restart_after_revocation);
    RUN_TEST(test_loader_alert_denies_without_waiting_for_safety_round);
    RUN_TEST(test_request_wakes_owner_and_full_wake_queue_preserves_admission);
    RUN_TEST(test_pulse_between_samples_is_not_claimed_detected);
    RUN_TEST(test_sample_gap_breaks_overload_sequence);
    RUN_TEST(test_quota_commits_at_dispatch_and_releases_only_after_hiz_readback);
    RUN_TEST(test_shutdown_verifies_every_gate_and_disconnects_matrix);
    RUN_TEST(test_shutdown_readback_failure_is_not_confirmed);
    RUN_TEST(test_shutdown_does_not_wait_for_full_caller_queue);
    RUN_TEST(test_exact_350ma_warns_on_first_sample_and_trips_on_second);
    RUN_TEST(test_warning_and_short_pulse);
    RUN_TEST(test_sustained_overload_latches_and_disables);
    RUN_TEST(test_user_limit_and_fixed_cap);
    RUN_TEST(test_disconnected_sensor_reports_read_failure_and_informs_safety);
    RUN_TEST(test_stale_data_cannot_trip_or_remain_enabled);
    RUN_TEST(test_repeated_sample_not_continuous_evidence);
    RUN_TEST(test_topic_state_changes);
    RUN_TEST(test_exact_boundaries_and_negative_current);
    RUN_TEST(test_gate_request_copy_and_completion);
    RUN_TEST(test_request_queue_full_and_invalid_requests);
    RUN_TEST(test_queued_request_rechecks_lock);
    RUN_TEST(test_queued_request_rechecks_stale_measurement);
    RUN_TEST(test_tripped_forbids_enable_but_allows_isolation);
    RUN_TEST(test_completion_backpressure_retains_result);
    RUN_TEST(test_inflight_request_reisolates_on_lock);
    RUN_TEST(test_matrix_request_prevents_raw_second_driver);
    RUN_TEST(test_alert_cuts_immediately_then_locks_and_records);
    RUN_TEST(test_lost_alert_notice_is_recovered_by_latched_poll);
    RUN_TEST(test_emergency_isolation_precedes_blocked_normal_reply);
    RUN_TEST(test_alert_registers_and_full_scale_clamp);
    RUN_TEST(test_matrix_isolation_does_not_wait_for_runtime_or_full_caller_queue);
    RUN_TEST(test_software_trip_isolates_active_row_and_reports_overcurrent);
    RUN_TEST(test_recovery_checks_cause_and_needs_physical_confirmation);
    RUN_TEST(test_recovery_limit_flow_override_and_window_expiry);
    RUN_TEST(test_history_wrap_keeps_last_sixteen_in_order);
    RUN_TEST(test_limit_hardware_then_comm_persistence_and_validation);
    RUN_TEST(test_limit_persistence_failure_restores_old_threshold);
    RUN_TEST(test_healthy_recover_refusal_does_not_inhibit_existing_power);
    RUN_TEST(test_old_energizer_and_old_alert_notice_cannot_replay_after_recovery);
    RUN_TEST(test_failed_limit_i2c_rolls_back_without_persisting_new_value);
    return UNITY_END();
}
