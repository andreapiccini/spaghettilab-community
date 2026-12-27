#include "row_adc.h"
#include <math.h>
#include <string.h>
#include "unity.h"
#include "generator.h"
#include "row_manager.h"
#include "meter.h"
#include "hal_analog.h"
#include "hal_pwm_capture.h"
#include "hal_system.h"
#include "hal_rows.h"
#include "hal_platform_services.h"
#include "error_codes.h"
#include "diagnostics.h"
#include "health_supervisor.h"
static float adcGain;
static unsigned gainReads;

ErrorCode row_adc_snapshot(float *gain)
{
    gainReads++;
    *gain = adcGain;
    return ERR_OK;
}

static RowStatus rows[16];
static uint16_t voltage[16];
static uint16_t output;
static uint16_t limit;
static uint64_t now;
static unsigned reads;
static ErrorCode readError;
static ErrorCode writeError;
static ErrorCode offError;
static ErrorCode reserveError;
static uint8_t reserved;
static uint8_t inhibited;
static uint8_t queue_full;
static uint8_t pwmOn;
static uint32_t pwmHz;
static uint16_t pwmDuty;
static ErrorCode pwmStartError;
static ErrorCode pwmStopError;
static HalCompletion notice;
static unsigned notices;
static unsigned restarts;
static ErrorCode restartCause;
static PartId restartPart;
static MatrixPresence matrix_presence;

ErrorCode hal_matrix_presence(MatrixPresence *presence)
{
    *presence = matrix_presence;
    return ERR_OK;
}

ErrorCode health_supervisor_force_restart(ErrorCode cause, PartId part)
{
    restarts++;
    restartCause = cause;
    restartPart = part;
    return cause;
}

void diagnostics_log(LogLevel level, uint8_t source, uint16_t message, int32_t a, int32_t b)
{
    (void)level;
    (void)source;
    (void)message;
    (void)a;
    (void)b;
}

ErrorCode hal_pwm_start(PinRef pin, uint32_t hz, uint16_t duty, uint32_t *actual)
{
    TEST_ASSERT_EQUAL(0, pin.is_signal);
    TEST_ASSERT_EQUAL(4, pin.id);
    pwmOn = 1;
    pwmHz = hz;
    pwmDuty = duty;
    if (hz > 1)
    {
        *actual = hz - 1;
    }
    else
    {
        *actual = hz;
    }
    return pwmStartError;
}

ErrorCode hal_pwm_stop(PinRef pin)
{
    TEST_ASSERT_EQUAL(0, pin.is_signal);
    TEST_ASSERT_EQUAL(4, pin.id);
    if (pwmStopError)
    {
        return pwmStopError;
    }
    pwmOn = 0;
    return ERR_OK;
}

uint64_t hal_time_us(void)
{
    return now;
}

void row_manager_note_voltage(RowId row, float value)
{
    (void)row;
    (void)value;
}

ErrorCode row_manager_row_state(RowId row, RowStatus *s)
{
    *s = rows[row];
    return ERR_OK;
}

ErrorCode hal_analog_read(RowId row, uint16_t *mv)
{
    ++reads;
    *mv = voltage[row];
    return readError;
}

ErrorCode hal_analog_write(SignalId signal, uint16_t mv)
{
    (void)signal;
    if (!mv && offError)
    {
        return offError;
    }
    output = mv;
    if (mv)
    {
        return writeError;
    }
    else
    {
        return ERR_OK;
    }
}

ErrorCode hal_board_limits(uint16_t *fixed, uint16_t *matrix)
{
    *fixed = 1700;
    *matrix = limit;
    return ERR_OK;
}

ErrorCode hal_safety_output_state(uint8_t *state)
{
    *state = inhibited;
    return ERR_OK;
}

ErrorCode meter_reserve(uint8_t pt, MeterResource r)
{
    (void)pt;
    (void)r;
    if (reserveError)
    {
        return reserveError;
    }
    reserved = 1;
    return ERR_OK;
}

ErrorCode meter_release(uint8_t pt, MeterResource r)
{
    (void)pt;
    (void)r;
    TEST_ASSERT_EQUAL(1, reserved);
    reserved = 0;
    return ERR_OK;
}

ErrorCode hal_queue_send(HalQueue *q, const void *item)
{
    (void)q;
    if (queue_full)
    {
        return HAL_QUEUE_FULL;
    }
    notice = *(const HalCompletion *)item;
    ++notices;
    return ERR_OK;
}

void setUp(void)
{
    adcGain = 1;
    gainReads = 0;
    matrix_presence = MATRIX_PRESENT;
    memset(rows, 0, sizeof rows);
    memset(voltage, 0, sizeof voltage);
    rows[4] = (RowStatus){.mode = ROW_MODE_NET, .state = ROW_STATE_CONNECTED, .net = 1};
    voltage[4] = 1000;
    output = reads = reserved = inhibited = queue_full = notices = now = 0;
    limit = 15;
    readError = writeError = offError = reserveError = ERR_OK;
    pwmOn = pwmHz = pwmDuty = 0;
    pwmStartError = pwmStopError = ERR_OK;
    restarts = 0;
    restartCause = ERR_OK;
    restartPart = PART_COUNT;
    generator_init();
    generator_bind_queue((HalQueue *)1);
}

void tearDown(void)
{
    TEST_ASSERT_EQUAL(0, reserved);
}

static void begin(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, generator_reference_begin(0, 4, 1.0f, 17));
}

static void result(ErrorCode err, float expected)
{
    uint32_t values[2];
    TEST_ASSERT_EQUAL(1, generator_take_result(17, values));
    TEST_ASSERT_EQUAL(err, values[1]);
    float volts;
    memcpy(&volts, values, 4);
    TEST_ASSERT_FLOAT_WITHIN(.0001f, expected, volts);
    TEST_ASSERT_EQUAL(0, generator_take_result(17, values));
}

static void test_settles_without_blocking_and_returns_measured_voltage(void)
{
    voltage[4] = 970;
    begin();
    TEST_ASSERT_EQUAL(1000, output);
    TEST_ASSERT_EQUAL(0, reads);
    now = 4999;
    generator_round();
    TEST_ASSERT_EQUAL(0, reads);
    TEST_ASSERT_EQUAL(0, notices);
    now = 5000;
    generator_round();
    TEST_ASSERT_EQUAL(8, reads);
    TEST_ASSERT_EQUAL(17, notice.operation_id);
    result(ERR_OK, .970f);
    now = 14999;
    generator_round();
    TEST_ASSERT_EQUAL(8, reads);
    now = 15000;
    generator_round();
    TEST_ASSERT_EQUAL(16, reads);
    generator_cancel_pt(0);
    TEST_ASSERT_EQUAL(0, output);
    TEST_ASSERT_EQUAL(ERR_OK, generator_quiescent());
}

static void test_all_net_loads_and_backfeed_are_checked(void)
{
    rows[8] = rows[4];
    voltage[8] = 3000;
    begin();
    now = 5000;
    generator_round();
    TEST_ASSERT_EQUAL(0, output);
    result(MEAS_CURRENT_LIMIT, 0);
    TEST_ASSERT_EQUAL(ERR_OK, generator_quiescent());
}

static void test_overload_after_success_stops_output(void)
{
    begin();
    now = 5000;
    generator_round();
    result(ERR_OK, 1);
    voltage[4] = 3000;
    now = 15000;
    generator_round();
    TEST_ASSERT_EQUAL(0, output);
    TEST_ASSERT_EQUAL(ERR_OK, generator_quiescent());
}

static void test_invalid_configuration_never_drives(void)
{
    TEST_ASSERT_EQUAL(MEAS_OUT_OF_RANGE, generator_reference_begin(0, 4, NAN, 17));
    TEST_ASSERT_EQUAL(MEAS_OUT_OF_RANGE, generator_reference_begin(0, 4, 3.4f, 17));
    rows[4].mode = ROW_MODE_INPUT;
    TEST_ASSERT_EQUAL(MEAS_ROW_NOT_READY, generator_reference_begin(0, 4, 1, 17));
    TEST_ASSERT_EQUAL(0, output);
}

static void test_busy_owner_and_queue_pressure_lifetime(void)
{
    begin();
    TEST_ASSERT_EQUAL(MEAS_BUSY, generator_reference_begin(1, 4, 1, 18));
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, generator_stop_for(1, 4));
    queue_full = 1;
    now = 5000;
    generator_round();
    TEST_ASSERT_EQUAL(0, notices);
    generator_cancel_pt(0);
    TEST_ASSERT_EQUAL(0, output);
    TEST_ASSERT_EQUAL(HAL_BUSY, generator_quiescent());
    queue_full = 0;
    generator_round();
    TEST_ASSERT_EQUAL(1, notices);
    result(IO_TIMEOUT, 0);
    TEST_ASSERT_EQUAL(ERR_OK, generator_quiescent());
}

static void test_read_failure_or_adc_busy_fails_closed(void)
{
    begin();
    readError = HAL_IO;
    now = 5000;
    generator_round();
    result(HAL_IO, 0);
    TEST_ASSERT_EQUAL(0, output);
    begin();
    readError = HAL_BUSY;
    now += 5000;
    generator_round();
    result(HAL_BUSY, 0);
    TEST_ASSERT_EQUAL(0, output);
    readError = ERR_OK;
    begin();
    reserveError = MEAS_BUSY;
    now += 5000;
    generator_round();
    result(MEAS_BUSY, 0);
    TEST_ASSERT_EQUAL(0, output);
}

static void test_shutdown_failure_prevents_reuse_and_retries(void)
{
    begin();
    offError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, generator_stop(4));
    TEST_ASSERT_EQUAL(1000, output);
    generator_round();
    TEST_ASSERT_EQUAL(0, notices);
    TEST_ASSERT_EQUAL(HAL_BUSY, generator_quiescent());
    offError = ERR_OK;
    generator_round();
    TEST_ASSERT_EQUAL(0, output);
    result(IO_TIMEOUT, 0);
    TEST_ASSERT_EQUAL(ERR_OK, generator_quiescent());
}

static void test_permanent_busy_shutdown_trips_once_at_first_500ms_deadline(void)
{
    begin();
    offError = HAL_BUSY;
    TEST_ASSERT_EQUAL(HAL_BUSY, generator_stop(4));
    now = 499999;
    TEST_ASSERT_EQUAL(HAL_BUSY, generator_stop(4));
    generator_round();
    TEST_ASSERT_EQUAL(0, restarts);
    TEST_ASSERT_EQUAL(1000, output);
    TEST_ASSERT_EQUAL(MEAS_BUSY, generator_reference_begin(0, 4, 1, 18));
    now = 500000;
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, generator_round());
    TEST_ASSERT_EQUAL(1, restarts);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, restartCause);
    TEST_ASSERT_EQUAL(PART_RUNTIME, restartPart);
    TEST_ASSERT_EQUAL(0, notices);
    /* A returning restart API must not reopen an unconfirmed output. */
    offError = ERR_OK;
    now += 1000000;
    generator_round();
    generator_stop(4);
    TEST_ASSERT_EQUAL(1, restarts);
    TEST_ASSERT_EQUAL(HAL_BUSY, generator_quiescent());
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, generator_reference_begin(0, 4, 1, 18));
    uint32_t values[2];
    TEST_ASSERT_FALSE(generator_take_result(17, values));
}

static void test_shutdown_recovery_just_before_deadline_avoids_restart(void)
{
    now = UINT64_C(0x100000000) - 200000;
    begin();
    offError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, generator_stop(4));
    now += 499999;
    offError = ERR_OK;
    generator_round();
    TEST_ASSERT_EQUAL(0, restarts);
    TEST_ASSERT_EQUAL(0, output);
    result(IO_TIMEOUT, 0);
    TEST_ASSERT_EQUAL(ERR_OK, generator_quiescent());
}

static void test_failed_square_start_busy_cleanup_is_bounded_across_clock32_wrap(void)
{
    now = UINT64_C(0x100000000) - 100000;
    rows[4].mode = ROW_MODE_OUTPUT;
    pwmStartError = HAL_IO;
    pwmStopError = HAL_BUSY;
    float actual;
    TEST_ASSERT_EQUAL(HAL_IO, generator_square_wave(0, 4, 10000, 30, &actual));
    now += 499999;
    generator_cancel_pt(0);
    generator_round();
    TEST_ASSERT_EQUAL(0, restarts);
    now++;
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, generator_round());
    TEST_ASSERT_EQUAL(1, restarts);
    TEST_ASSERT_EQUAL(PART_RUNTIME, restartPart);
    TEST_ASSERT_EQUAL(1, pwmOn);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, generator_square_wave(0, 4, 10000, 30, &actual));
}

static void test_factory_gain_changes_readback_and_shared_matrix_load_limit(void)
{
    adcGain = .9f;
    begin();
    now = 5000;
    generator_round();
    result(ERR_OK, .9f);
    TEST_ASSERT_EQUAL(1, gainReads);
    generator_cancel_pt(0);
    adcGain = 1.1f;
    voltage[4] = 1200;
    TEST_ASSERT_EQUAL(ERR_OK, generator_reference_begin(0, 4, 0, 17));
    now += 5000;
    generator_round();
    result(MEAS_CURRENT_LIMIT, 0);
    TEST_ASSERT_EQUAL(0, output);
    TEST_ASSERT_EQUAL(ERR_OK, generator_quiescent());
}

static void test_row_loss_and_safety_inhibit_stop(void)
{
    begin();
    rows[4].state = ROW_STATE_CHANGING;
    generator_round();
    result(MEAS_ROW_NOT_READY, 0);
    TEST_ASSERT_EQUAL(0, output);
    rows[4].state = ROW_STATE_CONNECTED;
    begin();
    inhibited = 1;
    now = 5000;
    generator_round();
    result(SAF_OVERCURRENT, 0);
    TEST_ASSERT_EQUAL(0, output);
}

static void test_failed_start_write_also_requires_confirmed_zero(void)
{
    writeError = HAL_IO;
    offError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, generator_reference_begin(0, 4, 1, 17));
    TEST_ASSERT_EQUAL(HAL_BUSY, generator_quiescent());
    offError = ERR_OK;
    generator_round();
    TEST_ASSERT_EQUAL(0, output);
    TEST_ASSERT_EQUAL(ERR_OK, generator_quiescent());
    TEST_ASSERT_EQUAL(0, notices);
}

static void test_exact_matrix_current_limit_and_adc_range(void)
{
    voltage[4] = 755;
    TEST_ASSERT_EQUAL(ERR_OK, generator_reference_begin(0, 4, 2, 17));
    now = 5000;
    generator_round();
    result(ERR_OK, .755f);
    voltage[4] = 754;
    now = 15000;
    generator_round();
    TEST_ASSERT_EQUAL(0, output);
    voltage[4] = 3200;
    TEST_ASSERT_EQUAL(ERR_OK, generator_reference_begin(0, 4, 3.3f, 17));
    now += 5000;
    generator_round();
    result(MEAS_OUT_OF_RANGE, 0);
    TEST_ASSERT_EQUAL(0, output);
}

static void test_square_direct_output_actual_frequency_and_stop(void)
{
    rows[4].mode = ROW_MODE_OUTPUT;
    float actual = 0;
    TEST_ASSERT_EQUAL(ERR_OK, generator_square_wave(0, 4, 10000, 30, &actual));
    TEST_ASSERT_EQUAL(10000, pwmHz);
    TEST_ASSERT_EQUAL(300, pwmDuty);
    TEST_ASSERT_EQUAL(1, pwmOn);
    TEST_ASSERT_FLOAT_WITHIN(.01f, 9999, actual);
    TEST_ASSERT_EQUAL(0, output);
    TEST_ASSERT_EQUAL(0, reads);
    TEST_ASSERT_EQUAL(MEAS_BUSY, generator_reference_begin(1, 4, 1, 17));
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, generator_stop_for(1, 4));
    TEST_ASSERT_EQUAL(ERR_OK, generator_stop_for(0, 4));
    TEST_ASSERT_EQUAL(0, pwmOn);
    TEST_ASSERT_EQUAL(ERR_OK, generator_quiescent());
}

static void test_square_limits_modes_and_output_unchanged_on_failure(void)
{
    float actual = 123;
    TEST_ASSERT_EQUAL(MEAS_ROW_NOT_READY, generator_square_wave(0, 4, 10000, 30, &actual));
    rows[4].mode = ROW_MODE_OUTPUT;
    TEST_ASSERT_EQUAL(MEAS_OUT_OF_RANGE, generator_square_wave(0, 4, 5000000, 30, &actual));
    TEST_ASSERT_EQUAL(MEAS_OUT_OF_RANGE, generator_square_wave(0, 4, NAN, 30, &actual));
    TEST_ASSERT_EQUAL(MEAS_OUT_OF_RANGE, generator_square_wave(0, 4, 10000, 101, &actual));
    TEST_ASSERT_EQUAL(MEAS_OUT_OF_RANGE, generator_square_wave(0, 4, .5f, 30, &actual));
    TEST_ASSERT_FLOAT_WITHIN(.01f, 123, actual);
    TEST_ASSERT_EQUAL(0, pwmOn);
}

static void test_square_failed_start_and_stop_retain_ownership(void)
{
    rows[4].mode = ROW_MODE_OUTPUT;
    float actual;
    pwmStartError = HAL_IO;
    pwmStopError = HAL_BUSY;
    TEST_ASSERT_EQUAL(HAL_IO, generator_square_wave(0, 4, 10000, 30, &actual));
    TEST_ASSERT_EQUAL(HAL_BUSY, generator_quiescent());
    pwmStopError = ERR_OK;
    generator_round();
    TEST_ASSERT_EQUAL(0, pwmOn);
    TEST_ASSERT_EQUAL(ERR_OK, generator_quiescent());
}

static void test_square_row_loss_inhibit_and_boundary_duties(void)
{
    rows[4].mode = ROW_MODE_OUTPUT;
    float actual;
    TEST_ASSERT_EQUAL(ERR_OK, generator_square_wave(0, 4, 1000000, 100, &actual));
    TEST_ASSERT_EQUAL(1000, pwmDuty);
    rows[4].state = ROW_STATE_CHANGING;
    generator_round();
    TEST_ASSERT_EQUAL(0, pwmOn);
    rows[4].state = ROW_STATE_CONNECTED;
    TEST_ASSERT_EQUAL(ERR_OK, generator_square_wave(0, 4, 1, 0, &actual));
    TEST_ASSERT_EQUAL(0, pwmDuty);
    inhibited = 1;
    generator_round();
    TEST_ASSERT_EQUAL(0, pwmOn);
}

static void test_reference_absent_or_unknown_never_drives_but_direct_pwm_survives(void)
{
    matrix_presence = MATRIX_ABSENT;
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, generator_reference_begin(0, 4, 1.0f, 17));
    TEST_ASSERT_EQUAL(0, output);
    TEST_ASSERT_EQUAL(0, reads);
    matrix_presence = MATRIX_UNKNOWN;
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, generator_reference_begin(0, 4, 1.0f, 17));
    TEST_ASSERT_EQUAL(0, output);
    matrix_presence = MATRIX_ABSENT;
    rows[4] = (RowStatus){.mode = ROW_MODE_OUTPUT, .state = ROW_STATE_CONNECTED};
    float actual = 0;
    TEST_ASSERT_EQUAL(ERR_OK, generator_square_wave(0, 4, 1000, 50, &actual));
    TEST_ASSERT_EQUAL(999.0f, actual);
    TEST_ASSERT_TRUE(pwmOn);
    TEST_ASSERT_EQUAL(ERR_OK, generator_stop(4));
    TEST_ASSERT_FALSE(pwmOn);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_factory_gain_changes_readback_and_shared_matrix_load_limit);
    RUN_TEST(test_square_direct_output_actual_frequency_and_stop);
    RUN_TEST(test_square_limits_modes_and_output_unchanged_on_failure);
    RUN_TEST(test_square_failed_start_and_stop_retain_ownership);
    RUN_TEST(test_square_row_loss_inhibit_and_boundary_duties);
    RUN_TEST(test_exact_matrix_current_limit_and_adc_range);
    RUN_TEST(test_settles_without_blocking_and_returns_measured_voltage);
    RUN_TEST(test_all_net_loads_and_backfeed_are_checked);
    RUN_TEST(test_overload_after_success_stops_output);
    RUN_TEST(test_invalid_configuration_never_drives);
    RUN_TEST(test_busy_owner_and_queue_pressure_lifetime);
    RUN_TEST(test_read_failure_or_adc_busy_fails_closed);
    RUN_TEST(test_shutdown_failure_prevents_reuse_and_retries);
    RUN_TEST(test_permanent_busy_shutdown_trips_once_at_first_500ms_deadline);
    RUN_TEST(test_shutdown_recovery_just_before_deadline_avoids_restart);
    RUN_TEST(test_failed_square_start_busy_cleanup_is_bounded_across_clock32_wrap);
    RUN_TEST(test_row_loss_and_safety_inhibit_stop);
    RUN_TEST(test_failed_start_write_also_requires_confirmed_zero);
    RUN_TEST(test_reference_absent_or_unknown_never_drives_but_direct_pwm_survives);
    return UNITY_END();
}
