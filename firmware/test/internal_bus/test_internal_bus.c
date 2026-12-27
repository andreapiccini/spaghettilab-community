/**
 * @file test_internal_bus.c
 * @brief Unit tests of the internal_bus module.
 *
 * Backlog: FND-01, BUS-01 (one test per acceptance row + system topics),
 *          BUS-02 (event queues), BUS-03 (filters), BUS-04 (interrupts),
 *          BUS-05 (quality).
 */
#include <string.h>
#include <math.h>

#include "unity.h"
#include "test_support.h"
#include "sim_control.h"
#include "diagnostics.h"
#include "error_codes.h"
#include "hal_system.h"
#include "internal_bus.h"
#include "system_tables.h"

#if defined(SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN) && SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN
static uint8_t admit_all_publications(void)
{
    return 1;
}

#define TEST_PUBLISH(network, who, value, len)                                                     \
    internal_bus_try_publish_prepared(network, who, value, len, admit_all_publications)
#else
#define TEST_PUBLISH internal_bus_publish
#endif

#define OWNER_A OWNER_PROTOTHREAD(1)
#define OWNER_B OWNER_PROTOTHREAD(2)

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_init(0));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_init());
}

void tearDown(void)
{
}

static void publishReal(uint16_t network, OwnerId who, float v, ErrorCode expected)
{
    uint8_t bytes[4];
    memcpy(bytes, &v, 4);
    TEST_ASSERT_EQUAL_UINT16(expected, TEST_PUBLISH(network, who, bytes, 4));
}

static float readReal(uint16_t network, uint64_t *t, Quality *q)
{
    uint8_t value[8];
    uint8_t len;
    float v;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_read(network, value, &len, t, q));
    TEST_ASSERT_EQUAL_UINT8(4, len);
    memcpy(&v, value, 4);
    return v;
}

static void declare300(void)
{
    uint8_t local;
    TEST_ASSERT_EQUAL_UINT16(
        ERR_OK,
        internal_bus_declare(
            0x012C, TOPIC_KIND_VALUE, TOPIC_FORMAT_REAL, UNIT_DEGC, OWNER_A, 1000, 0, &local));
}

/* Step 2: system topics answer after init. */
static void test_system_topics_declared(void)
{
    uint8_t value[8];
    uint8_t len = 9;
    uint64_t t;
    Quality q;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_read(TOPIC_VPORT_VOLTAGE, value, &len, &t, &q));
    TEST_ASSERT_EQUAL_UINT8(0, len);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_read(TOPIC_ROW_EDGE_15, value, &len, &t, &q));
    publishReal(TOPIC_VPORT_VOLTAGE, LOG_SOURCE_POWER, 5.0f, ERR_OK);
}

/* Row 1: 300 declared by A, A publishes 23.5 -> read 23.5, now, GOOD. */
static void test_owner_publishes(void)
{
    declare300();
    simAdvanceUs(1234);
    publishReal(0x012C, OWNER_A, 23.5f, ERR_OK);
    uint64_t t;
    Quality q;
    TEST_ASSERT_EQUAL_FLOAT(23.5f, readReal(0x012C, &t, &q));
    TEST_ASSERT_EQUAL_UINT64(hal_time_us(), t);
    TEST_ASSERT_EQUAL_INT(QUALITY_GOOD, q);
}

/* Row 2: B publishes -> BUS_NOT_OWNER, value unchanged, logged. */
static void test_not_owner_refused(void)
{
    declare300();
    publishReal(0x012C, OWNER_A, 23.5f, ERR_OK);
    publishReal(0x012C, OWNER_B, 99.0f, BUS_NOT_OWNER);
    uint64_t t;
    Quality q;
    TEST_ASSERT_EQUAL_FLOAT(23.5f, readReal(0x012C, &t, &q));
    LogRecord r;
    uint16_t count;
    uint32_t next;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_read(0, &r, 1, &count, &next));
    TEST_ASSERT_EQUAL_UINT16(1, count);
    TEST_ASSERT_EQUAL_HEX16(BUS_NOT_OWNER, r.message_id);
    TEST_ASSERT_EQUAL_INT32(0x012C, r.arg0);
    TEST_ASSERT_EQUAL_INT32(OWNER_B, r.arg1);
}

/* Row 3: 999 never declared -> BUS_UNKNOWN_TOPIC. */
static void test_unknown_topic(void)
{
    publishReal(999, OWNER_A, 1.0f, BUS_UNKNOWN_TOPIC);
}

/* Row 4: X subscribed, A publishes twice -> changed once, then not. */
static void test_changed_once(void)
{
    declare300();
    uint8_t x;
    uint8_t changed = 9;
    TEST_ASSERT_EQUAL_UINT16(
        ERR_OK,
        internal_bus_add_subscriber(OWNER_PROTOTHREAD(5), SUBSCRIBER_PROTOTHREAD, NULL, &x));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_subscribe(0x012C, x, NULL));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_changed(x, 0x012C, &changed));
    TEST_ASSERT_EQUAL_UINT8(0, changed);
    publishReal(0x012C, OWNER_A, 1.0f, ERR_OK);
    publishReal(0x012C, OWNER_A, 2.0f, ERR_OK);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_changed(x, 0x012C, &changed));
    TEST_ASSERT_EQUAL_UINT8(1, changed);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_changed(x, 0x012C, &changed));
    TEST_ASSERT_EQUAL_UINT8(0, changed);
    uint64_t t;
    Quality q;
    TEST_ASSERT_EQUAL_FLOAT(2.0f, readReal(0x012C, &t, &q));
}

/* Row 5: 256 topics declared -> the 257th gets BUS_TABLE_FULL. */
static void test_table_full(void)
{
    uint8_t local;
    unsigned declared = system_topic_count;

    for (uint16_t n = 0x0100; declared < INTERNAL_BUS_TOPICS; n++, declared++)
    {
        TEST_ASSERT_EQUAL_UINT16(ERR_OK,
                                 internal_bus_declare((uint16_t)(0xFFFF - n),
                                                      TOPIC_KIND_VALUE,
                                                      TOPIC_FORMAT_INT,
                                                      UNIT_NONE,
                                                      OWNER_A,
                                                      0,
                                                      0,
                                                      &local));
    }
    TEST_ASSERT_EQUAL_UINT16(
        BUS_TABLE_FULL,
        internal_bus_declare(
            0x0100, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, UNIT_NONE, OWNER_A, 0, 0, &local));
    /* the sorted index still finds every topic */
    uint8_t value[8];
    uint8_t len;
    uint64_t t;
    Quality q;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_read(0xFFFF - 0x0100, value, &len, &t, &q));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_read(TOPIC_CPU_LOAD, value, &len, &t, &q));
}

static void test_already_declared(void)
{
    uint8_t local;
    declare300();
    TEST_ASSERT_EQUAL_UINT16(
        BUS_ALREADY_DECLARED,
        internal_bus_declare(
            0x012C, TOPIC_KIND_VALUE, TOPIC_FORMAT_REAL, UNIT_DEGC, OWNER_B, 0, 0, &local));
}

/* ---- BUS-02 ---- */
static uint8_t woken[64];

static void countWake(uint8_t subscriber)
{
    woken[subscriber]++;
}

static int actionCalls;
static uint8_t actionData;

static void recordAction(uint8_t topic, const Event *event)
{
    (void)topic;
    actionCalls++;
    actionData = event->data[0];
}

static uint8_t addPt(uint8_t n)
{
    uint8_t s;
    TEST_ASSERT_EQUAL_UINT16(
        ERR_OK,
        internal_bus_add_subscriber(OWNER_PROTOTHREAD(n), SUBSCRIBER_PROTOTHREAD, NULL, &s));
    return s;
}

static void declareEvent400(void)
{
    uint8_t local;
    TEST_ASSERT_EQUAL_UINT16(
        ERR_OK,
        internal_bus_declare(
            400, TOPIC_KIND_EVENT, TOPIC_FORMAT_INT, UNIT_NONE, OWNER_A, 0, 0, &local));
}

static void publishInt(uint16_t network, int32_t v)
{
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, TEST_PUBLISH(network, OWNER_A, (const uint8_t *)&v, 4));
}

/* BUS-02 row 1: X and Y on event 400 -> in both queues, both woken; a
 * system action runs at once. */
static void test_event_reaches_every_queue(void)
{
    memset(woken, 0, sizeof woken);
    actionCalls = 0;
    declareEvent400();
    const uint8_t x = addPt(1);
    const uint8_t y = addPt(2);
    uint8_t act;
    TEST_ASSERT_EQUAL_UINT16(
        ERR_OK,
        internal_bus_add_subscriber(
            LOG_SOURCE_SAFETY_SUPERVISOR, SUBSCRIBER_SYSTEM_ACTION, recordAction, &act));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_subscribe(400, x, NULL));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_subscribe(400, y, NULL));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_subscribe(400, act, NULL));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_set_wake_hook(countWake));
    simAdvanceUs(77);
    publishInt(400, 42);
    Event e;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_next_event(x, &e));
    TEST_ASSERT_EQUAL_UINT8(42, e.data[0]);
    TEST_ASSERT_EQUAL_UINT64(77, e.timestamp_us);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_next_event(y, &e));
    TEST_ASSERT_EQUAL_UINT8(42, e.data[0]);
    TEST_ASSERT_EQUAL_UINT8(1, woken[x]);
    TEST_ASSERT_EQUAL_UINT8(1, woken[y]);
    TEST_ASSERT_EQUAL_INT(1, actionCalls);
    TEST_ASSERT_EQUAL_UINT8(42, actionData);
    TEST_ASSERT_EQUAL_UINT8(0, woken[act]);
}

/* BUS-02 row 2: X queue holds 8, 9th event -> first gone, dropped 1, log. */
static void test_full_queue_drops_oldest(void)
{
    declareEvent400();
    const uint8_t x = addPt(1);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_subscribe(400, x, NULL));

    for (int i = 1; i <= 9; i++)
    {
        publishInt(400, i);
    }
    uint16_t dropped = 0;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_dropped(x, &dropped));
    TEST_ASSERT_EQUAL_UINT16(1, dropped);
    Event e;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_next_event(x, &e));
    TEST_ASSERT_EQUAL_UINT8(2, e.data[0]);
    LogRecord r;
    uint16_t count;
    uint32_t next;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_read(0, &r, 1, &count, &next));
    TEST_ASSERT_EQUAL_UINT16(1, count);
    TEST_ASSERT_EQUAL_HEX16(BUS_QUEUE_FULL, r.message_id);
    TEST_ASSERT_EQUAL_INT32(x, r.arg0);
    TEST_ASSERT_EQUAL_INT32(400, r.arg1);
}

/* BUS-02 row 3: 3 events queued, 4 x next_event -> the 3 in order, then empty. */
static void test_events_in_order(void)
{
    declareEvent400();
    const uint8_t x = addPt(1);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_subscribe(400, x, NULL));
    publishInt(400, 10);
    publishInt(400, 11);
    publishInt(400, 12);
    Event e;

    for (int i = 10; i <= 12; i++)
    {
        TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_next_event(x, &e));
        TEST_ASSERT_EQUAL_UINT8(i, e.data[0]);
    }
    TEST_ASSERT_EQUAL_UINT16(BUS_EMPTY, internal_bus_next_event(x, &e));
}

static void test_unsubscribe_stops_delivery(void)
{
    declareEvent400();
    const uint8_t x = addPt(1);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_subscribe(400, x, NULL));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_unsubscribe(400, x));
    publishInt(400, 1);
    Event e;
    TEST_ASSERT_EQUAL_UINT16(BUS_EMPTY, internal_bus_next_event(x, &e));
    TEST_ASSERT_EQUAL_UINT16(BUS_UNKNOWN_TOPIC, internal_bus_unsubscribe(401, x));
}

/* ---- BUS-03 ---- */
static uint8_t subscribeWith(const SubscribeFilter *f)
{
    declare300();
    const uint8_t x = addPt(1);
    memset(woken, 0, sizeof woken);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_set_wake_hook(countWake));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_subscribe(0x012C, x, f));
    return x;
}

/* BUS-03 row 1: deadband 0.5, 20.0 -> 20.3: no delivery. */
static void test_deadband(void)
{
    const SubscribeFilter f = {.deadband = 0.5f};
    const uint8_t x = subscribeWith(&f);
    publishReal(0x012C, OWNER_A, 20.0f, ERR_OK);
    publishReal(0x012C, OWNER_A, 20.3f, ERR_OK);
    TEST_ASSERT_EQUAL_UINT8(1, woken[x]);
    publishReal(0x012C, OWNER_A, 20.6f, ERR_OK); /* 0.6 from the delivered 20.0 */
    TEST_ASSERT_EQUAL_UINT8(2, woken[x]);
}

/* BUS-03 row 2: max 10 Hz, 100 publications in 1 s -> 10 deliveries. */
static void test_max_rate(void)
{
    const SubscribeFilter f = {.min_interval_us = 100000};
    const uint8_t x = subscribeWith(&f);

    for (int i = 0; i < 100; i++)
    {
        simAdvanceUs(10000);
        publishReal(0x012C, OWNER_A, (float)i, ERR_OK);
    }
    TEST_ASSERT_EQUAL_UINT8(10, woken[x]);
}

/* BUS-03 rows 3 and 4: threshold 25, 24 -> 26 delivered, 26 -> 27 not,
 * 27 -> 24 delivered. */
static void test_threshold(void)
{
    const SubscribeFilter f = {.threshold = 25.0f, .has_threshold = 1};
    const uint8_t x = subscribeWith(&f);
    publishReal(0x012C, OWNER_A, 24.0f, ERR_OK); /* first value: reference */
    TEST_ASSERT_EQUAL_UINT8(1, woken[x]);
    publishReal(0x012C, OWNER_A, 26.0f, ERR_OK);
    TEST_ASSERT_EQUAL_UINT8(2, woken[x]);
    publishReal(0x012C, OWNER_A, 27.0f, ERR_OK);
    TEST_ASSERT_EQUAL_UINT8(2, woken[x]);
    publishReal(0x012C, OWNER_A, 24.0f, ERR_OK);
    TEST_ASSERT_EQUAL_UINT8(3, woken[x]);
}

static void test_negative_filter_refused(void)
{
    declare300();
    const uint8_t x = addPt(1);
    const SubscribeFilter f = {.deadband = -1.0f};
    TEST_ASSERT_EQUAL_UINT16(BUS_INVALID_FILTER, internal_bus_subscribe(0x012C, x, &f));
}

/* ---- BUS-04 ---- */
/* Row 1: 3 events in the ring -> 3 publications in order, original times. */
static void test_dispatch_irq_keeps_order_and_time(void)
{
    const uint8_t x = addPt(1);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_subscribe(TOPIC_ROW_EDGE_3, x, NULL));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK,
                             hal_interrupt_register((PinRef){0, 3}, EDGE_BOTH, TOPIC_ROW_EDGE_3));
    simAdvanceUs(100);
    simTriggerEdge(3, 1);
    simAdvanceUs(100);
    simTriggerEdge(3, 0);
    simAdvanceUs(100);
    simTriggerEdge(3, 1);
    simAdvanceUs(5000); /* the dispatcher runs later */
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_dispatch_irq());
    Event e;
    const uint8_t levels[3] = {
        1,
        0,
        1,
    };

    for (int i = 0; i < 3; i++)
    {
        TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_next_event(x, &e));
        TEST_ASSERT_EQUAL_UINT8(levels[i], e.data[0]);
        TEST_ASSERT_EQUAL_UINT64(100u * (unsigned)(i + 1), e.timestamp_us);
    }
    TEST_ASSERT_EQUAL_UINT16(BUS_EMPTY, internal_bus_next_event(x, &e));
}

/* Row 2: empty ring -> no work. */
static void test_dispatch_irq_empty(void)
{
    const uint8_t x = addPt(1);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_subscribe(TOPIC_ROW_EDGE_3, x, NULL));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_dispatch_irq());
    Event e;
    TEST_ASSERT_EQUAL_UINT16(BUS_EMPTY, internal_bus_next_event(x, &e));
}

/* ---- BUS-05 ---- */
static Quality qualityOf(uint16_t network)
{
    uint8_t value[8];
    uint8_t len;
    uint64_t t;
    Quality q;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_read(network, value, &len, &t, &q));
    return q;
}

/* Rows 1 and 2: period 100 ms, nothing for 1.2 s -> STALE; publish -> GOOD. */
static void test_quality_stale_then_good(void)
{
    uint8_t local;
    TEST_ASSERT_EQUAL_UINT16(
        ERR_OK,
        internal_bus_declare(
            0x0200, TOPIC_KIND_VALUE, TOPIC_FORMAT_REAL, UNIT_V, OWNER_A, 100, 0, &local));
    publishReal(0x0200, OWNER_A, 1.0f, ERR_OK);
    simAdvanceUs(900000);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_check_quality());
    TEST_ASSERT_EQUAL_INT(QUALITY_GOOD, qualityOf(0x0200)); /* minimum 1 s */
    simAdvanceUs(300000);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_check_quality());
    TEST_ASSERT_EQUAL_INT(QUALITY_STALE, qualityOf(0x0200));
    publishReal(0x0200, OWNER_A, 2.0f, ERR_OK);
    TEST_ASSERT_EQUAL_INT(QUALITY_GOOD, qualityOf(0x0200));
}

static void test_source_lost_unreachable(void)
{
    uint8_t local;
    TEST_ASSERT_EQUAL_UINT16(
        ERR_OK,
        internal_bus_declare(
            0x0201, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, UNIT_NONE, OWNER_CAN, 100, 0, &local));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_set_received(0x0201, 3));
    int32_t v = 5;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, TEST_PUBLISH(0x0201, OWNER_CAN, (uint8_t *)&v, 4));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_set_source_lost(2));
    TEST_ASSERT_EQUAL_INT(QUALITY_GOOD, qualityOf(0x0201));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_set_source_lost(3));
    TEST_ASSERT_EQUAL_INT(QUALITY_UNREACHABLE, qualityOf(0x0201));
    simAdvanceUs(2000000);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_check_quality());
    TEST_ASSERT_EQUAL_INT(QUALITY_UNREACHABLE, qualityOf(0x0201));
}

static Event tokenEvents[3];
static unsigned token_count;

static void saveToken(uint8_t local, const Event *event)
{
    (void)local;
    tokenEvents[token_count++] = *event;
}

static void test_publication_boundary_distinguishes_equal_time_and_topic_reuse(void)
{
    declare300();
    uint8_t subscriber;
    token_count = 0;
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_add_subscriber(
                          LOG_SOURCE_METER, SUBSCRIBER_SYSTEM_ACTION, saveToken, &subscriber));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(300, subscriber, NULL));
    publishReal(300, OWNER_A, 1, ERR_OK);
    publishReal(300, OWNER_A, 2, ERR_OK);
    uint32_t sequence;
    uint32_t epoch;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_publication_cursor(&sequence, &epoch));
    TEST_ASSERT_EQUAL(2, sequence);
    TEST_ASSERT_EQUAL(0, epoch);
    TEST_ASSERT_EQUAL(0, tokenEvents[0].timestamp_us);
    TEST_ASSERT_EQUAL(tokenEvents[0].timestamp_us, tokenEvents[1].timestamp_us);
    TEST_ASSERT_EQUAL(1, tokenEvents[0].publication);
    TEST_ASSERT_EQUAL(2, tokenEvents[1].publication);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_remove_user_topics());
    declare300();
    internal_bus_subscribe(300, subscriber, NULL);
    publishReal(300, OWNER_A, 3, ERR_OK);
    TEST_ASSERT_EQUAL(3, tokenEvents[2].publication);
    TEST_ASSERT_EQUAL(1, tokenEvents[2].program_epoch);
    TEST_ASSERT_EQUAL(24, sizeof(Event));
}

/* CAN-03: quality-only changes preserve sample and filtered-delivery identity. */
static void test_quality_loss_wakes_byte_value_without_system_action_or_empty_sample(void)
{
    uint8_t local;
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_BYTES, 0, OWNER_CAN, 100, 0, &local);
    internal_bus_set_received(0x200, 3);
    uint8_t reader = addPt(1);
    uint8_t action;
    internal_bus_subscribe(0x200, reader, NULL);
    internal_bus_add_subscriber(
        LOG_SOURCE_DEBUG_CONTROL, SUBSCRIBER_SYSTEM_ACTION, recordAction, &action);
    internal_bus_subscribe(0x200, action, NULL);
    internal_bus_set_wake_hook(countWake);
    actionCalls = 0;
    memset(woken, 0, sizeof woken);
    internal_bus_set_source_lost(3);
    Event event;
    TEST_ASSERT_EQUAL(BUS_EMPTY, internal_bus_take_delivery(reader, local, &event));
    TEST_ASSERT_EQUAL(0, woken[reader]);
    TEST_ASSERT_EQUAL(0, actionCalls);
    uint8_t byte = 9;
    simAdvanceUs(123);
    TEST_PUBLISH(0x200, OWNER_CAN, &byte, 1);
    internal_bus_take_delivery(reader, local, &event);
    memset(woken, 0, sizeof woken);
    internal_bus_set_source_lost(3);
    TEST_ASSERT_EQUAL(1, woken[reader]);
    TEST_ASSERT_EQUAL(1, actionCalls);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_take_delivery(reader, local, &event));
    TEST_ASSERT_EQUAL(1, event.len);
    TEST_ASSERT_EQUAL(9, event.data[0]);
    TEST_ASSERT_EQUAL(123, event.timestamp_us);
    internal_bus_mark_stale(0x200);
    TEST_ASSERT_EQUAL(QUALITY_UNREACHABLE, qualityOf(0x200));
    TEST_ASSERT_EQUAL(1, woken[reader]);
}

static void test_filtered_value_quality_recovers_without_replacing_filtered_data(void)
{
    uint8_t local;
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_REAL, 0, OWNER_CAN, 100, 0, &local);
    internal_bus_set_received(0x200, 3);
    uint8_t reader = addPt(1);
    SubscribeFilter filter = {.deadband = 10};
    internal_bus_subscribe(0x200, reader, &filter);
    internal_bus_set_wake_hook(countWake);
    float value = 1;
    simAdvanceUs(100);
    TEST_PUBLISH(0x200, OWNER_CAN, (uint8_t *)&value, 4);
    Event event;
    internal_bus_take_delivery(reader, local, &event);
    internal_bus_set_source_lost(3);
    internal_bus_take_delivery(reader, local, &event);
    memset(woken, 0, sizeof woken);
    value = 1.1f;
    simAdvanceUs(100);
    TEST_PUBLISH(0x200, OWNER_CAN, (uint8_t *)&value, 4);
    TEST_ASSERT_EQUAL(QUALITY_GOOD, qualityOf(0x200));
    TEST_ASSERT_EQUAL(1, woken[reader]);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_take_delivery(reader, local, &event));
    float filtered;
    memcpy(&filtered, event.data, 4);
    TEST_ASSERT_EQUAL_FLOAT(1, filtered);
    TEST_ASSERT_EQUAL(100, event.timestamp_us);
}

/* TOP-02: no authority before identity, and a delayed identity result cannot
 * resolve a replacement package's same-numbered signal. */
static void test_unresolved_received_owner_is_fenced_across_program_replacement(void)
{
    uint8_t local;
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_declare(
                          0x700, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, &local));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_received(0x700, 0xff));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_sharing(0x700, TOPIC_ROLE_RECEIVED, 55));
    Topic topic;
    uint32_t epoch;
    uint32_t version;
    internal_bus_sharing_state(0x700, &topic, &epoch, &version);
    TEST_ASSERT_EQUAL(QUALITY_UNREACHABLE, topic.quality);
    ReceivedTopic pending = {.program_epoch = epoch,
                             .sharing_version = version,
                             .can_channel = 55,
                             .source_board = 0xff};
    uint32_t value = 123;
    TEST_ASSERT_EQUAL(
        SYS_INVALID_VALUE,
        internal_bus_publish_received(0x700, &pending, (uint8_t *)&value, 4, 0, QUALITY_GOOD));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_resolve_received(0x700, &pending, 31));
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, internal_bus_resolve_received(0x700, &pending, 30));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_remove_user_topics());
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_declare(
                          0x700, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, &local));
    internal_bus_set_received(0x700, 0xff);
    internal_bus_set_sharing(0x700, TOPIC_ROLE_RECEIVED, 55);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, internal_bus_resolve_received(0x700, &pending, 31));
    internal_bus_sharing_state(0x700, &topic, &epoch, &version);
    TEST_ASSERT_EQUAL(0xff, topic.source_board);
}

static void test_psram_table_failure_does_not_publish_partial_bus(void)
{
    simReset();
    simSetBigMemoryLimit(1);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, internal_bus_init());
    uint8_t subscriber = 0xcc;
    TEST_ASSERT_EQUAL(
        HAL_BUSY, internal_bus_add_subscriber(OWNER_A, SUBSCRIBER_PROTOTHREAD, NULL, &subscriber));
    TEST_ASSERT_EQUAL_HEX8(0xcc, subscriber);
    simSetBigMemoryLimit(0);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    uint8_t local = 255;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_find(system_topic_table[0].network, &local));
}

/* Named interface capacities: a failed new subscription must not consume or
 * alter a successful one, including replacement at the full-table boundary. */
static void test_subscriber_and_subscription_limits_preserve_existing_pairs(void)
{
    uint8_t ids[INTERNAL_BUS_SUBSCRIBERS];
    uint8_t local;

    for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIBERS; ++i)
    {
        SubscriberKind kind;
        if (i < 32)
        {
            kind = SUBSCRIBER_PROTOTHREAD;
        }
        else
        {
            kind = SUBSCRIBER_FLOW;
        }
        TEST_ASSERT_EQUAL(ERR_OK, internal_bus_add_subscriber(OWNER_A, kind, NULL, &ids[i]));
        TEST_ASSERT_EQUAL(i, ids[i]);
    }
    uint8_t extra = 0xcc;
    TEST_ASSERT_EQUAL(BUS_TABLE_FULL,
                      internal_bus_add_subscriber(OWNER_B, SUBSCRIBER_FLOW, NULL, &extra));
    TEST_ASSERT_EQUAL(0xcc, extra);
    unsigned pairs = 0;

    for (unsigned topic = 0; topic < 6; ++topic)
    {
        TEST_ASSERT_EQUAL(ERR_OK,
                          internal_bus_declare((uint16_t)(0x3000 + topic),
                                               TOPIC_KIND_VALUE,
                                               TOPIC_FORMAT_INT,
                                               UNIT_NONE,
                                               OWNER_A,
                                               0,
                                               0,
                                               &local));

        for (unsigned sub = 0; sub < INTERNAL_BUS_SUBSCRIBERS && pairs < INTERNAL_BUS_SUBSCRIPTIONS;
             ++sub, ++pairs)
        {
            TEST_ASSERT_EQUAL(ERR_OK,
                              internal_bus_subscribe((uint16_t)(0x3000 + topic), ids[sub], NULL));
        }
    }
    TEST_ASSERT_EQUAL(256, pairs);
    TEST_ASSERT_EQUAL(BUS_TOO_MANY_SUBSCRIPTIONS, internal_bus_subscribe(0x3005, ids[16], NULL));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x3000, ids[0], NULL));
    publishInt(0x3000, 42);
    uint8_t changed = 0;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_changed(ids[0], 0x3000, &changed));
    TEST_ASSERT_EQUAL(1, changed);
    publishInt(0x3005, 77);
    changed = 0;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_changed(ids[15], 0x3005, &changed));
    TEST_ASSERT_EQUAL(1, changed);
}

static void test_invalid_filter_does_not_replace_an_existing_subscription(void)
{
    SubscribeFilter filter = {.deadband = 0.5f};
    const uint8_t x = subscribeWith(&filter);
    publishReal(0x012c, OWNER_A, 20.0f, ERR_OK);
    TEST_ASSERT_EQUAL(1, woken[x]);
    filter.deadband = NAN;
    TEST_ASSERT_EQUAL(BUS_INVALID_FILTER, internal_bus_subscribe(0x012c, x, &filter));
    filter.deadband = 0;
    filter.has_threshold = 1;
    filter.threshold = NAN;
    TEST_ASSERT_EQUAL(BUS_INVALID_FILTER, internal_bus_subscribe(0x012c, x, &filter));
    TEST_ASSERT_EQUAL(BUS_UNKNOWN_TOPIC, internal_bus_subscribe(999, x, NULL));
    publishReal(0x012c, OWNER_A, 20.3f, ERR_OK);
    TEST_ASSERT_EQUAL(1, woken[x]);
    publishReal(0x012c, OWNER_A, 20.6f, ERR_OK);
    TEST_ASSERT_EQUAL(2, woken[x]);
}

static uint8_t indexOrder[8];
static uint8_t indexOrderCount;

static void indexActionA(uint8_t topic, const Event *event)
{
    (void)topic;
    (void)event;
    TEST_ASSERT_LESS_THAN(sizeof indexOrder, indexOrderCount);
    indexOrder[indexOrderCount++] = 1;
}

static void indexActionB(uint8_t topic, const Event *event)
{
    (void)topic;
    (void)event;
    TEST_ASSERT_LESS_THAN(sizeof indexOrder, indexOrderCount);
    indexOrder[indexOrderCount++] = 2;
}

static void indexActionC(uint8_t topic, const Event *event)
{
    (void)topic;
    (void)event;
    TEST_ASSERT_LESS_THAN(sizeof indexOrder, indexOrderCount);
    indexOrder[indexOrderCount++] = 3;
}

static void test_sparse_publication_preserves_order_through_hole_reuse_and_topic_replacement(void)
{
    uint8_t a;
    uint8_t b;
    uint8_t c;
    uint8_t local;
    declare300();
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_declare(
            0x012d, TOPIC_KIND_VALUE, TOPIC_FORMAT_REAL, UNIT_DEGC, OWNER_A, 0, 0, &local));
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_add_subscriber(10, SUBSCRIBER_SYSTEM_ACTION, indexActionA, &a));
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_add_subscriber(11, SUBSCRIBER_SYSTEM_ACTION, indexActionB, &b));
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_add_subscriber(12, SUBSCRIBER_SYSTEM_ACTION, indexActionC, &c));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x012c, a, NULL));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x012d, b, NULL));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x012c, c, NULL));
    indexOrderCount = 0;
    publishReal(0x012c, OWNER_A, 1, ERR_OK);
    const uint8_t ac[] = {
        1,
        3,
    };
    TEST_ASSERT_EQUAL(2, indexOrderCount);
    TEST_ASSERT_EQUAL_MEMORY(ac, indexOrder, 2);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_unsubscribe(0x012d, b));
    TEST_ASSERT_EQUAL(
        ERR_OK, internal_bus_subscribe(0x012c, b, NULL)); /* Reuse slot1, not append after slot2. */
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_subscribe(0x012c, c, NULL)); /* Filter update, no duplicate. */
    indexOrderCount = 0;
    publishReal(0x012c, OWNER_A, 2, ERR_OK);
    const uint8_t abc[] = {
        1,
        2,
        3,
    };
    TEST_ASSERT_EQUAL(3, indexOrderCount);
    TEST_ASSERT_EQUAL_MEMORY(abc, indexOrder, 3);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_unsubscribe(0x012c, a));
    indexOrderCount = 0;
    publishReal(0x012c, OWNER_A, 3, ERR_OK);
    const uint8_t bc[] = {
        2,
        3,
    };
    TEST_ASSERT_EQUAL(2, indexOrderCount);
    TEST_ASSERT_EQUAL_MEMORY(bc, indexOrder, 2);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(TOPIC_VPORT_VOLTAGE, c, NULL));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_remove_user_topics());
    declare300();
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x012c, a, NULL));
    indexOrderCount = 0;
    publishReal(0x012c, OWNER_A, 4, ERR_OK);
    TEST_ASSERT_EQUAL(1, indexOrderCount);
    TEST_ASSERT_EQUAL(1, indexOrder[0]);
    indexOrderCount = 0;
    publishReal(TOPIC_VPORT_VOLTAGE, LOG_SOURCE_POWER, 5, ERR_OK);
    TEST_ASSERT_EQUAL(1, indexOrderCount);
    TEST_ASSERT_EQUAL(3, indexOrder[0]);
}
#if (defined(SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS) &&                                           \
     SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS) ||                                                   \
    (defined(SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM) && SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM) ||         \
    (defined(SBB_EXPERIMENT_BUS_WAKE_BITS) && SBB_EXPERIMENT_BUS_WAKE_BITS) ||                     \
    (defined(SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN) && SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN)
static uint8_t sparseOrder[64];
static unsigned sparseCalls;

static void recordSparseOrder(uint8_t subscriber)
{
    if (sparseCalls < 64)
    {
        sparseOrder[sparseCalls] = subscriber;
    }
    ++sparseCalls;
}

static void test_active_slots_preserve_capacity_and_wakes_across_word_boundaries(void)
{
    uint8_t ids[INTERNAL_BUS_SUBSCRIBERS];
    uint8_t local;

    for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIBERS; i++)
    {
        SubscriberKind selectedKind;
        if (i < 32)
        {
            selectedKind = SUBSCRIBER_PROTOTHREAD;
        }
        else
        {
            selectedKind = SUBSCRIBER_FLOW;
        }
        TEST_ASSERT_EQUAL(ERR_OK,
                          internal_bus_add_subscriber(OWNER_A, selectedKind, NULL, &ids[i]));
    }

    for (unsigned topic = 0; topic < 7; topic++)
    {
        TEST_ASSERT_EQUAL(ERR_OK,
                          internal_bus_declare((uint16_t)(0x3100 + topic),
                                               TOPIC_KIND_VALUE,
                                               TOPIC_FORMAT_INT,
                                               UNIT_NONE,
                                               OWNER_A,
                                               0,
                                               0,
                                               &local));
    }

    for (unsigned slot = 0; slot < 256; slot++)
    {
        TEST_ASSERT_EQUAL(
            ERR_OK,
            internal_bus_subscribe((uint16_t)(0x3100 + slot / INTERNAL_BUS_SUBSCRIBERS),
                                   ids[slot % INTERNAL_BUS_SUBSCRIBERS],
                                   NULL));
    }
    const unsigned holes[] = {
        1,
        31,
        32,
        63,
        255,
    };
    const uint8_t expected[] = {
        47,
        32,
        31,
        0,
        46,
    };

    for (unsigned n = 0; n < 5; n++)
    {
        TEST_ASSERT_EQUAL(
            ERR_OK,
            internal_bus_unsubscribe((uint16_t)(0x3100 + holes[n] / INTERNAL_BUS_SUBSCRIBERS),
                                     ids[holes[n] % INTERNAL_BUS_SUBSCRIBERS]));
    }

    for (unsigned n = 0; n < 5; n++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x3106, ids[expected[n]], NULL));
    }
    sparseCalls = 0;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_wake_hook(recordSparseOrder));
    publishInt(0x3106, 42);
    const uint8_t expectedWake[] = {
        0,
        31,
        32,
        46,
        47,
    };
    TEST_ASSERT_EQUAL(5, sparseCalls);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expectedWake, sparseOrder, 5);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_remove_user_topics());
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_add_subscriber(OWNER_A, SUBSCRIBER_FLOW, NULL, &ids[0]));
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_declare(
            0x3106, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, UNIT_NONE, OWNER_A, 0, 0, &local));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x3106, ids[0], NULL));
    sparseCalls = 0;
    publishInt(0x3106, 77);
    TEST_ASSERT_EQUAL(1, sparseCalls);
    TEST_ASSERT_EQUAL(ids[0], sparseOrder[0]);
}
#endif
#if defined(SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN) && SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN
static unsigned admissionQueries;
static unsigned admissionRejectAt;

static uint8_t controlledAdmission(void)
{
    return ++admissionQueries != admissionRejectAt;
}

static void test_preparation_abort_preserves_value_time_filter_and_changed(void)
{
    declare300();
    uint8_t subscriber;
    uint8_t changed;
    uint64_t before;
    uint64_t after;
    Quality quality;
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_FLOW, NULL, &subscriber));
    SubscribeFilter filter = {.deadband = 10.0f};
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x012c, subscriber, &filter));
    simAdvanceUs(1);
    publishReal(0x012c, OWNER_A, 10.0f, ERR_OK);
    TEST_ASSERT_EQUAL_FLOAT(10.0f, readReal(0x012c, &before, &quality));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_changed(subscriber, 0x012c, &changed));
    TEST_ASSERT_EQUAL(1, changed);
    float aborted = 20.0f;
    admissionQueries = 0;
    admissionRejectAt = 5;
    simAdvanceUs(10);
    TEST_ASSERT_EQUAL(HAL_BUSY,
                      internal_bus_try_publish_prepared(
                          0x012c, OWNER_A, (const uint8_t *)&aborted, 4, controlledAdmission));
    TEST_ASSERT_EQUAL(5, admissionQueries);
    TEST_ASSERT_EQUAL_FLOAT(10.0f, readReal(0x012c, &after, &quality));
    TEST_ASSERT_EQUAL_UINT64(before, after);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_changed(subscriber, 0x012c, &changed));
    TEST_ASSERT_EQUAL(0, changed);
    float accepted = 21.0f;
    admissionQueries = 0;
    admissionRejectAt = 0;
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_try_publish_prepared(
                          0x012c, OWNER_A, (const uint8_t *)&accepted, 4, controlledAdmission));
    TEST_ASSERT_EQUAL(2 + INTERNAL_BUS_SUBSCRIPTIONS / SBB_PUBLISH_PREPARED_SCAN_BLOCK_SLOTS,
                      admissionQueries); /* initial +blocks +final commit */
    TEST_ASSERT_EQUAL_FLOAT(21.0f, readReal(0x012c, &after, &quality));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_changed(subscriber, 0x012c, &changed));
    TEST_ASSERT_EQUAL(1, changed);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_changed(subscriber, 0x012c, &changed));
    TEST_ASSERT_EQUAL(0, changed);
}
#endif
int main(void)
{
    /* Also runs with the index OFF: expected behavior comes from the original implementation. */
    UNITY_BEGIN();
#if defined(SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN) && SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN
    RUN_TEST(test_preparation_abort_preserves_value_time_filter_and_changed);
#endif
#if (defined(SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS) &&                                           \
     SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS) ||                                                   \
    (defined(SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM) && SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM) ||         \
    (defined(SBB_EXPERIMENT_BUS_WAKE_BITS) && SBB_EXPERIMENT_BUS_WAKE_BITS) ||                     \
    (defined(SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN) && SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN)
    RUN_TEST(test_active_slots_preserve_capacity_and_wakes_across_word_boundaries);
#endif
    RUN_TEST(test_sparse_publication_preserves_order_through_hole_reuse_and_topic_replacement);
    RUN_TEST(test_subscriber_and_subscription_limits_preserve_existing_pairs);
    RUN_TEST(test_invalid_filter_does_not_replace_an_existing_subscription);
    RUN_TEST(test_psram_table_failure_does_not_publish_partial_bus);
    RUN_TEST(test_unresolved_received_owner_is_fenced_across_program_replacement);
    RUN_TEST(test_quality_loss_wakes_byte_value_without_system_action_or_empty_sample);
    RUN_TEST(test_filtered_value_quality_recovers_without_replacing_filtered_data);
    RUN_TEST(test_publication_boundary_distinguishes_equal_time_and_topic_reuse);
    RUN_TEST(test_system_topics_declared);
    RUN_TEST(test_owner_publishes);
    RUN_TEST(test_not_owner_refused);
    RUN_TEST(test_unknown_topic);
    RUN_TEST(test_changed_once);
    RUN_TEST(test_table_full);
    RUN_TEST(test_already_declared);
    RUN_TEST(test_event_reaches_every_queue);
    RUN_TEST(test_full_queue_drops_oldest);
    RUN_TEST(test_events_in_order);
    RUN_TEST(test_unsubscribe_stops_delivery);
    RUN_TEST(test_deadband);
    RUN_TEST(test_max_rate);
    RUN_TEST(test_threshold);
    RUN_TEST(test_negative_filter_refused);
    RUN_TEST(test_dispatch_irq_keeps_order_and_time);
    RUN_TEST(test_dispatch_irq_empty);
    RUN_TEST(test_quality_stale_then_good);
    RUN_TEST(test_source_lost_unreachable);
    return UNITY_END();
}
