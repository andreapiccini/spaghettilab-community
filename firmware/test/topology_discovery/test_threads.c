/** TOP-01: actual CAN/Comm threads discover two peers and serve frozen USB pages. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "entry.h"
#include "topology_discovery.h"
#include "can_bridge.h"
#include "device_registry.h"
#include "internal_bus.h"
#include "message_codec.h"
#include "system_tables.h"
#include "sim_control.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "error_codes.h"
#include "uavcan/node/GetInfo_1_0.h"
static sbb_Frame tx;
static sbb_Frame rx;
static sbb_Frame decoded;
static uint8_t bytes[8192];
static uint8_t local;
static uint8_t answer;
static uint8_t alive[2] = {
    1,
    1,
};
static uint8_t sequence[2];
static uint8_t summaryBytes[2][10];
static uint8_t summaryUsed[2];
static uint32_t peer_version;
static uint8_t matchingMajor;
static unsigned used;
static uint32_t ids;
static uint32_t wanted;
static uint64_t next[2];
static uint64_t pingAt;

static void delay(void)
{
    struct timespec t = {0, 1000000};
    nanosleep(&t, NULL);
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

static void information(uint8_t node, uint8_t tid)
{
    uavcan_node_GetInfo_Response_1_0 info = {0};
    uint64_t uid;
    if (node == 1)
    {
        uid = 0x111111;
    }
    else
    {
        uid = 0x222222;
    }

    for (unsigned i = 0; i < 8; i++)
    {
        info.unique_id[i] = (uint8_t)(uid >> (8 * i));
    }
    info.protocol_version.major = 1;
    info.software_version.major = matchingMajor;
    info.software_version.minor = 3;
    info.software_vcs_revision_id = ((uint64_t)1 << 32) | 1;
    const char *selectedName;
    if (node == 1)
    {
        selectedName = "remote.one";
    }
    else
    {
        selectedName = "remote.two";
    }
    const char *name = selectedName;
    info.name.count = strlen(name);
    memcpy(info.name.elements, name, info.name.count);
    uint8_t data[450];
    size_t size = 448;
    uavcan_node_GetInfo_Response_1_0_serialize_(&info, data, &size);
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
        uint32_t selectedFlags = (tid);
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
}

static void summary(const CanFrame *request, uint8_t node)
{
    unsigned slot = node - 1;
    unsigned n = request->len - 1;
    uint8_t tail = request->data[n];
    if (tail & 0x80)
    {
        summaryUsed[slot] = 0;
    }
    if (summaryUsed[slot] + n > 10)
    {
        return;
    }
    memcpy(summaryBytes[slot] + summaryUsed[slot], request->data, n);
    summaryUsed[slot] += n;
    if (!(tail & 0x40) || summaryUsed[slot] != 10)
    {
        return;
    }
    uint8_t data[23] = {0};
    memcpy(data, summaryBytes[slot], 8);
    uint64_t uid;
    if (node == 1)
    {
        uid = 0x111111;
    }
    else
    {
        uid = 0x222222;
    }

    for (unsigned i = 0; i < 8; i++)
    {
        data[8 + i] = (uint8_t)(uid >> (8 * i));
    }

    for (unsigned i = 0; i < 4; i++)
    {
        data[16 + i] = (uint8_t)(peer_version >> (8 * i));
    }
    data[20] = 1;
    uint16_t crc = crc16(data, 21);
    data[21] = (uint8_t)(crc >> 8);
    data[22] = (uint8_t)crc;
    unsigned at = 0;
    unsigned index = 0;

    while (at < 23)
    {
        CanFrame f = {.id = (5u << 26) | (1u << 25) | (202u << 14) | ((uint32_t)local << 7) | node,
                      .timestamp_us = hal_time_us()};
        n = 23 - at;
        if (n > 7)
        {
            n = 7;
        }
        memcpy(f.data, data + at, n);
        at += n;
        uint32_t selectedFlags2 = (tail & 31);
        if (!index)
        {
            selectedFlags2 |= 0x80;
        }
        if (at == 23)
        {
            selectedFlags2 |= 0x40;
        }
        if (!(index & 1))
        {
            selectedFlags2 |= 0x20;
        }
        f.data[n] = (uint8_t)(selectedFlags2);
        f.len = n + 1;
        simCanInject(&f);
        index++;
    }
}

static int send(uint8_t wait)
{
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t size;
    uint16_t n;
    tx.request_id = ++ids;
    if (message_codec_encode(&tx, raw, sizeof raw, &size) ||
        message_codec_frame(raw, size, wire, sizeof wire, &n))
    {
        return 0;
    }
    if (wait)
    {
        wanted = ids;
        answer = 0;
    }
    simUsbInject(wire, n);
    return 1;
}

static int tick(void)
{
    uint64_t now = hal_time_us();

    for (unsigned i = 0; i < 2; i++)
    {
        if (alive[i] && now >= next[i])
        {
            CanFrame frame = {.id = (4u << 26) | (3u << 21) | (7509u << 8) | (i + 1),
                              .len = 8,
                              .timestamp_us = now};
            uint32_t uptime = 10 + (uint32_t)(now / 1000000);

            for (unsigned n = 0; n < 4; n++)
            {
                frame.data[n] = (uint8_t)(uptime >> (8 * n));
            }
            frame.data[6] = (uint8_t)peer_version;
            frame.data[7] = (uint8_t)(0xe0 | (sequence[i]++ & 31));
            simCanInject(&frame);
            next[i] = now + 1000000;
        }
    }
    CanFrame frame;

    while (simCanTake(&frame))
    {
        if ((frame.id & (1u << 25)) && (frame.id & (1u << 24)))
        {
            uint8_t destination = (frame.id >> 7) & 127;
            unsigned service = (frame.id >> 14) & 511;
            if (destination == 1 || destination == 2)
            {
                if (service == 430)
                {
                    information(destination, frame.data[frame.len - 1] & 31);
                }
                else if (service == 202)
                {
                    summary(&frame, destination);
                }
            }
        }
    }
    if (now >= pingAt)
    {
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_ping_tag;
        if (!send(0))
        {
            return 0;
        }
        pingAt = now + 800000;
    }
    used += simUsbTake(bytes + used, sizeof bytes - used);
    unsigned at = 0;

    while (at < used)
    {
        unsigned end = at;

        while (end < used && bytes[end])
        {
            end++;
        }
        if (end == used)
        {
            break;
        }
        uint8_t raw[600];
        uint16_t n;
        if (end - at + 1 > 600 ||
            message_codec_unframe(bytes + at, end - at, raw, sizeof raw, &n) ||
            message_codec_decode(raw, n, &decoded))
        {
            return 0;
        }
        at = end + 1;
        if (decoded.request_id == wanted)
        {
            rx = decoded;
            answer = 1;
        }
    }
    memmove(bytes, bytes + at, used - at);
    used -= at;
    return !simWatchdogFired() && !simRestartRequested();
}

static int request(void)
{
    if (!send(1))
    {
        return 0;
    }
    uint64_t deadline = hal_time_us() + 1500000;

    while (!answer && hal_time_us() < deadline)
    {
        if (!tick())
        {
            return 0;
        }
        delay();
    }
    return answer;
}

static int page(uint32_t snapshot, uint32_t offset, uint32_t count)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_boards_tag;
    tx.body.boards = (sbb_Boards){.snapshot = snapshot, .offset = offset, .count = count};
    return request() && rx.which_body == sbb_Frame_board_list_tag;
}

int main(void)
{
    simReset();
    simSetBigMemoryLimit(2u * 1024u * 1024u);
    uint8_t power[16] = {0};
    power[4] = 0x0a;
    power[5] = 0x50;
    power[8] = 6;
    power[9] = 0x40;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, power, sizeof power);
    simAddBackboneExpanders();
    firmware_start();
    if (can_bridge_node_id(&local))
    {
        return 1;
    }
    RemoteBoard own;
    uint64_t ownUid;
    if (hal_unique_id(&ownUid) || topology_discovery_find(ownUid, &own))
    {
        return 1;
    }
    matchingMajor = own.firmware_major;
    uint8_t events;
    if (internal_bus_add_subscriber(OWNER_PROTOTHREAD(31), SUBSCRIBER_PROTOTHREAD, NULL, &events) ||
        internal_bus_subscribe(TOPIC_BOARD_PRESENCE, events, NULL))
    {
        return 2;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    if (!request() || rx.which_body != sbb_Frame_info_tag)
    {
        return 3;
    }
    RemoteBoard first;
    RemoteBoard second;
    uint64_t deadline = hal_time_us() + 2000000;

    while (
        (topology_discovery_find(0x111111, &first) || topology_discovery_find(0x222222, &second)) &&
        hal_time_us() < deadline)
    {
        if (!tick())
        {
            return 4;
        }
        delay();
    }
    if (topology_discovery_find(0x111111, &first) || topology_discovery_find(0x222222, &second))
    {
        return 5;
    }
    if (!page(0, 0, 1) || rx.body.board_list.total != 3 || rx.body.board_list.next_offset != 1)
    {
        return 6;
    }
    uint32_t snapshot = rx.body.board_list.snapshot;
    uint32_t generation = rx.body.board_list.generation;
    alive[1] = 0;
    deadline = hal_time_us() + 3250000;

    while (hal_time_us() < deadline)
    {
        if (!tick())
        {
            return 7;
        }
        delay();
    }
    if (topology_discovery_find(0x222222, &second) != DEV_UNKNOWN)
    {
        return 8;
    }
    uint8_t sawLost = 0;
    Event event;

    while (internal_bus_next_event(events, &event) == ERR_OK)
    {
        if (event.data[0] == 2 && event.data[1] == REMOTE_BOARD_LOST)
        {
            sawLost = 1;
        }
    }
    if (!sawLost)
    {
        return 9;
    }

    for (unsigned offset = 1; offset < 3; offset++)
    {
        if (!page(snapshot, offset, 1) || rx.body.board_list.snapshot != snapshot ||
            rx.body.board_list.generation != generation ||
            rx.body.board_list.boards[0].state != REMOTE_BOARD_PRESENT)
        {
            return 10;
        }
    }
    if (!page(0, 0, 8) || rx.body.board_list.total != 3 ||
        rx.body.board_list.boards[2].state != REMOTE_BOARD_LOST)
    {
        return 11;
    }
    uint8_t original = second.source_index;
    alive[1] = 1;
    next[1] = 0;
    deadline = hal_time_us() + 2000000;

    while (topology_discovery_find(0x222222, &second) && hal_time_us() < deadline)
    {
        if (!tick())
        {
            return 12;
        }
        delay();
    }
    if (topology_discovery_find(0x222222, &second) || second.source_index != original)
    {
        return 13;
    }

    /* TOP-02: real Comm writes, Runtime isolation/installation and CAN discovery
     * continue concurrently; a complete result includes the full version. */
    uint64_t uid;
    hal_unique_id(&uid);
    peer_version = 260;
    next[0] = next[1] = 0;

    for (unsigned attempt = 0; attempt < 4; attempt++)
    {
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_topology_tag;
        tx.body.topology.version = 257 + attempt;
        tx.body.topology.boards_count = 3;
        tx.body.topology.boards[0].unique_id = uid;
        strcpy(tx.body.topology.boards[0].name, "Native local");
        tx.body.topology.boards[1].unique_id = 0x111111;
        strcpy(tx.body.topology.boards[1].name, "Remote alias one");
        tx.body.topology.boards[2].unique_id = 0x222222;
        strcpy(tx.body.topology.boards[2].name, "Remote alias two");
        if (attempt == 3)
        {
            tx.body.topology.devices_count = 1;
            tx.body.topology.devices[0] = (sbb_DeviceEntryMsg){.device_id = 12,
                                                               .class_id = 5,
                                                               .board = 0x222222,
                                                               .driver_chapter = 0xffff,
                                                               .bus = 0xff,
                                                               .address = 0xffff};
        }
        if (!request() || rx.which_body != sbb_Frame_result_tag || rx.body.result.error ||
            rx.body.result.position != 257 + attempt)
        {
            return 14;
        }
        if (topology_discovery_version() != 257 + attempt)
        {
            return 15;
        }
        if (!page(0, 0, 8) || rx.body.board_list.total != 3 ||
            strcmp(rx.body.board_list.boards[0].name, "Native local") ||
            rx.body.board_list.boards[0].topology_version != (uint8_t)(257 + attempt) ||
            strcmp(rx.body.board_list.boards[1].name, "Remote alias one"))
        {
            return 16;
        }
    }

    /* TOP-03: real CAN proofs, Comm comparison and Runtime registry mailbox. */
    deadline = hal_time_us() + 1200000;
    DeviceState state = DEVICE_UNREACHABLE;
    uint8_t compatible = 0;

    while (hal_time_us() < deadline)
    {
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_topology_diff_tag;
        if (!request() || rx.which_body != sbb_Frame_topology_diff_tag)
        {
            return 19;
        }
        if (rx.body.topology_diff.versions_verified && !rx.body.topology_diff.incompatible_total &&
            !rx.body.topology_diff.missing_total)
        {
            compatible = 1;
            break;
        }
        if (!tick())
        {
            return 20;
        }
        delay();
    }
    if (!compatible)
    {
        return 21;
    }
    deadline = hal_time_us() + 300000;

    do
    {
        if (!tick())
        {
            return 22;
        }
        delay();
        device_registry_status(12, &state);
    } while (state == DEVICE_UNREACHABLE && hal_time_us() < deadline);
    if (state != DEVICE_STARTING)
    {
        return 23; /* Presence alone never invents READY. */
    }
    alive[1] = 0;
    deadline = hal_time_us() + 3250000;

    while (hal_time_us() < deadline)
    {
        if (!tick())
        {
            return 24;
        }
        delay();
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_topology_diff_tag;
    if (!request() || rx.which_body != sbb_Frame_topology_diff_tag ||
        rx.body.topology_diff.missing_total != 1 || rx.body.topology_diff.missing[0] != 0x222222)
    {
        return 25;
    }
    device_registry_status(12, &state);
    if (state != DEVICE_UNREACHABLE)
    {
        return 26;
    }

    /* Explicit transfer also crosses the real Comm/Runtime boundary. */
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_topology_transfer_tag;
    tx.body.topology_transfer.transaction = 999;
    tx.body.topology_transfer.version = 261;
    if (!request() || rx.which_body != sbb_Frame_topology_transfer_tag ||
        rx.body.topology_transfer.error ||
        rx.body.topology_transfer.state != sbb_TopologyTransfer_State_RECEIVING)
    {
        return 17;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_topology_transfer_tag;
    tx.body.topology_transfer.transaction = 999;
    tx.body.topology_transfer.action = sbb_TopologyTransfer_Action_COMMIT;
    if (!request() || rx.which_body != sbb_Frame_topology_transfer_tag ||
        rx.body.topology_transfer.error ||
        rx.body.topology_transfer.state != sbb_TopologyTransfer_State_COMMITTED ||
        topology_discovery_version() != 261)
    {
        return 18;
    }
    simReset();
    puts(
        "Three-board native discovery kept stable identities, emitted loss, froze USB pages and recovered with live watchdog");
    return 0;
}
