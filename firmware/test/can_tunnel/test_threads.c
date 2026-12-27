/** CAN-04: actual five contexts, independent Cyphal peer, two endpoint roles. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdatomic.h>
#include <string.h>
#include <time.h>
#include "entry.h"
#include "can_bridge.h"
#include "flow_channel.h"
#include "message_codec.h"
#include "row_manager.h"
#include "safety_supervisor.h"
#include "health_supervisor.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "hal_sampler.h"
#include "hal_bus.h"
#include "power.h"
#include "internal_bus.h"
#include "system_tables.h"
#include "sim_control.h"
#include "error_codes.h"
#include "uavcan/node/GetInfo_1_0.h"
#include "capture_fixture_sbp.h"
/* PC fixture only: use the existing divisor range to tolerate OS preemption.
 * Firmware clocks, all D# thresholds and intentional Safety gaps stay intact.
 * The old fixture used divisor4 with host delays; preserve those wire/poll
 * intervals in firmware time while using divisor16. Never change target time. */
#define FIXTURE_CLOCK_DIVISOR 16u
#define PREVIOUS_CLOCK_DIVISOR 4u
#define PEER_UID UINT64_C(0x9988776655443322)
static sbb_Frame tx;
static sbb_Frame decoded;
static sbb_Frame usbFrame;
static uint8_t node;
static uint8_t peer;
static uint8_t mode;
static uint8_t failed;
static uint8_t hbTid;
static uint8_t requestTid;
static uint8_t captureTid;
static uint8_t session;
static uint8_t rowsSeen;
static uint8_t receipt;
static uint8_t samplesDone;
static uint8_t bytes[8192];
static unsigned used;
static uint64_t heartbeatAt;
static uint64_t pingAt;
static uint64_t resultAt;
static uint64_t samplesAt;
static uint32_t ids;
static uint32_t wanted;
static uint32_t resultSeen;
static uint32_t sample_count;
static uint32_t sampleIndex;
static uint32_t capture_id;
static uint32_t peerResets;
static uint32_t acks;
static uint8_t faultCapture;
static uint8_t faultInjected;
static ErrorCode captureError;

enum
{
    FAULT_MISSING,
    FAULT_DELAYED,
    FAULT_SAFETY_GAP
};

static uint8_t faultKind;
static HalQueue *faultProbeQueue;
static uint8_t sensorRegister = 4;
static uint8_t sensorReadback[2];
static atomic_uint monitorFaultAge;
static atomic_uint monitorFaultStatus;
static atomic_uint monitorFaultSeen;

static void observeMonitorFault(uint8_t local, const Event *event)
{
    (void)local;
    ErrorCode expected;
    if (faultKind == FAULT_SAFETY_GAP)
    {
        expected = SYS_WATCHDOG;
    }
    else
    {
        expected = PWR_READING_FAILED;
    }
    if (event->len < 2 || (uint16_t)(event->data[0] | ((uint16_t)event->data[1] << 8)) != expected)
    {
        return;
    }
    PowerReading reading = {0};
    ErrorCode status = power_last_reading(&reading);
    uint64_t now = hal_time_us();
    uint64_t age;
    if (now >= reading.timestamp_us)
    {
        age = now - reading.timestamp_us;
    }
    else
    {
        age = UINT64_MAX;
    }
    uint32_t selectedState;
    if (age > UINT32_MAX)
    {
        selectedState = UINT32_MAX;
    }
    else
    {
        selectedState = (uint32_t)age;
    }
    atomic_store(&monitorFaultAge, selectedState);
    atomic_store(&monitorFaultStatus, status);
    atomic_store(&monitorFaultSeen, 1);
}

static struct
{
    uint8_t bytes[604];
    uint8_t tid;
    uint8_t toggle;
    unsigned len;
} transfers[2];

static void delay_us(unsigned us)
{
    uint64_t host = (uint64_t)us * FIXTURE_CLOCK_DIVISOR / PREVIOUS_CLOCK_DIVISOR;
    struct timespec t = {(time_t)(host / 1000000u), (long)(host % 1000000u) * 1000};
    nanosleep(&t, NULL);
}

static void fail_at(unsigned line)
{
    fprintf(
        stderr,
        "CAN tunnel native failure at %u: role=%u id=%u result=%u samples=%u chunks=%u receipt=%u\n",
        line,
        mode,
        wanted,
        resultSeen,
        sample_count,
        sampleIndex,
        receipt);
    fprintf(
        stderr,
        "Maximum HAL engine host sleep: %llu firmware us; monitor fault seen=%u age=%u status=0x%04x\n",
        (unsigned long long)simMaxEngineSleepUs(),
        atomic_load(&monitorFaultSeen),
        atomic_load(&monitorFaultAge),
        atomic_load(&monitorFaultStatus));
    Intervention history[16];
    uint8_t count = 0;
    if (simContextCreated(CONTEXT_SAFETY) &&
        safety_supervisor_history(history, 16, &count) == ERR_OK)
    {
        for (unsigned i = 0; i < count; i++)
        {
            fprintf(stderr,
                    "Safety intervention: code=0x%04x rows=0x%04x current=%d at=%llu\n",
                    history[i].code,
                    history[i].rows,
                    history[i].current_ma,
                    (unsigned long long)history[i].timestamp_us);
        }
    }
    failed = 1;
}

#define CHECK(x)                                                                                   \
    do                                                                                             \
    {                                                                                              \
        if (!(x))                                                                                  \
        {                                                                                          \
            fail_at(__LINE__);                                                                     \
            return;                                                                                \
        }                                                                                          \
    } while (0)

static uint16_t crc16(const uint8_t *p, unsigned n)
{
    uint16_t crc = 0xffff;

    for (unsigned i = 0; i < n; i++)
    {
        crc ^= (uint16_t)p[i] << 8;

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

static void emit(unsigned service, uint8_t request, const uint8_t *payload, unsigned size,
                 uint8_t tid)
{
    uint8_t raw[604];
    CHECK(size <= 602);
    if (size)
    {
        memcpy(raw, payload, size);
    }
    unsigned length = size;
    if (size > 7)
    {
        uint16_t crc = crc16(raw, size);
        raw[length++] = (uint8_t)(crc >> 8);
        raw[length++] = (uint8_t)crc;
    }
    unsigned at = 0;
    unsigned index = 0;

    do
    {
        CanFrame f = {.id = (5u << 26) | (1u << 25) | ((uint32_t)request << 24) | (service << 14) |
                            ((uint32_t)node << 7) | peer,
                      .timestamp_us = hal_time_us()};
        unsigned n = length - at;
        if (n > 7)
        {
            n = 7;
        }
        if (n)
        {
            memcpy(f.data, raw + at, n);
        }
        at += n;
        uint32_t selectedFlags = (tid);
        if (!index)
        {
            selectedFlags |= 0x80;
        }
        if (at == length)
        {
            selectedFlags |= 0x40;
        }
        if (!(index & 1))
        {
            selectedFlags |= 0x20;
        }
        f.data[n] = (uint8_t)(selectedFlags);
        f.len = (uint8_t)(n + 1);
        simCanInject(&f);
        index++;
        /* Native CAN input is a real 32-frame queue, unlike the unit-test pump. */
        if (at < length)
        {
            delay_us(250);
        }
    } while (at < length);
}

static void tunnelEmit(uint8_t request, const uint8_t *payload, unsigned size, uint8_t tid)
{
    uint8_t raw[602];
    CHECK(size <= 600);
    raw[0] = (uint8_t)size;
    raw[1] = (uint8_t)(size >> 8);
    if (size)
    {
        memcpy(raw + 2, payload, size);
    }
    emit(200, request, raw, size + 2, tid);
}

static void frameEmit(uint8_t request, uint8_t tid)
{
    uint8_t raw[600];
    uint16_t len;
    CHECK(message_codec_encode(&tx, raw, sizeof raw, &len) == ERR_OK);
    tunnelEmit(request, raw, len, tid);
}

static void information(uint8_t tid)
{
    uavcan_node_GetInfo_Response_1_0 info = {0};

    for (unsigned i = 0; i < 8; i++)
    {
        info.unique_id[i] = (uint8_t)(PEER_UID >> (8 * i));
    }
    info.protocol_version.major = 1;
    info.software_vcs_revision_id = ((uint64_t)1 << 32) | 1;
    const char name[] = "native.tunnel";
    info.name.count = sizeof name - 1;
    memcpy(info.name.elements, name, sizeof name - 1);
    uint8_t raw[448];
    size_t size = sizeof raw;
    CHECK(uavcan_node_GetInfo_Response_1_0_serialize_(&info, raw, &size) >= 0);
    emit(430, 0, raw, (unsigned)size, tid);
}

static void usbCollect(void)
{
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
        if (end > at)
        {
            uint8_t raw[600];
            uint16_t len;
            CHECK(message_codec_unframe(bytes + at, (uint16_t)(end - at), raw, sizeof raw, &len) ==
                  ERR_OK);
            CHECK(message_codec_decode(raw, len, &usbFrame) == ERR_OK);
            if (usbFrame.request_id == wanted)
            {
                if (usbFrame.which_body == sbb_Frame_info_tag)
                {
                    session = 1;
                }
                else if (usbFrame.which_body == sbb_Frame_rows_state_tag)
                {
                    CHECK(usbFrame.body.rows_state.rows_count == 16);
                    rowsSeen = 1;
                }
                else if (usbFrame.which_body == sbb_Frame_result_tag)
                {
                    CHECK(usbFrame.body.result.ok && !usbFrame.body.result.error);
                    resultSeen = wanted;
                }
                else if (usbFrame.which_body == sbb_Frame_samples_tag)
                {
                    CHECK(usbFrame.target_board == PEER_UID);
                    CHECK(usbFrame.body.samples.index == sampleIndex);
                    sample_count += usbFrame.body.samples.data.size / 2;
                    sampleIndex++;
                    samplesDone = usbFrame.body.samples.last;
                }
                else if (usbFrame.which_body == sbb_Frame_error_tag)
                {
                    CHECK(0);
                }
            }
        }
        at = end + 1;
    }
    memmove(bytes, bytes + at, used - at);
    used -= at;
}

static void usbSend(uint8_t wait)
{
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t len;
    uint16_t size;
    tx.request_id = ++ids;
    CHECK(message_codec_encode(&tx, raw, sizeof raw, &len) == ERR_OK);
    CHECK(message_codec_frame(raw, len, wire, sizeof wire, &size) == ERR_OK);
    if (wait)
    {
        wanted = ids;
    }
    simUsbInject(wire, size);
}

static void onTunnel(uint8_t request, const uint8_t *raw, unsigned len, uint8_t tid)
{
    if (!request)
    {
        if (mode == 1)
        {
            usbCollect();
            if (acks == 1)
            {
                CHECK(samplesDone);
            }
            acks++;
            return;
        }
        if (!len)
        {
            if (tid == 0)
            {
                session = 1;
            }
            if (tid == captureTid)
            {
                receipt = 1;
            }
            return;
        }
        CHECK(message_codec_decode(raw, (uint16_t)len, &decoded) == ERR_OK);
        if (decoded.which_body == sbb_Frame_rows_state_tag && decoded.request_id == 44)
        {
            CHECK(decoded.body.rows_state.rows_count == 16);
            const sbb_RowInfo *row = &decoded.body.rows_state.rows[2];
            if (row->mode != ROW_MODE_INPUT || row->state != ROW_STATE_CONNECTED)
            {
                fprintf(stderr,
                        "Remote row 2: mode=%u state=%u error=0x%04x net=%u at=%llu\n",
                        (unsigned)row->mode,
                        (unsigned)row->state,
                        (unsigned)row->last_error,
                        (unsigned)row->net,
                        (unsigned long long)hal_time_us());
            }
            CHECK(row->mode == ROW_MODE_INPUT);
            CHECK(row->state == ROW_STATE_CONNECTED);
            rowsSeen = 1;
        }
        else
        {
            CHECK(decoded.which_body != sbb_Frame_error_tag);
        }
        return;
    }
    if (mode == 1)
    {
        if (!len)
        {
            peerResets++;
            tunnelEmit(0, NULL, 0, tid);
            return;
        }
        CHECK(message_codec_decode(raw, (uint16_t)len, &decoded) == ERR_OK);
        if (!decoded.request_id && decoded.which_body == sbb_Frame_ping_tag)
        {
            tunnelEmit(0, NULL, 0, tid);
            return;
        }
        CHECK(decoded.target_board == PEER_UID);
        if (decoded.which_body == sbb_Frame_read_rows_tag)
        {
            memset(&tx, 0, sizeof tx);
            tx.request_id = decoded.request_id;
            tx.which_body = sbb_Frame_rows_state_tag;
            tx.body.rows_state.rows_count = 16;

            for (unsigned i = 0; i < 16; i++)
            {
                tx.body.rows_state.rows[i].row = i;
            }
            frameEmit(0, tid);
        }
        else if (decoded.which_body == sbb_Frame_capture_tag)
        {
            tunnelEmit(0, NULL, 0, tid);
            resultAt = hal_time_us() + 1200000;
            samplesAt = resultAt + 100000;
        }
        else
        {
            CHECK(0);
        }
    }
    else
    {
        CHECK(len && message_codec_decode(raw, (uint16_t)len, &decoded) == ERR_OK);
        if (decoded.request_id == 77 && decoded.which_body == sbb_Frame_result_tag)
        {
            if (!decoded.body.result.ok || decoded.body.result.error)
            {
                fprintf(stderr,
                        "Remote capture result: ok=%u error=0x%04x position=%u at=%llu\n",
                        (unsigned)decoded.body.result.ok,
                        (unsigned)decoded.body.result.error,
                        (unsigned)decoded.body.result.position,
                        (unsigned long long)hal_time_us());
            }
            if (faultCapture && faultInjected && !decoded.body.result.ok &&
                decoded.body.result.error)
            {
                captureError = decoded.body.result.error;
            }
            else
            {
                CHECK(decoded.body.result.ok && !decoded.body.result.error);
                resultSeen = 77;
            }
        }
        else if (decoded.request_id == 77 && decoded.which_body == sbb_Frame_samples_tag)
        {
            CHECK(!faultCapture); /* An aborted four-second capture cannot produce data. */
            CHECK(decoded.target_board != PEER_UID);
            CHECK(decoded.body.samples.index == sampleIndex);
            CHECK(!samplesDone);
            if (!sampleIndex)
            {
                capture_id = decoded.body.samples.capture_id;
            }
            CHECK(capture_id && decoded.body.samples.capture_id == capture_id);

            for (unsigned i = 0; i < decoded.body.samples.data.size; i += 2)
            {
                CHECK(((unsigned)decoded.body.samples.data.bytes[i] |
                       ((unsigned)decoded.body.samples.data.bytes[i + 1] << 8)) == 4);
            }
            sample_count += decoded.body.samples.data.size / 2;
            sampleIndex++;
            samplesDone = decoded.body.samples.last;
        }
        tunnelEmit(0, NULL, 0, tid);
    }
}

static void tick(void)
{
    uint64_t now = hal_time_us();
    if (now >= heartbeatAt)
    {
        CanFrame f = {
            .id = (4u << 26) | (3u << 21) | (7509u << 8) | peer, .len = 8, .timestamp_us = now};
        uint32_t up = 10 + (uint32_t)(now / 1000000);

        for (unsigned i = 0; i < 4; i++)
        {
            f.data[i] = (uint8_t)(up >> (8 * i));
        }
        f.data[7] = (uint8_t)(0xe0 | (hbTid++ & 31));
        simCanInject(&f);
        heartbeatAt = now + 500000;
    }
    if (session && now >= pingAt)
    {
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_ping_tag;
        if (mode == 1)
        {
            usbSend(0);
        }
        else
        {
            frameEmit(1, requestTid++ & 31);
        }
        pingAt = now + 800000;
    }
    if (mode == 1 && resultAt && now >= resultAt)
    {
        resultAt = 0;
        memset(&tx, 0, sizeof tx);
        tx.request_id = wanted;
        tx.which_body = sbb_Frame_result_tag;
        tx.body.result.ok = 1;
        frameEmit(1, requestTid++ & 31);
    }
    if (mode == 1 && samplesAt && now >= samplesAt)
    {
        samplesAt = 0;
        memset(&tx, 0, sizeof tx);
        tx.request_id = wanted;
        tx.target_board = PEER_UID;
        tx.which_body = sbb_Frame_samples_tag;
        tx.body.samples.capture_id = 1;
        tx.body.samples.data.size = 512;
        tx.body.samples.last = 1;
        frameEmit(1, requestTid++ & 31);
    }
    if (mode == 1)
    {
        usbCollect();
    }
    CanFrame f;

    while (simCanTake(&f))
    {
        if (!(f.id & (1u << 25)) || ((f.id >> 7) & 127) != peer)
        {
            continue;
        }
        unsigned service = (f.id >> 14) & 511;
        uint8_t tail = f.data[f.len - 1];
        uint8_t kind = (f.id >> 24) & 1;
        if (service == 430 && kind)
        {
            information(tail & 31);
            continue;
        }
        if (service != 200)
        {
            continue;
        }
        if (tail & 0x80)
        {
            transfers[kind].len = 0;
            transfers[kind].tid = tail & 31;
            transfers[kind].toggle = 1;
        }
        CHECK(transfers[kind].tid == (tail & 31) && transfers[kind].toggle == ((tail >> 5) & 1));
        transfers[kind].toggle ^= 1;
        unsigned size = f.len - 1;
        CHECK(transfers[kind].len + size <= sizeof transfers[kind].bytes);
        memcpy(transfers[kind].bytes + transfers[kind].len, f.data, size);
        transfers[kind].len += size;
        if (!(tail & 0x40))
        {
            continue;
        }
        size = transfers[kind].len;
        if (!(tail & 0x80))
        {
            CHECK(crc16(transfers[kind].bytes, size) == 0);
            size -= 2;
        }
        CHECK(size >= 2);
        unsigned len =
            (unsigned)transfers[kind].bytes[0] | ((unsigned)transfers[kind].bytes[1] << 8);
        CHECK(len <= 600 && size == len + 2);
        onTunnel(kind, transfers[kind].bytes + 2, len, tail & 31);
        if (failed)
        {
            return;
        }
    }
    CHECK(!simWatchdogFired());
    if (simRestartRequested())
    {
        HealthResetCause cause;
        CHECK(faultCapture && faultInjected && faultKind == FAULT_SAFETY_GAP &&
              health_supervisor_peek_reset(&cause) == ERR_OK && cause.cause == SYS_WATCHDOG &&
              cause.part == PART_SAFETY);
    }
}

static int waitFlag(uint8_t *flag, uint32_t timeout)
{
    uint64_t until = hal_time_us() + timeout;

    while (!*flag && !failed && hal_time_us() < until)
    {
        tick();
        delay_us(500);
    }
    return *flag && !failed;
}

static int prepare(uint8_t role)
{
    simReset();
    faultInjected = 0;
    captureError = ERR_OK;
    faultProbeQueue = NULL;
    atomic_store(&monitorFaultSeen, 0);
    atomic_store(&monitorFaultAge, 0);
    atomic_store(&monitorFaultStatus, 0);
    if (simSetClockDivisor(FIXTURE_CLOCK_DIVISOR) != ERR_OK)
    {
        return 0;
    }
    mode = role;
    failed = hbTid = requestTid = session = rowsSeen = receipt = samplesDone = 0;
    used = ids = wanted = resultSeen = sample_count = sampleIndex = capture_id = peerResets = acks =
        0;
    captureTid = 255;
    heartbeatAt = pingAt = resultAt = samplesAt = 0;
    memset(transfers, 0, sizeof transfers);
    simSetBigMemoryLimit(2u * 1024u * 1024u);
    static uint8_t power[16];
    memset(power, 0, sizeof power);
    power[4] = 0x0a;
    power[5] = 0x50;
    power[8] = 6;
    power[9] = 0x40;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, power, sizeof power);
    simAddBackboneExpanders();
    if (faultCapture && faultKind == FAULT_SAFETY_GAP &&
        hal_queue_create(1, sizeof(HalCompletion), &faultProbeQueue) != ERR_OK)
    {
        return 0;
    }
    if (role == 1)
    {
        firmware_start();
    }
    else
    {
        firmware_start_package(capture_fixture_sbp, sizeof capture_fixture_sbp);
    }
    uint8_t observer;
    if (internal_bus_add_subscriber(
            LOG_SOURCE_DEBUG_CONTROL, SUBSCRIBER_SYSTEM_ACTION, observeMonitorFault, &observer) !=
            ERR_OK ||
        internal_bus_subscribe(TOPIC_SAFETY_FAULT, observer, NULL) != ERR_OK)
    {
        return 0;
    }
    if (can_bridge_node_id(&node))
    {
        return 0;
    }
    if (node == 1)
    {
        peer = 2;
    }
    else
    {
        peer = 1;
    }
    uint64_t until = hal_time_us() + 4500000;
    CanManagementPeer identity;

    while (hal_time_us() < until && !failed)
    {
        tick();
        if (can_bridge_tunnels_ready() && can_bridge_management_peer(PEER_UID, &identity) == ERR_OK)
        {
            return 1;
        }
        delay_us(500);
    }
    return 0;
}

static int proxy(void)
{
    if (!prepare(1))
    {
        fail_at(__LINE__);
        return 0;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    usbSend(1);
    if (!waitFlag(&session, 1000000))
    {
        fail_at(__LINE__);
        return 0;
    }
    memset(&tx, 0, sizeof tx);
    tx.target_board = PEER_UID;
    tx.which_body = sbb_Frame_read_rows_tag;
    usbSend(1);
    if (!waitFlag(&rowsSeen, 1500000) || peerResets != 1)
    {
        fail_at(__LINE__);
        return 0;
    }
    memset(&tx, 0, sizeof tx);
    tx.target_board = PEER_UID;
    tx.which_body = sbb_Frame_capture_tag;
    tx.body.capture = (sbb_Capture){.rows = 4, .rate_hz = 1000, .duration_ms = 4000};
    usbSend(1);
    simUsbSetSendLimit(32);
    if (!waitFlag(&samplesDone, 4000000) || resultSeen != wanted || sample_count != 256)
    {
        fail_at(__LINE__);
        return 0;
    }
    uint64_t until = hal_time_us() + 500000;

    while (acks < 2 && !failed && hal_time_us() < until)
    {
        tick();
        delay_us(500);
    }
    if (acks != 2)
    {
        fail_at(__LINE__);
        return 0;
    }
    simUsbConnect(0);
    session = 0;
    until = hal_time_us() + 100000;

    while (hal_time_us() < until && !failed)
    {
        tick();
        delay_us(500);
    }
    memset(&tx, 0, sizeof tx);
    tx.request_id = wanted;
    tx.which_body = sbb_Frame_result_tag;
    tx.body.result.ok = 1;
    frameEmit(1, requestTid++ & 31);
    until = hal_time_us() + 100000;

    while (hal_time_us() < until && !failed)
    {
        tick();
        delay_us(500);
    }
    uint8_t linked;
    flow_channel_linked(&linked);
    return !linked && !failed;
}

static int endpoint(void)
{
    if (!prepare(2))
    {
        fail_at(__LINE__);
        return 0;
    }
    tunnelEmit(1, NULL, 0, requestTid++);
    if (!waitFlag(&session, 1000000))
    {
        fail_at(__LINE__);
        return 0;
    }
    memset(&tx, 0, sizeof tx);
    tx.request_id = 44;
    tx.which_body = sbb_Frame_read_rows_tag;
    frameEmit(1, requestTid++);
    if (!waitFlag(&rowsSeen, 1000000))
    {
        fail_at(__LINE__);
        return 0;
    }
    simSetRowLevel(2, 1);
    memset(&tx, 0, sizeof tx);
    tx.request_id = 77;
    tx.which_body = sbb_Frame_capture_tag;
    tx.body.capture = (sbb_Capture){.rows = 4, .rate_hz = 1000, .duration_ms = 4000};
    captureTid = requestTid++;
    frameEmit(1, captureTid);
    if (!waitFlag(&receipt, 1000000) || !waitFlag(&samplesDone, 5500000))
    {
        fail_at(__LINE__);
        return 0;
    }
    if (resultSeen != 77 || sample_count != 4000 || sampleIndex != 16)
    {
        fail_at(__LINE__);
        return 0;
    }
    uint8_t unused[16];
    return !simUsbTake(unused, sizeof unused) && !failed;
}

static int endpointI2cFault(uint8_t analog, uint8_t kind, uint8_t terminal)
{
    if (!prepare(2))
    {
        fail_at(__LINE__);
        return 0;
    }
    tunnelEmit(1, NULL, 0, requestTid++);
    if (!waitFlag(&session, 1000000))
    {
        fail_at(__LINE__);
        return 0;
    }
    memset(&tx, 0, sizeof tx);
    tx.request_id = 44;
    tx.which_body = sbb_Frame_read_rows_tag;
    frameEmit(1, requestTid++);
    if (!waitFlag(&rowsSeen, 1000000))
    {
        fail_at(__LINE__);
        return 0;
    }
    simSetRowLevel(2, 1);
    simSetRowMv(2, 1234);
    memset(&tx, 0, sizeof tx);
    tx.request_id = 77;
    tx.which_body = sbb_Frame_capture_tag;
    tx.body.capture =
        (sbb_Capture){.rows = 4, .analog = analog, .rate_hz = 1000, .duration_ms = 4000};
    captureTid = requestTid++;
    frameEmit(1, captureTid);
    uint64_t deadline = hal_time_us() + 1000000;

    while (hal_time_us() < deadline && !failed)
    {
        tick();
        if (receipt && resultSeen == 77 && hal_sampler_quiescent() == HAL_BUSY)
        {
            break;
        }
        delay_us(500);
    }
    if (failed || !receipt || resultSeen != 77 || hal_sampler_quiescent() != HAL_BUSY)
    {
        fail_at(__LINE__);
        return 0;
    }
    deadline = hal_time_us() + 20000;

    while (hal_time_us() < deadline && !failed)
    {
        tick();
        delay_us(500);
    }
    if (failed || hal_sampler_quiescent() != HAL_BUSY || samplesDone || sample_count)
    {
        fail_at(__LINE__);
        return 0;
    }
    if (safety_supervisor_vport(1) != ERR_OK || simGetSignal(SIGNAL_VPORT_EN) != 1)
    {
        fail_at(__LINE__);
        return 0;
    }
    printf("CAPTURE_I2C_FAULT_BEGIN analog=%u kind=%u at=%llu\n",
           analog,
           kind,
           (unsigned long long)hal_time_us());
    fflush(stdout);
    faultInjected = 1;
    if (kind == FAULT_SAFETY_GAP)
    {
        PowerReading reading = {0};
        if (power_last_reading(&reading) != ERR_OK)
        {
            fail_at(__LINE__);
            return 0;
        }
        /* DEC-POWER-10HZ permits a 150 ms-old snapshot. The former 5 ms
         * fixture no longer induced a fault. Derive the injection from the
         * public product contract; do not change the product threshold. */
        /* A whole-Safety stall also misses its existing 50 ms heartbeat.
         * Health is polled every 100 ms and may intervene before the 150 ms
         * Power deadline. Keep that protection enabled: this scenario requires
         * the real Safety-stall watchdog cause, plus independently stale data.
         * Missing/delayed-device scenarios still require PWR_READING_FAILED. */
        simContextPause(CONTEXT_SAFETY, 1);
        deadline = hal_time_us() + POWER_READING_MAX_AGE_US + 20000u;

        while (hal_time_us() < deadline)
        {
            (void)power_last_reading(&reading);
            if (hal_time_us() - reading.timestamp_us > POWER_READING_MAX_AGE_US)
            {
                break;
            }
            tick();
            delay_us(500);
        }
        /* Read the real HAL device while only its policy consumer is paused. This
         * proves the bus/engine/device remain responsive; no reading is injected. */
        HalCompletion probe;
        ErrorCode err = hal_bus_transfer(BUS_I2C_INTERNAL,
                                         0x40,
                                         &sensorRegister,
                                         1,
                                         sensorReadback,
                                         2,
                                         (Completion){faultProbeQueue, 0x7ffd});
        if (err == ERR_OK)
        {
            err = hal_queue_receive(faultProbeQueue, &probe, 10000);
        }
        uint64_t age = hal_time_us() - reading.timestamp_us;
        uint8_t valid = err == ERR_OK && probe.operation_id == 0x7ffd && probe.status == ERR_OK &&
                        probe.length == 2 && sensorReadback[0] == 6 && sensorReadback[1] == 0x40 &&
                        age > POWER_READING_MAX_AGE_US &&
                        power_last_reading(&reading) == PWR_READING_FAILED;
        printf("SAFETY_GAP_SENSOR_PROBE valid=%u cache_age=%llu engine_sleep=%llu\n",
               valid,
               (unsigned long long)age,
               (unsigned long long)simMaxEngineSleepUs());
        fflush(stdout);
        HealthResetCause cause = {0};
        deadline = hal_time_us() + 200000;

        while (health_supervisor_peek_reset(&cause) != ERR_OK && hal_time_us() < deadline &&
               !failed)
        {
            tick();
            delay_us(500);
        }
        valid = valid && !failed && health_supervisor_peek_reset(&cause) == ERR_OK &&
                cause.cause == SYS_WATCHDOG && cause.part == PART_SAFETY;
        simContextPause(CONTEXT_SAFETY, 0);
        if (!valid)
        {
            fail_at(__LINE__);
            return 0;
        }
    }
    else
    {
        ErrorCode err;
        if (kind == FAULT_DELAYED)
        {
            err = simSetBusLatency(BUS_I2C_INTERNAL, 100000);
        }
        else
        {
            err = simRemoveI2cDevice(BUS_I2C_INTERNAL, 0x40);
        }
        if (err != ERR_OK)
        {
            fail_at(__LINE__);
            return 0;
        }
    }
    uint8_t observed = 0;
    deadline = hal_time_us() + 2000000;

    while (hal_time_us() < deadline && !failed)
    {
        tick();
        uint8_t inhibited = 0;
        uint8_t count = 0;
        Intervention records[16];
        if (hal_safety_output_state(&inhibited) != ERR_OK ||
            safety_supervisor_history(records, 16, &count) != ERR_OK)
        {
            fail_at(__LINE__);
            return 0;
        }

        for (unsigned i = 0; i < count; ++i)
        {
            int conditionMatches;
            if (kind == FAULT_SAFETY_GAP)
            {
                conditionMatches = (records[i].code == (SYS_WATCHDOG)) != 0;
            }
            else
            {
                conditionMatches = (records[i].code == (PWR_READING_FAILED)) != 0;
            }
            if (conditionMatches)
            {
                conditionMatches = ((records[i].rows & 4)) != 0;
            }
            if (conditionMatches)
            {
                conditionMatches = (inhibited) != 0;
            }
            if (conditionMatches)
            {
                conditionMatches = (simGetSignal(SIGNAL_VPORT_EN) == 0) != 0;
            }
            if (conditionMatches)
            {
                observed = 1;
            }
        }
        if (observed && atomic_load(&monitorFaultSeen))
        {
            break;
        }
        delay_us(500);
    }
    if (!observed || failed || samplesDone || sample_count)
    {
        fail_at(__LINE__);
        return 0;
    }
    if (terminal)
    {
        deadline = hal_time_us() + 1000000;

        while (hal_time_us() < deadline && !failed && !captureError)
        {
            tick();
            delay_us(500);
        }
        if (failed || !captureError || hal_sampler_quiescent() != ERR_OK)
        {
            fail_at(__LINE__);
            return 0;
        }
    }
    if (!atomic_load(&monitorFaultSeen))
    {
        fail_at(__LINE__);
        return 0;
    }
    if (kind == FAULT_SAFETY_GAP)
    {
        HealthResetCause cause;
        if (health_supervisor_peek_reset(&cause) != ERR_OK || cause.cause != SYS_WATCHDOG ||
            cause.part != PART_SAFETY ||
            (captureError != MEAS_ROW_NOT_READY && captureError != IO_TIMEOUT))
        {
            fail_at(__LINE__);
            return 0;
        }
    }
    else if (atomic_load(&monitorFaultStatus) != PWR_READING_FAILED)
    {
        fail_at(__LINE__);
        return 0;
    }
    printf(
        "CAPTURE_I2C_FAULT_OBSERVED analog=%u kind=%u terminal=%u error=0x%04x monitor_age=%u engine_sleep=%llu\n",
        analog,
        kind,
        terminal,
        captureError,
        atomic_load(&monitorFaultAge),
        (unsigned long long)simMaxEngineSleepUs());
    puts("CAPTURE_I2C_RESET_BEGIN");
    fflush(stdout);
    simReset();

    for (unsigned context = 0; context < CONTEXT_COUNT; ++context)
    {
        if (simContextCreated((ContextId)context))
        {
            return 0;
        }
    }
    puts("CAPTURE_I2C_RESET_COMPLETE");
    fflush(stdout);
    return 1;
}

static uint64_t hostTimeUs(void)
{
    struct timespec value;
    clock_gettime(CLOCK_MONOTONIC, &value);
    return (uint64_t)value.tv_sec * 1000000u + (uint64_t)value.tv_nsec / 1000u;
}

static int clockContract(void)
{
    simReset();
    if (simSetClockDivisor(0) != HAL_INVALID_PARAM || simSetClockDivisor(17) != HAL_INVALID_PARAM ||
        simSetClockDivisor(FIXTURE_CLOCK_DIVISOR) != ERR_OK)
    {
        return 0;
    }
    uint64_t host = hostTimeUs();
    uint64_t firmware = hal_time_us();
    simAdvanceUs(20000);
    uint64_t elapsed = hal_time_us() - firmware;
    uint64_t wall = hostTimeUs() - host;
    if (elapsed < 20000 || wall < 20000u * FIXTURE_CLOCK_DIVISOR ||
        wall + 16 < elapsed * FIXTURE_CLOCK_DIVISOR)
    {
        return 0;
    }
    HalQueue *queue = NULL;
    if (hal_queue_create(2, sizeof(HalCompletion), &queue) != ERR_OK)
    {
        return 0;
    }
    if (simSetClockDivisor(2) != HAL_BUSY)
    {
        return 0;
    }
    HalCompletion event;
    host = hostTimeUs();
    firmware = hal_time_us();
    if (hal_queue_receive(queue, &event, 20000) != HAL_TIMEOUT)
    {
        return 0;
    }
    elapsed = hal_time_us() - firmware;
    wall = hostTimeUs() - host;
    if (elapsed < 20000 || wall < 20000u * FIXTURE_CLOCK_DIVISOR ||
        wall + 16 < elapsed * FIXTURE_CLOCK_DIVISOR)
    {
        return 0;
    }
    firmware = hal_time_us();
    if (hal_timer_start(20000, queue) != ERR_OK)
    {
        return 0;
    }
    if (hal_queue_receive(queue, &event, 100000) != ERR_OK ||
        event.operation_id != HAL_OPERATION_TIMER || hal_time_us() - firmware < 20000)
    {
        return 0;
    }
    simReset();
    host = hostTimeUs();
    firmware = hal_time_us();
    simAdvanceUs(20000);
    elapsed = hal_time_us() - firmware;
    wall = hostTimeUs() - host;
    return elapsed >= 20000 && wall + 16 >= elapsed && wall <= elapsed + 5000;
}

int main(int argc, char **argv)
{
    if (!clockContract())
    {
        fprintf(stderr, "Native simulator clock/queue/timer contract failed\n");
        simReset();
        return 3;
    }

    if ((argc == 4 || argc == 5) && !strcmp(argv[1], "--fault-capture"))
    {
        if (argc == 5 && strcmp(argv[4], "--wait-terminal"))
        {
            return 4;
        }
        if ((strcmp(argv[2], "analog") && strcmp(argv[2], "digital")) ||
            (strcmp(argv[3], "delayed") && strcmp(argv[3], "missing") &&
             strcmp(argv[3], "safety-gap")))
        {
            return 4;
        }
        faultCapture = 1;
        if (!strcmp(argv[3], "safety-gap"))
        {
            faultKind = FAULT_SAFETY_GAP;
        }
        else
        {
            if (!strcmp(argv[3], "delayed"))
            {
                faultKind = FAULT_DELAYED;
            }
            else
            {
                faultKind = FAULT_MISSING;
            }
        }
        if (faultKind == FAULT_SAFETY_GAP && argc != 5)
        {
            return 4;
        }
        int ok = endpointI2cFault(!strcmp(argv[2], "analog"), faultKind, argc == 5);
        if (!ok)
        {
            fprintf(stderr, "Native active-capture I2C fault case failed\n");
            simReset();
            return 5;
        }
        return 0;
    }
    if (argc != 1)
    {
        return 4;
    }
    if (!proxy())
    {
        fprintf(stderr, "Native Flow proxy phase failed\n");
        simReset();
        return 1;
    }
    if (!endpoint())
    {
        fprintf(stderr, "Native Flow endpoint phase failed\n");
        simReset();
        return 2;
    }
    simReset();
    puts(
        "Five-context CAN Flow proxy, deferred result, USB receipt and four-second firmware capture passed in 2 MiB PSRAM (host clock / 16)");
    return 0;
}
