/** Actual backend, not a physical USB/timing proof. No source copy of filter. */
#include <setjmp.h>
#include <string.h>
#include "unity.h"
#ifndef USB_HAL_SOURCE
#define USB_HAL_SOURCE "../../platform/esp32s3/hal_comm_esp32s3.c"
#endif
#include USB_HAL_SOURCE

static struct
{
    uint64_t time;
    int present;
    int n;
    int full;
} steps[16];

static unsigned count;
static unsigned stepIndex;
static unsigned current;
static unsigned events;
static unsigned attempts;
static unsigned installs;
static unsigned uninstalls;
static int installError;
static int taskError;
static int writeResult;
static int queueToken;
static TaskFunction_t driver;
static UsbEvent recorded[32];
static uint64_t eventTimes[32];
static jmp_buf stopped;

void setUp(void)
{
    atomic_store(&usb_queue, NULL);
    usb_ready = 0;
    memset(steps, 0, sizeof steps);
    memset(recorded, 0, sizeof recorded);
    count = stepIndex = current = events = attempts = installs = uninstalls = 0;
    installError = taskError = writeResult = 0;
    driver = NULL;
}

void tearDown(void)
{
}

esp_err_t usb_serial_jtag_driver_install(const usb_serial_jtag_driver_config_t *cfg)
{
    TEST_ASSERT_EQUAL(4096, cfg->tx_buffer_size);
    TEST_ASSERT_EQUAL(4096, cfg->rx_buffer_size);
    ++installs;
    return installError;
}

esp_err_t usb_serial_jtag_driver_uninstall(void)
{
    ++uninstalls;
    return ESP_OK;
}

BaseType_t xTaskCreatePinnedToCore(TaskFunction_t fn, const char *name, uint32_t stack, void *arg,
                                   UBaseType_t priority, TaskHandle_t *out, BaseType_t core)
{
    TEST_ASSERT_EQUAL_STRING("usb", name);
    TEST_ASSERT_EQUAL(4096, stack);
    TEST_ASSERT_EQUAL(3, priority);
    TEST_ASSERT_EQUAL(0, core);
    TEST_ASSERT_NULL(arg);
    TEST_ASSERT_NULL(out);
    if (taskError)
    {
        return 0;
    }
    driver = fn;
    return pdPASS;
}

int usb_serial_jtag_read_bytes(void *buf, uint32_t max, TickType_t ticks)
{
    TEST_ASSERT_EQUAL(64, max);
    TEST_ASSERT_EQUAL(10, ticks);
    if (stepIndex == count)
    {
        longjmp(stopped, 1);
    }
    current = stepIndex++;
    memset(buf, 0x5a, max);
    return steps[current].n;
}

bool usb_serial_jtag_is_connected(void)
{
    return steps[current].present != 0;
}

int usb_serial_jtag_write_bytes(const void *p, size_t n, TickType_t ticks)
{
    TEST_ASSERT_EQUAL(0, ticks);
    TEST_ASSERT_TRUE(p != NULL || n == 0);
    return writeResult;
}

uint64_t hal_time_us(void)
{
    return steps[current].time;
}

ErrorCode hal_queue_send(HalQueue *q, const void *p)
{
    TEST_ASSERT_EQUAL_PTR(&queueToken, q);
    ++attempts;
    if (steps[current].full)
    {
        return HAL_QUEUE_FULL;
    }
    TEST_ASSERT_LESS_THAN(32, events);
    eventTimes[events] = steps[current].time;
    recorded[events++] = *(const UsbEvent *)p;
    return ERR_OK;
}

static void add(uint64_t time, int present, int n, int full)
{
    TEST_ASSERT_LESS_THAN(16, count);
    steps[count].time = time;
    steps[count].present = present;
    steps[count].n = n;
    steps[count++].full = full;
}

static void run(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_usb_set_receiver((HalQueue *)&queueToken));
    TEST_ASSERT_NOT_NULL(driver);
    if (!setjmp(stopped))
    {
        driver(NULL);
    }
}

static void kind(unsigned at, unsigned wanted)
{
    TEST_ASSERT_LESS_THAN(events, at);
    TEST_ASSERT_EQUAL(wanted, recorded[at].kind);
}

static void test_initial_disconnected_and_single_connect(void)
{
    add(0, 0, 0, 0);
    add(50000, 0, 0, 0);
    add(50001, 1, 0, 0);
    add(60000, 1, 0, 0);
    run();
    TEST_ASSERT_EQUAL(1, events);
    kind(0, USB_CONNECTED);
}

static void test_short_absence_and_positive_cancellation(void)
{
    add(0, 1, 0, 0);
    add(1, 0, 0, 0);
    add(30000, 0, 0, 0);
    add(30001, 1, 0, 0);
    add(40000, 0, 0, 0);
    add(69999, 0, 0, 0);
    add(70000, 0, 0, 0);
    run();
    TEST_ASSERT_EQUAL(2, events);
    kind(1, USB_DISCONNECTED);
}

static void test_elapsed_time_not_poll_count(void)
{
    add(0, 1, 0, 0);

    for (unsigned i = 0; i < 10; ++i)
    {
        add(1, 0, 0, 0);
    }
    add(30000, 0, 0, 0);
    run();
    TEST_ASSERT_EQUAL(1, events);
}

static void test_boundary_once_and_reconnect(void)
{
    add(0, 1, 0, 0);
    add(0, 0, 0, 0);
    add(29999, 0, 0, 0);
    add(30000, 0, 0, 0);
    add(60000, 0, 0, 0);
    add(60001, 1, 0, 0);
    add(70000, 1, 0, 0);
    run();
    TEST_ASSERT_EQUAL(3, events);
    kind(0, USB_CONNECTED);
    kind(1, USB_DISCONNECTED);
    TEST_ASSERT_EQUAL_UINT64(30000, eventTimes[1]);
    kind(2, USB_CONNECTED);
}

static void test_data_does_not_cancel_absence_and_order_is_preserved(void)
{
    add(0, 1, 0, 0);
    add(1, 0, 2, 0);
    add(30001, 0, 3, 0);
    run();
    TEST_ASSERT_EQUAL(4, events);
    kind(1, USB_DATA);
    TEST_ASSERT_EQUAL(2, recorded[1].len);
    TEST_ASSERT_EQUAL_HEX8(0x5a, recorded[1].data[0]);
    kind(2, USB_DATA);
    kind(3, USB_DISCONNECTED);
}

static void test_counter_wrap(void)
{
    add(UINT64_MAX - 10001, 1, 0, 0);
    add(UINT64_MAX - 10000, 0, 0, 0);
    add(19998, 0, 0, 0);
    add(19999, 0, 0, 0);
    run();
    TEST_ASSERT_EQUAL(2, events);
    kind(1, USB_DISCONNECTED);
    TEST_ASSERT_EQUAL_UINT64(19999, eventTimes[1]);
}

static void test_queue_full_preserves_nonblocking_drop_contract(void)
{
    add(0, 1, 0, 0);
    add(1, 0, 0, 0);
    add(30001, 0, 2, 1);
    add(50000, 0, 0, 0);
    add(60000, 1, 0, 0);
    run();
    TEST_ASSERT_EQUAL(4, attempts);
    TEST_ASSERT_EQUAL(2, events);
    kind(1, USB_CONNECTED);
}

static void test_no_receiver_does_not_write_queue(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_usb_set_receiver(NULL));
    add(0, 1, 5, 0);
    add(1, 0, 0, 0);
    add(30001, 0, 0, 0);
    if (!setjmp(stopped))
    {
        driver(NULL);
    }
    TEST_ASSERT_EQUAL(0, attempts);
}

static void test_start_failures_and_single_install(void)
{
    installError = 1;
    TEST_ASSERT_EQUAL(HAL_IO, hal_usb_set_receiver((HalQueue *)&queueToken));
    TEST_ASSERT_NULL(atomic_load(&usb_queue));
    installError = 0;
    taskError = 1;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, hal_usb_set_receiver((HalQueue *)&queueToken));
    TEST_ASSERT_EQUAL(1, uninstalls);
    taskError = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_usb_set_receiver((HalQueue *)&queueToken));
    TEST_ASSERT_EQUAL(3, installs);
    TEST_ASSERT_EQUAL(ERR_OK, hal_usb_set_receiver(NULL));
    TEST_ASSERT_EQUAL(3, installs);
}

static void test_send_remains_nonblocking_and_partial(void)
{
    uint16_t accepted = 9;
    uint8_t b[4] = {0};
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_usb_send(NULL, 1, &accepted));
    writeResult = 2;
    TEST_ASSERT_EQUAL(ERR_OK, hal_usb_send(b, 4, &accepted));
    TEST_ASSERT_EQUAL(2, accepted);
    writeResult = -1;
    TEST_ASSERT_EQUAL(ERR_OK, hal_usb_send(b, 4, &accepted));
    TEST_ASSERT_EQUAL(0, accepted);
    TEST_ASSERT_EQUAL(1, installs);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_initial_disconnected_and_single_connect);
    RUN_TEST(test_short_absence_and_positive_cancellation);
    RUN_TEST(test_elapsed_time_not_poll_count);
    RUN_TEST(test_boundary_once_and_reconnect);
    RUN_TEST(test_data_does_not_cancel_absence_and_order_is_preserved);
    RUN_TEST(test_counter_wrap);
    RUN_TEST(test_queue_full_preserves_nonblocking_drop_contract);
    RUN_TEST(test_no_receiver_does_not_write_queue);
    RUN_TEST(test_start_failures_and_single_install);
    RUN_TEST(test_send_remains_nonblocking_and_partial);
    return UNITY_END();
}
