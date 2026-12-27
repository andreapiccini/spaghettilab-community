/** DEV-01: topology metadata, instance isolation and deferred topic binding. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "device_registry.h"
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
#include "../../middleware/device_registry/registry_private.h"
#endif
#include "internal_bus.h"
#include "hal_types.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "error_codes.h"
#include "system_tables.h"
static DeviceDescription descriptions[3];

void setUp(void)
{
    test_reset_all();
    internal_bus_init();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_init());
    descriptions[0] = (DeviceDescription){.device_id = 11,
                                          .class_id = 5,
                                          .board = 0,
                                          .driver_chapter = 1,
                                          .bus = BUS_I2C_USER,
                                          .address = 0x48,
                                          .rows = {2, 0xff, 0xff},
                                          .first_topic_network = 0x300,
                                          .topic_count = 1};
    descriptions[1] = descriptions[0];
    descriptions[1].device_id = 12;
    descriptions[1].board = 42;
    descriptions[1].address = 0x49;
    descriptions[1].first_topic_network = 0x301;
    descriptions[2] = descriptions[0];
    descriptions[2].device_id = 13;
    descriptions[2].board = 99;
    descriptions[2].driver_chapter = 0xffff;
    descriptions[2].first_topic_network = 0x302;
}

void tearDown(void)
{
}

static void build(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(descriptions, 3, 42));
}

static void test_local_remote_and_unknown_ids(void)
{
    build();
    uint8_t count;
    uint8_t pt;
    uint64_t board;
    DeviceEntry entry;
    DeviceState state;
    device_registry_count(&count);
    TEST_ASSERT_EQUAL(3, count);
    device_registry_entry(0, &entry);
    TEST_ASSERT_TRUE(entry.local);
    TEST_ASSERT_EQUAL(42, entry.board);
    device_registry_entry(1, &entry);
    TEST_ASSERT_TRUE(entry.local);
    device_registry_entry(2, &entry);
    TEST_ASSERT_FALSE(entry.local);
    TEST_ASSERT_EQUAL(0xff, entry.instance);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_locate(13, &board, &pt));
    TEST_ASSERT_EQUAL(99, board);
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_locate(100, &board, &pt));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_status(11, &state));
    TEST_ASSERT_EQUAL(DEVICE_STARTING, state);
}

static void test_binding_and_one_instance_per_device(void)
{
    build();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_set_instance(11, 2));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_set_instance(12, 3));
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, device_registry_set_instance(12, 2));
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_set_instance(13, 4));
    uint32_t v;
    uint32_t expected[] = {
        BUS_I2C_USER,
        0x48,
        2,
        0xff,
        0xff,
        11,
    };

    for (unsigned f = 0; f < 6; ++f)
    {
        TEST_ASSERT_EQUAL(ERR_OK, device_registry_binding(2, f, &v));
        TEST_ASSERT_EQUAL(expected[f], v);
    }
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_binding(7, 0, &v));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, device_registry_binding(2, 6, &v));
    uint16_t network;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_topic(3, 0, &network));
    TEST_ASSERT_EQUAL(0x301, network);
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, device_registry_topic(3, 1, &network));
    device_registry_detach();
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_binding(2, 0, &v));
    DeviceEntry e;
    device_registry_entry(0, &e);
    TEST_ASSERT_EQUAL(11, e.device_id);
    TEST_ASSERT_EQUAL(0xff, e.instance);
}

static void test_invalid_topology_is_transactional(void)
{
    build();
    descriptions[1].device_id = 11;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, device_registry_build(descriptions, 3, 42));
    DeviceEntry e;
    device_registry_entry(1, &e);
    TEST_ASSERT_EQUAL(12, e.device_id);
    descriptions[1].device_id = 12;
    descriptions[1].first_topic_network = 0x300;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, device_registry_build(descriptions, 3, 42));
    descriptions[1].topic_count = 0;
    descriptions[0].bus = BUS_I2C_INTERNAL;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, device_registry_build(descriptions, 3, 42));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, device_registry_build(NULL, 33, 42));
}

static void test_topic_resolution_requires_all_consecutive_local_slots(void)
{
    build();
    TEST_ASSERT_EQUAL(BUS_UNKNOWN_TOPIC, device_registry_resolve_topics());
    uint8_t local;

    for (unsigned i = 0; i < 3; ++i)
    {
        internal_bus_declare(
            (uint16_t)(0x300 + i), TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 0, 0, &local);
    }
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_resolve_topics());
    DeviceEntry e;
    device_registry_entry(2, &e);
    TEST_ASSERT_EQUAL(local, e.first_topic);
    descriptions[0].topic_count = 2;
    descriptions[1].topic_count = descriptions[2].topic_count = 0;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(descriptions, 3, 42));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_resolve_topics());
    internal_bus_init();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(descriptions, 3, 42));
    internal_bus_declare(0x300, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 0, 0, &local);
    internal_bus_declare(0x999, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 0, 0, &local);
    internal_bus_declare(0x301, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 0, 0, &local);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, device_registry_resolve_topics());
    device_registry_entry(0, &e);
    TEST_ASSERT_EQUAL(0xff, e.first_topic);
}

static HalQueue *commandQueue;

static void commands(void)
{
    static const uint8_t table[] = {
        1,
        0,
        1,
        0,
        1,
        0,
        2,
        0,
    };
    build();
    device_registry_set_instance(11, 2);
    device_registry_set_instance(12, 3);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(1, sizeof(HalCompletion), &commandQueue));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_bind_queue(commandQueue));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_load_commands(table, 2));
}

static void completion(uint16_t expected, uint32_t values[2])
{
    HalCompletion c;
    int found = 0;

    for (unsigned n = 0; n < 10; ++n)
    {
        device_registry_round();
        if (hal_queue_receive(commandQueue, &c, 0) == ERR_OK && c.operation_id)
        {
            found = 1;
            break;
        }
    }
    TEST_ASSERT_TRUE(found);
    TEST_ASSERT_EQUAL(expected, c.operation_id);
    TEST_ASSERT_EQUAL(1, device_registry_take_result(c.operation_id, values));
}

static void test_command_fifo_bounds_and_descriptor_authority(void)
{
    commands();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_allowed(1, 1));
    TEST_ASSERT_EQUAL(DEV_COMMAND_REJECTED, device_registry_allowed(2, 1));
    TEST_ASSERT_EQUAL(DEV_COMMAND_REJECTED, device_registry_command(11, 99, 0, 34));
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_command(99, 1, 0, 34));
    TEST_ASSERT_EQUAL(DEV_UNREACHABLE, device_registry_command(13, 1, 0, 34));

    for (unsigned i = 1; i <= 4; ++i)
    {
        TEST_ASSERT_EQUAL(ERR_OK, device_registry_command(11, 1, (int32_t)i, (uint16_t)i));
    }
    TEST_ASSERT_EQUAL(DEV_COMMAND_REJECTED, device_registry_command(11, 1, 5, 5));

    for (unsigned i = 1; i <= 4; ++i)
    {
        Command c;
        TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(2, &c));
        TEST_ASSERT_EQUAL(i, c.argument);
        TEST_ASSERT_EQUAL(i, c.token);
        if (i == 1)
        {
            TEST_ASSERT_EQUAL(DEV_COMMAND_REJECTED,
                              device_registry_reply_from(1, c.token, 0, ERR_OK));
        }
        TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_reply_from(2, c.token, 0, ERR_OK));
    }
    Command c;
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(2, &c));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
}

static void test_full_width_reply_backpressure_and_wrong_driver(void)
{
    commands();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_submit(0, 100, 100000, 11, 1, -1234567));
    Command c;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(2, &c));
    TEST_ASSERT_EQUAL(-1234567, c.argument);
    TEST_ASSERT_EQUAL(DEV_COMMAND_REJECTED, device_registry_reply_from(3, c.token, 99, ERR_OK));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_reply_from(2, c.token, 0x12345678, 0x8001));
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_reply_from(2, c.token, 12, ERR_OK));
    uint32_t values[2];
    completion(100, values);
    TEST_ASSERT_EQUAL_HEX32(0x12345678, values[0]);
    TEST_ASSERT_EQUAL(0x8001, values[1]);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
}

static void test_timed_out_inflight_reply_cannot_complete_next_request(void)
{
    commands();
    Command old;
    Command next;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_submit(0, 100, 100000, 11, 1, 10));
    device_registry_next_command(2, &old);
    TEST_ASSERT_EQUAL(1, device_registry_cancel_operation(100));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_submit(0, 101, 100000, 11, 1, 20));
    device_registry_next_command(2, &next);
    TEST_ASSERT_NOT_EQUAL(old.token, next.token);
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_reply_from(2, old.token, 111, ERR_OK));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_reply_from(2, next.token, -222, ERR_OK));
    uint32_t values[2];
    completion(101, values);
    TEST_ASSERT_EQUAL((uint32_t)-222, values[0]);
    TEST_ASSERT_EQUAL(ERR_OK, values[1]);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
}

static void test_posted_reply_survives_cancel_until_notice_is_consumed(void)
{
    commands();
    Command c;
    HalCompletion notice;
    device_registry_submit(0, 100, 100000, 11, 1, 10);
    device_registry_next_command(2, &c);
    device_registry_reply_from(2, c.token, 111, ERR_OK);
    hal_queue_receive(commandQueue, &notice, 0);
    device_registry_round();
    TEST_ASSERT_EQUAL(2, device_registry_cancel_operation(100));
    device_registry_cancel_all();
    TEST_ASSERT_EQUAL(HAL_BUSY, device_registry_quiescent());
    uint32_t values[2];
    completion(100, values);
    TEST_ASSERT_EQUAL(0, values[0]);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, values[1]);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
}

static void test_queued_expiry_and_token_exhaustion_are_safe(void)
{
    commands();
    Command c;
    uint32_t values[2];
    device_registry_submit(0, 100, 100000, 11, 1, 0);
    simAdvanceUs(100000);
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(2, &c));
    completion(100, values);
    TEST_ASSERT_EQUAL(0, values[0]);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, values[1]);
    uint16_t first = 0;

    for (unsigned n = 1; n <= 2047; ++n)
    {
        TEST_ASSERT_EQUAL(ERR_OK,
                          device_registry_submit(0, (uint16_t)n, hal_time_us() + 100000, 11, 1, 0));
        TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(2, &c));
        if (n == 1)
        {
            first = c.token;
        }
        TEST_ASSERT_EQUAL(1, device_registry_cancel_operation((uint16_t)n));
    }
    TEST_ASSERT_EQUAL(DEV_COMMAND_REJECTED,
                      device_registry_submit(0, 3000, hal_time_us() + 100000, 11, 1, 0));
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_reply_from(2, first, 0, ERR_OK));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_submit(0, 3000, hal_time_us() + 100000, 11, 1, 0));
    TEST_ASSERT_EQUAL(1, device_registry_cancel_operation(3000));
    device_registry_cancel_all();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
}

static unsigned healthEvents;
static uint8_t lastEvent[6];

static void stateEvent(uint8_t local, const Event *event)
{
    (void)local;
    ++healthEvents;
    TEST_ASSERT_EQUAL(6, event->len);
    memcpy(lastEvent, event->data, 6);
}

static void healthSetup(uint16_t period)
{
    commands();
    uint8_t local;

    for (unsigned i = 0; i < 3; ++i)
    {
        OwnerId selectedOwner;
        if (i < 2)
        {
            selectedOwner = OWNER_PROTOTHREAD(i + 2);
        }
        else
        {
            selectedOwner = OWNER_CAN;
        }
        internal_bus_declare((uint16_t)(0x300 + i),
                             TOPIC_KIND_VALUE,
                             TOPIC_FORMAT_INT,
                             0,
                             selectedOwner,
                             period,
                             0,
                             &local);
    }
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_resolve_topics());
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_watch_topics());
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_start());
    uint8_t sub;
    internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_SYSTEM_ACTION, stateEvent, &sub);
    internal_bus_subscribe(TOPIC_DEVICE_STATE, sub, NULL);
    healthEvents = 0;
}

static DeviceEntry healthEntry(void)
{
    DeviceEntry e;
    device_registry_entry(0, &e);
    return e;
}

static void sample(void)
{
    const uint8_t value[4] = {
        42,
        0,
        0,
        0,
    };
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_publish(0x300, OWNER_PROTOTHREAD(2), value, 4));
}

static void test_three_errors_then_good_value_recovers_and_emits_exact_payload(void)
{
    healthSetup(100);
    sample();
    TEST_ASSERT_EQUAL(DEVICE_STARTING, healthEntry().state);
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, healthEntry().state);
    TEST_ASSERT_EQUAL(1, healthEvents);
    TEST_ASSERT_EQUAL(11, lastEvent[0]);
    TEST_ASSERT_EQUAL(0, lastEvent[1]);
    TEST_ASSERT_EQUAL(DEVICE_READY, lastEvent[2]);
    TEST_ASSERT_EQUAL(0, lastEvent[3]);
    Command command;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_report_error(2, 0x8001));
    TEST_ASSERT_EQUAL(DEVICE_RETRYING, healthEntry().state);
    TEST_ASSERT_EQUAL(1, healthEntry().retries);
    simAdvanceUs(150000);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(2, &command));
    TEST_ASSERT_EQUAL_HEX16(0xffff, command.command);
    TEST_ASSERT_EQUAL(0, command.token);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_report_error(2, 0x8002));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(2, &command));
    TEST_ASSERT_EQUAL_HEX16(0xffff, command.command);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_report_error(2, 0x8002));
    TEST_ASSERT_EQUAL(DEVICE_ERROR, healthEntry().state);
    TEST_ASSERT_EQUAL(3, healthEntry().retries);
    TEST_ASSERT_EQUAL(4, healthEvents);
    TEST_ASSERT_EQUAL(2, lastEvent[4]);
    TEST_ASSERT_EQUAL(0x80, lastEvent[5]);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_report_error(2, 0x8002));
    TEST_ASSERT_EQUAL(DEVICE_ERROR, healthEntry().state);
    TEST_ASSERT_EQUAL(3, healthEntry().retries);
    TEST_ASSERT_EQUAL(4, healthEvents);
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(2, &command));
    sample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, healthEntry().state);
    TEST_ASSERT_EQUAL(0, healthEntry().retries);
    TEST_ASSERT_EQUAL(ERR_OK, healthEntry().last_error);
    TEST_ASSERT_EQUAL(5, healthEvents);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, device_registry_report_error(2, HAL_IO));
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_report_error(9, 0x8001));
}

static void test_old_good_publication_cannot_undo_a_later_error(void)
{
    healthSetup(0);
    sample();
    device_registry_report_error(2, 0x8001);
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_RETRYING, healthEntry().state);
    sample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, healthEntry().state);
    Command command;
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(2, &command));
}

static void test_stale_periodic_data_retries_at_cadence_then_recovers(void)
{
    healthSetup(100);
    sample();
    device_registry_round();

    for (unsigned n = 1; n <= 3; ++n)
    {
        uint64_t selectedUs;
        if (n == 1)
        {
            selectedUs = 1000001;
        }
        else
        {
            selectedUs = 1000000;
        }
        simAdvanceUs(selectedUs);
        internal_bus_check_quality();
        device_registry_round();
        TEST_ASSERT_EQUAL(n, healthEntry().retries);
        UNITY_INT selectedExpected;
        if (n < 3)
        {
            selectedExpected = DEVICE_RETRYING;
        }
        else
        {
            selectedExpected = DEVICE_ERROR;
        }
        TEST_ASSERT_EQUAL(selectedExpected, healthEntry().state);
        if (n < 3)
        {
            Command c;
            TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(2, &c));
        }
    }
    TEST_ASSERT_EQUAL(DEV_DRIVER_ERROR, healthEntry().last_error);
    sample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, healthEntry().state);
    TEST_ASSERT_EQUAL(0, healthEntry().retries);
}

static void test_nonperiodic_topics_do_not_invent_faults(void)
{
    healthSetup(0);
    sample();
    device_registry_round();
    simAdvanceUs(5000000);
    internal_bus_check_quality();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, healthEntry().state);
    TEST_ASSERT_EQUAL(0, healthEntry().retries);
}

static void test_pause_stop_and_restart_rearm_periodic_health(void)
{
    healthSetup(100);
    sample();
    device_registry_round();
    device_registry_pause(1);
    simAdvanceUs(10000000);
    internal_bus_check_quality();
    device_registry_round();
    TEST_ASSERT_EQUAL(0, healthEntry().retries);
    device_registry_pause(0);
    device_registry_round();
    TEST_ASSERT_EQUAL(0, healthEntry().retries);
    simAdvanceUs(500000);
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, healthEntry().state);
    sample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, healthEntry().state);
    device_registry_cancel_all();
    simAdvanceUs(5000000);
    device_registry_round();
    TEST_ASSERT_EQUAL(0, healthEntry().retries);
    device_registry_start();
    TEST_ASSERT_EQUAL(DEVICE_STARTING, healthEntry().state);
    sample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, healthEntry().state);
}

static void test_retry_waits_for_queue_space_and_good_read_cancels_pending_resets(void)
{
    healthSetup(100);

    for (unsigned n = 1; n <= 4; ++n)
    {
        TEST_ASSERT_EQUAL(ERR_OK, device_registry_command(11, 1, n, (uint16_t)n));
    }
    device_registry_report_error(2, 0x8001);
    device_registry_report_error(2, 0x8001);
    Command c;
    device_registry_next_command(2, &c);
    TEST_ASSERT_EQUAL(1, c.command);
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_reply_from(2, c.token, 0, ERR_OK));
    device_registry_round();
    device_registry_next_command(2, &c);
    TEST_ASSERT_EQUAL_HEX16(0xffff, c.command);
    sample();
    device_registry_round();

    for (unsigned n = 0; n < 3; ++n)
    {
        TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(2, &c));
        TEST_ASSERT_EQUAL(1, c.command);
        device_registry_reply_from(2, c.token, 0, ERR_OK);
    }
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(2, &c));
}

static void test_startup_waits_for_the_actual_periodic_stale_window(void)
{
    healthSetup(2000);
    simAdvanceUs(1000000);
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_STARTING, healthEntry().state);
    TEST_ASSERT_EQUAL(0, healthEntry().retries);
    simAdvanceUs(5000000);
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_RETRYING, healthEntry().state);
    TEST_ASSERT_EQUAL(1, healthEntry().retries);
    sample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, healthEntry().state);
}

static void test_remote_reachability_is_queued_and_scoped_without_touching_local_drivers(void)
{
    build();
    DeviceState state;
    DeviceEntry entry;
    device_registry_status(13, &state);
    TEST_ASSERT_EQUAL(DEVICE_UNREACHABLE, state);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_set_board_reachable(99, 1));
    device_registry_status(13, &state);
    TEST_ASSERT_EQUAL(DEVICE_UNREACHABLE, state);
    device_registry_round();
    device_registry_status(13, &state);
    TEST_ASSERT_EQUAL(DEVICE_STARTING, state);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_set_board_reachable(99, 0));
    device_registry_status(13, &state);
    TEST_ASSERT_EQUAL(DEVICE_UNREACHABLE, state);
    device_registry_entry(2, &entry);
    TEST_ASSERT_EQUAL(DEV_UNREACHABLE, entry.last_error);
    device_registry_round();
    device_registry_detach();
    device_registry_status(13, &state);
    TEST_ASSERT_EQUAL(DEVICE_UNREACHABLE, state);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_set_board_reachable(42, 0));
    device_registry_round();
    device_registry_status(11, &state);
    TEST_ASSERT_EQUAL(DEVICE_STARTING, state);
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_entry(255, &entry));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, device_registry_set_board_reachable(0, 0));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, device_registry_set_board_reachable(99, 2));
}

static void remoteBinding(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_received(0x302, 1));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_sharing(0x302, TOPIC_ROLE_RECEIVED, 7));
}

static void remoteSample(void)
{
    Topic topic;
    uint32_t epoch;
    uint32_t version;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_sharing_state(0x302, &topic, &epoch, &version));
    ReceivedTopic binding = {.program_epoch = epoch,
                             .sharing_version = version,
                             .can_channel = topic.can_channel,
                             .source_board = topic.source_board};
    const uint8_t bytes[] = {
        55,
        0,
        0,
        0,
    };
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_publish_received(0x302, &binding, bytes, 4, hal_time_us(), QUALITY_GOOD));
}

static DeviceEntry remoteEntry(void)
{
    DeviceEntry e;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_entry(2, &e));
    return e;
}

static void test_remote_good_value_and_loss_recovery_need_a_new_admitted_publication(void)
{
    healthSetup(100);
    remoteBinding();
    device_registry_set_board_reachable(99, 1);
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_STARTING, remoteEntry().state);
    remoteSample();
    TEST_ASSERT_EQUAL(DEVICE_STARTING, remoteEntry().state);
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, remoteEntry().state);
    TEST_ASSERT_EQUAL(13, lastEvent[0]);
    device_registry_set_board_reachable(99, 0);
    remoteSample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_UNREACHABLE, remoteEntry().state);
    device_registry_set_board_reachable(99, 1);
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_STARTING, remoteEntry().state);
    device_registry_set_board_reachable(99, 0);
    device_registry_set_board_reachable(99, 1);
    remoteSample();
    device_registry_round();
    TEST_ASSERT_EQUAL(
        DEVICE_READY,
        remoteEntry().state); /* New data after admission, before mailbox drain, is retained. */
    device_registry_set_board_reachable(99, 0);
    device_registry_set_board_reachable(99, 1);
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_STARTING,
                      remoteEntry().state); /* A coalesced loss cannot retain old READY. */
    remoteSample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, remoteEntry().state);
}

static void test_remote_periodic_stale_faults_do_not_queue_local_reinitialization(void)
{
    healthSetup(100);
    remoteBinding();
    device_registry_set_board_reachable(99, 1);
    device_registry_round();
    remoteSample();
    device_registry_round();

    for (unsigned n = 1; n <= 3; n++)
    {
        uint64_t selectedUs2;
        if (n == 1)
        {
            selectedUs2 = 1000001;
        }
        else
        {
            selectedUs2 = 1000000;
        }
        simAdvanceUs(selectedUs2);
        internal_bus_check_quality();
        device_registry_round();
        DeviceEntry e = remoteEntry();
        TEST_ASSERT_EQUAL(n, e.retries);
        UNITY_INT selectedExpected2;
        if (n < 3)
        {
            selectedExpected2 = DEVICE_RETRYING;
        }
        else
        {
            selectedExpected2 = DEVICE_ERROR;
        }
        TEST_ASSERT_EQUAL(selectedExpected2, e.state);

        for (unsigned q = 0; q < 4; q++)
        {
            TEST_ASSERT_EQUAL(0, e.commands[q].command);
            TEST_ASSERT_EQUAL(0, e.commands[q].token);
        }
    }
    remoteSample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, remoteEntry().state);
    TEST_ASSERT_EQUAL(0, remoteEntry().retries);
    device_registry_set_board_reachable(99, 0);
    device_registry_round();
    simAdvanceUs(10000000);
    internal_bus_check_quality();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_UNREACHABLE, remoteEntry().state);
    TEST_ASSERT_EQUAL(0, remoteEntry().retries);
}

static void test_remote_local_role_and_cached_samples_do_not_prove_a_received_device_ready(void)
{
    healthSetup(0);
    device_registry_set_board_reachable(99, 1);
    device_registry_round();
    const uint8_t bytes[] = {
        55,
        0,
        0,
        0,
    };
    internal_bus_publish(0x302, OWNER_CAN, bytes, 4);
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_STARTING, remoteEntry().state);
    remoteBinding();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_STARTING, remoteEntry().state);
    remoteSample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, remoteEntry().state);
    device_registry_cancel_all();
    device_registry_start();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_STARTING, remoteEntry().state);
    remoteSample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, remoteEntry().state);
}

static uint8_t transitionDuringObserver;

static void transitionBeforeHealthObserver(uint8_t local, const Event *event,
                                           const PublishObservation *observation)
{
    (void)local;
    (void)event;
    (void)observation;
    if (transitionDuringObserver == 1)
    {
        transitionDuringObserver = 0;
        device_registry_set_board_reachable(99, 0);
        device_registry_set_board_reachable(99, 1);
    }
    else if (transitionDuringObserver == 2)
    {
        transitionDuringObserver = 0;
        device_registry_round();
    }
}

static void test_delayed_pre_return_observation_cannot_prove_remote_freshness(void)
{
    test_reset_all();
    internal_bus_init();
    uint8_t first;
    TEST_ASSERT_EQUAL(
        ERR_OK, internal_bus_add_observer(OWNER_FLOW, transitionBeforeHealthObserver, &first));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_init());
    healthSetup(0);
    remoteBinding();
    internal_bus_subscribe(0x302, first, NULL);
    device_registry_set_board_reachable(99, 1);
    device_registry_round();
    remoteSample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, remoteEntry().state);
    transitionDuringObserver = 1;
    remoteSample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_STARTING, remoteEntry().state);
    remoteSample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, remoteEntry().state);
    device_registry_set_board_reachable(99, 0);
    device_registry_round();
    device_registry_set_board_reachable(99, 1);
    transitionDuringObserver = 2;
    remoteSample();
    device_registry_round();
    TEST_ASSERT_EQUAL(DEVICE_READY, remoteEntry().state);
    /* The new commit survived a mailbox drain before its health observer ran. */
}

static void test_health_observer_registration_failure_releases_its_big_memory(void)
{
    test_reset_all();
    internal_bus_init();
    uint8_t subscriber;
    unsigned count = 0;

    while (internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_PROTOTHREAD, NULL, &subscriber) ==
           ERR_OK)
    {
        count++;
    }
    TEST_ASSERT_GREATER_THAN(0, count);
    uint32_t before;
    uint32_t after;
    simBigMemoryUsage(&before, NULL);
    TEST_ASSERT_EQUAL(BUS_TABLE_FULL, device_registry_init());
    simBigMemoryUsage(&after, NULL);
    TEST_ASSERT_EQUAL(before, after);
}
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
static void test_psram_high_token_clear_and_posted_late_retire(void)
{
    commands();
    TEST_ASSERT_EQUAL(0, registry.tokenUsed);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_command(11, 1, 0, 65535));
    TEST_ASSERT_EQUAL(1, registry.tokenUsed);
    TEST_ASSERT_TRUE(REGISTRY_TOKENS[8191] & 128u);
    TEST_ASSERT_EQUAL(DEV_COMMAND_REJECTED, device_registry_command(11, 1, 0, 65535));
    TEST_ASSERT_EQUAL(1, registry.tokenUsed);
    device_registry_cancel_all();
    TEST_ASSERT_EQUAL(0, registry.tokenUsed);
    TEST_ASSERT_EQUAL(0, REGISTRY_TOKENS[8191]);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
    Command cmd;
    HalCompletion notice;
    uint32_t values[2];
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_submit(0, 100, 100000, 11, 1, 10));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(2, &cmd));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_reply_from(2, cmd.token, 111, ERR_OK));
    (void)hal_queue_receive(commandQueue, &notice, 0);
    device_registry_round();
    device_registry_cancel_all();
    TEST_ASSERT_EQUAL(0, registry.tokenUsed);
    TEST_ASSERT_EQUAL(HAL_BUSY, device_registry_quiescent());
    completion(100, values);
    TEST_ASSERT_EQUAL(0, registry.tokenUsed);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
}

static void test_psram_allocation_failure_keeps_registry_unusable(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    uint32_t before;
    uint32_t after;
    simBigMemoryUsage(&before, NULL);
    simSetBigMemoryLimit(before + 8191);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, device_registry_init());
    TEST_ASSERT_NULL(registry.lock);
    TEST_ASSERT_NULL(registry.token_storage);
    simBigMemoryUsage(&after, NULL);
    TEST_ASSERT_EQUAL(before, after);
}

static void test_psram_init_reuses_same_boot_storage(void)
{
    void *saved = registry.token_storage;
    uint32_t before;
    uint32_t after;
    simBigMemoryUsage(&before, NULL);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_init());
    TEST_ASSERT_EQUAL_PTR(saved, registry.token_storage);
    simBigMemoryUsage(&after, NULL);
    TEST_ASSERT_EQUAL(before, after);
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
    RUN_TEST(test_psram_high_token_clear_and_posted_late_retire);
    RUN_TEST(test_psram_allocation_failure_keeps_registry_unusable);
    RUN_TEST(test_psram_init_reuses_same_boot_storage);
#endif
    RUN_TEST(test_health_observer_registration_failure_releases_its_big_memory);
    RUN_TEST(test_delayed_pre_return_observation_cannot_prove_remote_freshness);
    RUN_TEST(test_remote_good_value_and_loss_recovery_need_a_new_admitted_publication);
    RUN_TEST(test_remote_periodic_stale_faults_do_not_queue_local_reinitialization);
    RUN_TEST(test_remote_local_role_and_cached_samples_do_not_prove_a_received_device_ready);
    RUN_TEST(test_remote_reachability_is_queued_and_scoped_without_touching_local_drivers);
    RUN_TEST(test_three_errors_then_good_value_recovers_and_emits_exact_payload);
    RUN_TEST(test_old_good_publication_cannot_undo_a_later_error);
    RUN_TEST(test_stale_periodic_data_retries_at_cadence_then_recovers);
    RUN_TEST(test_nonperiodic_topics_do_not_invent_faults);
    RUN_TEST(test_pause_stop_and_restart_rearm_periodic_health);
    RUN_TEST(test_startup_waits_for_the_actual_periodic_stale_window);
    RUN_TEST(test_retry_waits_for_queue_space_and_good_read_cancels_pending_resets);
    RUN_TEST(test_command_fifo_bounds_and_descriptor_authority);
    RUN_TEST(test_full_width_reply_backpressure_and_wrong_driver);
    RUN_TEST(test_timed_out_inflight_reply_cannot_complete_next_request);
    RUN_TEST(test_posted_reply_survives_cancel_until_notice_is_consumed);
    RUN_TEST(test_queued_expiry_and_token_exhaustion_are_safe);
    RUN_TEST(test_local_remote_and_unknown_ids);
    RUN_TEST(test_binding_and_one_instance_per_device);
    RUN_TEST(test_invalid_topology_is_transactional);
    RUN_TEST(test_topic_resolution_requires_all_consecutive_local_slots);
    return UNITY_END();
}
