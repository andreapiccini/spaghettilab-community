/** TOP-02: actual Flow -> durable plan -> Runtime -> package/driver -> CAN roles. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "entry.h"
#include "mode_manager.h"
#include "interpreter.h"
#include "program_manager.h"
#include "health_supervisor.h"
#include "scheduler.h"
#include "topology_discovery.h"
#include "topology_store.h"
#include "topology_plan.h"
#include "device_registry.h"
#include "runtime_services.h"
#include "internal_bus.h"
#include "message_codec.h"
#include "hal_storage.h"
#include "hal_system.h"
#include "sim_control.h"
#include "settings.h"
#include "sha256.h"
#include "crc32.h"
#include "can_bridge.h"
#include "uavcan/node/GetInfo_1_0.h"
#include "spaghetti/Value_1_0.h"
#include "pb_encode.h"
#include "error_codes.h"
#include "device_bindings_sbp.h"
#define BOARD_A UINT64_C(0x5350424241434B01)
#define BOARD_B UINT64_C(0xfedcba9876543210)
static sbb_Frame tx;
static sbb_Frame rx;
static sbb_Frame incoming;
static sbb_Topology wire;
static uint8_t input[16384];
static uint8_t registers[16];
static unsigned used;
static uint32_t ids;
static uint32_t resultId;
static uint32_t position;
static ErrorCode result;

static void pump(void)
{
    for (unsigned i = 0; i < 8; i++)
    {
        simStep(CONTEXT_COMM);
    }
    used += simUsbTake(input + used, sizeof input - used);
    unsigned at = 0;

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
        uint8_t raw[600];
        uint16_t size;
        TEST_ASSERT_EQUAL(ERR_OK,
                          message_codec_unframe(input + at, end - at, raw, sizeof raw, &size));
        TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, size, &incoming));
        at = end + 1;
        if (!incoming.request_id)
        {
            continue;
        }
        rx = incoming;
        if (rx.which_body == sbb_Frame_result_tag)
        {
            resultId = rx.request_id;
            position = rx.body.result.position;
            result = (ErrorCode)rx.body.result.error;
        }
    }
    memmove(input, input + at, used - at);
    used -= at;
}

static uint32_t send(void)
{
    uint8_t raw[600];
    uint8_t bytes[600];
    uint16_t size;
    uint16_t length;
    tx.request_id = ++ids;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &size));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, size, bytes, sizeof bytes, &length));
    simUsbInject(bytes, length);
    pump();
    return ids;
}

static void hello(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();
}

static void runtimeStep(void)
{
    simStep(CONTEXT_RUNTIME);
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    for (unsigned job = 0; job < 4 && !runtime_services_registry_idle(); ++job)
    {
        simStep(CONTEXT_SERVICE);
    }
#endif
}

static void drive(unsigned us, uint8_t comm)
{
    for (unsigned at = 0; at < us; at += 1000)
    {
        simAdvanceUs(1000);

        for (unsigned n = 0; n < 3; n++)
        {
            simStep(CONTEXT_SAFETY);
            runtimeStep();
            simStep(CONTEXT_CAN);
        }
        if (comm)
        {
            pump();
        }
        if (comm && (at + 1000) % 1000000 == 0)
        {
            memset(&tx, 0, sizeof tx);
            tx.which_body = sbb_Frame_ping_tag;
            send();
        }
    }
}

static void startBoard(void)
{
    memset(registers, 0, sizeof registers);
    registers[4] = 0x0a;
    registers[5] = 0x50;
    registers[8] = 6;
    registers[9] = 0x40;
    TEST_ASSERT_EQUAL(ERR_OK,
                      simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, registers, sizeof registers));
    simAddBackboneExpanders();
    firmware_start();
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    simStep(CONTEXT_SERVICE);
#endif
    TEST_ASSERT_FALSE(simRestartRequested());
    hello();
}

static void resetBoard(uint64_t uid)
{
    test_reset_all();
    used = ids = resultId = position = 0;
    result = 0xffff;
    simSetUniqueId(uid);
    startBoard();
}

static void fixture(void)
{
    memset(&wire, 0, sizeof wire);
    wire.version = 257;
    wire.boards_count = 2;
    wire.boards[0].unique_id = BOARD_A;
    strcpy(wire.boards[0].name, "Temperatura è A");
    wire.boards[1].unique_id = BOARD_B;
    strcpy(wire.boards[1].name, "LED B");
    wire.devices_count = 2;

    for (unsigned i = 0; i < 2; i++)
    {
        uint64_t selectedBoard;
        if (i)
        {
            selectedBoard = BOARD_B;
        }
        else
        {
            selectedBoard = BOARD_A;
        }
        wire.devices[i] = (sbb_DeviceEntryMsg){.device_id = 11 + i,
                                               .class_id = 5,
                                               .board = selectedBoard,
                                               .driver_chapter = 1,
                                               .bus = 0xff,
                                               .address = 0xffff,
                                               .topics_count = 1,
                                               .topics = {0x300 + i}};
    }
    wire.shared_count = 1;
    wire.shared[0] = (sbb_SharedTopic){.network = 0x300,
                                       .owner_board = BOARD_A,
                                       .can_channel = 44,
                                       .subscribers_count = 1,
                                       .subscribers = {BOARD_B}};
}

void setUp(void)
{
    resetBoard(BOARD_A);
    fixture();
}

void tearDown(void)
{
}

static uint32_t topologySend(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_topology_tag;
    tx.body.topology = wire;
    return send();
}

static void apply(void)
{
    uint32_t id = topologySend();
    drive(100000, 1);
    TEST_ASSERT_EQUAL(id, resultId);
    TEST_ASSERT_EQUAL(ERR_OK, result);
    TEST_ASSERT_EQUAL(wire.version, position);
}

static void loadAndStart(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_begin_tag;
    tx.body.load_begin.total_size = sizeof device_bindings_sbp;
    tx.body.load_begin.isa_major = tx.body.load_begin.api_level = 1;
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, device_bindings_sbp, sizeof device_bindings_sbp);
    sha256_final(&sha, tx.body.load_begin.sha256);
    uint32_t id = send();
    TEST_ASSERT_EQUAL(id, resultId);
    TEST_ASSERT_EQUAL(ERR_OK, result);

    for (unsigned at = 0; at < sizeof device_bindings_sbp; at += 512)
    {
        unsigned count = sizeof device_bindings_sbp - at;
        if (count > 512)
        {
            count = 512;
        }
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_load_chunk_tag;
        tx.body.load_chunk.index = at / 512;
        tx.body.load_chunk.data.size = count;
        memcpy(tx.body.load_chunk.data.bytes, device_bindings_sbp + at, count);
        tx.body.load_chunk.crc32 = crc32_update(0, device_bindings_sbp + at, count);
        send();
        TEST_ASSERT_EQUAL(sbb_Frame_ack_tag, rx.which_body);
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_end_tag;
    id = send();
    TEST_ASSERT_EQUAL(id, resultId);
    TEST_ASSERT_EQUAL(ERR_OK, result);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_start_tag;
    id = send();
    drive(5200000, 1);
    TEST_ASSERT_EQUAL(id, resultId);
    TEST_ASSERT_EQUAL(ERR_OK, result);
}

static Topic shared(void)
{
    Topic topic;
    uint32_t epoch;
    uint32_t version;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_sharing_state(0x300, &topic, &epoch, &version));
    return topic;
}

static void saved(uint32_t version)
{
    const uint8_t *bytes;
    TopologyStoreTicket ticket;
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_load(&bytes, &ticket));
    TEST_ASSERT_EQUAL(version, ticket.version);
    static TopologyPlan plan;
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_decode(&plan, bytes, ticket.length));
    TEST_ASSERT_EQUAL(version, plan.version);
}

static void test_board_a_publishes_and_reboot_loads_topology_before_package(void)
{
    apply();
    TEST_ASSERT_EQUAL(257, topology_discovery_version());
    DeviceEntry d;
    device_registry_entry(0, &d);
    TEST_ASSERT_TRUE(d.local);
    device_registry_entry(1, &d);
    TEST_ASSERT_FALSE(d.local);
    loadAndStart();
    Topic t = shared();
    TEST_ASSERT_EQUAL(TOPIC_ROLE_PUBLISHED, t.role);
    TEST_ASSERT_EQUAL(44, t.can_channel);
    TEST_ASSERT_EQUAL(OWNER_PROTOTHREAD(1), t.owner);
    saved(257);
    simRestart();
    used = 0;
    startBoard();
    drive(100000, 1);
    saved(257);
    t = shared();
    TEST_ASSERT_EQUAL(TOPIC_ROLE_PUBLISHED, t.role);
    device_registry_entry(0, &d);
    TEST_ASSERT_TRUE(d.local);
    TEST_ASSERT_EQUAL(5, d.class_id);
    RemoteBoard boards[32];
    uint8_t count;
    uint32_t gen;
    topology_discovery_snapshot(boards, 32, &count, &gen);
    TEST_ASSERT_EQUAL(1, boards[0].topology_version);
    TEST_ASSERT_EQUAL_STRING("Temperatura è A", boards[0].name);
}

static void test_board_b_receives_same_topology_without_granting_unknown_source_authority(void)
{
    resetBoard(BOARD_B);
    apply();
    loadAndStart();
    Topic t = shared();
    TEST_ASSERT_EQUAL(TOPIC_ROLE_RECEIVED, t.role);
    TEST_ASSERT_EQUAL(OWNER_CAN, t.owner);
    TEST_ASSERT_EQUAL(0xff, t.source_board);
    TEST_ASSERT_EQUAL(QUALITY_UNREACHABLE, t.quality);
    TEST_ASSERT_EQUAL(44, t.can_channel);
    uint32_t epoch;
    uint32_t version;
    internal_bus_sharing_state(0x300, &t, &epoch, &version);
    ReceivedTopic fake = {
        .program_epoch = epoch, .sharing_version = version, .source_board = 0, .can_channel = 44};
    uint32_t value = 123;
    TEST_ASSERT_EQUAL(
        PRG_STATE_NOT_ALLOWED,
        internal_bus_publish_received(0x300, &fake, (uint8_t *)&value, 4, 0, QUALITY_GOOD));
    DeviceEntry d;
    device_registry_entry(0, &d);
    TEST_ASSERT_FALSE(d.local);
    device_registry_entry(1, &d);
    TEST_ASSERT_TRUE(d.local);
}

static void test_sensor_moves_between_boards_without_reuploading_code(void)
{
    apply();
    loadAndStart();
    uint8_t original[16];
    uint8_t after[16];
    hal_storage_read(PARTITION_PKG_0, 0, original, 16);
    wire.version = 258;
    wire.devices[0].board = BOARD_B;
    wire.shared[0].owner_board = BOARD_B;
    wire.shared[0].subscribers[0] = BOARD_A;
    apply();
    Topic t = shared();
    TEST_ASSERT_EQUAL(TOPIC_ROLE_RECEIVED, t.role);
    TEST_ASSERT_EQUAL(OWNER_CAN, t.owner);
    DeviceEntry d;
    device_registry_entry(0, &d);
    TEST_ASSERT_FALSE(d.local);
    saved(258);
    wire.version = 259;
    wire.devices[0].board = BOARD_A;
    wire.shared[0].owner_board = BOARD_A;
    wire.shared[0].subscribers[0] = BOARD_B;
    apply();
    t = shared();
    TEST_ASSERT_EQUAL(TOPIC_ROLE_PUBLISHED, t.role);
    device_registry_entry(0, &d);
    TEST_ASSERT_TRUE(d.local);
    hal_storage_read(PARTITION_PKG_0, 0, after, 16);
    TEST_ASSERT_EQUAL_MEMORY(original, after, 16);
    saved(259);
}

static void test_incompatible_local_driver_rolls_back_registry_roles_and_persistence(void)
{
    apply();
    loadAndStart();
    wire.version = 258;
    wire.devices[0].class_id = 6;
    uint32_t id = topologySend();
    drive(100000, 1);
    TEST_ASSERT_EQUAL(id, resultId);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, result);
    TEST_ASSERT_EQUAL(257, topology_discovery_version());
    saved(257);
    DeviceEntry d;
    device_registry_entry(0, &d);
    TEST_ASSERT_EQUAL(5, d.class_id);
    TEST_ASSERT_TRUE(d.local);
    Topic t = shared();
    TEST_ASSERT_EQUAL(TOPIC_ROLE_PUBLISHED, t.role);
    TEST_ASSERT_EQUAL(OWNER_PROTOTHREAD(1), t.owner);
}

static void test_prepare_failure_never_stops_old_program_and_commit_failure_restores_it(void)
{
    apply();
    loadAndStart();
    uint32_t epoch = internal_bus_program_epoch();
    wire.version = 258;
    simStorageFailNext(0, 1, 0);
    uint32_t id = topologySend();
    TEST_ASSERT_EQUAL(id, resultId);
    TEST_ASSERT_NOT_EQUAL(ERR_OK, result);
    TEST_ASSERT_EQUAL(epoch, internal_bus_program_epoch());
    saved(257);
    id = topologySend();
    drive(100000, 0);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_poll());
    simStorageFailNext(1, 0, 0);
    drive(100000, 1);
    TEST_ASSERT_EQUAL(id, resultId);
    TEST_ASSERT_NOT_EQUAL(ERR_OK, result);
    TEST_ASSERT_EQUAL(257, topology_discovery_version());
    saved(257);
    Topic t = shared();
    TEST_ASSERT_EQUAL(TOPIC_ROLE_PUBLISHED, t.role);
}

static void test_invalid_plan_does_not_change_runtime_or_saved_topology(void)
{
    apply();
    loadAndStart();
    uint32_t epoch = internal_bus_program_epoch();
    wire.version = 258;
    wire.shared[0].can_channel = 990;
    uint32_t id = topologySend();
    TEST_ASSERT_EQUAL(id, resultId);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, result);
    TEST_ASSERT_EQUAL(epoch, internal_bus_program_epoch());
    saved(257);
    wire.shared[0].can_channel = 44;
    wire.devices[0].topics[0] = 70000;
    id = topologySend();
    TEST_ASSERT_EQUAL(id, resultId);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, result);
    TEST_ASSERT_EQUAL(epoch, internal_bus_program_epoch());
    saved(257);
}

static void test_disconnect_after_acceptance_finishes_commit_without_old_session_reply(void)
{
    apply();
    wire.version = 258;
    uint32_t id = topologySend();
    simUsbConnect(0);
    pump();
    drive(100000, 1);
    TEST_ASSERT_NOT_EQUAL(id, resultId);
    TEST_ASSERT_EQUAL(258, topology_discovery_version());
    saved(258);
    simUsbConnect(1);
    pump();
    hello();
    TEST_ASSERT_EQUAL(258, topology_discovery_version());
}

static void test_corrupt_saved_topology_enters_safe_and_explicit_replacement_preserves_package(void)
{
    apply();
    loadAndStart();
    uint8_t package[16];
    uint8_t after[16];
    hal_storage_read(PARTITION_PKG_0, 0, package, 16);
    const uint8_t *bytes;
    TopologyStoreTicket ticket;
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_load(&bytes, &ticket));
    uint8_t zero = 0;
    TEST_ASSERT_EQUAL(ERR_OK,
                      hal_storage_write(PARTITION_TOPOLOGY, ticket.bank * 32768u + 32, &zero, 1));
    simRestart();
    used = 0;
    startBoard();
    drive(100000, 1);
    BoardMode mode;
    mode_manager_current(&mode);
    TEST_ASSERT_EQUAL(BOARD_MODE_SAFE, mode);
    uint8_t count;
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(0, count);
    TEST_ASSERT_FALSE(simRestartRequested());
    wire.version = 258;
    apply();
    saved(258);
    mode_manager_current(&mode);
    TEST_ASSERT_EQUAL(BOARD_MODE_SAFE, mode);
    hal_storage_read(PARTITION_PKG_0, 0, after, 16);
    TEST_ASSERT_EQUAL_MEMORY(package, after, 16);
    simRestart();
    used = 0;
    startBoard();
    drive(100000, 1);
    mode_manager_current(&mode);
    TEST_ASSERT_EQUAL(BOARD_MODE_NORMAL, mode);
    TEST_ASSERT_EQUAL(TOPIC_ROLE_PUBLISHED, shared().role);
}

static uint16_t crc16(const uint8_t *data, unsigned length)
{
    uint16_t crc = 0xffff;

    for (unsigned i = 0; i < length; i++)
    {
        crc ^= (uint16_t)data[i] << 8;

        for (unsigned j = 0; j < 8; j++)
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

static void proveRemote(uint8_t node, uint32_t uptime, uint8_t tid, const char *name)
{
    CanFrame hb = {.id = (4u << 26) | (3u << 21) | (7509u << 8) | node,
                   .len = 8,
                   .timestamp_us = hal_time_us()};

    for (unsigned i = 0; i < 4; i++)
    {
        hb.data[i] = (uint8_t)(uptime >> (8 * i));
    }
    hb.data[6] = (uint8_t)wire.version;
    hb.data[7] = (uint8_t)(0xe0 | tid);
    simCanInject(&hb);
    drive(10000, 1);
    CanFrame query;
    uint8_t transfer = 0;
    uint8_t found = 0;
    uint8_t local;
    can_bridge_node_id(&local);

    while (simCanTake(&query))
    {
        if ((query.id & (1u << 25)) && (query.id & (1u << 24)) && ((query.id >> 14) & 511) == 430 &&
            ((query.id >> 7) & 127) == node)
        {
            transfer = query.data[query.len - 1] & 31;
            found = 1;
        }
    }
    TEST_ASSERT_TRUE(found);
    uavcan_node_GetInfo_Response_1_0 info = {0};
    /* The compatible fixture must use this build's major, including tagged CI. */
    uint64_t ownUid;
    RemoteBoard own;
    TEST_ASSERT_EQUAL(ERR_OK, hal_unique_id(&ownUid));
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_find(ownUid, &own));
    info.software_version.major = own.firmware_major;

    for (unsigned i = 0; i < 8; i++)
    {
        info.unique_id[i] = (uint8_t)(BOARD_A >> (8 * i));
    }
    info.protocol_version.major = 1;
    info.software_vcs_revision_id = ((uint64_t)1 << 32) | 1;
    info.name.count = strlen(name);
    memcpy(info.name.elements, name, info.name.count);
    uint8_t data[450];
    size_t size = 448;
    TEST_ASSERT_EQUAL(0, uavcan_node_GetInfo_Response_1_0_serialize_(&info, data, &size));
    uint16_t crc = crc16(data, size);
    data[size++] = (uint8_t)(crc >> 8);
    data[size++] = (uint8_t)crc;
    unsigned at = 0;
    unsigned index = 0;

    while (at < size)
    {
        CanFrame frame = {.id = (5u << 26) | (1u << 25) | (430u << 14) | ((uint32_t)local << 7) |
                                node,
                          .timestamp_us = hal_time_us()};
        unsigned n = size - at;
        if (n > 7)
        {
            n = 7;
        }
        memcpy(frame.data, data + at, n);
        at += n;
        uint32_t selectedFlags = (transfer);
        if (!index)
        {
            selectedFlags |= 0x80;
        }
        if (at == size)
        {
            selectedFlags |= 0x40;
        }
        if (!(index & 1))
        {
            selectedFlags |= 0x20;
        }
        frame.data[n] = (uint8_t)(selectedFlags);
        frame.len = n + 1;
        simCanInject(&frame);
        index++;
    }
    drive(10000, 1);
    uint8_t challenge[10];
    unsigned received = 0;
    found = 0;

    while (simCanTake(&query))
    {
        if ((query.id & (1u << 25)) && (query.id & (1u << 24)) && ((query.id >> 14) & 511) == 202 &&
            ((query.id >> 7) & 127) == node)
        {
            unsigned n = query.len - 1;
            TEST_ASSERT_LESS_OR_EQUAL(sizeof challenge, received + n);
            memcpy(challenge + received, query.data, n);
            received += n;
            transfer = query.data[n] & 31;
            found = 1;
        }
    }
    TEST_ASSERT_TRUE(found);
    TEST_ASSERT_EQUAL(10, received);
    memcpy(data, challenge, 8);

    for (unsigned i = 0; i < 8; i++)
    {
        data[8 + i] = (uint8_t)(BOARD_A >> (8 * i));
    }

    for (unsigned i = 0; i < 4; i++)
    {
        data[16 + i] = (uint8_t)(wire.version >> (8 * i));
    }
    data[20] = 1;
    size = 21;
    crc = crc16(data, size);
    data[size++] = (uint8_t)(crc >> 8);
    data[size++] = (uint8_t)crc;
    at = index = 0;

    while (at < size)
    {
        CanFrame frame = {.id = (5u << 26) | (1u << 25) | (202u << 14) | ((uint32_t)local << 7) |
                                node,
                          .timestamp_us = hal_time_us()};
        unsigned n = size - at;
        if (n > 7)
        {
            n = 7;
        }
        memcpy(frame.data, data + at, n);
        at += n;
        uint32_t selectedFlags2 = (transfer);
        if (!index)
        {
            selectedFlags2 |= 0x80;
        }
        if (at == size)
        {
            selectedFlags2 |= 0x40;
        }
        if (!(index & 1))
        {
            selectedFlags2 |= 0x20;
        }
        frame.data[n] = (uint8_t)(selectedFlags2);
        frame.len = n + 1;
        simCanInject(&frame);
        index++;
    }
    drive(10000, 1);
    if (uptime >= 4)
    {
        /* Identity alone is not a phase proof. This independently encoded peer
         * snapshot matches the already established common time in this fixture. */
        static uint8_t domainTid;
        uint8_t domain[10] = {0};
        uint64_t common = hal_time_us();

        for (unsigned n = 0; n < 7; n++)
        {
            domain[n] = (uint8_t)(common >> (8 * n));
        }
        domain[7] = 1;
        crc = crc16(domain, 8);
        domain[8] = (uint8_t)(crc >> 8);
        domain[9] = (uint8_t)crc;
        CanFrame f = {.id = (1u << 26) | (3u << 21) | (2000u << 8) | node,
                      .len = 8,
                      .timestamp_us = hal_time_us()};
        memcpy(f.data, domain, 7);
        f.data[7] = (uint8_t)(0xa0 | (domainTid & 31));
        simCanInject(&f);
        memcpy(f.data, domain + 7, 3);
        f.data[3] = (uint8_t)(0x40 | (domainTid++ & 31));
        f.len = 4;
        simCanInject(&f);
        drive(10000, 1);
    }
}

static void value(uint8_t node, int32_t n, uint8_t tid)
{
    spaghetti_Value_1_0 v = {.time_ms = (uint16_t)(hal_time_us() / 1000), .quality = QUALITY_GOOD};
    memcpy(&v.value, &n, 4);
    CanFrame f = {.id = (3u << 26) | (3u << 21) | (1044u << 8) | node,
                  .len = 8,
                  .timestamp_us = hal_time_us()};
    size_t size = 7;
    TEST_ASSERT_EQUAL(0, spaghetti_Value_1_0_serialize_(&v, f.data, &size));
    f.data[7] = (uint8_t)(0xe0 | tid);
    simCanInject(&f);
    drive(10000, 1);
}

static void
test_confirmed_identity_resolves_pending_signal_and_cannot_override_new_local_owner(void)
{
    resetBoard(BOARD_B);
    apply();
    loadAndStart();
    uint8_t local;
    can_bridge_node_id(&local);
    uint8_t peer;
    if (local == 1)
    {
        peer = 2;
    }
    else
    {
        peer = 1;
    }
    value(peer, 999, 0);
    TEST_ASSERT_EQUAL(QUALITY_UNREACHABLE, shared().quality);
    proveRemote(peer, 10, 0, "temperature.product");
    RemoteBoard source;
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_find(BOARD_A, &source));
    TEST_ASSERT_EQUAL(source.source_index, shared().source_board);
    value(peer, 777, 1);
    uint8_t data[8];
    uint8_t length;
    uint64_t when;
    Quality quality;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_read(0x300, data, &length, &when, &quality));
    int32_t observed;
    memcpy(&observed, data, 4);
    TEST_ASSERT_EQUAL(777, observed);
    TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
    proveRemote(peer, 0, 1, "changed.product");
    TEST_ASSERT_EQUAL(source.source_index, shared().source_board);
    RemoteBoard boards[32];
    uint8_t count;
    uint32_t generation;
    topology_discovery_snapshot(boards, 32, &count, &generation);
    TEST_ASSERT_EQUAL(2, count);
    TEST_ASSERT_EQUAL_STRING("Temperatura è A", boards[1].name);
    wire.version = 258;
    wire.devices[0].board = BOARD_B;
    wire.shared[0].owner_board = BOARD_B;
    wire.shared[0].subscribers[0] = BOARD_A;
    apply();
    TEST_ASSERT_EQUAL(TOPIC_ROLE_PUBLISHED, shared().role);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_read(0x300, data, &length, &when, &quality));
    memcpy(&observed, data, 4);
    TEST_ASSERT_EQUAL(11, observed);
    value(peer, 1234567, 2);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_read(0x300, data, &length, &when, &quality));
    memcpy(&observed, data, 4);
    TEST_ASSERT_EQUAL(11, observed);
    TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
}

static uint32_t transferChecksum;

static void transferOpen(uint32_t id, uint32_t version, unsigned boards, unsigned devices,
                         unsigned shared, unsigned items)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_topology_transfer_tag;
    tx.body.topology_transfer = (sbb_TopologyTransfer){.transaction = id,
                                                       .version = version,
                                                       .board_count = boards,
                                                       .device_count = devices,
                                                       .shared_count = shared,
                                                       .item_count = items};
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_topology_transfer_tag, rx.which_body);
    TEST_ASSERT_EQUAL(0, rx.body.topology_transfer.error);
    TEST_ASSERT_EQUAL(sbb_TopologyTransfer_State_RECEIVING, rx.body.topology_transfer.state);
    transferChecksum = 0;
}

static void transferData(uint32_t id, unsigned index)
{
    tx.body.topology_transfer.action = sbb_TopologyTransfer_Action_DATA;
    tx.body.topology_transfer.transaction = id;
    tx.body.topology_transfer.index = index;
    uint8_t bytes[256];
    pb_ostream_t stream = pb_ostream_from_buffer(bytes, sizeof bytes);
    TEST_ASSERT_TRUE(pb_encode(&stream, sbb_TopologyTransfer_fields, &tx.body.topology_transfer));
    uint8_t length[2] = {
        (uint8_t)stream.bytes_written,
        (uint8_t)(stream.bytes_written >> 8),
    };
    transferChecksum = crc32_update(transferChecksum, length, 2);
    transferChecksum = crc32_update(transferChecksum, bytes, stream.bytes_written);
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_topology_transfer_tag, rx.which_body);
    TEST_ASSERT_EQUAL(0, rx.body.topology_transfer.error);
    TEST_ASSERT_EQUAL(index + 1, rx.body.topology_transfer.next_index);
    TEST_ASSERT_EQUAL_HEX32(transferChecksum, rx.body.topology_transfer.checksum);
}

static void transferEmpty(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_topology_transfer_tag;
}

static uint32_t transferCommit(uint32_t id)
{
    transferEmpty();
    tx.body.topology_transfer = (sbb_TopologyTransfer){.action = sbb_TopologyTransfer_Action_COMMIT,
                                                       .transaction = id,
                                                       .checksum = transferChecksum};
    return send();
}

static void test_full_network_transfers_832_bounded_items_and_survives_reboot(void)
{
    uint32_t usedBefore;
    uint32_t peak;
    uint32_t usedAfter;
    simBigMemoryUsage(&usedBefore, &peak);
    TEST_ASSERT_EQUAL(4752, sizeof(sbb_Frame));
    transferOpen(123, 0x12345678, 32, 32, 192, 832);
    unsigned index = 0;
    uint64_t uids[32];

    for (unsigned i = 0; i < 32; i++)
    {
        if (i)
        {
            uids[i] = i;
        }
        else
        {
            uids[i] = BOARD_A;
        }
    }

    for (unsigned i = 0; i < 32; i++)
    {
        transferEmpty();
        sbb_TopologyTransfer *t = &tx.body.topology_transfer;
        t->which_item = sbb_TopologyTransfer_board_tag;
        t->item.board.unique_id = uids[i];
        strcpy(t->item.board.name, "Maximum board");
        transferData(123, index++);
    }

    for (unsigned i = 0; i < 32; i++)
    {
        transferEmpty();
        sbb_TopologyTransfer *t = &tx.body.topology_transfer;
        t->which_item = sbb_TopologyTransfer_device_tag;
        t->item.device.has_device = 1;
        t->item.device.device = (sbb_DeviceEntryMsg){.device_id = 100 + i,
                                                     .class_id = 5,
                                                     .board = uids[i],
                                                     .driver_chapter = 1,
                                                     .bus = 0xff,
                                                     .address = 0xffff};
        t->item.device.first_topic = 0x300 + i;
        t->item.device.topic_count = 1;
        transferData(123, index++);
    }

    for (unsigned i = 0; i < 192; i++)
    {
        transferEmpty();
        sbb_TopologyTransfer *t = &tx.body.topology_transfer;
        t->which_item = sbb_TopologyTransfer_shared_tag;
        t->item.shared = (sbb_SharedTopic){.network = 0x400 + i,
                                           .owner_board = uids[i % 32],
                                           .can_channel = i,
                                           .subscribers_count = 8};

        for (unsigned j = 0; j < 8; j++)
        {
            t->item.shared.subscribers[j] = uids[j];
        }
        transferData(123, index++);

        for (unsigned group = 1; group < 4; group++)
        {
            transferEmpty();
            t = &tx.body.topology_transfer;
            t->which_item = sbb_TopologyTransfer_subscribers_tag;
            t->item.subscribers.network = 0x400 + i;
            t->item.subscribers.boards_count = 8;

            for (unsigned j = 0; j < 8; j++)
            {
                t->item.subscribers.boards[j] = uids[group * 8 + j];
            }
            transferData(123, index++);
        }
    }
    TEST_ASSERT_EQUAL(832, index);
    uint32_t commitId = transferCommit(123);
    transferEmpty();
    tx.body.topology_transfer =
        (sbb_TopologyTransfer){.action = sbb_TopologyTransfer_Action_STATUS, .transaction = 123};
    send();
    TEST_ASSERT_EQUAL(sbb_TopologyTransfer_State_APPLYING, rx.body.topology_transfer.state);
    drive(100000, 1);
    TEST_ASSERT_EQUAL(commitId, rx.request_id);
    TEST_ASSERT_EQUAL(sbb_Frame_topology_transfer_tag, rx.which_body);
    TEST_ASSERT_EQUAL(sbb_TopologyTransfer_State_COMMITTED, rx.body.topology_transfer.state);
    TEST_ASSERT_EQUAL(0, rx.body.topology_transfer.error);
    TEST_ASSERT_EQUAL(0x12345678, topology_discovery_version());
    const uint8_t *payload;
    TopologyStoreTicket ticket;
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_load(&payload, &ticket));
    static TopologyPlan full;
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_decode(&full, payload, ticket.length));
    TEST_ASSERT_EQUAL(32, full.board_count);
    TEST_ASSERT_EQUAL(32, full.device_count);
    TEST_ASSERT_EQUAL(192, full.shared_count);
    TEST_ASSERT_EQUAL(3308, ticket.length);

    for (unsigned i = 0; i < 192; i++)
    {
        TEST_ASSERT_EQUAL_HEX32(UINT32_MAX, full.shared[i].subscribers);
    }
    simBigMemoryUsage(&usedAfter, &peak);
    TEST_ASSERT_EQUAL(usedBefore, usedAfter);
    uint32_t generation = ticket.generation;
    transferCommit(123);
    TEST_ASSERT_EQUAL(sbb_TopologyTransfer_State_COMMITTED, rx.body.topology_transfer.state);
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_load(&payload, &ticket));
    TEST_ASSERT_EQUAL(generation, ticket.generation);
    simRestart();
    used = 0;
    startBoard();
    saved(0x12345678);
    uint8_t count;
    device_registry_count(&count);
    TEST_ASSERT_EQUAL(32, count);
}

static void test_transfer_retries_are_idempotent_and_bad_order_or_checksum_never_commit(void)
{
    transferOpen(44, 100, 2, 0, 0, 2);
    transferEmpty();
    tx.body.topology_transfer.which_item = sbb_TopologyTransfer_device_tag;
    tx.body.topology_transfer.item.device.has_device = 1;
    tx.body.topology_transfer.transaction = 44;
    tx.body.topology_transfer.action = sbb_TopologyTransfer_Action_DATA;
    send();
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, rx.body.topology_transfer.error);
    TEST_ASSERT_EQUAL(0, rx.body.topology_transfer.next_index);
    transferEmpty();
    tx.body.topology_transfer.which_item = sbb_TopologyTransfer_board_tag;
    tx.body.topology_transfer.item.board.unique_id = BOARD_A;
    transferData(44, 0);
    sbb_Frame previous = tx;
    send();
    TEST_ASSERT_EQUAL(0, rx.body.topology_transfer.error);
    TEST_ASSERT_EQUAL(1, rx.body.topology_transfer.next_index);
    strcpy(tx.body.topology_transfer.item.board.name, "Different");
    send();
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, rx.body.topology_transfer.error);
    tx = previous;
    tx.body.topology_transfer.index = 2;
    send();
    TEST_ASSERT_EQUAL(COM_MISSING_CHUNK, rx.body.topology_transfer.error);
    transferEmpty();
    tx.body.topology_transfer.which_item = sbb_TopologyTransfer_board_tag;
    tx.body.topology_transfer.item.board.unique_id = BOARD_B;
    transferData(44, 1);
    uint32_t checksum = transferChecksum;
    transferChecksum ^= 1;
    transferCommit(44);
    TEST_ASSERT_EQUAL(PRG_INTEGRITY, rx.body.topology_transfer.error);
    TEST_ASSERT_EQUAL(0, topology_discovery_version());
    transferChecksum = checksum;
    uint32_t id = transferCommit(44);
    drive(100000, 1);
    TEST_ASSERT_EQUAL(id, rx.request_id);
    TEST_ASSERT_EQUAL(sbb_TopologyTransfer_State_COMMITTED, rx.body.topology_transfer.state);
    saved(100);
}

static void test_transfer_disconnect_timeout_and_abort_release_only_inactive_plan(void)
{
    apply();
    uint32_t epoch = internal_bus_program_epoch();
    transferOpen(100, 300, 1, 0, 0, 1);
    uint32_t id = topologySend();
    TEST_ASSERT_EQUAL(id, resultId);
    TEST_ASSERT_EQUAL(HAL_BUSY, result);
    TEST_ASSERT_EQUAL(epoch, internal_bus_program_epoch());
    simUsbConnect(0);
    pump();
    simUsbConnect(1);
    pump();
    hello();
    transferEmpty();
    tx.body.topology_transfer =
        (sbb_TopologyTransfer){.action = sbb_TopologyTransfer_Action_STATUS, .transaction = 100};
    send();
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, rx.body.topology_transfer.error);
    saved(257);
    transferOpen(101, 301, 0, 0, 0, 0);
    drive(11000000, 1);
    transferEmpty();
    tx.body.topology_transfer =
        (sbb_TopologyTransfer){.action = sbb_TopologyTransfer_Action_STATUS, .transaction = 101};
    send();
    TEST_ASSERT_EQUAL(sbb_TopologyTransfer_State_ABORTED, rx.body.topology_transfer.state);
    saved(257);
    transferOpen(102, 302, 0, 0, 0, 0);
    transferEmpty();
    tx.body.topology_transfer =
        (sbb_TopologyTransfer){.action = sbb_TopologyTransfer_Action_ABORT, .transaction = 102};
    send();
    TEST_ASSERT_EQUAL(sbb_TopologyTransfer_State_ABORTED, rx.body.topology_transfer.state);
    saved(257);
    transferOpen(103, 303, 0, 0, 0, 0);
    uint32_t commit = transferCommit(103);
    drive(100000, 1);
    TEST_ASSERT_EQUAL(commit, rx.request_id);
    TEST_ASSERT_EQUAL(sbb_TopologyTransfer_State_COMMITTED, rx.body.topology_transfer.state);
    saved(303);
}

static void test_same_version_is_idempotent_and_cannot_relabel_a_different_mapping(void)
{
    apply();
    loadAndStart();
    uint32_t epoch = internal_bus_program_epoch();
    const uint8_t *payload;
    TopologyStoreTicket before;
    TopologyStoreTicket after;
    topology_store_load(&payload, &before);
    apply();
    TEST_ASSERT_EQUAL(epoch, internal_bus_program_epoch());
    topology_store_load(&payload, &after);
    TEST_ASSERT_EQUAL(before.generation, after.generation);
    sbb_BoardEntry board = wire.boards[0];
    wire.boards[0] = wire.boards[1];
    wire.boards[1] = board;
    sbb_DeviceEntryMsg device = wire.devices[0];
    wire.devices[0] = wire.devices[1];
    wire.devices[1] = device;
    apply();
    TEST_ASSERT_EQUAL(epoch, internal_bus_program_epoch());
    topology_store_load(&payload, &after);
    TEST_ASSERT_EQUAL(before.generation, after.generation);
    wire.shared[0].can_channel = 45;
    uint32_t id = topologySend();
    TEST_ASSERT_EQUAL(id, resultId);
    TEST_ASSERT_EQUAL(CAN_TOPOLOGY_MISMATCH, result);
    TEST_ASSERT_EQUAL(epoch, internal_bus_program_epoch());
    saved(257);
}

static void test_lost_commit_readback_resolves_durable_new_plan_without_false_rollback(void)
{
    apply();
    loadAndStart();
    wire.version = 258;
    wire.shared[0].can_channel = 45;
    uint32_t id = topologySend();
    drive(100000, 0);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_poll());
    simTopologyFailAfterWrite(1);
    drive(100000, 1);
    TEST_ASSERT_EQUAL(id, resultId);
    TEST_ASSERT_EQUAL(ERR_OK, result);
    TEST_ASSERT_EQUAL(258, topology_discovery_version());
    saved(258);
    TEST_ASSERT_EQUAL(45, shared().can_channel);
    TEST_ASSERT_TRUE(scheduler_execution_enabled());
}

static void test_unresolved_durable_decision_keeps_code_stopped_until_restart(void)
{
    apply();
    loadAndStart();
    wire.version = 258;
    uint32_t id = topologySend();
    drive(100000, 0);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_poll());
    simTopologyFailAfterWrite(UINT32_MAX);
    drive(250000, 1);
    TEST_ASSERT_TRUE(health_supervisor_is_stopping());
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
    TEST_ASSERT_NOT_EQUAL(id, resultId);
    TEST_ASSERT_EQUAL(257, topology_discovery_version());
    /* Only reboot resolves this unreadable durable decision; no RAM rollback
       was guessed. The physically programmed committed bank is still present. */
    simRestart();
    used = 0;
    startBoard();
    drive(100000, 1);
    saved(258);
    TEST_ASSERT_EQUAL(258, topology_discovery_version());
    TEST_ASSERT_TRUE(scheduler_execution_enabled());
}

static void test_saved_topology_wins_over_compiled_fixture_defaults_on_restart(void)
{
    wire.devices[0].board = BOARD_B;
    wire.shared[0].owner_board = BOARD_B;
    wire.shared[0].subscribers[0] = BOARD_A;
    apply();
    simRestart();
    used = 0;
    memset(registers, 0, sizeof registers);
    registers[4] = 0x0a;
    registers[5] = 0x50;
    registers[8] = 6;
    registers[9] = 0x40;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, registers, sizeof registers);
    simAddBackboneExpanders();
    DeviceDescription defaults = {.device_id = 11,
                                  .class_id = 5,
                                  .driver_chapter = 1,
                                  .bus = 0xff,
                                  .address = 0xffff,
                                  .rows = {0xff, 0xff, 0xff},
                                  .first_topic_network = 0x300,
                                  .topic_count = 1};
    firmware_start_fixture(device_bindings_sbp, sizeof device_bindings_sbp, &defaults, 1, BOARD_A);
    TEST_ASSERT_FALSE(simRestartRequested());
    drive(100000, 1);
    DeviceEntry entry;
    device_registry_entry(0, &entry);
    TEST_ASSERT_FALSE(entry.local);
    TEST_ASSERT_EQUAL_UINT64(BOARD_B, entry.board);
    TEST_ASSERT_EQUAL(TOPIC_ROLE_RECEIVED, shared().role);
    TEST_ASSERT_EQUAL(0xff, shared().source_board);
    saved(257);
}

static void test_transfer_commit_progresses_under_usb_backpressure_and_retries_final_reply(void)
{
    transferOpen(500, 500, 0, 0, 0, 0);
    simUsbSetSendLimit(0);

    for (unsigned i = 0; i < 32; i++)
    {
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_ping_tag;
        send();
    }
    uint32_t commit = transferCommit(500);
    drive(100000, 1);
    TEST_ASSERT_EQUAL(500, topology_discovery_version());
    saved(500);
    TEST_ASSERT_NOT_EQUAL(commit, rx.request_id);
    simUsbSetSendLimit(600);
    drive(100000, 1);
    TEST_ASSERT_EQUAL(commit, rx.request_id);
    TEST_ASSERT_EQUAL(sbb_Frame_topology_transfer_tag, rx.which_body);
    TEST_ASSERT_EQUAL(sbb_TopologyTransfer_State_COMMITTED, rx.body.topology_transfer.state);
    TEST_ASSERT_EQUAL(0, rx.body.topology_transfer.error);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_transfer_commit_progresses_under_usb_backpressure_and_retries_final_reply);
    RUN_TEST(test_saved_topology_wins_over_compiled_fixture_defaults_on_restart);
    RUN_TEST(test_lost_commit_readback_resolves_durable_new_plan_without_false_rollback);
    RUN_TEST(test_unresolved_durable_decision_keeps_code_stopped_until_restart);
    RUN_TEST(test_same_version_is_idempotent_and_cannot_relabel_a_different_mapping);
    RUN_TEST(test_full_network_transfers_832_bounded_items_and_survives_reboot);
    RUN_TEST(test_transfer_retries_are_idempotent_and_bad_order_or_checksum_never_commit);
    RUN_TEST(test_transfer_disconnect_timeout_and_abort_release_only_inactive_plan);
    RUN_TEST(test_confirmed_identity_resolves_pending_signal_and_cannot_override_new_local_owner);
    RUN_TEST(test_corrupt_saved_topology_enters_safe_and_explicit_replacement_preserves_package);
    RUN_TEST(test_board_a_publishes_and_reboot_loads_topology_before_package);
    RUN_TEST(test_board_b_receives_same_topology_without_granting_unknown_source_authority);
    RUN_TEST(test_sensor_moves_between_boards_without_reuploading_code);
    RUN_TEST(test_incompatible_local_driver_rolls_back_registry_roles_and_persistence);
    RUN_TEST(test_prepare_failure_never_stops_old_program_and_commit_failure_restores_it);
    RUN_TEST(test_invalid_plan_does_not_change_runtime_or_saved_topology);
    RUN_TEST(test_disconnect_after_acceptance_finishes_commit_without_old_session_reply);
    return UNITY_END();
}
