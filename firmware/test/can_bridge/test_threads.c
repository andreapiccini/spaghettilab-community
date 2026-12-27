/** CAN-01: ten seconds of actual CAN-context receive/transmit with all five contexts. */
#define _POSIX_C_SOURCE 200809L
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>
#include "entry.h"
#include "can_bridge.h"
#include "internal_bus.h"
#include <string.h>
#include "sim_control.h"
#include "hal_system.h"
#include "error_codes.h"
static atomic_uint heard;
static atomic_uint received_samples;

static void recordSample(uint8_t local, const Event *event)
{
    (void)local;
    (void)event;
    atomic_fetch_add(&received_samples, 1);
}

static void presence(uint8_t source, const uint8_t *data, uint16_t size, uint8_t tid)
{
    (void)source;
    (void)data;
    (void)tid;
    if (size == 7)
    {
        atomic_fetch_add(&heard, 1);
    }
}

static void delay(unsigned ms)
{
    struct timespec t = {ms / 1000, (ms % 1000) * 1000000};
    nanosleep(&t, NULL);
}

/* A wire peer with a10s older network clock. No firmware clock/state setter.
 * Standard7168 carries PREVIOUS TX;2000 is only a bounded lease snapshot. */
#define PEER_EPOCH_US UINT64_C(10000000)
static uint8_t peerSyncTid;
static uint8_t peerDomainTid;
static uint8_t peerHbTid;
static uint64_t peerPreviousTx;
static uint64_t peerNextSync;
static uint64_t peerNextDomain;

static uint16_t peerCrc(const uint8_t *bytes, unsigned size)
{
    uint16_t crc = 65535;

    for (unsigned i = 0; i < size; i++)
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
    return crc;
}

static void peerHeartbeat(uint8_t source, uint64_t now)
{
    CanFrame f = {
        .id = (4u << 26) | (3u << 21) | (7509u << 8) | source, .len = 8, .timestamp_us = now};
    uint32_t uptime = (uint32_t)((now + PEER_EPOCH_US) / 1000000);

    for (unsigned n = 0; n < 4; n++)
    {
        f.data[n] = (uint8_t)(uptime >> (8 * n));
    }
    f.data[7] = (uint8_t)(0xe0 | (peerHbTid++ & 31));
    simCanInject(&f);
}

static void peerClock(uint8_t source, uint64_t now)
{
    if (now >= peerNextSync)
    {
        CanFrame f = {
            .id = (3u << 26) | (3u << 21) | (7168u << 8) | source, .len = 8, .timestamp_us = now};

        for (unsigned n = 0; n < 7; n++)
        {
            f.data[n] = (uint8_t)(peerPreviousTx >> (8 * n));
        }
        f.data[7] = (uint8_t)(0xe0 | (peerSyncTid++ & 31));
        simCanInject(&f);
        peerPreviousTx = now + PEER_EPOCH_US;
        peerNextSync = now + 500000;
    }
    if (now >= peerNextDomain)
    {
        uint8_t bytes[10] = {0};
        uint64_t common = now + PEER_EPOCH_US;

        for (unsigned n = 0; n < 7; n++)
        {
            bytes[n] = (uint8_t)(common >> (8 * n));
        }
        bytes[7] = 1;
        uint16_t crc = peerCrc(bytes, 8);
        bytes[8] = (uint8_t)(crc >> 8);
        bytes[9] = (uint8_t)crc;
        CanFrame f = {
            .id = (1u << 26) | (3u << 21) | (2000u << 8) | source, .len = 8, .timestamp_us = now};
        memcpy(f.data, bytes, 7);
        f.data[7] = (uint8_t)(0xa0 | (peerDomainTid & 31));
        simCanInject(&f);
        memcpy(f.data, bytes + 7, 3);
        f.data[3] = (uint8_t)(0x40 | (peerDomainTid++ & 31));
        f.len = 4;
        simCanInject(&f);
        peerNextDomain = now + 1000000;
    }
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
    uint8_t node;
    if (can_bridge_node_id(&node) || can_bridge_subscribe(7509, 12, presence))
    {
        return 1;
    }
    if (internal_bus_declare(
            0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_FLOW, 10, 0, NULL) ||
        internal_bus_set_sharing(0x200, TOPIC_ROLE_PUBLISHED, 7))
    {
        return 5;
    }
    uint8_t remote;
    if (node == 1)
    {
        remote = 2;
    }
    else
    {
        remote = 1;
    }
    uint8_t subscriber;
    if (can_bridge_bind_source(3, remote) ||
        internal_bus_declare(
            0x201, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, NULL) ||
        internal_bus_set_sharing(0x201, TOPIC_ROLE_RECEIVED, 8) ||
        internal_bus_set_received(0x201, 3) || can_bridge_listen(8, 0x201) ||
        internal_bus_add_subscriber(12, SUBSCRIBER_SYSTEM_ACTION, recordSample, &subscriber) ||
        internal_bus_subscribe(0x201, subscriber, NULL))
    {
        return 7;
    }
    /* Let the actual protocol and3.2s boot TX guard settle before measuring ten
     * seconds. Keep the original steady-state counters/rate assertions below. */
    uint64_t warm = hal_time_us();
    uint64_t warmHb = warm;

    while (hal_time_us() - warm < 3400000)
    {
        uint64_t now = hal_time_us();
        peerClock(remote, now);
        if (now >= warmHb)
        {
            peerHeartbeat(remote, now);
            warmHb = now + 1000000;
        }
        if (simWatchdogFired() || simRestartRequested())
        {
            return 14;
        }
        delay(1);
    }
    delay(25);
    CanFrame discard;

    while (simCanTake(&discard))
    {
    }
    atomic_store(&heard, 0);
    atomic_store(&received_samples, 0);
    uint32_t sample = 0;
    uint32_t previous = 0;
    unsigned shared = 0;
    uint16_t previousMs = 0;
    unsigned sent = 0;
    unsigned heartbeats = 0;
    uint64_t start = hal_time_us();
    uint64_t next = start;

    while (hal_time_us() - start < 10100000)
    {
        uint64_t now = hal_time_us();
        if (now >= next && sent < 10)
        {
            peerHeartbeat(remote, now);
            sent++;
            next += 1000000;
        }
        peerClock(remote, now);
        internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&sample, 4);
        CanFrame incoming = {
            .id = (3u << 26) | (3u << 21) | (1008u << 8) | remote, .len = 8, .timestamp_us = now};
        memcpy(incoming.data, &sample, 4);
        incoming.data[4] = QUALITY_GOOD;
        incoming.data[5] = (uint8_t)((now + PEER_EPOCH_US) / 1000);
        incoming.data[6] = (uint8_t)((now + PEER_EPOCH_US) / 1000 >> 8);
        incoming.data[7] = (uint8_t)(0xe0 | (sample & 31));
        simCanInject(&incoming);
        sample++;
        CanFrame frame;

        while (simCanTake(&frame))
        {
            if (((frame.id >> 8) & 8191) == 7509 && (frame.id & 127) == node)
            {
                if (frame.len != 8 || !(frame.data[7] & 0xc0))
                {
                    return 2;
                }
                heartbeats++;
            }
            else if (((frame.id >> 8) & 8191) == 1008)
            {
                return 8;
            }
            else if (((frame.id >> 8) & 8191) == 1007 && (frame.id & 127) == node)
            {
                uint32_t value;
                memcpy(&value, frame.data, 4);
                uint16_t time = (uint16_t)(frame.data[5] | ((uint16_t)frame.data[6] << 8));
                if (frame.len != 8 || (frame.id >> 26) != 3 || frame.data[4] != QUALITY_GOOD ||
                    (shared && (value <= previous || (uint16_t)(time - previousMs) < 10)))
                {
                    return 6;
                }
                previous = value;
                previousMs = time;
                shared++;
            }
        }
        if (simWatchdogFired() || simRestartRequested())
        {
            return 3;
        }
        delay(1);
    }
    unsigned received = atomic_load(&heard);
    delay(25);
    unsigned inputs = atomic_load(&received_samples);
    if (inputs < 5000)
    {
        return 9;
    }

    while (hal_time_us() - start < 12200000)
    {
        CanFrame discard;

        while (simCanTake(&discard))
        {
        }
        if (simWatchdogFired() || simRestartRequested())
        {
            return 10;
        }
        delay(1);
    }
    uint8_t bytes[8];
    uint8_t len;
    uint64_t time;
    Quality quality;
    if (internal_bus_read(0x201, bytes, &len, &time, &quality) || quality != QUALITY_UNREACHABLE ||
        atomic_load(&received_samples) != inputs)
    {
        return 11;
    }
    uint64_t now = hal_time_us();
    uint8_t wrong;
    if (remote == 1)
    {
        wrong = 3;
    }
    else
    {
        wrong = 1;
    }
    CanFrame incoming = {
        .id = (3u << 26) | (3u << 21) | (1008u << 8) | wrong, .len = 8, .timestamp_us = now};
    incoming.data[0] = 99;
    incoming.data[7] = 0xe0;
    simCanInject(&incoming);
    delay(20);
    if (atomic_load(&received_samples) != inputs)
    {
        return 12;
    }
    peerHeartbeat(remote, now);
    uint64_t resume = hal_time_us();

    while (hal_time_us() - resume < 600000)
    {
        peerClock(remote, hal_time_us());
        if (simWatchdogFired() || simRestartRequested())
        {
            return 15;
        }
        delay(1);
    }
    now = hal_time_us();
    incoming.timestamp_us = now;
    incoming.id = (3u << 26) | (3u << 21) | (1008u << 8) | remote;
    incoming.data[0] = 42;
    incoming.data[5] = (uint8_t)((now + PEER_EPOCH_US) / 1000);
    incoming.data[6] = (uint8_t)((now + PEER_EPOCH_US) / 1000 >> 8);
    simCanInject(&incoming);
    uint64_t deadline = hal_time_us() + 1000000;

    do
    {
        delay(1);
        internal_bus_read(0x201, bytes, &len, &time, &quality);
    } while (quality != QUALITY_GOOD && hal_time_us() < deadline);
    if (quality != QUALITY_GOOD || bytes[0] != 42 || atomic_load(&received_samples) != inputs + 1)
    {
        return 13;
    }
    printf("CAN native teardown begin: peer=%u, own=%u, shared=%u, inputs=%u\n",
           received,
           heartbeats,
           shared,
           inputs);
    fflush(stdout);
    simReset();
    if (received != 10 || heartbeats < 10 || heartbeats > 12 || shared < 750 || shared > 1010)
    {
        return 4;
    }
    printf(
        "CAN context observed %u peer heartbeats and sent %u over ten seconds with live watchdog\n",
        received,
        heartbeats);
    printf(
        "Forwarded %u shared values and received %u samples; silence changed quality without inventing samples and heartbeat recovery restored delivery\n",
        shared,
        inputs);
    return 0;
}
