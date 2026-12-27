#include <setjmp.h>
#include <string.h>
#include "usb_sdk.h"
#include "unity.h"
#include "hal_comm.h"
#include "hal_platform_services.h"
#include "error_codes.h"
static unsigned installs;
static unsigned uninstalls;
static unsigned step;
static unsigned events;
static uint8_t taskFail;
static uint8_t detachOnRead;
static int accepted;
static esp_err_t installResult;
static TaskFunction_t reader;
static jmp_buf escaped;
static UsbEvent received[4];
static int queueToken;

void setUp(void)
{
    step = events = 0;
    taskFail = detachOnRead = 0;
    accepted = 0;
    installResult = ESP_OK;
}

void tearDown(void)
{
}

esp_err_t usb_serial_jtag_driver_install(usb_serial_jtag_driver_config_t *cfg)
{
    TEST_ASSERT_EQUAL(4096, cfg->rx_buffer_size);
    TEST_ASSERT_EQUAL(4096, cfg->tx_buffer_size);
    ++installs;
    return installResult;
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
    (void)arg;
    (void)out;
    if (taskFail)
    {
        return 0;
    }
    reader = fn;
    return pdPASS;
}

int usb_serial_jtag_read_bytes(void *out, uint32_t max, TickType_t wait)
{
    TEST_ASSERT_EQUAL(64, max);
    TEST_ASSERT_EQUAL(10, wait);
    if (step == 4)
    {
        longjmp(escaped, 1);
    }
    ++step;
    if (step == 1)
    {
        memset(out, 0xA5, 64);
        if (detachOnRead)
        {
            TEST_ASSERT_EQUAL(ERR_OK, hal_usb_set_receiver(NULL));
        }
        return 64;
    }
    return 0;
}

bool usb_serial_jtag_is_connected(void)
{
    return step == 1 || step == 4;
}

int usb_serial_jtag_write_bytes(const void *src, size_t len, TickType_t wait)
{
    TEST_ASSERT_NOT_NULL(src);
    TEST_ASSERT_EQUAL(4, len);
    TEST_ASSERT_EQUAL(0, wait);
    return accepted;
}

ErrorCode hal_queue_send(HalQueue *q, const void *event)
{
    TEST_ASSERT_EQUAL_PTR(&queueToken, q);
    TEST_ASSERT_LESS_THAN(4, events);
    received[events++] = *(const UsbEvent *)event;
    return ERR_OK;
}

/* Approved30ms absence: steps2/3 are false at10ms/40ms. */
uint64_t hal_time_us(void)
{
    if (step == 1)
    {
        return 0;
    }
    else
    {
        if (step == 2)
        {
            return 10000;
        }
        else
        {
            if (step == 3)
            {
                return 40000;
            }
            else
            {
                return 50000;
            }
        }
    }
}

static void runReader(void)
{
    TEST_ASSERT_NOT_NULL(reader);
    if (!setjmp(escaped))
    {
        reader(NULL);
    }
}

static void test_driver_and_task_failures_retry_with_cleanup(void)
{
    installResult = ESP_FAIL;
    TEST_ASSERT_EQUAL(HAL_IO, hal_usb_set_receiver((HalQueue *)&queueToken));
    TEST_ASSERT_EQUAL(0, uninstalls);
    installResult = ESP_OK;
    taskFail = 1;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, hal_usb_set_receiver((HalQueue *)&queueToken));
    TEST_ASSERT_EQUAL(1, uninstalls);
    taskFail = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_usb_set_receiver((HalQueue *)&queueToken));
    TEST_ASSERT_EQUAL(3, installs);
    runReader();
    TEST_ASSERT_EQUAL(4, events);
    TEST_ASSERT_EQUAL(USB_DATA, received[0].kind);
    TEST_ASSERT_EQUAL(64, received[0].len);
    TEST_ASSERT_EQUAL(USB_CONNECTED, received[1].kind);
    TEST_ASSERT_EQUAL(USB_DISCONNECTED, received[2].kind);
    TEST_ASSERT_EQUAL(USB_CONNECTED, received[3].kind);
}

static void test_partial_and_zero_writes_keep_exact_acceptance(void)
{
    uint8_t data[4] = {1};
    uint16_t out = 99;
    accepted = 2;
    TEST_ASSERT_EQUAL(ERR_OK, hal_usb_send(data, 4, &out));
    TEST_ASSERT_EQUAL(2, out);
    accepted = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_usb_send(data, 4, &out));
    TEST_ASSERT_EQUAL(0, out);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_usb_send(NULL, 4, &out));
    TEST_ASSERT_EQUAL(3, installs);
}

static void test_detached_receiver_has_no_further_delivery(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_usb_set_receiver((HalQueue *)&queueToken));
    detachOnRead = 1;
    runReader();
    TEST_ASSERT_EQUAL(0, events);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_driver_and_task_failures_retry_with_cleanup);
    RUN_TEST(test_partial_and_zero_writes_keep_exact_acceptance);
    RUN_TEST(test_detached_receiver_has_no_further_delivery);
    return UNITY_END();
}
