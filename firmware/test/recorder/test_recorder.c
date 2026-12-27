/** LOG-04: actual bus publications -> frozen trace -> retained USB Samples. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "meter_private.h"
#include "recorder_window.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "message_codec.h"
#include "sim_control.h"
#include "system_tables.h"
#include "error_codes.h"
void recorderTestObservation(uint8_t local, const Event *event,
                             const PublishObservation *observation);
#define CAPACITY (524288u / 12u)
static HalQueue *comm;
static HalQueue *runtime;
static sbb_Frame tx;
static sbb_Frame rx;
static sbb_Frame decoded;
static uint8_t wire[8192];
static uint8_t data[524288];
static unsigned used;
static unsigned data_size;
static uint32_t ids;
static uint32_t wanted;
static uint32_t downloadId;
static uint32_t nextBlock;
static uint32_t first_index;
static uint8_t answered;
static uint8_t last;

static uint32_t get(const uint8_t *p, unsigned width)
{
    uint32_t n = 0;

    for (unsigned i = 0; i < width; ++i)
    {
        n |= (uint32_t)p[i] << (8 * i);
    }
    return n;
}

static void pump(void)
{
    UsbEvent event;

    while (hal_queue_receive(comm, &event, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(ERR_OK, flow_channel_on_usb(&event));
    }
    TEST_ASSERT_EQUAL(ERR_OK, meter_round());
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
            if (decoded.request_id == wanted && decoded.which_body != sbb_Frame_samples_tag)
            {
                rx = decoded;
                answered = 1;
            }
            if (decoded.which_body == sbb_Frame_samples_tag &&
                decoded.body.samples.capture_id == 0xffff && decoded.request_id == downloadId)
            {
                sbb_Samples *sample = &decoded.body.samples;
                TEST_ASSERT_FALSE(last);
                TEST_ASSERT_EQUAL(nextBlock++, sample->index);
                if (sample->index == 0)
                {
                    first_index = sample->trigger_sample;
                }
                else
                {
                    TEST_ASSERT_EQUAL(first_index, sample->trigger_sample);
                }
                if (!sample->last)
                {
                    TEST_ASSERT_EQUAL(512, sample->data.size);
                }
                TEST_ASSERT_LESS_OR_EQUAL(sizeof data, data_size + sample->data.size);
                memcpy(data + data_size, sample->data.bytes, sample->data.size);
                data_size += sample->data.size;
                last = sample->last;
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

    for (unsigned i = 0; i < 100 && !answered; ++i)
    {
        pump();
    }
    TEST_ASSERT_TRUE(answered);
}

static void hello(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
}

static void ping(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_ping_tag;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_pong_tag, rx.which_body);
}

void setUp(void)
{
    test_reset_all();
    diagnostics_init(0);
    internal_bus_init();
    hal_queue_create(32, sizeof(UsbEvent), &comm);
    hal_queue_create(64, sizeof(HalCompletion), &runtime);
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_init(comm));
    TEST_ASSERT_EQUAL(ERR_OK, meter_init(runtime));

    for (unsigned i = 0; i < 3; ++i)
    {
        uint8_t local;
        TopicFormat selectedFormat;
        if (i == 1)
        {
            selectedFormat = TOPIC_FORMAT_REAL;
        }
        else
        {
            selectedFormat = TOPIC_FORMAT_INT;
        }
        TEST_ASSERT_EQUAL(ERR_OK,
                          internal_bus_declare(0x200 + i,
                                               TOPIC_KIND_VALUE,
                                               selectedFormat,
                                               0,
                                               OWNER_PROTOTHREAD(0),
                                               0,
                                               0,
                                               &local));
    }
    used = data_size = ids = downloadId = 0;
    last = 0;
    hello();
}

void tearDown(void)
{
}

static void start(unsigned count, unsigned duration)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_recorder_tag;
    tx.body.recorder.start = 1;
    tx.body.recorder.duration_s = duration;
    tx.body.recorder.networks_count = count;

    for (unsigned i = 0; i < count; ++i)
    {
        tx.body.recorder.networks[i] = 0x200 + i;
    }
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.result.error);
}

static void stop(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_recorder_tag;
    send();
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.result.error);
}

static void publish(unsigned topic, uint32_t value)
{
    uint8_t bytes[4];

    for (unsigned i = 0; i < 4; ++i)
    {
        bytes[i] = (uint8_t)(value >> (8 * i));
    }
    TEST_ASSERT_EQUAL(
        ERR_OK, internal_bus_publish((uint16_t)(0x200 + topic), OWNER_PROTOTHREAD(0), bytes, 4));
}

static ErrorCode readBegin(uint32_t from)
{
    data_size = nextBlock = 0;
    last = 0;
    downloadId = ids + 1;
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_recorder_tag;
    tx.body.read_recorder.from_index = from;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    return (ErrorCode)rx.body.result.error;
}

static void read_all(uint32_t from)
{
    TEST_ASSERT_EQUAL(ERR_OK, readBegin(from));

    for (unsigned i = 0; i < 2000 && !last; ++i)
    {
        pump();
    }
    TEST_ASSERT_TRUE(last);
    TEST_ASSERT_EQUAL(0, data_size % 12);
    pump();
}

static void test_three_topics_for_sixty_seconds_keep_time_topic_and_raw_values(void)
{
    start(3, 60);

    for (unsigned tick = 0; tick < 6000; ++tick)
    {
        for (unsigned topic = 0; topic < 3; ++topic)
        {
            publish(topic, (tick << 8) | topic);
        }
        simAdvanceUs(10000);
        if ((tick + 1) % 100 == 0)
        {
            ping();
        }
    }
    pump();
    read_all(0);
    TEST_ASSERT_EQUAL(18000 * 12, data_size);
    TEST_ASSERT_EQUAL(0, first_index);

    for (unsigned i = 0; i < 18000; ++i)
    {
        const uint8_t *record = data + i * 12;
        TEST_ASSERT_EQUAL((i / 3) * 10000, get(record, 4));
        TEST_ASSERT_EQUAL(0x200 + i % 3, get(record + 4, 2));
        TEST_ASSERT_EQUAL(0, get(record + 6, 2));
        TEST_ASSERT_EQUAL(((i / 3) << 8) | (i % 3), get(record + 8, 4));
    }
    publish(0, 999);
    read_all(0);
    TEST_ASSERT_EQUAL(18000 * 12, data_size);
}

static void test_ring_wrap_and_absolute_cursor_clamping(void)
{
    start(1, 0);

    for (unsigned i = 0; i < 50000; ++i)
    {
        publish(0, i);
    }
    stop();
    read_all(0);
    TEST_ASSERT_EQUAL(CAPACITY * 12, data_size);
    TEST_ASSERT_EQUAL(50000 - CAPACITY, first_index);

    for (unsigned i = 0; i < CAPACITY; ++i)
    {
        TEST_ASSERT_EQUAL(first_index + i, get(data + i * 12 + 8, 4));
    }
    read_all(49990);
    TEST_ASSERT_EQUAL(120, data_size);
    TEST_ASSERT_EQUAL(49990, first_index);
    TEST_ASSERT_EQUAL(49999, get(data + 9 * 12 + 8, 4));
    read_all(1);
    TEST_ASSERT_EQUAL(50000 - CAPACITY, first_index);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, readBegin(50001));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, readBegin(UINT32_MAX));
}

static void test_active_trace_and_transfer_lease_are_not_overwritten(void)
{
    start(1, 0);
    publish(0, 42);
    TEST_ASSERT_EQUAL(MEAS_BUSY, readBegin(0));
    stop();
    TEST_ASSERT_EQUAL(ERR_OK, meter_samples_claim(METER_SAMPLES_CAPTURE));
    TEST_ASSERT_EQUAL(MEAS_BUSY, readBegin(0));
    meter_samples_release(METER_SAMPLES_CAPTURE);
    simUsbSetSendLimit(0);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_recorder_tag;
    tx.request_id = wanted = ++ids;
    tx.body.read_recorder.from_index = 0;
    uint8_t raw[600];
    uint8_t packet[600];
    uint16_t len;
    uint16_t n;
    message_codec_encode(&tx, raw, sizeof raw, &len);
    message_codec_frame(raw, len, packet, sizeof packet, &n);
    simUsbInject(packet, n);
    pump();
    /* Neither capture nor a second download can take the retained transfer. */
    TEST_ASSERT_EQUAL(MEAS_BUSY, meter_samples_claim(METER_SAMPLES_CAPTURE));
    simUsbSetSendLimit(UINT16_MAX);

    for (unsigned i = 0; i < 4; ++i)
    {
        pump();
    }
    TEST_ASSERT_EQUAL(ERR_OK, meter_samples_claim(METER_SAMPLES_CAPTURE));
    meter_samples_release(METER_SAMPLES_CAPTURE);
    read_all(0);
    TEST_ASSERT_EQUAL(12, data_size);
    TEST_ASSERT_EQUAL(42, get(data + 8, 4));
}

static void test_recording_survives_link_loss_but_stale_download_is_cancelled(void)
{
    start(1, 0);
    publish(0, 1);
    simUsbConnect(0);
    pump();
    publish(0, 2);
    simUsbConnect(1);
    pump();
    hello();
    publish(0, 3);
    stop();
    read_all(0);
    TEST_ASSERT_EQUAL(36, data_size);
    simUsbSetSendLimit(0);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_recorder_tag;
    tx.request_id = wanted = ++ids;
    uint8_t raw[600];
    uint8_t packet[600];
    uint16_t len;
    uint16_t n;
    message_codec_encode(&tx, raw, sizeof raw, &len);
    message_codec_frame(raw, len, packet, sizeof packet, &n);
    simUsbInject(packet, n);
    pump();
    simUsbConnect(0);
    pump();
    simUsbSetSendLimit(UINT16_MAX);
    simUsbConnect(1);
    pump();
    hello();
    read_all(0);
    TEST_ASSERT_EQUAL(36, data_size);

    for (unsigned i = 0; i < 3; ++i)
    {
        TEST_ASSERT_EQUAL(i + 1, get(data + i * 12 + 8, 4));
    }
}

static void test_invalid_configuration_preserves_the_previous_frozen_trace(void)
{
    start(1, 0);
    publish(0, 7);
    stop();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_recorder_tag;
    tx.body.recorder.start = 1;
    send();
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, rx.body.result.error);
    tx.body.recorder.networks_count = 2;
    tx.body.recorder.networks[0] = tx.body.recorder.networks[1] = 0x200;
    send();
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, rx.body.result.error);
    tx.body.recorder.networks_count = 1;
    tx.body.recorder.networks[0] = 0x10000;
    send();
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, rx.body.result.error);
    tx.body.recorder.networks[0] = 0xffff;
    send();
    TEST_ASSERT_EQUAL(BUS_UNKNOWN_TOPIC, rx.body.result.error);
    uint8_t local;
    internal_bus_declare(
        0x300, TOPIC_KIND_EVENT, TOPIC_FORMAT_INT, 0, OWNER_PROTOTHREAD(0), 0, 0, &local);
    tx.body.recorder.networks[0] = 0x300;
    send();
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, rx.body.result.error);
    read_all(0);
    TEST_ASSERT_EQUAL(12, data_size);
    TEST_ASSERT_EQUAL(7, get(data + 8, 4));
}

static void test_timestamp_wrap_uses_real_event_time_and_duration_uses_full_clock(void)
{
    simAdvanceUs(UINT32_MAX - 100);
    hello();
    start(1, 1);
    publish(0, 1);
    simAdvanceUs(200);
    publish(0, 2);
    stop();
    read_all(0);
    TEST_ASSERT_EQUAL(24, data_size);
    TEST_ASSERT_EQUAL(UINT32_MAX - 100, get(data, 4));
    TEST_ASSERT_EQUAL(99, get(data + 12, 4));
}

static void test_user_topic_reuse_stops_trace_but_system_only_trace_survives(void)
{
    start(1, 0);
    publish(0, 1);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_remove_user_topics());
    uint8_t local;
    internal_bus_declare(
        0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_PROTOTHREAD(0), 0, 0, &local);
    publish(0, 999);
    pump();
    read_all(0);
    TEST_ASSERT_EQUAL(12, data_size);
    TEST_ASSERT_EQUAL(1, get(data + 8, 4));
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_recorder_tag;
    tx.body.recorder.start = 1;
    tx.body.recorder.networks_count = 1;
    tx.body.recorder.networks[0] = TOPIC_CPU_LOAD;
    send();
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.result.error);
    float a = 12;
    float b = 13;
    internal_bus_publish(TOPIC_CPU_LOAD, LOG_SOURCE_HEALTH_SUPERVISOR, (uint8_t *)&a, 4);
    internal_bus_remove_user_topics();
    pump();
    internal_bus_publish(TOPIC_CPU_LOAD, LOG_SOURCE_HEALTH_SUPERVISOR, (uint8_t *)&b, 4);
    stop();
    read_all(0);
    TEST_ASSERT_EQUAL(24, data_size);
    TEST_ASSERT_EQUAL(TOPIC_CPU_LOAD, get(data + 4, 2));
    uint32_t bits;
    memcpy(&bits, &a, 4);
    TEST_ASSERT_EQUAL_HEX32(bits, get(data + 8, 4));
    memcpy(&bits, &b, 4);
    TEST_ASSERT_EQUAL_HEX32(bits, get(data + 20, 4));
}

static void test_partial_usb_download_keeps_every_record(void)
{
    start(1, 0);

    for (unsigned i = 0; i < 100; ++i)
    {
        publish(0, i);
    }
    stop();
    simUsbSetSendLimit(7);
    read_all(0);
    TEST_ASSERT_EQUAL(1200, data_size);

    for (unsigned i = 0; i < 100; ++i)
    {
        TEST_ASSERT_EQUAL(i, get(data + i * 12 + 8, 4));
    }
}

/* Boundary observations exercise the actual production callback without billions
 * of unrelated Bus publications. Existing tests above remain end-to-end Bus/USB. */
static void boundaryObservation(uint64_t publication, uint32_t epoch, uint32_t value)
{
    uint8_t local;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_find(0x200, &local));
    Event event = {.topic = local,
                   .len = 4,
                   .program_epoch = (uint16_t)epoch,
                   .publication = (uint32_t)publication,
                   .timestamp_us = hal_time_us()};
    memcpy(event.data, &value, 4);
    PublishObservation observation = {.publication = publication, .program_epoch = epoch};
    recorderTestObservation(local, &event, &observation);
}

static void test_new_publication_after_half_range_gap_is_still_recorded(void)
{
    start(1, 0);
    uint64_t cursor;
    uint32_t epoch;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_observation_cursor(&cursor, &epoch));
    boundaryObservation(cursor + UINT64_C(0x80000000), epoch, 123);
    stop();
    read_all(0);
    TEST_ASSERT_EQUAL(12, data_size);
    TEST_ASSERT_EQUAL(123, get(data + 8, 4));
}

static void test_full_program_generation_rejects_a_low16_alias_before_runtime_cleanup(void)
{
    start(1, 0);
    publish(0, 7);
    uint64_t cursor;
    uint32_t epoch;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_observation_cursor(&cursor, &epoch));
    boundaryObservation(cursor + 1, epoch + 65536u, 99);
    stop();
    read_all(0);
    TEST_ASSERT_EQUAL(12, data_size);
    TEST_ASSERT_EQUAL(7, get(data + 8, 4));
}

static void test_wrapped_publication_callbacks_may_arrive_out_of_order(void)
{
    start(1, 0);
    uint64_t cursor;
    uint32_t epoch;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_observation_cursor(&cursor, &epoch));
    boundaryObservation(cursor + UINT64_C(0x100000002), epoch, 2);
    boundaryObservation(cursor + UINT64_C(0x100000001), epoch, 1);
    stop();
    read_all(0);
    TEST_ASSERT_EQUAL(24, data_size);
    TEST_ASSERT_EQUAL(2, get(data + 8, 4));
    TEST_ASSERT_EQUAL(1, get(data + 20, 4));
}

static void test_duration_auto_stop_is_exact_across_low32_timestamp_wrap(void)
{
    simAdvanceUs(UINT32_MAX - 100);
    hello();
    start(1, 1);
    publish(0, 1);
    simAdvanceUs(200);
    publish(0, 2);
    simAdvanceUs(999800);
    publish(0, 99);
    pump();
    read_all(0);
    TEST_ASSERT_EQUAL(24, data_size);
    TEST_ASSERT_EQUAL(UINT32_MAX - 100, get(data, 4));
    TEST_ASSERT_EQUAL(99, get(data + 12, 4));
    TEST_ASSERT_EQUAL(1, get(data + 8, 4));
    TEST_ASSERT_EQUAL(2, get(data + 20, 4));
}

static void test_pre_start_and_exact_cut_callbacks_are_not_admitted(void)
{
    publish(0, 7);
    start(1, 0);
    uint64_t cursor;
    uint32_t epoch;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_observation_cursor(&cursor, &epoch));
    TEST_ASSERT_GREATER_THAN_UINT64(0, cursor);
    boundaryObservation(cursor - 1, epoch, 98);
    boundaryObservation(cursor, epoch, 99);
    boundaryObservation(cursor + 1, epoch, 8);
    stop();
    read_all(0);
    TEST_ASSERT_EQUAL(12, data_size);
    TEST_ASSERT_EQUAL(8, get(data + 8, 4));
}

static void expectWindow(uint64_t written, uint32_t count, uint32_t head, uint32_t from,
                         ErrorCode result, uint32_t first, uint32_t slot, uint32_t records)
{
    RecorderWindow out = {123, 456, 789};
    TEST_ASSERT_EQUAL(result, recorder_window(written, count, head, CAPACITY, from, &out));
    if (result != ERR_OK)
    {
        TEST_ASSERT_EQUAL(123, out.first);
        TEST_ASSERT_EQUAL(456, out.slot);
        TEST_ASSERT_EQUAL(789, out.records);
        return;
    }
    TEST_ASSERT_EQUAL(first, out.first);
    TEST_ASSERT_EQUAL(slot, out.slot);
    TEST_ASSERT_EQUAL(records, out.records);
}

static void test_download_cursor_initial_and_half_range_boundaries(void)
{
    expectWindow(0, 0, 0, 0, ERR_OK, 0, 0, 0);
    expectWindow(10, 10, 10, 11, SYS_INVALID_VALUE, 0, 0, 0);
    expectWindow(10, 10, 10, 10, ERR_OK, 10, 10, 0);
    expectWindow(10, 10, 10, 1, ERR_OK, 1, 1, 9);
    expectWindow(
        UINT32_MAX, 20, 7, UINT32_C(0x80000000), ERR_OK, UINT32_MAX - 20, CAPACITY - 13, 20);
    expectWindow(UINT32_MAX, 20, 7, UINT32_C(0x7fffffff), SYS_INVALID_VALUE, 0, 0, 0);
    expectWindow(UINT32_MAX, 20, 7, UINT32_C(0x7ffffffe), SYS_INVALID_VALUE, 0, 0, 0);
}

static void test_download_cursor_wrap_and_zero_sentinel(void)
{
    const uint64_t wrap = UINT64_C(1) << 32;
    expectWindow(wrap, 20, 7, UINT32_MAX, ERR_OK, UINT32_MAX, 6, 1);
    expectWindow(wrap + 3, 20, 7, UINT32_MAX - 1, ERR_OK, UINT32_MAX - 1, 2, 5);
    expectWindow(wrap + 3, 20, 7, 4, SYS_INVALID_VALUE, 0, 0, 0);
    expectWindow(wrap + 3, 20, 7, 3, ERR_OK, 3, 7, 0);
    expectWindow(wrap + 3, 20, 7, 0, ERR_OK, UINT32_MAX - 16, CAPACITY - 13, 20);
    expectWindow(3 * wrap + 3, 20, 7, UINT32_MAX - 1, ERR_OK, UINT32_MAX - 1, 2, 5);
    expectWindow(wrap + 3, CAPACITY, 0, 0, ERR_OK, (uint32_t)(wrap + 3 - CAPACITY), 0, CAPACITY);
}

static void test_idle_rejects_recorder_mailbox_before_runtime_starts_job(void)
{
    TEST_ASSERT_TRUE(meter_runtime_idle());
    memset(&tx, 0, sizeof tx);
    tx.request_id = ++ids;
    tx.which_body = sbb_Frame_recorder_tag;
    tx.body.recorder.start = 0;
    uint8_t raw[600];
    uint8_t packet[600];
    uint16_t size;
    uint16_t n;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &size));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, size, packet, sizeof packet, &n));
    simUsbInject(packet, n);
    UsbEvent event;

    while (hal_queue_receive(comm, &event, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(ERR_OK, flow_channel_on_usb(&event));
    }
    TEST_ASSERT_EQUAL(ERR_OK, meter_recorder_quiescent());
    TEST_ASSERT_FALSE(meter_runtime_idle());
    wanted = tx.request_id;
    answered = 0;
    pump();
    TEST_ASSERT_TRUE(answered);
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.result.error);
    TEST_ASSERT_TRUE(meter_runtime_idle());
}

static void test_all_sixteen_high_network_ids_survive_private_index_storage(void)
{
    uint16_t networks[16];

    for (unsigned i = 0; i < 16; ++i)
    {
        uint8_t local;
        networks[i] = (uint16_t)(0xfe00u + (i * 7u) % 16u);
        TEST_ASSERT_EQUAL(ERR_OK,
                          internal_bus_declare(networks[i],
                                               TOPIC_KIND_VALUE,
                                               TOPIC_FORMAT_INT,
                                               0,
                                               OWNER_PROTOTHREAD(0),
                                               0,
                                               0,
                                               &local));
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_recorder_tag;
    tx.body.recorder.start = 1;
    tx.body.recorder.networks_count = 16;

    for (unsigned i = 0; i < 16; ++i)
    {
        tx.body.recorder.networks[i] = networks[i];
    }
    send();
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.result.error);
    const unsigned records = CAPACITY + 7u;

    for (unsigned n = 0; n < records; ++n)
    {
        uint16_t network = networks[n % 16u];
        uint32_t value = (n << 16) | network;
        uint8_t bytes[4];

        for (unsigned j = 0; j < 4; ++j)
        {
            bytes[j] = (uint8_t)(value >> (j * 8));
        }
        TEST_ASSERT_EQUAL(ERR_OK, internal_bus_publish(network, OWNER_PROTOTHREAD(0), bytes, 4));
    }
    stop();
    read_all(0);
    TEST_ASSERT_EQUAL(CAPACITY * 12u, data_size);
    TEST_ASSERT_EQUAL(7, first_index);

    for (unsigned n = 0; n < CAPACITY; ++n)
    {
        unsigned ordinal = first_index + n;
        const uint8_t *record = data + n * 12u;
        uint16_t network = networks[ordinal % 16u];
        TEST_ASSERT_EQUAL(network, get(record + 4, 2));
        TEST_ASSERT_EQUAL(0, get(record + 6, 2));
        TEST_ASSERT_EQUAL((ordinal << 16) | network, get(record + 8, 4));
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_all_sixteen_high_network_ids_survive_private_index_storage);
    RUN_TEST(test_idle_rejects_recorder_mailbox_before_runtime_starts_job);
    RUN_TEST(test_download_cursor_initial_and_half_range_boundaries);
    RUN_TEST(test_download_cursor_wrap_and_zero_sentinel);
    RUN_TEST(test_partial_usb_download_keeps_every_record);
    RUN_TEST(test_user_topic_reuse_stops_trace_but_system_only_trace_survives);
    RUN_TEST(test_three_topics_for_sixty_seconds_keep_time_topic_and_raw_values);
    RUN_TEST(test_ring_wrap_and_absolute_cursor_clamping);
    RUN_TEST(test_active_trace_and_transfer_lease_are_not_overwritten);
    RUN_TEST(test_recording_survives_link_loss_but_stale_download_is_cancelled);
    RUN_TEST(test_invalid_configuration_preserves_the_previous_frozen_trace);
    RUN_TEST(test_timestamp_wrap_uses_real_event_time_and_duration_uses_full_clock);
    RUN_TEST(test_new_publication_after_half_range_gap_is_still_recorded);
    RUN_TEST(test_full_program_generation_rejects_a_low16_alias_before_runtime_cleanup);
    RUN_TEST(test_wrapped_publication_callbacks_may_arrive_out_of_order);
    RUN_TEST(test_duration_auto_stop_is_exact_across_low32_timestamp_wrap);
    RUN_TEST(test_pre_start_and_exact_cut_callbacks_are_not_admitted);
    return UNITY_END();
}
