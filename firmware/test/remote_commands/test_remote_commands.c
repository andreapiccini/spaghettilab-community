/** DEV-04: independent CAN framing and retained Runtime completion. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "device_registry.h"
#include "interpreter.h"
#include "scheduler.h"
#include "device_commands_sbp.h"
#include "can_bridge.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "settings.h"
#include "sim_control.h"
#include "hal_platform_services.h"
#include "error_codes.h"
static HalQueue *runtime;
static HalQueue *can;
static uint8_t peer;
static uint8_t local;
static uint8_t available;
static uint32_t lifetime;
static uint8_t alternate[2];
static uint64_t frameTime;
static const uint8_t commands[] = {
    1,
    0,
    1,
    0,
};

static ErrorCode resolve(uint64_t uid, uint8_t node, DeviceRemotePeer *out)
{
    if (!available)
    {
        return DEV_UNREACHABLE;
    }
    uint8_t nodes[] = {
        peer,
        alternate[0],
        alternate[1],
    };

    for (unsigned i = 0; i < 3; i++)
    {
        if (nodes[i] && (!uid || uid == 99u + i) && (node == 255 || node == nodes[i]))
        {
            *out = (DeviceRemotePeer){.board = 99u + i, .node = nodes[i], .lifetime = lifetime};
            return ERR_OK;
        }
    }
    return DEV_UNREACHABLE;
}

void setUp(void)
{
    test_reset_all();
    can_bridge_startup_reset();
    internal_bus_init();
    diagnostics_init(0);
    settings_init();
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(HalCompletion), &runtime));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(CanFrame), &can));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_init(can));
    simAdvanceUs(2101000);
    can_bridge_node_id(&local);
    if (local == 1)
    {
        peer = 2;
    }
    else
    {
        peer = 1;
    }
    available = 1;
    lifetime = 1;
    alternate[0] = alternate[1] = 0;
    frameTime = UINT64_MAX;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_init());
    device_registry_bind_remote(resolve);
    device_registry_bind_queue(runtime);
    DeviceDescription device = {.device_id = 13,
                                .class_id = 5,
                                .board = 99,
                                .driver_chapter = 0xffff,
                                .bus = 0xff,
                                .address = 0xffff,
                                .rows = {0xff, 0xff, 0xff}};
    DeviceDescription devices[2] = {
        device,
        device,
    };
    devices[1].device_id = 11;
    devices[1].board = 42;
    devices[1].driver_chapter = 1;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(devices, 2, 42));
    device_registry_set_instance(11, 3);
    device_registry_load_commands(commands, 1);
    device_registry_set_board_reachable(99, 1);
    device_registry_round();
    device_registry_start();
    CanFrame stale;

    while (simCanTake(&stale))
    {
    }
}

void tearDown(void)
{
    device_registry_cancel_all();
}

static void submit(uint16_t operation)
{
    TEST_ASSERT_EQUAL(
        ERR_OK, device_registry_submit(0, operation, hal_time_us() + 100000, 13, 1, -123456789));
    device_registry_round();
}

static uint8_t query(uint8_t *tid, uint8_t payload[10])
{
    can_bridge_round();
    CanFrame frame;
    unsigned size = 0;

    while (simCanTake(&frame))
    {
        if ((frame.id & (1u << 25)) && (frame.id & (1u << 24)) && ((frame.id >> 14) & 511) == 201 &&
            ((frame.id >> 7) & 127) == peer)
        {
            unsigned n = frame.len - 1;
            TEST_ASSERT_LESS_OR_EQUAL(10, size + n);
            memcpy(payload + size, frame.data, n);
            size += n;
            *tid = frame.data[n] & 31;
        }
    }
    return (uint8_t)size;
}

static void response(uint8_t source, uint8_t tid, int32_t result, uint16_t status)
{
    CanFrame f = {.id = (2u << 26) | (1u << 25) | (201u << 14) | ((uint32_t)local << 7) | source,
                  .len = 7,
                  .timestamp_us = hal_time_us()};

    for (unsigned i = 0; i < 4; i++)
    {
        f.data[i] = (uint8_t)((uint32_t)result >> (8 * i));
    }
    f.data[4] = (uint8_t)status;
    f.data[5] = (uint8_t)(status >> 8);
    f.data[6] = (uint8_t)(0xe0 | tid);
    simCanInject(&f);

    while (hal_queue_receive(can, &f, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&f));
    }
}

static void result(uint16_t operation, int32_t value, ErrorCode status)
{
    device_registry_round();
    HalCompletion c;
    uint8_t found = 0;

    while (hal_queue_receive(runtime, &c, 0) == ERR_OK)
    {
        if (c.operation_id)
        {
            TEST_ASSERT_EQUAL(operation, c.operation_id);
            found = 1;
        }
    }
    TEST_ASSERT_TRUE(found);
    uint32_t values[2];
    TEST_ASSERT_TRUE(device_registry_take_result(operation, values));
    TEST_ASSERT_EQUAL_HEX32((uint32_t)value, values[0]);
    TEST_ASSERT_EQUAL(status, values[1]);
}

static void test_remote_wire_command_and_signed_result_only_complete_in_runtime(void)
{
    submit(51);
    uint8_t tid;
    uint8_t data[10];
    TEST_ASSERT_EQUAL(10, query(&tid, data));
    const uint8_t expected[] = {
        13,
        0,
        1,
        0,
        0xeb,
        0x32,
        0xa4,
        0xf8,
    };
    TEST_ASSERT_EQUAL_MEMORY(expected, data, 8);
    response(peer, tid, -777, 0x8123);
    HalCompletion c;

    while (hal_queue_receive(runtime, &c, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(0, c.operation_id);
    }
    result(51, -777, 0x8123);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
}

static void test_timeout_and_peer_lifetime_change_are_unreachable(void)
{
    submit(52);
    uint8_t tid;
    uint8_t data[10];
    TEST_ASSERT_EQUAL(10, query(&tid, data));
    TEST_ASSERT_EQUAL(DEV_UNREACHABLE, device_registry_timeout_status(52));
    simAdvanceUs(100000);
    can_bridge_round();
    result(52, 0, DEV_UNREACHABLE);
    submit(53);
    TEST_ASSERT_EQUAL(10, query(&tid, data));
    lifetime++;
    response(peer, tid, 999, ERR_OK);
    result(53, 0, DEV_UNREACHABLE);
}

static void test_cancellation_purges_unsent_request_and_old_reply_cannot_resume(void)
{
    submit(54);
    TEST_ASSERT_EQUAL(1, device_registry_cancel_operation(54));
    device_registry_round();
    uint8_t tid = 0;
    uint8_t data[10];
    TEST_ASSERT_EQUAL(0, query(&tid, data));
    submit(55);
    TEST_ASSERT_EQUAL(10, query(&tid, data));
    response(peer, (uint8_t)((tid + 31) & 31), 999, ERR_OK);
    device_registry_round();
    uint32_t values[2];
    TEST_ASSERT_FALSE(device_registry_take_result(55, values));
    /* A new source session avoids poisoning the independent peer's transfer history. */
    simAdvanceUs(100000);
    can_bridge_round();
    result(55, 0, DEV_UNREACHABLE);
}

static void test_loss_mailbox_blocks_pending_and_new_commands(void)
{
    submit(56);
    uint8_t tid;
    uint8_t data[10];
    TEST_ASSERT_EQUAL(10, query(&tid, data));
    device_registry_set_board_reachable(99, 0);
    result(56, 0, DEV_UNREACHABLE);
    TEST_ASSERT_EQUAL(DEV_UNREACHABLE,
                      device_registry_submit(0, 57, hal_time_us() + 100000, 13, 1, 0));
}

static uint16_t crc16(const uint8_t *bytes, unsigned size)
{
    uint16_t crc = 0xffff;

    for (unsigned i = 0; i < size; i++)
    {
        crc ^= (uint16_t)bytes[i] << 8;

        for (unsigned b = 0; b < 8; b++)
        {
            if (crc & 0x8000)
            {
                crc = (uint16_t)((crc << 1) ^ 0x1021);
            }
            else
            {
                crc = (uint16_t)(crc << 1);
            }
        }
    }
    return crc;
}

static void incomingRequestSource(uint8_t source, uint16_t device, uint16_t command,
                                  int32_t argument, uint8_t tid, uint8_t extra)
{
    uint8_t bytes[11] = {
        (uint8_t)device,
        (uint8_t)(device >> 8),
        (uint8_t)command,
        (uint8_t)(command >> 8),
    };

    for (unsigned i = 0; i < 4; i++)
    {
        bytes[4 + i] = (uint8_t)((uint32_t)argument >> (8 * i));
    }
    unsigned total = 8 + extra;
    if (extra)
    {
        bytes[8] = 0x5a;
    }
    uint16_t crc = crc16(bytes, total);
    bytes[total++] = (uint8_t)(crc >> 8);
    bytes[total++] = (uint8_t)crc;
    unsigned at = 0;
    unsigned index = 0;

    while (at < total)
    {
        uint64_t selectedTimestampUs;
        if (frameTime == UINT64_MAX)
        {
            selectedTimestampUs = hal_time_us();
        }
        else
        {
            selectedTimestampUs = frameTime;
        }
        CanFrame f = {.id = (2u << 26) | (1u << 25) | (1u << 24) | (201u << 14) |
                            ((uint32_t)local << 7) | source,
                      .timestamp_us = selectedTimestampUs};
        unsigned n = total - at;
        if (n > 7)
        {
            n = 7;
        }
        memcpy(f.data, bytes + at, n);
        at += n;
        uint32_t selectedFlags = (tid);
        if (!index)
        {
            selectedFlags |= 0x80;
        }
        if (at == total)
        {
            selectedFlags |= 0x40;
        }
        if (!(index & 1))
        {
            selectedFlags |= 0x20;
        }
        f.data[n] = (uint8_t)(selectedFlags);
        f.len = n + 1;
        simCanInject(&f);
        index++;
    }
    CanFrame f;

    while (hal_queue_receive(can, &f, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&f));
    }
}

static void incomingRequestSize(uint16_t device, uint16_t command, int32_t argument, uint8_t tid,
                                uint8_t extra)
{
    incomingRequestSource(peer, device, command, argument, tid, extra);
}

static void incomingRequest(uint16_t device, uint16_t command, int32_t argument, uint8_t tid)
{
    incomingRequestSize(device, command, argument, tid, 0);
}

static uint8_t incomingResultTo(uint8_t destination, uint8_t wanted, int32_t value,
                                ErrorCode status)
{
    can_bridge_round();
    CanFrame f;
    uint8_t found = 0;

    while (simCanTake(&f))
    {
        if ((f.id & (1u << 25)) && !(f.id & (1u << 24)) && ((f.id >> 14) & 511) == 201)
        {
            TEST_ASSERT_EQUAL(wanted, f.data[f.len - 1] & 31);
            TEST_ASSERT_EQUAL(7, f.len);
            TEST_ASSERT_EQUAL(destination, (f.id >> 7) & 127);
            int32_t result = (int32_t)((uint32_t)f.data[0] | ((uint32_t)f.data[1] << 8) |
                                       ((uint32_t)f.data[2] << 16) | ((uint32_t)f.data[3] << 24));
            TEST_ASSERT_EQUAL(value, result);
            TEST_ASSERT_EQUAL(status, f.data[4] | ((uint16_t)f.data[5] << 8));
            found = 1;
        }
    }
    return found;
}

static uint8_t incomingResult(uint8_t wanted, int32_t value, ErrorCode status)
{
    return incomingResultTo(peer, wanted, value, status);
}

static void test_incoming_request_enters_driver_only_in_runtime_and_returns_status(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_remote_can_init());
    incomingRequest(11, 1, -17, 0);
    Command c;
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(3, &c));
    device_registry_round();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &c));
    TEST_ASSERT_EQUAL(-17, c.argument);
    TEST_ASSERT_EQUAL(1, c.command);
    TEST_ASSERT_EQUAL(DEV_COMMAND_REJECTED, device_registry_reply_from(2, c.token, 123, ERR_OK));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_reply_from(3, c.token, -999, 0x8123));
    TEST_ASSERT_FALSE(incomingResult(0, 0, 0));
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(0, -999, 0x8123));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
}

static void test_incoming_unknown_rejected_command_and_remote_target_do_not_forward(void)
{
    device_registry_remote_can_init();
    incomingRequest(99, 1, 0, 0);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(0, 0, DEV_UNKNOWN));
    incomingRequest(11, 2, 0, 1);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(1, 0, DEV_COMMAND_REJECTED));
    incomingRequest(13, 1, 0, 2);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(2, 0, DEV_UNREACHABLE));
}

static void test_incoming_timeout_tombstone_and_identity_change_never_replay_driver_command(void)
{
    device_registry_remote_can_init();
    incomingRequest(11, 1, 123, 0);
    device_registry_round();
    Command c;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &c));
    simAdvanceUs(100001);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(0, 0, DEV_UNREACHABLE));
    TEST_ASSERT_EQUAL(HAL_BUSY, device_registry_quiescent());
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_reply_from(3, c.token, 999, ERR_OK));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
    TEST_ASSERT_FALSE(incomingResult(0, 0, 0));
    incomingRequest(11, 1, 456, 1);
    lifetime++;
    device_registry_round();
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(3, &c));
    TEST_ASSERT_FALSE(incomingResult(1, 0, 0));
}

static void test_oversized_and_stopped_requests_never_enter_driver_fifo(void)
{
    device_registry_remote_can_init();
    incomingRequestSize(11, 1, 123, 0, 1);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(0, 0, COM_INVALID_MESSAGE));
    Command c;
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(3, &c));
    device_registry_cancel_all();
    incomingRequest(11, 1, 456, 1);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(1, 0, DEV_UNREACHABLE));
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(3, &c));
    device_registry_start();
    incomingRequest(11, 1, 789, 2);
    device_registry_round();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &c));
    TEST_ASSERT_EQUAL(789, c.argument);
    device_registry_reply_from(3, c.token, 789, ERR_OK);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(2, 789, ERR_OK));
}

static ProtothreadContext *context(uint8_t pt)
{
    ProtothreadContext *ctx = NULL;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(pt, &ctx));
    return ctx;
}

static void vmPackage(void)
{
    interpreter_init();
    scheduler_init(NULL);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(device_commands_sbp, sizeof device_commands_sbp));
    const uint8_t *index = device_commands_sbp + 16 + 6 * 8;
    uint32_t offset = (uint32_t)index[0] | ((uint32_t)index[1] << 8) | ((uint32_t)index[2] << 16) |
                      ((uint32_t)index[3] << 24);
    uint16_t count = (uint16_t)(index[4] | ((uint16_t)index[5] << 8));
    device_registry_load_commands(device_commands_sbp + offset, count);
    context(1)->state = PT_DONE;
    DeviceDescription device = {.device_id = 7,
                                .class_id = 5,
                                .board = 99,
                                .driver_chapter = 0xffff,
                                .bus = 0xff,
                                .address = 0xffff,
                                .rows = {0xff, 0xff, 0xff}};
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(&device, 1, 42));
    device_registry_set_board_reachable(99, 1);
    device_registry_round();
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_declare(
            0x500, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_PROTOTHREAD(0), 0, 0, NULL));
}

static void vmRound(unsigned us)
{
    for (unsigned at = 0; at < us; at += 1000)
    {
        simAdvanceUs(1000);
        HalCompletion c;

        while (hal_queue_receive(runtime, &c, 0) == ERR_OK)
        {
            if (c.operation_id)
            {
                TEST_ASSERT_EQUAL(ERR_OK,
                                  scheduler_operation_done(c.operation_id, c.status, c.length));
            }
        }
        device_registry_round();
        scheduler_round();
        device_registry_round();
        can_bridge_round();
    }
}

static void test_vm_remote_success_keeps_the_same_device_command_service(void)
{
    vmPackage();
    vmRound(5000);
    TEST_ASSERT_EQUAL(PT_WAITING, context(0)->state);
    uint8_t tid;
    uint8_t bytes[10];
    TEST_ASSERT_EQUAL(10, query(&tid, bytes));
    TEST_ASSERT_EQUAL(7, bytes[0]);
    response(peer, tid, -777, ERR_OK);
    vmRound(10000);
    TEST_ASSERT_EQUAL(PT_DONE, context(0)->state);
    TEST_ASSERT_EQUAL(ERR_OK, context(0)->locals[0]);
    TEST_ASSERT_EQUAL_HEX32((uint32_t)-777, context(0)->locals[1]);
}

static void test_vm_remote_timeout_reports_unreachable_instead_of_local_driver_timeout(void)
{
    vmPackage();
    vmRound(120000);
    TEST_ASSERT_EQUAL(PT_DONE, context(0)->state);
    TEST_ASSERT_EQUAL(DEV_UNREACHABLE, context(0)->locals[0]);
    TEST_ASSERT_EQUAL(0, context(0)->locals[1]);
}

static void test_three_attempts_keep_same_wire_request_and_original_deadline(void)
{
    submit(71);
    uint8_t tid;
    uint8_t first[10];
    uint8_t next[10];
    uint8_t again;
    TEST_ASSERT_EQUAL(10, query(&tid, first));
    simAdvanceUs(33334);
    device_registry_round();
    TEST_ASSERT_EQUAL(10, query(&again, next));
    TEST_ASSERT_EQUAL(tid, again);
    TEST_ASSERT_EQUAL_MEMORY(first, next, 10);
    simAdvanceUs(33334);
    device_registry_round();
    TEST_ASSERT_EQUAL(10, query(&again, next));
    TEST_ASSERT_EQUAL(tid, again);
    TEST_ASSERT_EQUAL_MEMORY(first, next, 10);
    simAdvanceUs(33334);
    result(71, 0, DEV_UNREACHABLE);
    TEST_ASSERT_EQUAL(0, query(&again, next));
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, can_bridge_retry_command(peer, tid));
}

static void test_reply_retries_and_old_out_of_order_requests_never_execute_twice(void)
{
    device_registry_remote_can_init();
    incomingRequest(11, 1, 55, 0);
    device_registry_round();
    Command c;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &c));
    incomingRequest(11, 1, 55, 0);
    device_registry_round();
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(3, &(Command){0}));
    device_registry_reply_from(3, c.token, 1234, 0x8123);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(0, 1234, 0x8123));
    incomingRequest(11, 1, 55, 0);
    TEST_ASSERT_TRUE(incomingResult(0, 1234, 0x8123));
    incomingRequest(11, 1, 66, 1);
    device_registry_round();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &c));
    device_registry_reply_from(3, c.token, 5678, ERR_OK);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(1, 5678, ERR_OK));
    /* libcanard may accept an older TID after a newer complete transfer. */
    incomingRequest(11, 1, 55, 0);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(0, 1234, 0x8123));
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(3, &c));
}

static void test_replay_survives_stop_as_tombstone_and_cannot_run_after_restart(void)
{
    device_registry_remote_can_init();
    incomingRequest(11, 1, 55, 0);
    device_registry_round();
    Command c;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &c));
    device_registry_reply_from(3, c.token, 1234, ERR_OK);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(0, 1234, ERR_OK));
    device_registry_cancel_all();
    device_registry_start();
    incomingRequest(11, 1, 55, 0);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(0, 0, DEV_UNREACHABLE));
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(3, &c));
}

static void test_transfer_id_wrap_waits_instead_of_accepting_an_old_response(void)
{
    uint8_t tid;
    uint8_t bytes[10];

    for (unsigned i = 0; i < 32; i++)
    {
        submit((uint16_t)(100 + i));
        TEST_ASSERT_EQUAL(10, query(&tid, bytes));
        TEST_ASSERT_EQUAL(i, tid);
        response(peer, tid, (int32_t)i, ERR_OK);
        result((uint16_t)(100 + i), (int32_t)i, ERR_OK);
        simAdvanceUs(100);
    }
    submit(132);
    TEST_ASSERT_EQUAL(0, query(&tid, bytes));
    response(peer, 0, 999, ERR_OK);
    device_registry_round();
    uint32_t values[2];
    TEST_ASSERT_FALSE(device_registry_take_result(132, values));
    simAdvanceUs(100000);
    result(132, 0, DEV_UNREACHABLE);
    simAdvanceUs(2200000);
    submit(133);
    TEST_ASSERT_EQUAL(10, query(&tid, bytes));
    TEST_ASSERT_EQUAL(0, tid);
    response(peer, tid, 777, ERR_OK);
    result(133, 777, ERR_OK);
}

static void test_result_cache_saturation_preserves_old_results_and_refuses_new_execution(void)
{
    device_registry_remote_can_init();
    if (local == 3)
    {
        alternate[0] = 4;
    }
    else
    {
        alternate[0] = 3;
    }
    if (local == 5)
    {
        alternate[1] = 6;
    }
    else
    {
        alternate[1] = 5;
    }
    Command command;

    for (unsigned i = 0; i < 64; i++)
    {
        uint8_t node;
        if (i < 32)
        {
            node = peer;
        }
        else
        {
            node = alternate[0];
        }
        uint8_t tid = (uint8_t)(i & 31);
        incomingRequestSource(node, 11, 1, (int32_t)i, tid, 0);
        device_registry_round();
        TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &command));
        device_registry_reply_from(3, command.token, (int32_t)(777 + i), ERR_OK);
        device_registry_round();
        TEST_ASSERT_TRUE(incomingResultTo(node, tid, (int32_t)(777 + i), ERR_OK));
    }
    incomingRequestSource(alternate[1], 11, 1, 999, 0, 0);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResultTo(alternate[1], 0, 0, DEV_COMMAND_REJECTED));
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(3, &command));
    incomingRequest(11, 1, 0, 0);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(0, 777, ERR_OK));
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(3, &command));
    simAdvanceUs(2200000);
    incomingRequestSource(alternate[1], 11, 1, 999, 0, 0);
    device_registry_round();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &command));
    TEST_ASSERT_EQUAL(999, command.argument);
    device_registry_reply_from(3, command.token, 999, ERR_OK);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResultTo(alternate[1], 0, 999, ERR_OK));
}

static void test_lost_start_frame_does_not_fake_a_rejection_and_retry_executes_once(void)
{
    device_registry_remote_can_init();
    uint8_t data[8] = {
        11,
        0,
        1,
        0,
        55,
        0,
        0,
        0,
    };
    uint16_t crc = crc16(data, 8);
    CanFrame f = {.id = (2u << 26) | (1u << 25) | (1u << 24) | (201u << 14) |
                        ((uint32_t)local << 7) | peer,
                  .len = 4,
                  .timestamp_us = hal_time_us()};
    f.data[0] = data[7];
    f.data[1] = (uint8_t)(crc >> 8);
    f.data[2] = (uint8_t)crc;
    f.data[3] = 0x40;
    simCanInject(&f);

    while (hal_queue_receive(can, &f, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&f));
    }
    device_registry_round();
    TEST_ASSERT_FALSE(incomingResult(0, 0, 0));
    Command c;
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(3, &c));
    incomingRequest(11, 1, 55, 0);
    device_registry_round();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &c));
    device_registry_reply_from(3, c.token, 1234, ERR_OK);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(0, 1234, ERR_OK));
}

static void test_expired_inbox_cannot_overwrite_reused_cache_or_new_reply_permit(void)
{
    device_registry_remote_can_init();
    if (local == 3)
    {
        alternate[0] = 4;
    }
    else
    {
        alternate[0] = 3;
    }
    incomingRequest(11, 1, 0, 0);
    device_registry_round();
    Command old;
    Command current;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &old));

    for (unsigned i = 1; i < 64; i++)
    {
        uint8_t node;
        if (i < 32)
        {
            node = peer;
        }
        else
        {
            node = alternate[0];
        }
        uint8_t tid = (uint8_t)(i & 31);
        incomingRequestSource(node, 11, 1, (int32_t)i, tid, 0);
        device_registry_round();
        TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &current));
        device_registry_reply_from(3, current.token, (int32_t)i, ERR_OK);
        device_registry_round();
        TEST_ASSERT_TRUE(incomingResultTo(node, tid, (int32_t)i, ERR_OK));
    }
    simAdvanceUs(2200000);
    incomingRequest(11, 1, 555, 0);
    device_registry_round();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &current));
    TEST_ASSERT_EQUAL(555, current.argument);
    incomingRequest(11, 1, 555, 0);
    TEST_ASSERT_FALSE(incomingResult(0, 0, 0));
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_reply_from(3, old.token, 999, ERR_OK));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_reply_from(3, current.token, 555, ERR_OK));
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(0, 555, ERR_OK));
}

static void test_both_command_roles_fit_the_extra_nine_kib_startup_budget(void)
{
    device_registry_remote_can_init();
    uint32_t before;
    uint32_t after;
    simBigMemoryUsage(&before, NULL);
    submit(171);
    uint8_t tid;
    uint8_t bytes[10];
    TEST_ASSERT_EQUAL(10, query(&tid, bytes));
    response(peer, tid, 123, ERR_OK);
    result(171, 123, ERR_OK);
    incomingRequest(11, 1, 55, 0);
    device_registry_round();
    Command c;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &c));
    device_registry_reply_from(3, c.token, 1234, ERR_OK);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(0, 1234, ERR_OK));
    simBigMemoryUsage(&after, NULL);
    TEST_ASSERT_GREATER_THAN(before, after);
    TEST_ASSERT_LESS_OR_EQUAL(9u * 1024u, after - before);
}

static void test_old_rx_frames_and_pre_restart_requests_never_enter_a_new_driver_run(void)
{
    device_registry_remote_can_init();
    frameTime = hal_time_us();
    simAdvanceUs(100001);
    incomingRequest(11, 1, 123, 0);
    device_registry_round();
    Command c;
    TEST_ASSERT_FALSE(incomingResult(0, 0, 0));
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(3, &c));
    frameTime = hal_time_us();
    simAdvanceUs(1000);
    device_registry_cancel_all();
    device_registry_start();
    incomingRequest(11, 1, 456, 1);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(1, 0, DEV_UNREACHABLE));
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(3, &c));
    frameTime = UINT64_MAX;
    incomingRequest(11, 1, 789, 2);
    device_registry_round();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &c));
    device_registry_reply_from(3, c.token, 789, ERR_OK);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(2, 789, ERR_OK));
}

static void test_resume_cutoff_rejects_an_inbox_that_arrived_before_pause(void)
{
    device_registry_remote_can_init();
    incomingRequest(11, 1, 123, 0);
    simAdvanceUs(1);
    device_registry_pause(1);
    device_registry_pause(0);
    device_registry_round();
    Command c;
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(3, &c));
    TEST_ASSERT_TRUE(incomingResult(0, 0, DEV_UNREACHABLE));
    incomingRequest(11, 1, 77, 1);
    simAdvanceUs(1);
    device_registry_pause(0);
    device_registry_round();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &c));
    device_registry_reply_from(3, c.token, 77, ERR_OK);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(1, 77, ERR_OK));
}

static void test_reassembly_does_not_refresh_an_old_first_frame_deadline(void)
{
    device_registry_remote_can_init();
    uint8_t data[8] = {
        11,
        0,
        1,
        0,
        55,
        0,
        0,
        0,
    };
    uint16_t crc = crc16(data, 8);
    CanFrame f = {.id = (2u << 26) | (1u << 25) | (1u << 24) | (201u << 14) |
                        ((uint32_t)local << 7) | peer,
                  .len = 8,
                  .timestamp_us = hal_time_us()};
    memcpy(f.data, data, 7);
    f.data[7] = 0xa0;
    simCanInject(&f);

    while (hal_queue_receive(can, &f, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&f));
    }
    simAdvanceUs(100001);
    f.timestamp_us = hal_time_us();
    f.len = 4;
    f.data[0] = data[7];
    f.data[1] = (uint8_t)(crc >> 8);
    f.data[2] = (uint8_t)crc;
    f.data[3] = 0x40;
    simCanInject(&f);

    while (hal_queue_receive(can, &f, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&f));
    }
    device_registry_round();
    Command c;
    TEST_ASSERT_EQUAL(DEV_NO_COMMAND, device_registry_next_command(3, &c));
    TEST_ASSERT_FALSE(incomingResult(0, 0, 0));
    incomingRequest(11, 1, 66, 1);
    device_registry_round();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &c));
    device_registry_reply_from(3, c.token, 66, ERR_OK);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(1, 66, ERR_OK));
}

static void test_command_only_devices_become_ready_from_a_timely_success_on_either_board(void)
{
    submit(172);
    uint8_t tid;
    uint8_t bytes[10];
    TEST_ASSERT_EQUAL(10, query(&tid, bytes));
    response(peer, tid, 123, ERR_OK);
    result(172, 123, ERR_OK);
    device_registry_round();
    DeviceState state;
    device_registry_status(13, &state);
    TEST_ASSERT_EQUAL(DEVICE_READY, state);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_command(11, 1, 55, 500));
    Command c;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_next_command(3, &c));
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, device_registry_reply_from(3, c.token, 55, ERR_OK));
    device_registry_round();
    device_registry_status(11, &state);
    TEST_ASSERT_EQUAL(DEVICE_READY, state);
    device_registry_cancel_all();
    device_registry_start();
    device_registry_status(11, &state);
    TEST_ASSERT_EQUAL(DEVICE_STARTING, state);
    device_registry_status(13, &state);
    TEST_ASSERT_EQUAL(DEVICE_STARTING, state);
}

static void test_remote_entry_node_cache_tracks_mapping_and_hides_lost_nodes(void)
{
    DeviceEntry entry;
    device_registry_round();
    device_registry_entry(0, &entry);
    TEST_ASSERT_EQUAL(peer, entry.node);
    if (local == 3)
    {
        peer = 4;
    }
    else
    {
        peer = 3;
    }
    lifetime++;
    simAdvanceUs(100001);
    device_registry_round();
    device_registry_entry(0, &entry);
    TEST_ASSERT_EQUAL(peer, entry.node);
    device_registry_set_board_reachable(99, 0);
    device_registry_entry(0, &entry);
    TEST_ASSERT_EQUAL(255, entry.node);
    device_registry_round();
    device_registry_set_board_reachable(99, 1);
    device_registry_round();
    device_registry_entry(0, &entry);
    TEST_ASSERT_EQUAL(peer, entry.node);
}

static void test_old_queued_response_cannot_consume_the_live_request_or_poison_its_session(void)
{
    submit(173);
    uint8_t tid;
    uint8_t bytes[10];
    TEST_ASSERT_EQUAL(10, query(&tid, bytes));
    CanFrame f = {.id = (2u << 26) | (1u << 25) | (201u << 14) | ((uint32_t)local << 7) | peer,
                  .len = 7,
                  .timestamp_us = hal_time_us() - 100001};
    f.data[0] = 0xe7;
    f.data[1] = 3;
    f.data[6] = (uint8_t)(0xe0 | tid);
    simCanInject(&f);

    while (hal_queue_receive(can, &f, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&f));
    }
    device_registry_round();
    uint32_t values[2];
    TEST_ASSERT_FALSE(device_registry_take_result(173, values));
    response(peer, tid, 123, ERR_OK);
    result(173, 123, ERR_OK);
}

static void test_idle_covers_remote_inbox_even_with_empty_registry_and_retains_replay(void)
{
    device_registry_cancel_all();
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(NULL, 0, 42));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_start());
    device_registry_round();
    TEST_ASSERT_TRUE(device_registry_runtime_idle());
    device_registry_remote_can_init();
    incomingRequest(999, 1, 77, 0);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
    TEST_ASSERT_FALSE(device_registry_runtime_idle());
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(0, 0, DEV_UNKNOWN));
    TEST_ASSERT_TRUE(device_registry_runtime_idle());
    incomingRequest(999, 1, 77, 0);
    device_registry_round();
    TEST_ASSERT_TRUE(incomingResult(0, 0, DEV_UNKNOWN));
    TEST_ASSERT_TRUE(device_registry_runtime_idle());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_idle_covers_remote_inbox_even_with_empty_registry_and_retains_replay);
    RUN_TEST(test_old_queued_response_cannot_consume_the_live_request_or_poison_its_session);
    RUN_TEST(test_remote_entry_node_cache_tracks_mapping_and_hides_lost_nodes);
    RUN_TEST(test_command_only_devices_become_ready_from_a_timely_success_on_either_board);
    RUN_TEST(test_reassembly_does_not_refresh_an_old_first_frame_deadline);
    RUN_TEST(test_old_rx_frames_and_pre_restart_requests_never_enter_a_new_driver_run);
    RUN_TEST(test_resume_cutoff_rejects_an_inbox_that_arrived_before_pause);
    RUN_TEST(test_both_command_roles_fit_the_extra_nine_kib_startup_budget);
    RUN_TEST(test_lost_start_frame_does_not_fake_a_rejection_and_retry_executes_once);
    RUN_TEST(test_expired_inbox_cannot_overwrite_reused_cache_or_new_reply_permit);
    RUN_TEST(test_three_attempts_keep_same_wire_request_and_original_deadline);
    RUN_TEST(test_reply_retries_and_old_out_of_order_requests_never_execute_twice);
    RUN_TEST(test_replay_survives_stop_as_tombstone_and_cannot_run_after_restart);
    RUN_TEST(test_transfer_id_wrap_waits_instead_of_accepting_an_old_response);
    RUN_TEST(test_result_cache_saturation_preserves_old_results_and_refuses_new_execution);
    RUN_TEST(test_oversized_and_stopped_requests_never_enter_driver_fifo);
    RUN_TEST(test_vm_remote_success_keeps_the_same_device_command_service);
    RUN_TEST(test_vm_remote_timeout_reports_unreachable_instead_of_local_driver_timeout);
    RUN_TEST(test_incoming_request_enters_driver_only_in_runtime_and_returns_status);
    RUN_TEST(test_incoming_unknown_rejected_command_and_remote_target_do_not_forward);
    RUN_TEST(test_incoming_timeout_tombstone_and_identity_change_never_replay_driver_command);
    RUN_TEST(test_remote_wire_command_and_signed_result_only_complete_in_runtime);
    RUN_TEST(test_timeout_and_peer_lifetime_change_are_unreachable);
    RUN_TEST(test_cancellation_purges_unsent_request_and_old_reply_cannot_resume);
    RUN_TEST(test_loss_mailbox_blocks_pending_and_new_commands);
    return UNITY_END();
}
