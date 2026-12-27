/** LOG-03: paced batches, durable levels and record-accurate slow-link losses. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "diagnostics.h"
#include "internal_bus.h"
#include "flow_channel.h"
#include "settings.h"
#include "message_codec.h"
#include "hal_storage.h"
#include "system_tables.h"
#include "sim_control.h"
#include "error_codes.h"
static HalQueue *queue;
static sbb_Frame tx;
static sbb_Frame rx;
static sbb_Frame decoded;
static uint8_t wire[16384];
static unsigned used;
static unsigned received;
static unsigned notices;
static uint32_t ids;
static uint32_t wanted;
static uint32_t lastLost;
static uint8_t answered;
static int32_t values[6000];

static void pump(void)
{
    UsbEvent event;

    while (hal_queue_receive(queue, &event, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(ERR_OK, flow_channel_on_usb(&event));
    }
    settings_comm_round();
    settings_flow_round();
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_round());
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
        if (end > at)
        {
            uint8_t raw[600];
            uint16_t size;
            TEST_ASSERT_LESS_OR_EQUAL(600, end - at + 1);
            TEST_ASSERT_EQUAL(ERR_OK,
                              message_codec_unframe(wire + at, end - at, raw, sizeof raw, &size));
            TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, size, &decoded));
            if (decoded.request_id == wanted && wanted)
            {
                rx = decoded;
                answered = 1;
            }
            if (decoded.which_body == sbb_Frame_log_tag)
            {
                sbb_Log *log = &decoded.body.log;
                TEST_ASSERT_EQUAL(0, log->records.size % 16);
                TEST_ASSERT_GREATER_OR_EQUAL(lastLost, log->lost);
                lastLost = log->lost;
                if (!log->records.size)
                {
                    ++notices;
                }

                for (unsigned i = 0; i < log->records.size / 16; ++i)
                {
                    const uint8_t *p = log->records.bytes + i * 16 + 8;
                    uint32_t value = 0;

                    for (unsigned b = 0; b < 4; ++b)
                    {
                        value |= (uint32_t)p[b] << (8 * b);
                    }
                    TEST_ASSERT_LESS_THAN(6000, received);
                    values[received++] = (int32_t)value;
                }
            }
        }
        at = end + 1;
    }
    memmove(wire, wire + at, used - at);
    used -= at;
}

static void send(void)
{
    uint8_t raw[600];
    uint8_t packet[600];
    uint16_t size;
    uint16_t n;
    tx.request_id = wanted = ++ids;
    answered = 0;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &size));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, size, packet, sizeof packet, &n));
    simUsbInject(packet, n);

    for (unsigned i = 0; i < 200 && !answered; ++i)
    {
        pump();
    }
    TEST_ASSERT_TRUE(answered);
}

static void observeReset(void)
{
    received = notices = 0;
    lastLost = 0;
}

void setUp(void)
{
    test_reset_all();
    diagnostics_init(0);
    internal_bus_init();
    settings_init();
    hal_queue_create(32, sizeof(UsbEvent), &queue);
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_init(queue));
    TEST_ASSERT_EQUAL(ERR_OK, settings_flow_init());
    used = ids = 0;
    observeReset();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
    simAdvanceUs(100000);
    pump();
    TEST_ASSERT_EQUAL(1, received);
    observeReset();
}

void tearDown(void)
{
}

static void logValues(unsigned start, unsigned count)
{
    for (unsigned i = 0; i < count; ++i)
    {
        diagnostics_log(LOG_INFO, LOG_SOURCE_SYSTEM, 0x8001, (int32_t)(start + i), 0);
    }
}

static void levelsRequest(const uint8_t *levels, unsigned count)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_set_log_levels_tag;
    tx.body.set_log_levels.levels.size = count;
    memcpy(tx.body.set_log_levels.levels.bytes, levels, count);
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
}

static void test_partial_batch_waits_one_hundred_ms_full_batch_is_immediate(void)
{
    logValues(0, 31);
    pump();
    TEST_ASSERT_EQUAL(0, received);
    simAdvanceUs(99999);
    pump();
    TEST_ASSERT_EQUAL(0, received);
    simAdvanceUs(1);
    pump();
    TEST_ASSERT_EQUAL(31, received);
    TEST_ASSERT_EQUAL(0, lastLost);
    logValues(31, 32);
    pump();
    TEST_ASSERT_EQUAL(63, received);

    for (unsigned i = 0; i < 63; ++i)
    {
        TEST_ASSERT_EQUAL(i, values[i]);
    }
}

static void test_levels_commit_then_apply_reject_partial_or_failed_changes(void)
{
    uint8_t levels[32];
    memset(levels, LOG_INFO, sizeof levels);
    levels[LOG_SOURCE_INTERNAL_BUS] = LOG_DEBUG;
    levelsRequest(levels, 32);
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.result.error);
    diagnostics_log(LOG_DEBUG, LOG_SOURCE_INTERNAL_BUS, 0x8001, 123, 0);
    diagnostics_log(LOG_DEBUG, LOG_SOURCE_POWER, 0x8001, 999, 0);
    simAdvanceUs(100000);
    pump();
    TEST_ASSERT_EQUAL(1, received);
    TEST_ASSERT_EQUAL(123, values[0]);
    uint8_t stored[32];
    uint16_t count;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(SETTING_LOG_LEVELS, stored, sizeof stored, &count));
    TEST_ASSERT_EQUAL_MEMORY(levels, stored, 32);
    levels[LOG_SOURCE_INTERNAL_BUS] = LOG_ERROR;
    simStorageFailNext(0, 0, 1);
    levelsRequest(levels, 32);
    TEST_ASSERT_EQUAL(HAL_IO, rx.body.result.error);
    diagnostics_log(LOG_DEBUG, LOG_SOURCE_INTERNAL_BUS, 0x8001, 124, 0);
    simAdvanceUs(100000);
    pump();
    TEST_ASSERT_EQUAL(2, received);
    TEST_ASSERT_EQUAL(124, values[1]);
    levels[31] = 4;
    levelsRequest(levels, 32);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, rx.body.result.error);
    levelsRequest(levels, 31);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, rx.body.result.error);
    simRestart();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(1));
    diagnostics_log(LOG_DEBUG, LOG_SOURCE_INTERNAL_BUS, 0x8001, 125, 0);
    LogRecord record;
    uint32_t next;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read(0, &record, 1, &count, &next));
    TEST_ASSERT_EQUAL(1, count);
    TEST_ASSERT_EQUAL(125, record.arg0);
}

static void test_fast_reader_has_no_false_loss_when_ring_wraps(void)
{
    for (unsigned start = 0; start < 5000; start += 32)
    {
        unsigned n = 5000 - start;
        if (n > 32)
        {
            n = 32;
        }
        logValues(start, n);
        pump();
    }
    simAdvanceUs(100000);
    pump();
    TEST_ASSERT_EQUAL(5000, received);
    TEST_ASSERT_EQUAL(0, lastLost);

    for (unsigned i = 0; i < 5000; ++i)
    {
        TEST_ASSERT_EQUAL(i, values[i]);
    }
    uint32_t overwritten;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_lost(&overwritten));
    TEST_ASSERT_GREATER_THAN(0, overwritten);
}

static void test_slow_reader_counts_refused_records_and_reports_final_loss_only(void)
{
    simUsbSetSendLimit(0);
    logValues(0, 5000);

    for (unsigned i = 0; i < 200; ++i)
    {
        pump();
    }
    TEST_ASSERT_EQUAL(0, received);
    simUsbSetSendLimit(UINT16_MAX);
    pump();
    TEST_ASSERT_GREATER_THAN(0, received);
    simAdvanceUs(100000);
    pump();
    TEST_ASSERT_EQUAL(5000, received + lastLost);
    TEST_ASSERT_GREATER_THAN(0, notices);
}

static void test_evicted_loss_notice_is_retried_without_inflating_record_loss(void)
{
    simUsbSetSendLimit(0);
    logValues(0, 224);

    for (unsigned i = 0; i < 7; ++i)
    {
        pump();
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_samples_tag;
    tx.body.samples.data.size = 512;

    for (unsigned i = 0; i < 7; ++i)
    {
        TEST_ASSERT_EQUAL(ERR_OK, flow_channel_send(CHANNEL_USB, &tx, PRIORITY_REPLY));
    }
    simAdvanceUs(100000);
    pump(); /* only loss notice is pending at low priority */
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_pong_tag;
    tx.body.pong.time_us = 42;
    unsigned n = 0;

    while (flow_channel_send(CHANNEL_USB, &tx, PRIORITY_REPLY) == ERR_OK)
    {
        ++n;
        TEST_ASSERT_LESS_THAN(1024, n);
    }
    simUsbSetSendLimit(UINT16_MAX);
    pump();
    TEST_ASSERT_EQUAL(0, received);
    TEST_ASSERT_EQUAL(0, notices);
    simAdvanceUs(100000);
    pump();
    TEST_ASSERT_EQUAL(224, lastLost);
    TEST_ASSERT_EQUAL(1, notices);
}

static void test_reconnect_replays_available_records_in_a_new_epoch(void)
{
    simUsbSetSendLimit(0);
    logValues(0, 64);
    pump();
    pump();
    TEST_ASSERT_EQUAL(0, received);
    uint32_t previous = flow_channel_epoch();
    simUsbConnect(0);
    pump();
    TEST_ASSERT_NOT_EQUAL(previous, flow_channel_epoch());
    simUsbSetSendLimit(UINT16_MAX);
    simUsbConnect(1);
    pump();
    observeReset();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();

    for (unsigned i = 0; i < 8; ++i)
    {
        pump();
    }
    simAdvanceUs(100000);
    pump();
    /* Old and new connection records plus 64 user records are replayed; no
     * queued old-session packet or old-session loss metadata survives. */
    TEST_ASSERT_EQUAL(67, received);
    TEST_ASSERT_EQUAL(0, lastLost);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_reconnect_replays_available_records_in_a_new_epoch);
    RUN_TEST(test_partial_batch_waits_one_hundred_ms_full_batch_is_immediate);
    RUN_TEST(test_levels_commit_then_apply_reject_partial_or_failed_changes);
    RUN_TEST(test_fast_reader_has_no_false_loss_when_ring_wraps);
    RUN_TEST(test_slow_reader_counts_refused_records_and_reports_final_loss_only);
    RUN_TEST(test_evicted_loss_notice_is_retried_without_inflating_record_loss);
    return UNITY_END();
}
