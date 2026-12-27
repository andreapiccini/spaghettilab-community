/** LOG-02: complete last-crash read through real paged USB packets. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "diagnostics.h"
#include "entry.h"
#include "health_supervisor.h"
#include "message_codec.h"
#include "sim_control.h"
#include "system_tables.h"
#include "error_codes.h"
static sbb_Frame tx;
static sbb_Frame rx;
static uint8_t power[16];
static uint8_t wire[8192];
static uint8_t packet[600];
static unsigned used;
static uint16_t packet_size;
static uint32_t ids;
static uint32_t wanted;
static uint8_t answered;

static void pump(void)
{
    simStep(CONTEXT_COMM);
    used += simUsbTake(wire + used, sizeof wire - used);
    unsigned at = 0;

    while (at < used)
    {
        unsigned end = at;

        while (end < used && wire[end])
        {
            ++end;
        }
        if (end == used)
        {
            break;
        }
        TEST_ASSERT_LESS_OR_EQUAL(600, end - at + 1);
        uint8_t raw[600];
        uint16_t size;
        sbb_Frame reply;
        TEST_ASSERT_EQUAL(ERR_OK,
                          message_codec_unframe(wire + at, end - at, raw, sizeof raw, &size));
        TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, size, &reply));
        if (reply.request_id == wanted)
        {
            rx = reply;
            answered = 1;
        }
        at = end + 1;
    }
    memmove(wire, wire + at, used - at);
    used -= at;
}

static void send(void)
{
    uint8_t raw[600];
    uint16_t size;
    tx.request_id = wanted = ++ids;
    answered = 0;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &size));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, size, packet, sizeof packet, &packet_size));
    simUsbInject(packet, packet_size);

    for (unsigned n = 0; n < 200 && !answered; ++n)
    {
        pump();
    }
    TEST_ASSERT_TRUE(answered);
}

void setUp(void)
{
    test_reset_all();
    diagnostics_init(5);

    for (int i = 0; i < 237; ++i)
    {
        diagnostics_log(LOG_INFO, LOG_SOURCE_SYSTEM, 0x8001, i, 0);
    }
    diagnostics_black_box_cause(SYS_WATCHDOG, PART_RUNTIME);
    simSetResetReason(RESET_CRASH);
    simRestart();
    memset(power, 0, sizeof power);
    power[8] = 6;
    power[9] = 0x40;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, power, sizeof power);
    simAddBackboneExpanders();
    firmware_start();
    used = ids = 0;
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
}

void tearDown(void)
{
}

static void request(unsigned offset, unsigned count)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_black_box_tag;
    tx.body.read_black_box.offset = offset;
    tx.body.read_black_box.count = count;
    send();
}

static int32_t arg(unsigned index)
{
    const uint8_t *p = rx.body.black_box.records.bytes + index * 16 + 8;
    uint32_t n = 0;

    for (unsigned i = 0; i < 4; ++i)
    {
        n |= (uint32_t)p[i] << (8 * i);
    }
    return (int32_t)n;
}

static void test_all_two_hundred_fit_pages_and_legacy_returns_latest(void)
{
    uint32_t generation = 0;
    unsigned offset = 0;

    while (offset < 200)
    {
        request(offset, 32);
        TEST_ASSERT_EQUAL(sbb_Frame_black_box_tag, rx.which_body);
        sbb_BlackBox *b = &rx.body.black_box;
        TEST_ASSERT_EQUAL(200, b->total_records);
        TEST_ASSERT_EQUAL(offset, b->offset);
        TEST_ASSERT_EQUAL(5, b->boot_count);
        TEST_ASSERT_EQUAL(SYS_WATCHDOG, b->cause);
        TEST_ASSERT_EQUAL(PART_RUNTIME, b->detail);
        TEST_ASSERT_EQUAL(RESET_WATCHDOG, b->reset_reason);
        if (generation)
        {
            TEST_ASSERT_EQUAL(generation, b->generation);
        }
        generation = b->generation;
        unsigned n = b->records.size / 16;
        TEST_ASSERT_EQUAL(offset + n, b->next_offset);

        for (unsigned i = 0; i < n; ++i)
        {
            TEST_ASSERT_EQUAL(37 + offset + i, arg(i));
        }
        offset = b->next_offset;
    }
    request(0, 0);
    TEST_ASSERT_EQUAL(sbb_Frame_black_box_tag, rx.which_body);
    TEST_ASSERT_EQUAL(168, rx.body.black_box.offset);
    TEST_ASSERT_EQUAL(205, arg(0));
    TEST_ASSERT_EQUAL(236, arg(31));
}

static void test_invalid_page_and_terminal_empty_page_are_explicit(void)
{
    request(201, 32);
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, rx.body.result.error);
    request(0, 33);
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, rx.body.result.error);
    request(1, 0);
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, rx.body.result.error);
    request(200, 1);
    TEST_ASSERT_EQUAL(sbb_Frame_black_box_tag, rx.which_body);
    TEST_ASSERT_EQUAL(0, rx.body.black_box.records.size);
    TEST_ASSERT_EQUAL(200, rx.body.black_box.next_offset);
}

static void test_duplicate_and_partial_usb_preserve_the_snapshot(void)
{
    request(64, 32);
    sbb_BlackBox expected = rx.body.black_box;
    answered = 0;
    simUsbSetSendLimit(7);
    simUsbInject(packet, packet_size);

    for (unsigned i = 0; i < 200 && !answered; ++i)
    {
        pump();
    }
    TEST_ASSERT_TRUE(answered);
    TEST_ASSERT_EQUAL(sbb_Frame_black_box_tag, rx.which_body);
    TEST_ASSERT_EQUAL(expected.records.size, rx.body.black_box.records.size);
    TEST_ASSERT_EQUAL(expected.generation, rx.body.black_box.generation);
    TEST_ASSERT_EQUAL(expected.offset, rx.body.black_box.offset);
    TEST_ASSERT_EQUAL_MEMORY(
        expected.records.bytes, rx.body.black_box.records.bytes, expected.records.size);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_all_two_hundred_fit_pages_and_legacy_returns_latest);
    RUN_TEST(test_invalid_page_and_terminal_empty_page_are_explicit);
    RUN_TEST(test_duplicate_and_partial_usb_preserve_the_snapshot);
    return UNITY_END();
}
