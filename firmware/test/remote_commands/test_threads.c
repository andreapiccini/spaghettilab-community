/** DEV-04: all five actual contexts, independent CAN peer, real VM caller/driver. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "entry.h"
#include "can_bridge.h"
#include "topology_discovery.h"
#include "../../middleware/topology_discovery/topology_plan.h"
#include "../../middleware/topology_discovery/topology_store.h"
#include "internal_bus.h"
#include "device_registry.h"
#include "hal_system.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "error_codes.h"
#include "uavcan/node/GetInfo_1_0.h"
#include "remote_caller_sbp.h"
#include "remote_driver_sbp.h"
#include "remote_reader_sbp.h"
#define PEER_UID UINT64_C(0x9988776655443322)
static uint8_t local;
static uint8_t peer;
static uint8_t hbTid;
static uint8_t requestTid;
static uint8_t firstCommand[8];
static uint8_t parts[2][16];
static uint8_t counts[2];
static uint8_t replyCount[2];
static uint8_t matchingMajor;
static uint64_t heartbeatAt;
static uint64_t dataAt;
static uint8_t test_mode;
static uint8_t peerAlive;
static uint8_t dataAlive;
static uint8_t valueTid;
static unsigned commandCount;
static uint8_t failed;
static int32_t results[2];

static void delay(void)
{
    struct timespec t = {0, 1000000};
    nanosleep(&t, NULL);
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

static void emit(uint16_t service, uint8_t response, const uint8_t *payload, unsigned size,
                 uint8_t tid)
{
    uint8_t bytes[452];
    memcpy(bytes, payload, size);
    unsigned total = size;
    if (size > 7)
    {
        uint16_t crc = crc16(bytes, size);
        bytes[total++] = (uint8_t)(crc >> 8);
        bytes[total++] = (uint8_t)crc;
    }
    unsigned at = 0;
    unsigned index = 0;

    do
    {
        uint32_t priority = 5u;
        if (service == 201)
        {
            priority = 2u;
        }
        uint32_t serviceId = (priority << 26) | (1u << 25) | ((uint32_t)service << 14) |
                             ((uint32_t)local << 7) | peer;
        if (!response)
        {
            serviceId |= 1u << 24;
        }
        CanFrame f = {.id = serviceId, .timestamp_us = hal_time_us()};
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
    } while (at < total);
}

static void information(uint8_t tid)
{
    uavcan_node_GetInfo_Response_1_0 info = {0};

    for (unsigned i = 0; i < 8; i++)
    {
        info.unique_id[i] = (uint8_t)(PEER_UID >> (8 * i));
    }
    info.protocol_version.major = 1;
    info.software_version.major = matchingMajor;
    info.software_vcs_revision_id = ((uint64_t)1 << 32) | 1;
    const char name[] = "native.remote";
    info.name.count = sizeof name - 1;
    memcpy(info.name.elements, name, sizeof name - 1);
    uint8_t bytes[448];
    size_t n = sizeof bytes;
    if (uavcan_node_GetInfo_Response_1_0_serialize_(&info, bytes, &n) < 0)
    {
        failed = 1;
        return;
    }
    emit(430, 1, bytes, (unsigned)n, tid);
}

static int32_t signed32(const uint8_t *p)
{
    return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
                     ((uint32_t)p[3] << 24));
}

/* Independent real wire clock: previous actual peer publication in7168,
 * full source-domain snapshot2000, no firmware clock/owner setter. */
#define PEER_EPOCH_US UINT64_C(10000000)
static uint8_t syncTid;
static uint8_t domainTid;
static uint64_t previousSync;
static uint64_t nextSync;
static uint64_t nextDomain;

static void peerClock(uint64_t now)
{
    if (now >= nextSync)
    {
        CanFrame f = {
            .id = (3u << 26) | (3u << 21) | (7168u << 8) | peer, .len = 8, .timestamp_us = now};

        for (unsigned n = 0; n < 7; n++)
        {
            f.data[n] = (uint8_t)(previousSync >> (8 * n));
        }
        f.data[7] = (uint8_t)(0xe0 | (syncTid++ & 31));
        simCanInject(&f);
        previousSync = now + PEER_EPOCH_US;
        nextSync = now + 500000;
    }
    if (now >= nextDomain)
    {
        uint8_t data[10] = {0};

        for (unsigned n = 0; n < 7; n++)
        {
            data[n] = (uint8_t)((now + PEER_EPOCH_US) >> (8 * n));
        }
        data[7] = 1;
        uint16_t crc = crc16(data, 8);
        data[8] = (uint8_t)(crc >> 8);
        data[9] = (uint8_t)crc;
        CanFrame f = {
            .id = (1u << 26) | (3u << 21) | (2000u << 8) | peer, .len = 8, .timestamp_us = now};
        memcpy(f.data, data, 7);
        f.data[7] = (uint8_t)(0xa0 | (domainTid & 31));
        simCanInject(&f);
        memcpy(f.data, data + 7, 3);
        f.data[3] = (uint8_t)(0x40 | (domainTid++ & 31));
        f.len = 4;
        simCanInject(&f);
        nextDomain = now + 1000000;
    }
}

static void sweep(void)
{
    uint64_t now = hal_time_us();
    if (test_mode == 2 && peerAlive)
    {
        peerClock(now);
    }
    if (peerAlive && now >= heartbeatAt)
    {
        CanFrame f = {
            .id = (4u << 26) | (3u << 21) | (7509u << 8) | peer, .len = 8, .timestamp_us = now};
        uint32_t uptime = 10 + (uint32_t)(now / 1000000);

        for (unsigned i = 0; i < 4; i++)
        {
            f.data[i] = (uint8_t)(uptime >> (8 * i));
        }
        f.data[6] = 9;
        f.data[7] = (uint8_t)(0xe0 | (hbTid++ & 31));
        simCanInject(&f);
        heartbeatAt = now + 500000;
    }
    if (test_mode == 2 && dataAlive && now >= dataAt)
    {
        CanFrame value = {
            .id = (3u << 26) | (3u << 21) | (1044u << 8) | peer, .len = 8, .timestamp_us = now};
        value.data[0] = 55;
        value.data[4] = QUALITY_GOOD;
        uint16_t ms = (uint16_t)((now + PEER_EPOCH_US) / 1000u);
        value.data[5] = (uint8_t)ms;
        value.data[6] = (uint8_t)(ms >> 8);
        value.data[7] = (uint8_t)(0xe0 | (valueTid++ & 31));
        simCanInject(&value);
        dataAt = now + 100000;
    }
    CanFrame f;

    while (simCanTake(&f))
    {
        if (!(f.id & (1u << 25)))
        {
            continue;
        }
        unsigned service = (f.id >> 14) & 511;
        uint8_t tid = f.data[f.len - 1] & 31;
        if ((f.id >> 7 & 127) != peer)
        {
            continue;
        }
        if (!(f.id & (1u << 24)))
        {
            if (service == 201 && f.len == 7 && tid < 2)
            {
                results[tid] = signed32(f.data);
                if (f.data[4] || f.data[5])
                {
                    failed = 1;
                }
                replyCount[tid]++;
            }
            continue;
        }
        if (service == 430)
        {
            information(tid);
            continue;
        }
        if (service != 202 && service != 201)
        {
            continue;
        }
        unsigned slot;
        if (service == 202)
        {
            slot = 0;
        }
        else
        {
            slot = 1;
        }
        unsigned n = f.len - 1;
        if (f.data[n] & 0x80)
        {
            counts[slot] = 0;
        }
        if (counts[slot] + n > sizeof parts[slot])
        {
            failed = 1;
            continue;
        }
        memcpy(parts[slot] + counts[slot], f.data, n);
        counts[slot] += n;
        if (!(f.data[n] & 0x40))
        {
            continue;
        }
        if (counts[slot] != 10)
        {
            failed = 1;
            continue;
        }
        if (crc16(parts[slot], 8) != (uint16_t)(((uint16_t)parts[slot][8] << 8) | parts[slot][9]))
        {
            failed = 1;
            continue;
        }
        if (service == 202)
        {
            uint8_t bytes[21] = {0};
            memcpy(bytes, parts[slot], 8);

            for (unsigned i = 0; i < 8; i++)
            {
                bytes[8 + i] = (uint8_t)(PEER_UID >> (8 * i));
            }
            bytes[16] = 9;
            bytes[20] = 1;
            emit(202, 1, bytes, sizeof bytes, tid);
        }
        else
        {
            commandCount++;
            if (commandCount == 1)
            {
                memcpy(firstCommand, parts[slot], 8);
                requestTid = tid;
            }
            else if (tid != requestTid || memcmp(firstCommand, parts[slot], 8))
            {
                failed = 1;
            }
            if (commandCount >= 2)
            {
                int32_t value = signed32(parts[slot] + 4) + 1;
                uint8_t bytes[6] = {0};

                for (unsigned i = 0; i < 4; i++)
                {
                    bytes[i] = (uint8_t)((uint32_t)value >> (8 * i));
                }
                emit(201, 1, bytes, sizeof bytes, tid);
            }
        }
    }
    if (simWatchdogFired() || simRestartRequested())
    {
        failed = 1;
    }
}

static int prepare(uint8_t owner)
{
    simReset();
    syncTid = domainTid = 0;
    previousSync = nextSync = nextDomain = 0;
    test_mode = owner;
    peerAlive = dataAlive = 1;
    dataAt = 0;
    valueTid = 0;
    simSetBigMemoryLimit(2u * 1024u * 1024u);
    heartbeatAt = 0;
    hbTid = 0;
    commandCount = failed = 0;
    memset(parts, 0, sizeof parts);
    memset(counts, 0, sizeof counts);
    memset(replyCount, 0, sizeof replyCount);
    static uint8_t power[16];
    memset(power, 0, sizeof power);
    power[4] = 0x0a;
    power[5] = 0x50;
    power[8] = 6;
    power[9] = 0x40;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, power, sizeof power);
    simAddBackboneExpanders();
    uint64_t uid;
    if (hal_unique_id(&uid))
    {
        return 0;
    }
    static TopologyPlan plan;
    static uint8_t bytes[TOPOLOGY_PLAN_MAX_ENCODED];
    topology_plan_begin(&plan, 9);
    sbb_BoardEntry board = {.unique_id = uid};
    if (topology_plan_board(&plan, &board))
    {
        return 0;
    }
    board.unique_id = PEER_UID;
    if (topology_plan_board(&plan, &board))
    {
        return 0;
    }
    uint64_t selectedBoard;
    if (owner == 1)
    {
        selectedBoard = uid;
    }
    else
    {
        selectedBoard = PEER_UID;
    }
    uint32_t selectedDriverChapter;
    if (owner == 1)
    {
        selectedDriverChapter = 1;
    }
    else
    {
        selectedDriverChapter = 0xffff;
    }
    sbb_DeviceEntryMsg device = {.device_id = 13,
                                 .class_id = 5,
                                 .board = selectedBoard,
                                 .driver_chapter = selectedDriverChapter,
                                 .bus = 0xff,
                                 .address = 0xffff};
    if (owner == 2)
    {
        device.topics_count = 1;
        device.topics[0] = 0x600;
    }
    if (topology_plan_device(&plan, &device))
    {
        return 0;
    }
    if (owner == 2)
    {
        sbb_SharedTopic shared = {.network = 0x600,
                                  .owner_board = PEER_UID,
                                  .can_channel = 44,
                                  .subscribers_count = 1,
                                  .subscribers = {uid}};
        if (topology_plan_shared(&plan, &shared))
        {
            return 0;
        }
    }
    if (topology_plan_canonicalize(&plan))
    {
        return 0;
    }
    uint32_t size;
    TopologyStoreTicket ticket;
    if (topology_plan_encode(&plan, bytes, sizeof bytes, &size) ||
        topology_store_prepare(bytes, size, 9, &ticket) || topology_store_commit(&ticket))
    {
        return 0;
    }
    const uint8_t *selectedPackage;
    if (owner == 2)
    {
        selectedPackage = remote_reader_sbp;
    }
    else
    {
        if (owner == 1)
        {
            selectedPackage = remote_driver_sbp;
        }
        else
        {
            selectedPackage = remote_caller_sbp;
        }
    }
    const uint8_t *package = selectedPackage;
    uint32_t length;
    if (owner == 2)
    {
        length = sizeof remote_reader_sbp;
    }
    else
    {
        if (owner == 1)
        {
            length = sizeof remote_driver_sbp;
        }
        else
        {
            length = sizeof remote_caller_sbp;
        }
    }
    firmware_start_package(package, length);
    RemoteBoard own;
    if (topology_discovery_find(uid, &own))
    {
        return 0;
    }
    matchingMajor = own.firmware_major;
    if (can_bridge_node_id(&local))
    {
        return 0;
    }
    if (local == 1)
    {
        peer = 2;
    }
    else
    {
        peer = 1;
    }
    return 1;
}

static int caller(void)
{
    if (!prepare(0))
    {
        return 0;
    }
    uint64_t until = hal_time_us() + 4000000;
    uint8_t bytes[8];
    uint8_t n;
    uint64_t time;
    Quality quality;

    while (hal_time_us() < until && !failed)
    {
        sweep();
        if (internal_bus_read(0x501, bytes, &n, &time, &quality) == ERR_OK && n == 4 &&
            quality == QUALITY_GOOD)
        {
            if (signed32(bytes) != ERR_OK)
            {
                return 0;
            }
            if (internal_bus_read(0x500, bytes, &n, &time, &quality) || n != 4 ||
                signed32(bytes) != 123456790 || commandCount != 2)
            {
                return 0;
            }
            return 1;
        }
        delay();
    }
    return 0;
}

static void command(uint8_t tid, int32_t argument)
{
    uint8_t bytes[8] = {
        13,
        0,
        1,
        0,
    };

    for (unsigned i = 0; i < 4; i++)
    {
        bytes[4 + i] = (uint8_t)((uint32_t)argument >> (8 * i));
    }
    emit(201, 0, bytes, sizeof bytes, tid);
}

static int waitReply(uint8_t tid, uint8_t count)
{
    uint64_t until = hal_time_us() + 120000;

    while (hal_time_us() < until && !failed)
    {
        sweep();
        if (replyCount[tid] >= count)
        {
            return 1;
        }
        delay();
    }
    return 0;
}

static int owner(void)
{
    if (!prepare(1))
    {
        return 0;
    }
    uint64_t until = hal_time_us() + 3000000;
    DeviceRemotePeer peer_info;
    uint8_t ready = 0;

    while (hal_time_us() < until && !failed)
    {
        sweep();
        if (can_bridge_commands_ready() &&
            topology_discovery_peer(
                PEER_UID, 255, &peer_info.board, &peer_info.node, &peer_info.lifetime) == ERR_OK)
        {
            ready = 1;
            break;
        }
        delay();
    }
    if (!ready)
    {
        return 0;
    }
    command(0, 100);
    if (!waitReply(0, 1) || results[0] != 101)
    {
        return 0; /* discard the first wire reply */
    }
    struct timespec lost = {0, 33000000};
    nanosleep(&lost, NULL);
    command(0, 100);
    if (!waitReply(0, 2) || results[0] != 101)
    {
        return 0;
    }
    command(1, 200);
    if (!waitReply(1, 1) || results[1] != 202)
    {
        return 0; /* count proves duplicate did not execute */
    }
    return !failed;
}

static int waitDevice(DeviceState desired, uint32_t timeout_us)
{
    uint64_t until = hal_time_us() + timeout_us;

    while (hal_time_us() < until && !failed)
    {
        sweep();
        DeviceState state;
        if (device_registry_status(13, &state) == ERR_OK && state == desired)
        {
            return 1;
        }
        delay();
    }
    return 0;
}

static int reader(void)
{
    if (!prepare(2) || !waitDevice(DEVICE_READY, 2000000))
    {
        return 0;
    }
    uint8_t bytes[8];
    uint8_t n;
    uint64_t time;
    Quality quality;
    if (internal_bus_read(0x600, bytes, &n, &time, &quality) || n != 4 || quality != QUALITY_GOOD ||
        signed32(bytes) != 55)
    {
        return 0;
    }
    peerAlive = dataAlive = 0;
    if (!waitDevice(DEVICE_UNREACHABLE, 4000000))
    {
        return 0;
    }
    peerAlive = 1;
    heartbeatAt = 0;
    if (!waitDevice(DEVICE_STARTING, 1500000))
    {
        return 0;
    }
    /* Presence/proof alone cannot turn the retained value into a new reading. */
    uint64_t until = hal_time_us() + 100000;

    while (hal_time_us() < until && !failed)
    {
        sweep();
        delay();
    }
    DeviceState state;
    if (device_registry_status(13, &state) || state != DEVICE_STARTING)
    {
        return 0;
    }
    dataAlive = 1;
    dataAt = 0;
    return waitDevice(DEVICE_READY, 1000000) && !failed;
}

int main(void)
{
    if (!caller())
    {
        puts("Native remote caller failed");
        simReset();
        return 1;
    }
    if (!owner())
    {
        puts("Native remote driver/replay failed");
        simReset();
        return 2;
    }
    if (!reader())
    {
        puts("Native remote reader health/recovery failed");
        simReset();
        return 3;
    }
    simReset();
    puts(
        "Five-context remote caller, driver replay and fresh reader recovery passed in 2 MiB PSRAM");
    return 0;
}
