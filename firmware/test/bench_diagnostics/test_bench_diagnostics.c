/** Actual diagnostic command bodies; deterministic HAL boundary, not hardware. */
#include <string.h>
#include "unity.h"
#include "bench.h"
#include "hal_pwm_capture.h"
#include "hal_analog.h"
#include "hal_system.h"
#include "hal_led_strip.h"
#include "hal_platform_services.h"
#include "error_codes.h"
static int capToken;
static int irqToken;
static uint64_t now;
static ErrorCode createError;
static ErrorCode admission;
static ErrorCode terminal;
static ErrorCode receiveError;
static ErrorCode notifyError;
static ErrorCode registerError;
static ErrorCode takeError;
static ErrorCode lostError;
static unsigned created;
static unsigned pwmCalls;
static unsigned stopCalls;
static unsigned refCalls;
static unsigned captureCalls;
static unsigned registerCalls;
static unsigned detachCalls;
static unsigned takes;
static uint32_t lastWindow;
static uint32_t lastHz;
static uint16_t lastDuty;
static uint16_t lastMv;
static uint16_t reported;
static uint8_t last_row;
static uint8_t deliver;
static uint8_t wrongId;
static uint8_t owned;
static uint8_t flood;
static Edge *borrowed;
static Completion captureDone;
static HalQueue *notify;

void setUp(void)
{
    now = 0;
    createError = admission = terminal = receiveError = notifyError = registerError = lostError =
        ERR_OK;
    takeError = HAL_EMPTY;
    pwmCalls = stopCalls = refCalls = captureCalls = registerCalls = detachCalls = takes = 0;
    deliver = 1;
    wrongId = flood = 0;
    reported = 200;
    notify = NULL;
    TEST_ASSERT_FALSE(owned);
}

void tearDown(void)
{
    TEST_ASSERT_FALSE(owned);
}

uint64_t hal_time_us(void)
{
    return now;
}

ErrorCode hal_queue_create(uint16_t count, uint16_t size, HalQueue **q)
{
    TEST_ASSERT_EQUAL(sizeof(HalCompletion), size);
    if (createError)
    {
        return createError;
    }
    ++created;
    if (count == 2)
    {
        *q = (HalQueue *)(&capToken);
    }
    else
    {
        *q = (HalQueue *)(&irqToken);
    }
    return ERR_OK;
}

ErrorCode hal_queue_receive(HalQueue *q, void *out, uint32_t wait)
{
    if (receiveError)
    {
        return receiveError;
    }
    if (q == (HalQueue *)&capToken)
    {
        if (owned && deliver)
        {
            *(HalCompletion *)out = (HalCompletion){
                (uint16_t)(captureDone.operation_id + ((wrongId != 0))), terminal, reported};
            if (!wrongId)
            {
                owned = 0;
                borrowed[0] = (Edge){17, 1};
            }
            return ERR_OK;
        }
    }
    else
    {
        TEST_ASSERT_EQUAL_PTR(&irqToken, q);
        if (flood)
        {
            now += 10000000;
            return HAL_TIMEOUT;
        }
    }
    now += wait;
    return HAL_TIMEOUT;
}

ErrorCode hal_pwm_start(PinRef pin, uint32_t hz, uint16_t duty, uint32_t *real)
{
    ++pwmCalls;
    TEST_ASSERT_EQUAL(0, pin.is_signal);
    last_row = pin.id;
    lastHz = hz;
    lastDuty = duty;
    *real = hz;
    return admission;
}

ErrorCode hal_pwm_stop(PinRef pin)
{
    ++stopCalls;
    last_row = pin.id;
    return admission;
}

ErrorCode hal_analog_write(SignalId signal, uint16_t mv)
{
    TEST_ASSERT_EQUAL(SIGNAL_GEN_PWM, signal);
    ++refCalls;
    lastMv = mv;
    return admission;
}

ErrorCode hal_capture_edges(RowId row, uint32_t window, Edge *buffer, uint16_t max, Completion done)
{
    TEST_ASSERT_FALSE(owned);
    ++captureCalls;
    last_row = row;
    lastWindow = window;
    TEST_ASSERT_EQUAL(1024, max);
    if (admission == ERR_OK)
    {
        owned = 1;
        borrowed = buffer;
        captureDone = done;
    }
    return admission;
}

ErrorCode hal_irq_set_notify(HalQueue *q)
{
    if (q)
    {
        if (notifyError)
        {
            return notifyError;
        }
        notify = q;
    }
    else
    {
        ++detachCalls;
        notify = NULL;
    }
    return ERR_OK;
}

ErrorCode hal_interrupt_register(PinRef pin, EdgeKind edge, uint16_t network)
{
    ++registerCalls;
    TEST_ASSERT_EQUAL(0, pin.is_signal);
    TEST_ASSERT_EQUAL(EDGE_BOTH, edge);
    TEST_ASSERT_EQUAL(0x10 + pin.id, network);
    last_row = pin.id;
    return registerError;
}

ErrorCode hal_irq_take(IrqEvent *e)
{
    ++takes;
    if (flood)
    {
        *e = (IrqEvent){.network = 0x12, .value = 1, .timestamp_us = now};
        return ERR_OK;
    }
    return takeError;
}

ErrorCode hal_irq_lost(uint32_t *lost)
{
    *lost = 3;
    return lostError;
}

void esp32s3IrqStats(uint32_t *events, uint32_t *max_us)
{
    *events = 1000;
    *max_us = 4;
}

ErrorCode hal_led_strip_write(const uint8_t colors[16][3], Completion done)
{
    (void)colors;
    (void)done;
    return HAL_IO;
}

ErrorCode hal_cpu_load(uint8_t *load)
{
    *load = 0;
    return ERR_OK;
}

static ErrorCode capture(char *row, char *ms)
{
    char *a[] = {
        "capture",
        row,
        ms,
    };
    return benchCapture(3, a);
}

static ErrorCode irq(char *row)
{
    char *a[] = {
        "irq",
        row,
    };
    return bench_irq(2, a);
}

static void test_invalid_numbers_never_reach_hardware(void)
{
    char *a[] = {
        "pwm",
        "256",
        "1000",
        "500",
    };
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, bench_pwm(4, a));
    a[1] = "0";
    a[3] = "65536";
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, bench_pwm(4, a));
    a[3] = "500x";
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, bench_pwm(4, a));
    a[3] = "500";
    a[2] = "4294967296";
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, bench_pwm(4, a));
    a[2] = "0";
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, bench_pwm(4, a));
    char *b[] = {
        "ref",
        "65536",
    };
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, benchRef(2, b));
    b[1] = "-1";
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, benchRef(2, b));
    b[1] = " 1";
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, benchRef(2, b));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, capture("256", "10"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, capture("0", "4294968"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, capture("0", "0"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, irq("256"));
    TEST_ASSERT_EQUAL(0, pwmCalls + refCalls + captureCalls + registerCalls);
    TEST_ASSERT_EQUAL(0, created);
}

static void test_pwm_reference_boundaries_and_errors(void)
{
    char *a[] = {
        "pwm",
        "15",
        "1000000",
        "1000",
    };
    TEST_ASSERT_EQUAL(ERR_OK, bench_pwm(4, a));
    TEST_ASSERT_EQUAL(15, last_row);
    TEST_ASSERT_EQUAL(1000000, lastHz);
    TEST_ASSERT_EQUAL(1000, lastDuty);
    admission = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, bench_pwm(4, a));
    char *b[] = {
        "pwm_stop",
        "15",
    };
    TEST_ASSERT_EQUAL(HAL_IO, benchPwmStop(2, b));
    b[1] = "16";
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, benchPwmStop(2, b));
    TEST_ASSERT_EQUAL(1, stopCalls);
    char *c[] = {
        "ref",
        "3300",
    };
    TEST_ASSERT_EQUAL(HAL_IO, benchRef(2, c));
    TEST_ASSERT_EQUAL(3300, lastMv);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, bench_pwm(3, a));
}

static void test_capture_setup_admission_and_full_window(void)
{
    createError = SYS_OUT_OF_MEMORY;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, capture("0", "10"));
    createError = ERR_OK;
    admission = HAL_BUSY;
    TEST_ASSERT_EQUAL(HAL_BUSY, capture("0", "10"));
    admission = ERR_OK;
    TEST_ASSERT_EQUAL(ERR_OK, capture("15", "4294967"));
    TEST_ASSERT_EQUAL(4294967000u, lastWindow);
    TEST_ASSERT_EQUAL(15, last_row);
    TEST_ASSERT_EQUAL(1, created);
}

static void test_capture_terminal_errors_and_length(void)
{
    terminal = HAL_TIMEOUT;
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, capture("1", "10"));
    terminal = ERR_OK;
    reported = 1025;
    TEST_ASSERT_EQUAL(HAL_IO, capture("1", "10"));
    reported = 1024;
    TEST_ASSERT_EQUAL(ERR_OK, capture("1", "10"));
}

static void test_capture_timeout_retains_buffer_until_late_notice(void)
{
    deliver = 0;
    TEST_ASSERT_EQUAL(IO_TIMEOUT, capture("1", "10"));
    TEST_ASSERT_EQUAL(1010000, now);
    TEST_ASSERT_TRUE(owned);
    Edge *old = borrowed;
    TEST_ASSERT_EQUAL(HAL_BUSY, capture("2", "10"));
    TEST_ASSERT_EQUAL(1, captureCalls);
    old[1] = (Edge){44, 1};
    deliver = 1;
    TEST_ASSERT_EQUAL(ERR_OK, capture("2", "10"));
    TEST_ASSERT_EQUAL_PTR(old, borrowed);
    TEST_ASSERT_EQUAL(44, old[1].time_us);
    TEST_ASSERT_EQUAL(2, captureCalls);
}

static void test_capture_queue_and_unrelated_notice_do_not_release_owner(void)
{
    receiveError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, capture("1", "10"));
    TEST_ASSERT_TRUE(owned);
    receiveError = ERR_OK;
    wrongId = 1;
    TEST_ASSERT_EQUAL(HAL_IO, capture("1", "10"));
    TEST_ASSERT_EQUAL(1, captureCalls);
    TEST_ASSERT_TRUE(owned);
    wrongId = 0;
    TEST_ASSERT_EQUAL(ERR_OK, capture("1", "10"));
    TEST_ASSERT_EQUAL(2, captureCalls);
}

static void test_irq_setup_failures_and_detach_on_registration_failure(void)
{
    createError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, irq("2"));
    createError = SYS_OUT_OF_MEMORY;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, irq("2"));
    createError = ERR_OK;
    notifyError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, irq("2"));
    TEST_ASSERT_EQUAL(0, registerCalls);
    notifyError = ERR_OK;
    registerError = HAL_BUSY;
    TEST_ASSERT_EQUAL(HAL_BUSY, irq("2"));
    TEST_ASSERT_NULL(notify);
    TEST_ASSERT_EQUAL(1, detachCalls);
}

static void test_irq_normal_errors_and_bounded_ring_drain(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, irq("2"));
    TEST_ASSERT_EQUAL(10000000, now);
    TEST_ASSERT_NULL(notify);
    receiveError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, irq("2"));
    TEST_ASSERT_NULL(notify);
    receiveError = ERR_OK;
    takeError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, irq("2"));
    TEST_ASSERT_NULL(notify);
    takeError = HAL_EMPTY;
    now = 0;
    takes = 0;
    flood = 1;
    TEST_ASSERT_EQUAL(ERR_OK, irq("2"));
    TEST_ASSERT_EQUAL(64, takes);
    TEST_ASSERT_NULL(notify);
}

static void test_irq_statistics_error_is_not_reported_as_success(void)
{
    char *a[] = {"irq_stats"};
    lostError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, benchIrqStats(1, a));
    lostError = ERR_OK;
    TEST_ASSERT_EQUAL(ERR_OK, benchIrqStats(1, a));
}

int main(int argc, char **argv)
{
    (void)argv;
    UNITY_BEGIN();
    if (argc > 1)
    {
        RUN_TEST(test_invalid_numbers_never_reach_hardware);
        RUN_TEST(test_irq_statistics_error_is_not_reported_as_success);
        return UNITY_END();
    }
    RUN_TEST(test_invalid_numbers_never_reach_hardware);
    RUN_TEST(test_pwm_reference_boundaries_and_errors);
    RUN_TEST(test_capture_setup_admission_and_full_window);
    RUN_TEST(test_capture_terminal_errors_and_length);
    RUN_TEST(test_capture_timeout_retains_buffer_until_late_notice);
    RUN_TEST(test_capture_queue_and_unrelated_notice_do_not_release_owner);
    RUN_TEST(test_irq_setup_failures_and_detach_on_registration_failure);
    RUN_TEST(test_irq_normal_errors_and_bounded_ring_drain);
    RUN_TEST(test_irq_statistics_error_is_not_reported_as_success);
    return UNITY_END();
}
