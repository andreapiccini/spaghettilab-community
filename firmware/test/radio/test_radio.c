/** Common stream core against real SIM HAL locks/memory, both transports. */
#include <string.h>
#include "unity.h"
#include "hal_radio.h"
#include "radio_core.h"
#include "sim_control.h"
#include "error_codes.h"
static RadioConfig config;
static uint8_t bytes[1400];

void setUp(void)
{
    simReset();
    memset(&config, 0, sizeof config);
    strcpy(config.ssid, "SpaghettiLAB-test");
    strcpy(config.password, "temporary-test-code");
    config.port = 3333;

    for (unsigned i = 0; i < sizeof bytes; i++)
    {
        bytes[i] = (uint8_t)(i * 17 + 3);
    }
}

void tearDown(void)
{
}

static uint32_t attach(RadioTransport kind)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_enable(1));
    const RadioConfig *selectedConfig;
    if (kind == RADIO_WIFI)
    {
        selectedConfig = &config;
    }
    else
    {
        selectedConfig = NULL;
    }
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_connect(kind, selectedConfig));
    uint32_t generation = 0;
    TEST_ASSERT_EQUAL(ERR_OK, simRadioPeer(kind, 1, &generation));
    TEST_ASSERT_NOT_EQUAL(0, generation);
    return generation;
}

static void test_disabled_default_does_not_allocate_or_accept_connections(void)
{
    uint8_t enabled = 99;
    uint32_t used = 99;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_status(&enabled));
    TEST_ASSERT_EQUAL(0, enabled);
    simBigMemoryUsage(&used, NULL);
    TEST_ASSERT_EQUAL(0, used);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_radio_connect(RADIO_WIFI, &config));
    RadioEvent event;
    memset(&event, 0xcc, sizeof event);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_radio_receive(&event));
    TEST_ASSERT_EQUAL_HEX32(0xcccccccc, event.generation);
}

static void test_invalid_configuration_never_opens_transport(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_enable(1));
    RadioConfig bad = config;
    memset(bad.ssid, 'x', sizeof bad.ssid);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_radio_connect(RADIO_WIFI, &bad));
    bad = config;
    strcpy(bad.password, "short");
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_radio_connect(RADIO_WIFI, &bad));
    bad = config;
    bad.port = 0;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_radio_connect(RADIO_WIFI, &bad));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_radio_connect(RADIO_BLE, &config));
    RadioStatus status;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_link_status(RADIO_WIFI, &status));
    TEST_ASSERT_EQUAL(RADIO_OFF, status.state);
}

static void test_byte_stream_fragmentation_preserves_transport_and_generation(void)
{
    uint32_t generation = attach(RADIO_WIFI);
    RadioEvent e;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_receive(&e));
    TEST_ASSERT_EQUAL(RADIO_CONNECTED_EVENT, e.kind);
    TEST_ASSERT_EQUAL(ERR_OK, simRadioInject(RADIO_WIFI, generation, bytes, 131));
    unsigned at = 0;

    while (hal_radio_receive(&e) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(RADIO_DATA, e.kind);
        TEST_ASSERT_EQUAL(RADIO_WIFI, e.transport);
        TEST_ASSERT_EQUAL(generation, e.generation);
        TEST_ASSERT_EQUAL_MEMORY(bytes + at, e.data, e.length);
        at += e.length;
    }
    TEST_ASSERT_EQUAL(131, at);
}

static void test_send_backpressure_and_partial_drain_never_repeat_bytes(void)
{
    uint32_t generation = attach(RADIO_WIFI);
    uint16_t sent = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_send(RADIO_WIFI, generation, bytes, sizeof bytes, &sent));
    TEST_ASSERT_EQUAL(1024, sent);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_radio_send(RADIO_WIFI, generation, bytes + 1024, 376, &sent));
    TEST_ASSERT_EQUAL(0, sent);
    uint8_t out[1400];
    TEST_ASSERT_EQUAL(211, simRadioTake(RADIO_WIFI, generation, out, 211));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_send(RADIO_WIFI, generation, bytes + 1024, 376, &sent));
    TEST_ASSERT_EQUAL(211, sent);
    TEST_ASSERT_EQUAL(1024, simRadioTake(RADIO_WIFI, generation, out + 211, 1024));
    TEST_ASSERT_EQUAL_MEMORY(bytes, out, 1235);
}

static void test_reconnect_discards_old_bytes_and_rejects_late_callbacks(void)
{
    uint32_t first = attach(RADIO_BLE);
    TEST_ASSERT_EQUAL(ERR_OK, simRadioInject(RADIO_BLE, first, bytes, 64));
    uint16_t sent;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_send(RADIO_BLE, first, bytes, 100, &sent));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_disconnect(RADIO_BLE, first));
    uint32_t second = 0;
    TEST_ASSERT_EQUAL(ERR_OK, simRadioPeer(RADIO_BLE, 1, &second));
    TEST_ASSERT_NOT_EQUAL(first, second);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, simRadioInject(RADIO_BLE, first, bytes, 64));
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_disconnect(RADIO_BLE, first));
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_send(RADIO_BLE, first, bytes, 1, &sent));
    uint8_t out[64];
    TEST_ASSERT_EQUAL(0, simRadioTake(RADIO_BLE, second, out, sizeof out));
    RadioEvent e;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_receive(&e));
    TEST_ASSERT_EQUAL(RADIO_CONNECTED_EVENT, e.kind);
    TEST_ASSERT_EQUAL(second, e.generation);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_radio_receive(&e));
}

static void test_rx_full_is_atomic_and_reserves_disconnects_for_both_transports(void)
{
    uint32_t wifi = attach(RADIO_WIFI);
    uint32_t ble = attach(RADIO_BLE);
    RadioEvent e;

    while (hal_radio_receive(&e) == ERR_OK)
    {
    }
    TEST_ASSERT_EQUAL(ERR_OK, simRadioInject(RADIO_WIFI, wifi, bytes, 64 * 13));
    TEST_ASSERT_EQUAL(HAL_BUSY, simRadioInject(RADIO_BLE, ble, bytes, 65));
    TEST_ASSERT_EQUAL(ERR_OK, simRadioInject(RADIO_BLE, ble, bytes, 64));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_disconnect(RADIO_WIFI, wifi));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_disconnect(RADIO_BLE, ble));
    unsigned count = 0;

    while (hal_radio_receive(&e) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(RADIO_DISCONNECTED_EVENT, e.kind);
        count++;
    }
    TEST_ASSERT_EQUAL(2, count);
}

static void test_disable_fences_old_operation_after_reenable(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_enable(1));
    uint32_t old = 0;
    TEST_ASSERT_EQUAL(ERR_OK, radio_core_start(RADIO_WIFI, &config, &old));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_enable(0));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_enable(1));
    uint32_t current = 0;
    TEST_ASSERT_EQUAL(ERR_OK, radio_core_start(RADIO_WIFI, &config, &current));
    TEST_ASSERT_NOT_EQUAL(old, current);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, radio_core_ready(RADIO_WIFI, old));
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, radio_core_error(RADIO_WIFI, old, HAL_IO));
    TEST_ASSERT_EQUAL(ERR_OK, radio_core_ready(RADIO_WIFI, current));
    RadioStatus status;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_link_status(RADIO_WIFI, &status));
    TEST_ASSERT_EQUAL(RADIO_LISTENING, status.state);
}

static void test_enable_allocation_failure_keeps_radio_off(void)
{
    simSetBigMemoryLimit(1);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, hal_radio_enable(1));
    uint8_t enabled = 99;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_status(&enabled));
    TEST_ASSERT_EQUAL(0, enabled);
    simSetBigMemoryLimit(0);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_enable(1));
    uint32_t used = 0;
    simBigMemoryUsage(&used, NULL);
    TEST_ASSERT_LESS_OR_EQUAL(4096, used);
    TEST_ASSERT_GREATER_OR_EQUAL(3072, used);
}

static void test_one_transport_disconnect_preserves_other_transport_stream(void)
{
    uint32_t wifi = attach(RADIO_WIFI);
    uint32_t ble = attach(RADIO_BLE);
    RadioEvent e;

    while (hal_radio_receive(&e) == ERR_OK)
    {
    }
    TEST_ASSERT_EQUAL(ERR_OK, simRadioInject(RADIO_WIFI, wifi, bytes, 64));
    TEST_ASSERT_EQUAL(ERR_OK, simRadioInject(RADIO_BLE, ble, bytes + 64, 8));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_disconnect(RADIO_WIFI, wifi));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_receive(&e));
    TEST_ASSERT_EQUAL(RADIO_BLE, e.transport);
    TEST_ASSERT_EQUAL(RADIO_DATA, e.kind);
    TEST_ASSERT_EQUAL_MEMORY(bytes + 64, e.data, 8);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_receive(&e));
    TEST_ASSERT_EQUAL(RADIO_WIFI, e.transport);
    TEST_ASSERT_EQUAL(RADIO_DISCONNECTED_EVENT, e.kind);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_radio_receive(&e));
    RadioStatus status;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_link_status(RADIO_BLE, &status));
    TEST_ASSERT_EQUAL(1, status.connected);
    TEST_ASSERT_EQUAL(ble, status.generation);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_disabled_default_does_not_allocate_or_accept_connections);
    RUN_TEST(test_invalid_configuration_never_opens_transport);
    RUN_TEST(test_byte_stream_fragmentation_preserves_transport_and_generation);
    RUN_TEST(test_send_backpressure_and_partial_drain_never_repeat_bytes);
    RUN_TEST(test_reconnect_discards_old_bytes_and_rejects_late_callbacks);
    RUN_TEST(test_rx_full_is_atomic_and_reserves_disconnects_for_both_transports);
    RUN_TEST(test_disable_fences_old_operation_after_reenable);
    RUN_TEST(test_enable_allocation_failure_keeps_radio_off);
    RUN_TEST(test_one_transport_disconnect_preserves_other_transport_stream);
    return UNITY_END();
}
