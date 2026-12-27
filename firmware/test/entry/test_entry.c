/**
 * @file test_entry.c
 * @brief Start-up with the simulated platform. Backlog: CTX-01.
 */
#include "unity.h"
#include <string.h>
#include "flow_channel.h"
#include "test_support.h"

#include "../../app/entry/contexts.h"
#include "entry.h"
#include "mode_manager.h"
#include "settings.h"
#include "system_tables.h"
#include "safety_supervisor.h"
#include "row_manager.h"
#include "error_codes.h"
#include "sim_control.h"
#include "interpreter.h"
#include "program_manager.h"
#include "../../middleware/topology_discovery/topology_plan.h"
#include "crc32.h"
#include "isa.h"
#include "scheduler.h"
#include "message_codec.h"
#include "can_bridge.h"
#include "internal_bus.h"
#include "hal_radio.h"
#include "device_registry.h"
#include "meter.h"
#include "debug_control.h"
#include "can_ids.h"
#include "scheduler_cases_sbp.h"

/* Healthy-board fixture: actual word registers used by power and alert setup. */
static uint8_t powerRegs[16];

static void boardSensor(void)
{
    memset(powerRegs, 0, sizeof powerRegs);
    powerRegs[4] = 0x0a;
    powerRegs[5] = 0x50;
    powerRegs[8] = 6;
    powerRegs[9] = 0x40;
    TEST_ASSERT_EQUAL(ERR_OK,
                      simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, powerRegs, sizeof powerRegs));
}

static void startFirmware(void)
{
    boardSensor();
    simAddBackboneExpanders();
    firmware_start();
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    simStep(CONTEXT_SERVICE);
#endif
}

void setUp(void)
{
    test_reset_all();
}

void tearDown(void)
{
}

/* CTX-01: 10 safety steps 10 ms apart (DEC-POWER-10HZ): 10 timer notices received. */
static void test_safety_receives_timer(void)
{
    startFirmware();
    unsigned receivedTimers = 0;

    for (int i = 0; i < 10; i++)
    {
        simAdvanceUs(10000);
        /* Observe actual HAL arrivals before Safety consumes them, then put
         * the exact unchanged entries back in FIFO order. No fabricated tick.
         * Empty-queue alone could hide a missing timer, so count each interval.
         */
        HalCompletion arrivals[64];
        HalCompletion notice;
        unsigned count = 0;
        unsigned timers = 0;

        while (hal_queue_receive(queue_safety, &notice, 0) == ERR_OK)
        {
            TEST_ASSERT_LESS_THAN(64, count);
            arrivals[count++] = notice;
            if (notice.operation_id == HAL_OPERATION_TIMER)
            {
                timers++;
            }
        }
        TEST_ASSERT_EQUAL(1, timers);
        receivedTimers += timers;

        for (unsigned n = 0; n < count; n++)
        {
            TEST_ASSERT_EQUAL(ERR_OK, hal_queue_send(queue_safety, &arrivals[n]));
        }

        /* Safety drains the real bounded timer + asynchronous sensor notices. */
        for (unsigned n = 0; n < 4; ++n)
        {
            simStep(CONTEXT_SAFETY);
        }
    }
    TEST_ASSERT_EQUAL(10, receivedTimers);
    HalCompletion item;
    /* every tick was consumed by one round: the queue is empty */
    TEST_ASSERT_EQUAL_UINT16(HAL_TIMEOUT, hal_queue_receive(queue_safety, &item, 0));
    simAdvanceUs(10000);
    unsigned timers = 0;

    while (hal_queue_receive(queue_safety, &item, 0) == ERR_OK)
    {
        if (item.operation_id == HAL_OPERATION_TIMER)
        {
            timers++;
        }
        else
        {
            TEST_ASSERT_TRUE(item.operation_id & 0x8000);
        }
    }
    TEST_ASSERT_EQUAL(1, timers);
}

/* CTX-01: all contexts run a round without errors. */
static void test_all_contexts_step(void)
{
    startFirmware();
    simAdvanceUs(10000);

    for (int id = 0; id < CONTEXT_COUNT; id++)
    {
        simStep((ContextId)id);
    }
    HalCompletion item;
    /* the single 10 ms tick was consumed by the system round */
    TEST_ASSERT_EQUAL_UINT16(HAL_TIMEOUT, hal_queue_receive(queue_system, &item, 0));
}

/* Backlog: SCH-03. Route an asynchronous HAL notice, then run the resumed VM. */
static void test_runtime_routes_operation_completion(void)
{
    startFirmware();

    for (unsigned i = 0; i < 100; ++i)
    {
        simAdvanceUs(1000);

        for (unsigned n = 0; n < 4; ++n)
        {
            simStep(CONTEXT_SAFETY);
            simStep(CONTEXT_RUNTIME);
        }
    }
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(scheduler_cases_sbp, sizeof scheduler_cases_sbp));
    uint16_t operation;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_wait_operation(1, 100000, &operation));
    HalCompletion done = {operation, ERR_OK, 7};
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_send(queue_runtime, &done));
    simStep(CONTEXT_RUNTIME);
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(1, &ctx));
    TEST_ASSERT_EQUAL(PT_READY, ctx->state);
    TEST_ASSERT_EQUAL(ERR_OK, ctx->stack[0]);
    TEST_ASSERT_EQUAL(7, ctx->stack[1]);
    /* The completion is delivered while Idle; Comm observes the enabled
     * Runtime snapshot before the global mode guard admits VM turns. */
    TEST_ASSERT_EQUAL(0, ctx->locals[0]);
    simStep(CONTEXT_COMM);
    simStep(CONTEXT_RUNTIME);
    TEST_ASSERT_EQUAL(1, ctx->locals[0]);
}

/* COM-02/05: startup binds the USB receiver and idle comm rounds keep
 * link timeouts alive; replies pass through the real context integration. */
static void test_comm_context_handles_hello_and_idle_timeout(void)
{
    startFirmware();
    static sbb_Frame request;
    static sbb_Frame response;
    memset(&request, 0, sizeof request);
    request.request_id = 7;
    request.which_body = sbb_Frame_hello_tag;
    request.body.hello.protocol_version = 1;
    uint8_t raw[600];
    uint8_t packet[600];
    uint16_t len;
    uint16_t framed;
    message_codec_encode(&request, raw, sizeof raw, &len);
    message_codec_frame(raw, len, packet, sizeof packet, &framed);
    simUsbInject(packet, framed);
    simStep(CONTEXT_COMM);
    framed = simUsbTake(packet, sizeof packet);
    TEST_ASSERT_GREATER_THAN(0, framed);
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_unframe(packet, framed - 1, raw, sizeof raw, &len));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len, &response));
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, response.which_body);
    TEST_ASSERT_EQUAL(7, response.request_id);
    simAdvanceUs(3000000);
    simStep(CONTEXT_COMM);
    uint8_t linked;
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_linked(&linked));
    TEST_ASSERT_EQUAL(0, linked);
}

/* SAF-02: an already-low alert must not be missed during registration. */
static void test_active_alert_at_startup_locks_unknown_rows(void)
{
    simTriggerAlert();
    startFirmware();

    for (unsigned i = 0; i < 300; ++i)
    {
        simAdvanceUs(1000);

        for (unsigned n = 0; n < 4; ++n)
        {
            simStep(CONTEXT_SAFETY);
            simStep(CONTEXT_RUNTIME);
        }
    }
    uint16_t mask;
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_locked_rows(&mask));
    TEST_ASSERT_EQUAL_HEX16(0xffff, mask);
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));
    RowStatus status;
    row_manager_row_state(2, &status);
    TEST_ASSERT_EQUAL(ROW_STATE_LOCKED, status.state);
}

static void test_safe_boot_also_prevents_embedded_fixture_autostart(void)
{
    uint8_t safe = 1;
    settings_write(SETTING_NEXT_BOOT_SAFE, &safe, 1, LOG_SOURCE_SYSTEM);
    boardSensor();
    simAddBackboneExpanders();
    firmware_start_package(scheduler_cases_sbp, sizeof scheduler_cases_sbp);

    for (unsigned i = 0; i < 20; ++i)
    {
        simAdvanceUs(1000);
        simStep(CONTEXT_SAFETY);
        simStep(CONTEXT_RUNTIME);
        simStep(CONTEXT_COMM);
    }
    BoardMode mode;
    mode_manager_current(&mode);
    TEST_ASSERT_EQUAL(BOARD_MODE_SAFE, mode);
    uint8_t count;
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(0, count);
}

/* Full192 received topics, each with a real received transfer/session, then
 * both radios through the actual USB management handler and protected PAIR. */
static sbb_Frame capacityRequest;
static sbb_Frame capacityResponse;
static void *capacityPlatformState;

static void capacityUsb(void)
{
    uint8_t raw[600];
    uint8_t wire[600];
    uint8_t input[8192];
    uint16_t size;
    uint16_t framed;
    unsigned used = 0;
    unsigned at = 0;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&capacityRequest, raw, sizeof raw, &size));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, size, wire, sizeof wire, &framed));
    simUsbInject(wire, framed);

    for (unsigned round = 0; round < 32; round++)
    {
        simStep(CONTEXT_COMM);
        used += simUsbTake(input + used, (uint16_t)(sizeof input - used));

        while (at < used)
        {
            unsigned end = at;

            while (end < used && input[end])
            {
                end++;
            }
            if (end == used)
            {
                break;
            }
            if (end > at &&
                message_codec_unframe(input + at, (uint16_t)(end - at), raw, sizeof raw, &size) ==
                    ERR_OK &&
                message_codec_decode(raw, size, &capacityResponse) == ERR_OK &&
                capacityResponse.request_id == capacityRequest.request_id)
            {
                return;
            }
            at = end + 1;
        }
    }
    TEST_FAIL_MESSAGE("capacity USB request did not complete");
}

/* Identity is resolved through the real management table. This fixture
 * supplies the inventory boundary, not a second command/result dispatcher. */
static ErrorCode capacityPeer(uint64_t uid, uint8_t node, DeviceRemotePeer *out)
{
    CanManagementPeer peer;
    ErrorCode err;
    if (uid)
    {
        err = can_bridge_management_peer(uid, &peer);
    }
    else
    {
        err = can_bridge_management_source(node, &peer);
    }
    if (err == ERR_OK)
    {
        *out = (DeviceRemotePeer){
            .board = peer.unique_id, .node = peer.node, .lifetime = peer.lifetime};
    }
    return err;
}

static void capacityCallback(uint8_t node, const uint8_t *data, uint16_t size, uint8_t tid)
{
    (void)node;
    (void)data;
    (void)size;
    (void)tid;
}

static void capacityHistories(uint8_t local, uint8_t peer)
{
    uint32_t before;
    uint32_t after;
    simBigMemoryUsage(&before, NULL);
    TEST_ASSERT_EQUAL(
        ERR_OK, can_bridge_confirm_management_peer(1, UINT64_C(0xaabbccdd), peer, hal_time_us()));
    device_registry_bind_remote(capacityPeer);
    uint8_t bytes[10] = {
        0xff,
        0xff,
    };
    uint8_t tid;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        can_bridge_request_tagged(
            peer, CAN_DEVICE_COMMAND_SERVICE, 4, bytes, 8, 100, capacityCallback, &tid));
    TEST_ASSERT_EQUAL(ERR_OK,
                      can_bridge_cancel_request_tagged(peer, CAN_DEVICE_COMMAND_SERVICE, tid));
    TEST_ASSERT_EQUAL(
        ERR_OK, can_bridge_request_tagged(peer, 200, 4, bytes, 2, 100, capacityCallback, &tid));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_cancel_request_tagged(peer, 200, tid));
    /* Other built-in RPC response ports may stay subscribed after a completed
     * topology/remote firmware operation; charge their real subscription too. */
    const uint16_t services[] = {
        202,
        435,
        408,
    };

    for (unsigned i = 0; i < sizeof services / sizeof *services; i++)
    {
        TEST_ASSERT_EQUAL(
            ERR_OK,
            can_bridge_request_tagged(peer, services[i], 4, bytes, 0, 100, capacityCallback, &tid));
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_cancel_request_tagged(peer, services[i], tid));
    }
    uint32_t beforeResult;
    simBigMemoryUsage(&beforeResult, NULL);
    uint16_t crc = 0xffff;

    for (unsigned i = 0; i < 8; i++)
    {
        crc ^= (uint16_t)bytes[i] << 8;

        for (unsigned n = 0; n < 8; n++)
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
    bytes[8] = (uint8_t)(crc >> 8);
    bytes[9] = (uint8_t)crc;
    CanFrame frame = {.id = (4u << 26) | (1u << 25) | (1u << 24) |
                            ((uint32_t)CAN_DEVICE_COMMAND_SERVICE << 14) | ((uint32_t)local << 7) |
                            peer,
                      .len = 8,
                      .timestamp_us = hal_time_us()};
    memcpy(frame.data, bytes, 7);
    frame.data[7] = 0xa0;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&frame));
    memcpy(frame.data, bytes + 7, 3);
    frame.data[3] = 0x40;
    frame.len = 4;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&frame));
    simBigMemoryUsage(&after, NULL);
    TEST_ASSERT_GREATER_THAN(beforeResult, after);
    TEST_ASSERT_GREATER_THAN(before + 7000, after);
    printf("Actual command/tunnel/reply/management histories: %u bytes added\n",
           (unsigned)(after - before));
}

/* Memory fixture peer supplies actual standard clock frames. Their original
 * HAL RX stamps survive delayed queue processing; no clock state is forced. */
static void capacityClock(uint8_t peer, uint8_t tid)
{
    uint64_t now = hal_time_us();
    TEST_ASSERT_GREATER_THAN_UINT64(500000, now);
    CanFrame frame = {.id = (3u << 26) | (3u << 21) | (7168u << 8) | peer,
                      .len = 8,
                      .timestamp_us = now - 500000};
    frame.data[7] = (uint8_t)(0xe0 | (tid & 31));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&frame));
    uint64_t previous = frame.timestamp_us;
    frame.timestamp_us = now;

    for (unsigned i = 0; i < 7; i++)
    {
        frame.data[i] = (uint8_t)(previous >> (8 * i));
    }
    frame.data[7] = (uint8_t)(0xe0 | ((tid + 1) & 31));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&frame));
}

static uint16_t capacityCrc(const uint8_t *bytes, unsigned size)
{
    uint16_t crc = 65535;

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

static uint8_t capacityDomainTid;

static void capacityDomain(uint8_t peer)
{
    uint8_t bytes[10] = {0};
    uint64_t common = hal_time_us();

    for (unsigned i = 0; i < 7; i++)
    {
        bytes[i] = (uint8_t)(common >> (8 * i));
    }
    bytes[7] = 1;
    uint16_t crc = capacityCrc(bytes, 8);
    bytes[8] = (uint8_t)(crc >> 8);
    bytes[9] = (uint8_t)crc;
    CanFrame f = {.id = (1u << 26) | (3u << 21) | (2000u << 8) | peer,
                  .len = 8,
                  .timestamp_us = hal_time_us()};
    memcpy(f.data, bytes, 7);
    f.data[7] = (uint8_t)(0xa0 | (capacityDomainTid & 31));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&f));
    memcpy(f.data, bytes + 7, 3);
    f.data[3] = (uint8_t)(0x40 | (capacityDomainTid++ & 31));
    f.len = 4;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&f));
}

static void capacityWitness(uint8_t local, uint8_t peer)
{
    CanFrame presence = {.id = (4u << 26) | (3u << 21) | (7509u << 8) | peer,
                         .len = 8,
                         .timestamp_us = hal_time_us()};
    presence.data[7] = 0xe0;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&presence));
    memset(&capacityRequest, 0, sizeof capacityRequest);
    capacityRequest.request_id = 90;
    capacityRequest.which_body = sbb_Frame_hello_tag;
    capacityRequest.body.hello.protocol_version = 1;
    capacityUsb();
    uint8_t query[16] = {0};
    uint8_t tid = 0;
    unsigned size = 0;
    CanFrame frame;

    for (unsigned attempt = 0; attempt < 8 && size < 10; attempt++)
    {
        simStep(CONTEXT_CAN);

        while (simCanTake(&frame))
        {
            if ((frame.id & (1u << 25)) && (frame.id & (1u << 24)) &&
                ((frame.id >> 14) & 511) == 203)
            {
                uint8_t tail = frame.data[frame.len - 1];
                if (tail & 0x80)
                {
                    size = 0;
                }
                TEST_ASSERT_LESS_OR_EQUAL(sizeof query, size + frame.len - 1);
                memcpy(query + size, frame.data, frame.len - 1);
                size += frame.len - 1;
                tid = tail & 31;
            }
        }
    }
    TEST_ASSERT_EQUAL(10, size);
    TEST_ASSERT_EQUAL(0, capacityCrc(query, size));
    uint8_t reply[26] = {0};
    memcpy(reply, query, 8);
    uint64_t uid = UINT64_C(0xaabbccdd);
    uint64_t common = hal_time_us();

    for (unsigned n = 0; n < 8; n++)
    {
        reply[8 + n] = (uint8_t)(uid >> (8 * n));
    }

    for (unsigned n = 0; n < 7; n++)
    {
        reply[16 + n] = (uint8_t)(common >> (8 * n));
    }
    reply[23] = 1;
    uint16_t crc = capacityCrc(reply, 24);
    reply[24] = (uint8_t)(crc >> 8);
    reply[25] = (uint8_t)crc;
    unsigned at = 0;
    unsigned index = 0;

    do
    {
        frame =
            (CanFrame){.id = (3u << 26) | (1u << 25) | (203u << 14) | ((uint32_t)local << 7) | peer,
                       .timestamp_us = hal_time_us()};
        unsigned n = sizeof reply - at;
        if (n > 7)
        {
            n = 7;
        }
        memcpy(frame.data, reply + at, n);
        at += n;
        uint32_t selectedFlags = (tid);
        if (!index)
        {
            selectedFlags |= 0x80;
        }
        if (at == sizeof reply)
        {
            selectedFlags |= 0x40;
        }
        if (!(index & 1))
        {
            selectedFlags |= 0x20;
        }
        frame.data[n] = (uint8_t)(selectedFlags);
        frame.len = (uint8_t)(n + 1);
        index++;
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&frame));
    } while (at < sizeof reply);
    uint64_t inherited;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &inherited));
    TEST_ASSERT_EQUAL_UINT64(common, inherited);
    simStep(CONTEXT_CAN);
    capacityDomain(peer); /* real phase proof before samples */
}

static void capacityReceivedAndRadio(void)
{
    for (unsigned i = 0; i < 3200; i++)
    {
        simAdvanceUs(1000);

        for (unsigned n = 0; n < 4; n++)
        {
            simStep(CONTEXT_SAFETY);
            simStep(CONTEXT_RUNTIME);
        }
        simStep(CONTEXT_CAN);
        simStep(CONTEXT_COMM);
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        simStep(CONTEXT_SERVICE); /* The real new context must make progress. */
#endif
        simStep(CONTEXT_SYSTEM);
    }
    uint8_t local;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_node_id(&local));
    uint8_t peer;
    if (local == 1)
    {
        peer = 2;
    }
    else
    {
        peer = 1;
    }
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_bind_source(0, peer));
    capacityWitness(local, peer);

    for (unsigned i = 0; i < 192; i++)
    {
        uint16_t network = (uint16_t)(0x400 + i);
        TEST_ASSERT_EQUAL(
            ERR_OK,
            internal_bus_declare(
                network, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, NULL));
        TEST_ASSERT_EQUAL(ERR_OK,
                          internal_bus_set_sharing(network, TOPIC_ROLE_RECEIVED, (uint16_t)i));
        TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_received(network, 0));
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_listen((uint16_t)i, network));
        CanFrame frame = {.id = (3u << 26) | (3u << 21) | ((1000u + i) << 8) | peer,
                          .len = 8,
                          .timestamp_us = hal_time_us()};
        frame.data[0] = (uint8_t)i;
        frame.data[4] = QUALITY_GOOD;
        frame.data[7] = 0xe0;
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&frame));
        uint8_t bytes[8];
        uint8_t len;
        uint64_t when;
        Quality quality;
        TEST_ASSERT_EQUAL(ERR_OK, internal_bus_read(network, bytes, &len, &when, &quality));
        TEST_ASSERT_EQUAL(4, len);
        TEST_ASSERT_EQUAL(i, bytes[0]);
        TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
    }
    capacityHistories(local, peer);
    memset(&capacityRequest, 0, sizeof capacityRequest);
    capacityRequest.request_id = 100;
    capacityRequest.which_body = sbb_Frame_hello_tag;
    capacityRequest.body.hello.protocol_version = 1;
    capacityUsb();
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, capacityResponse.which_body);

    for (unsigned action = 1; action <= 4; action++)
    {
        if (action != 3)
        {
            memset(&capacityRequest, 0, sizeof capacityRequest);
            capacityRequest.request_id = 100 + action;
            capacityRequest.which_body = sbb_Frame_radio_control_tag;
            capacityRequest.body.radio_control.action = (sbb_RadioControl_Action)action;
            if (action == 1)
            {
                strcpy(capacityRequest.body.radio_control.ssid, "capacity-model");
                strcpy(capacityRequest.body.radio_control.password, "temporary-test-code");
                capacityRequest.body.radio_control.port = 3333;
            }
            capacityUsb();
            TEST_ASSERT_EQUAL(sbb_Frame_radio_control_tag, capacityResponse.which_body);
            TEST_ASSERT_EQUAL(ERR_OK, capacityResponse.body.radio_control.error);
        }
    }
    TEST_ASSERT_TRUE(capacityResponse.body.radio_control.paired);
    RadioStatus status;

    for (unsigned i = 0; i < 2; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_radio_link_status((RadioTransport)i, &status));
        TEST_ASSERT_EQUAL(RADIO_LISTENING, status.state);
    }
    /* Both real ESP backend structs are compile-checked against this shared
     * bound. SIM has no SDK workers: conservatively charge their full bounds.
     * SDK internal heap, task stacks and allocator overhead are a separate gate. */
    TEST_ASSERT_EQUAL(
        ERR_OK,
        hal_big_alloc(RADIO_TRANSPORT_COUNT * HAL_RADIO_BACKEND_PSRAM_MAX, &capacityPlatformState));
    uint32_t used;
    uint32_t peak;
    simBigMemoryUsage(&used, &peak);
    printf("192 ACTIVE CAN + paired WiFi/BLE: used=%u peak=%u\n", (unsigned)used, (unsigned)peak);
}

static void capacityAssertReceived(void)
{
    uint8_t local;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_node_id(&local));
    uint8_t peer;
    if (local == 1)
    {
        peer = 2;
    }
    else
    {
        peer = 1;
    }
    capacityClock(peer, 2);
    capacityDomain(peer);

    for (unsigned i = 0; i < 192; i++)
    {
        CanFrame frame = {.id = (3u << 26) | (3u << 21) | ((1000u + i) << 8) | peer,
                          .len = 8,
                          .timestamp_us = hal_time_us()};
        frame.data[0] = (uint8_t)(i + 1);
        frame.data[4] = QUALITY_GOOD;
        frame.data[5] = 1;
        frame.data[7] = 0xe1;
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&frame));
        uint8_t data[8];
        uint8_t len;
        uint64_t when;
        Quality quality;
        TEST_ASSERT_EQUAL(ERR_OK,
                          internal_bus_read((uint16_t)(0x400 + i), data, &len, &when, &quality));
        TEST_ASSERT_EQUAL(i + 1, data[0]);
        TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
    }
}

/* Actual complete startup, not hand-counted placeholder allocations. */
static void test_maximum_programs_fit_with_all_fixed_buffers_in_2mib(void)
{
    simSetBigMemoryLimit(2u * 1024u * 1024u);
    startFirmware();
    TEST_ASSERT_FALSE(simRestartRequested());
    uint32_t used;
    uint32_t peak;
    uint32_t after;
    uint32_t at;
    simBigMemoryUsage(&used, &peak);
    TEST_ASSERT_GREATER_THAN(1800u * 1024u, used);
    static uint8_t bytes[96 + 65535];
    const unsigned widths[] = {
        16,
        8,
        8,
        8,
        12,
        8,
        4,
        1,
    };
    memset(bytes, 0, sizeof bytes);
    memcpy(bytes, "SBBP", 4);
    bytes[4] = 1;
    bytes[6] = 1;
    uint32_t size = sizeof bytes;

    for (unsigned i = 0; i < 4; i++)
    {
        bytes[8 + i] = (uint8_t)(size >> (8 * i));
    }

    for (unsigned i = 0; i < 8; i++)
    {
        if (i)
        {
            bytes[16 + 8 * i] = 96;
        }
        else
        {
            bytes[16 + 8 * i] = 80;
        }
        bytes[22 + 8 * i] = (uint8_t)widths[i];
    }
    bytes[20] = 1;
    bytes[81] = 1;
    bytes[88] = bytes[89] = 255;
    bytes[76] = bytes[77] = 255;
    /* Actual startup already owns both topology plans. Reserve a further 14 KiB
     * for concurrent command history/replay (9 KiB) and lazy Flow tunnel
     * history/management routes/response port (5 KiB). The actual fixed tunnel
     * mailbox is already part of startup. Both transport test suites measure
     * their additional allocations independently. */
    void *commandMemory = NULL;

    for (unsigned topology = 0; topology < 3; topology++)
    {
        if (topology == 1)
        {
            TEST_ASSERT_EQUAL(ERR_OK, hal_big_alloc(14u * 1024u, &commandMemory));
        }
        if (topology == 2)
        {
            TEST_ASSERT_EQUAL(ERR_OK, hal_big_free(commandMemory));
            commandMemory = NULL;
            capacityReceivedAndRadio();
        }
        uint32_t steady;
        simBigMemoryUsage(&steady, &peak);

        for (unsigned shape = 0; shape < 3; shape++)
        {
            int selectedValue;
            if (shape == 2)
            {
                selectedValue = OP_RET;
            }
            else
            {
                selectedValue = OP_NOP;
            }
            memset(bytes + 96, selectedValue, 65535);
            if (shape == 1)
            {
                for (unsigned pc = 0; pc + 3 < 65535; pc += 3)
                {
                    bytes[96 + pc] = OP_JMP;
                    bytes[97 + pc] = bytes[98 + pc] = 0;
                }
            }
            bytes[sizeof bytes - 1] = OP_HALT;
            uint32_t crc = crc32_update(0, bytes + 16, sizeof bytes - 16);

            for (unsigned i = 0; i < 4; i++)
            {
                bytes[12 + i] = (uint8_t)(crc >> (8 * i));
            }
            ErrorCode verified = program_manager_verify(bytes, sizeof bytes, &at);
            if (verified != ERR_OK)
            {
                simBigMemoryUsage(&after, &peak);
                printf("PSRAM failure: startup=%u used=%u peak=%u shape=%u extra=%u error=%u\n",
                       (unsigned)used,
                       (unsigned)after,
                       (unsigned)peak,
                       shape,
                       topology,
                       (unsigned)verified);
            }
            TEST_ASSERT_EQUAL(ERR_OK, verified);
            simBigMemoryUsage(&after, &peak);
            TEST_ASSERT_EQUAL(steady, after);
            TEST_ASSERT_LESS_OR_EQUAL(2u * 1024u * 1024u - 8192u, peak);
        }
    }
    /* The192 subscriptions must still deliver after verifier memory pressure,
     * not merely remain allocated. New TID/value exercises every RX session. */
    capacityAssertReceived();
    if (commandMemory)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_big_free(commandMemory));
    }
    printf("2 MiB PSRAM: startup=%u, verification peak=%u bytes\n", (unsigned)used, (unsigned)peak);
    simBigMemoryUsage(&used, NULL);
    /* Both early and later allocation failures release every transient block.
     * A dense branch graph retains a large leader table after the temporary
     * structural maps have been released. */
    memset(bytes + 96, 0, 65535);

    for (unsigned pc = 0; pc + 3 < 65535; pc += 3)
    {
        bytes[96 + pc] = OP_JMP;
    }
    bytes[sizeof bytes - 1] = OP_HALT;
    uint32_t crc = crc32_update(0, bytes + 16, sizeof bytes - 16);

    for (unsigned i = 0; i < 4; i++)
    {
        bytes[12 + i] = (uint8_t)(crc >> (8 * i));
    }
    const uint32_t shortage[] = {
        16,
        4u * 8192u + 256u + 2u + 512u + 1u + 8192u,
    };

    for (unsigned failure = 0; failure < 2; failure++)
    {
        /* The later budget fits initial maps and reserve but cannot fit
         * the leader table; its failure must release both map allocations. */
        simSetBigMemoryLimit(used + shortage[failure]);
        TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, program_manager_verify(bytes, sizeof bytes, &at));
        simBigMemoryUsage(&after, NULL);
        TEST_ASSERT_EQUAL(used, after);
    }
}

static void test_maximum_graph_preserves_more_than_255_full_type_states(void)
{
    simSetBigMemoryLimit(2u * 1024u * 1024u);
    startFirmware();
    static uint8_t bytes[96 + 65535];
    const unsigned widths[] = {
        16,
        8,
        8,
        8,
        12,
        8,
        4,
        1,
    };
    memset(bytes, 0, sizeof bytes);
    memcpy(bytes, "SBBP", 4);
    bytes[4] = 1;
    bytes[6] = 1;

    for (unsigned i = 0; i < 4; i++)
    {
        bytes[8 + i] = (uint8_t)(sizeof bytes >> (8 * i));
    }

    for (unsigned i = 0; i < 8; i++)
    {
        if (i)
        {
            bytes[16 + 8 * i] = 96;
        }
        else
        {
            bytes[16 + 8 * i] = 80;
        }
        bytes[22 + 8 * i] = (uint8_t)widths[i];
    }
    bytes[20] = 1;
    bytes[81] = 1;
    bytes[88] = bytes[89] = 255;
    bytes[76] = bytes[77] = 255;

    for (unsigned combined = 0; combined < 2; combined++)
    {
        if (combined)
        {
            capacityReceivedAndRadio();
        }
        unsigned pc = 0;
        unsigned prefix = 62529;
        unsigned previous = 0;
        memset(bytes + 96, 0, 65535);

        for (; pc < prefix; pc += 3)
        {
            bytes[96 + pc] = OP_JMP;
        }

        /* Gray-code local type vectors produce301 distinct complete entry states,
         * then a same-state backedge. No eight-bit type-ID limit is permissible. */
        for (unsigned state = 1; state <= 300; state++)
        {
            unsigned gray = state ^ (state >> 1);
            unsigned changed = gray ^ previous;
            unsigned local = 0;

            while (!(changed & (1u << local)))
            {
                local++;
            }
            if ((gray & (1u << local)))
            {
                bytes[96 + pc] = OP_PUSH_F32;
            }
            else
            {
                bytes[96 + pc] = OP_PUSH_I32;
            }
            pc += 5;
            bytes[96 + pc++] = OP_STORE_L;
            bytes[96 + pc++] = (uint8_t)local;
            bytes[96 + pc] = OP_JMP;
            pc += 3;
            previous = gray;
        }
        TEST_ASSERT_EQUAL(65529, pc);
        bytes[96 + pc] = OP_JMP;
        bytes[97 + pc] = 0xfd;
        bytes[98 + pc] = 0xff;
        bytes[sizeof bytes - 1] = OP_HALT;
        uint32_t crc = crc32_update(0, bytes + 16, sizeof bytes - 16);
        uint32_t at = 0;

        for (unsigned i = 0; i < 4; i++)
        {
            bytes[12 + i] = (uint8_t)(crc >> (8 * i));
        }
        TEST_ASSERT_EQUAL(ERR_OK, program_manager_verify(bytes, sizeof bytes, &at));
        /* The dense/compact choice must not turn this valid301-state graph into
         * OOM just because available memory crosses its representation threshold.
         * These three budgets all remain at or below2MiB, preserving the peak gate. */
        uint32_t steady = 0;
        uint32_t after = 0;
        simBigMemoryUsage(&steady, NULL);
        unsigned initialShortage = 8192;
        if (combined)
        {
            initialShortage = 0;
        }

        for (unsigned shortage = initialShortage;; shortage -= 4096)
        {
            simSetBigMemoryLimit(2u * 1024u * 1024u - shortage);
            TEST_ASSERT_EQUAL(ERR_OK, program_manager_verify(bytes, sizeof bytes, &at));
            simBigMemoryUsage(&after, NULL);
            TEST_ASSERT_EQUAL(steady, after);
            if (!shortage)
            {
                break;
            }
        }
        simSetBigMemoryLimit(2u * 1024u * 1024u);
        /* Jump into the previous local vector: exact full-state join must reject
         * it even though both states require an extended ID. */
        bytes[97 + pc] = 0xf3;
        crc = crc32_update(0, bytes + 16, sizeof bytes - 16);

        for (unsigned i = 0; i < 4; i++)
        {
            bytes[12 + i] = (uint8_t)(crc >> (8 * i));
        }
        TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, program_manager_verify(bytes, sizeof bytes, &at));
        /* Put the same301 vectors BEFORE the long chain, exercising a long run
         * of extended IDs rather than one overflow allocation per basic block. */
        memset(bytes + 96, 0, 65535);
        pc = 0;
        previous = 0;

        for (unsigned state = 1; state <= 300; state++)
        {
            unsigned gray = state ^ (state >> 1);
            unsigned changed = gray ^ previous;
            unsigned local = 0;

            while (!(changed & (1u << local)))
            {
                local++;
            }
            if ((gray & (1u << local)))
            {
                bytes[96 + pc] = OP_PUSH_F32;
            }
            else
            {
                bytes[96 + pc] = OP_PUSH_I32;
            }
            pc += 5;
            bytes[96 + pc++] = OP_STORE_L;
            bytes[96 + pc++] = (uint8_t)local;
            bytes[96 + pc] = OP_JMP;
            pc += 3;
            previous = gray;
        }

        for (; pc + 3 < 65535; pc += 3)
        {
            bytes[96 + pc] = OP_JMP;
        }
        bytes[sizeof bytes - 1] = OP_HALT;
        crc = crc32_update(0, bytes + 16, sizeof bytes - 16);

        for (unsigned i = 0; i < 4; i++)
        {
            bytes[12 + i] = (uint8_t)(crc >> (8 * i));
        }
        TEST_ASSERT_EQUAL(ERR_OK, program_manager_verify(bytes, sizeof bytes, &at));
        uint32_t used = 0;
        uint32_t peak = 0;
        simBigMemoryUsage(&used, &peak);
        uint32_t reserveBytes = 0;
        if (combined)
        {
            reserveBytes = 8192u;
        }
        TEST_ASSERT_LESS_OR_EQUAL(2u * 1024u * 1024u - reserveBytes, peak);
        printf("301 type states: combined=%u used=%u peak=%u\n",
               combined,
               (unsigned)used,
               (unsigned)peak);
        if (combined)
        {
            TEST_ASSERT_EQUAL(steady, used);
            capacityAssertReceived();
            RadioStatus status;

            for (unsigned i = 0; i < 2; i++)
            {
                TEST_ASSERT_EQUAL(ERR_OK, hal_radio_link_status((RadioTransport)i, &status));
                TEST_ASSERT_EQUAL(RADIO_LISTENING, status.state);
            }
        }
    }
}

/* A five-byte instruction crosses byte256; two chapters share segment0.
 * Operand bytes deliberately look like valid NOPs. Boundary checks must still
 * reject every interior target, and retain valid targets in both segments. */
static void test_instruction_anchors_preserve_cross_segment_and_chapter_boundaries(void)
{
    static uint8_t bytes[112 + 512];
    const unsigned widths[] = {
        16,
        8,
        8,
        8,
        12,
        8,
        4,
        1,
    };
    memset(bytes, 0, sizeof bytes);
    memcpy(bytes, "SBBP", 4);
    bytes[4] = 1;
    bytes[6] = 1;
    bytes[8] = (uint8_t)sizeof bytes;
    bytes[9] = (uint8_t)(sizeof bytes >> 8);

    for (unsigned i = 0; i < 8; i++)
    {
        if (i)
        {
            bytes[16 + 8 * i] = 112;
        }
        else
        {
            bytes[16 + 8 * i] = 80;
        }
        bytes[22 + 8 * i] = (uint8_t)widths[i];
    }
    bytes[20] = 2;
    bytes[76] = 0;
    bytes[77] = 2;
    bytes[81] = bytes[97] = 1;
    bytes[88] = 240;
    bytes[100] = 240;
    bytes[104] = 16;
    bytes[105] = 1;
    uint8_t *code = bytes + 112;
    memset(code, OP_NOP, 512);
    code[239] = OP_HALT;
    code[240] = OP_JMP;
    code[253] = OP_PUSH_I32;
    code[258] = OP_DROP;
    code[511] = OP_HALT;
    const unsigned targets[] = {
        253,
        254,
        255,
        256,
        257,
        259,
    };
    uint32_t at;

    for (unsigned i = 0; i < sizeof targets / sizeof *targets; i++)
    {
        uint16_t relative = (uint16_t)(targets[i] - 243);
        code[241] = (uint8_t)relative;
        code[242] = (uint8_t)(relative >> 8);
        uint32_t crc = crc32_update(0, bytes + 16, sizeof bytes - 16);

        for (unsigned n = 0; n < 4; n++)
        {
            bytes[12 + n] = (uint8_t)(crc >> (8 * n));
        }
        UNITY_INT selectedExpected;
        if (targets[i] == 253 || targets[i] == 259)
        {
            selectedExpected = ERR_OK;
        }
        else
        {
            selectedExpected = PRG_VERIFY_FAILED;
        }
        TEST_ASSERT_EQUAL(selectedExpected, program_manager_verify(bytes, sizeof bytes, &at));
    }
}

static void test_full_runtime_wake_queue_cannot_hide_a_new_capture_mailbox(void)
{
    startFirmware();
    sbb_Frame request = {0};
    request.request_id = 91;
    request.which_body = sbb_Frame_hello_tag;
    request.body.hello.protocol_version = 1;
    uint8_t raw[600];
    uint8_t packet[600];
    uint16_t size;
    uint16_t n;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&request, raw, sizeof raw, &size));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, size, packet, sizeof packet, &n));
    simUsbInject(packet, n);

    for (unsigned i = 0; i < 500; ++i)
    {
        simAdvanceUs(1000);

        for (unsigned c = 0; c < 5; ++c)
        {
            simStep((ContextId)c);
        }
    }

    while (simUsbTake(packet, sizeof packet))
    {
    }
    TEST_ASSERT_TRUE(program_manager_runtime_idle());
    TEST_ASSERT_TRUE(device_registry_runtime_idle());
    TEST_ASSERT_TRUE(row_manager_runtime_idle());
    TEST_ASSERT_TRUE(meter_runtime_idle());
    TEST_ASSERT_TRUE(debug_control_runtime_idle());
    HalCompletion wake = {HAL_OPERATION_WAKE, ERR_OK, 0};
    HalCompletion discard;

    while (hal_queue_receive(queue_runtime, &discard, 0) == ERR_OK)
    {
    }

    for (unsigned i = 0; i < 32; ++i)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_queue_send(queue_runtime, &wake));
    }
    TEST_ASSERT_EQUAL(HAL_QUEUE_FULL, hal_queue_send(queue_runtime, &wake));
    const sbb_Capture capture = {.rows = 0, .rate_hz = 1000, .duration_ms = 10};
    TEST_ASSERT_EQUAL(ERR_OK, meter_capture(&capture, 92));
    TEST_ASSERT_FALSE(meter_runtime_idle());
    simStep(CONTEXT_RUNTIME);

    for (unsigned i = 0; i < 8; ++i)
    {
        simStep(CONTEXT_COMM);
    }
    TEST_ASSERT_TRUE(meter_runtime_idle());
    uint8_t wire[4096];
    unsigned used = simUsbTake(wire, sizeof wire);
    unsigned at = 0;
    unsigned found = 0;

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
            TEST_ASSERT_EQUAL(
                ERR_OK,
                message_codec_unframe(wire + at, (uint16_t)(end - at), raw, sizeof raw, &size));
            TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, size, &request));
            if (request.request_id == 92)
            {
                TEST_ASSERT_EQUAL(sbb_Frame_result_tag, request.which_body);
                TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, request.body.result.error);
                found = 1;
            }
        }
        at = end + 1;
    }
    TEST_ASSERT_TRUE(found);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_full_runtime_wake_queue_cannot_hide_a_new_capture_mailbox);
    RUN_TEST(test_instruction_anchors_preserve_cross_segment_and_chapter_boundaries);
    RUN_TEST(test_maximum_graph_preserves_more_than_255_full_type_states);
    RUN_TEST(test_maximum_programs_fit_with_all_fixed_buffers_in_2mib);
    RUN_TEST(test_safe_boot_also_prevents_embedded_fixture_autostart);
    RUN_TEST(test_comm_context_handles_hello_and_idle_timeout);
    RUN_TEST(test_runtime_routes_operation_completion);
    RUN_TEST(test_safety_receives_timer);
    RUN_TEST(test_all_contexts_step);
    RUN_TEST(test_active_alert_at_startup_locks_unknown_rows);
    return UNITY_END();
}
