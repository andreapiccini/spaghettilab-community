/** PWR-02: actual Cyphal framing, generated codec and USB controller path. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "power.h"
#include "can_bridge.h"
#include "flow_channel.h"
#include "message_codec.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "settings.h"
#include "sim_control.h"
#include "error_codes.h"
static HalQueue *can_queue;
static HalQueue *usb_queue;
static uint8_t node;
static uint8_t remote;
static sbb_Frame helloFrame;

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, simSetUniqueId(100));
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(0));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK, settings_init());
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(UsbEvent), &usb_queue));
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_init(usb_queue));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(CanFrame), &can_queue));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_init(can_queue));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_node_id(&node));
    if (node == 1)
    {
        remote = 2;
    }
    else
    {
        remote = 1;
    }
    uint32_t before;
    uint32_t after;
    simBigMemoryUsage(&before, NULL);
    TEST_ASSERT_EQUAL(ERR_OK, power_quota_init());
    TEST_ASSERT_EQUAL(ERR_OK, power_can_init(can_queue));
    simBigMemoryUsage(&after, NULL);
    TEST_ASSERT_LESS_OR_EQUAL(2048, after - before);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_confirm_management_peer(1, 200, remote, hal_time_us()));
}

void tearDown(void)
{
}

static void pumpRx(void)
{
    CanFrame frame;

    while (hal_queue_receive(can_queue, &frame, 0) == ERR_OK)
    {
        if (frame.id != UINT32_MAX)
        {
            TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&frame));
        }
    }
}

static void announce(uint16_t reserved, uint16_t available, uint8_t tid, uint64_t at)
{
    CanFrame frame = {
        .id = (4u << 26) | (3u << 21) | (1990u << 8) | remote, .len = 5, .timestamp_us = at};
    frame.data[0] = (uint8_t)reserved;
    frame.data[1] = (uint8_t)(reserved >> 8);
    frame.data[2] = (uint8_t)available;
    frame.data[3] = (uint8_t)(available >> 8);
    frame.data[4] = (uint8_t)(0xe0 | (tid & 31));
    simCanInject(&frame);
    pumpRx();
}

static void ownWire(uint16_t reserved, uint16_t available)
{
    TEST_ASSERT_EQUAL(ERR_OK, power_can_round());
    pumpRx();

    for (unsigned attempt = 0; attempt < 10; attempt++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_round());
        CanFrame frame;

        while (simCanTake(&frame))
        {
            if (frame.id == ((4u << 26) | (3u << 21) | (1990u << 8) | node))
            {
                TEST_ASSERT_EQUAL(5, frame.len);
                TEST_ASSERT_EQUAL_HEX8(0xe0, frame.data[4] & 0xe0);
                TEST_ASSERT_EQUAL(reserved, frame.data[0] | ((unsigned)frame.data[1] << 8));
                TEST_ASSERT_EQUAL(available, frame.data[2] | ((unsigned)frame.data[3] << 8));
                return;
            }
        }
    }
    TEST_FAIL_MESSAGE("No actual PowerQuota CAN transfer");
}

static void localHello(void)
{
    memset(&helloFrame, 0, sizeof helloFrame);
    helloFrame.request_id = 123;
    helloFrame.which_body = sbb_Frame_hello_tag;
    helloFrame.body.hello.protocol_version = 1;
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t size;
    uint16_t length;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&helloFrame, raw, sizeof raw, &size));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, size, wire, sizeof wire, &length));
    simUsbInject(wire, length);
    UsbEvent event;

    while (hal_queue_receive(usb_queue, &event, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(ERR_OK, flow_channel_on_usb(&event));
    }
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_round());
    uint8_t linked = 0;
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_linked(&linked));
    TEST_ASSERT_TRUE(linked);
}

static void test_real_wire_budget_denies_overcommit_and_announces_local_claim(void)
{
    announce(800, 1000, 0, hal_time_us());
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(500));
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(200));
    ownWire(200, 0);
    TEST_ASSERT_EQUAL(ERR_OK, power_release_quota(100));
    ownWire(100, 0);
}

static void test_real_wire_preconfirmation_frame_cannot_assign_new_identity_budget(void)
{
    announce(800, 1000, 0, hal_time_us());
    simAdvanceUs(1000);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_confirm_management_peer(1, 300, remote, hal_time_us()));
    announce(0, 65535, 1, 500);
    uint16_t reserved = 0;
    uint16_t available = 0;
    TEST_ASSERT_EQUAL(ERR_OK, power_quota_snapshot(&reserved, &available));
    TEST_ASSERT_EQUAL(1500, available);
    TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD, power_peer_quota(remote, &reserved));
    simAdvanceUs(1);
    announce(800, 1000, 2, hal_time_us());
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(500));
}

static void test_real_usb_hello_alone_authorizes_local_total_announcement(void)
{
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, power_set_available_ma(1000));
    ownWire(0, 0);
    localHello();
    TEST_ASSERT_EQUAL(ERR_OK, power_set_available_ma(1000));
    ownWire(0, 1000);
    UsbEvent disconnected = {.kind = USB_DISCONNECTED};
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_on_usb(&disconnected));
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, power_set_available_ma(1200));
    ownWire(0, 0);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_real_wire_budget_denies_overcommit_and_announces_local_claim);
    RUN_TEST(test_real_wire_preconfirmation_frame_cannot_assign_new_identity_budget);
    RUN_TEST(test_real_usb_hello_alone_authorizes_local_total_announcement);
    return UNITY_END();
}
