/** MEAS-03: actual Comm/Runtime/sampler threads and USB session teardown. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "entry.h"
#include "diagnostics.h"
#include "capture_fixture_sbp.h"
#include "message_codec.h"
#include "internal_bus.h"
#include "hal_sampler.h"
#include "sim_control.h"
#include "error_codes.h"
/* Only this PC fixture is dilated. Fixed GPIO stimulus delays use firmware
 * time; keep sample counts, pre-trigger and all production deadlines intact. */
#define FIXTURE_CLOCK_DIVISOR 16u
static sbb_Frame tx;
static sbb_Frame rx;
static uint8_t bytes[8192];
static unsigned length;
static uint32_t ids;
static uint32_t wanted;
static uint32_t gotResult;
static uint32_t error;
static uint8_t info;
static uint8_t complete;
static uint8_t prepared;
static uint16_t values[64];
static unsigned total;

static void delay_us(unsigned us)
{
    simAdvanceUs(us);
}

static int receive(void)
{
    length += simUsbTake(bytes + length, sizeof bytes - length);
    unsigned at = 0;

    while (at < length)
    {
        unsigned end = at;

        while (end < length && bytes[end])
        {
            ++end;
        }
        if (end == length)
        {
            break;
        }
        if (end > at)
        {
            uint8_t raw[600];
            uint16_t size;
            if (message_codec_unframe(bytes + at, (uint16_t)(end - at), raw, sizeof raw, &size) ||
                message_codec_decode(raw, size, &rx))
            {
                return 0;
            }
            if (rx.which_body == sbb_Frame_info_tag)
            {
                info = 1;
            }
            if (rx.which_body == sbb_Frame_values_tag)
            {
                for (unsigned i = 0; i < rx.body.values.items_count; ++i)
                {
                    const sbb_Value *v = &rx.body.values.items[i];
                    if (v->network == 0x202 && v->quality == QUALITY_GOOD &&
                        v->which_data == sbb_Value_int_value_tag && !v->data.int_value)
                    {
                        prepared = 1;
                    }
                }
            }
            if (rx.which_body == sbb_Frame_result_tag && rx.request_id == wanted)
            {
                gotResult = wanted;
                error = rx.body.result.error;
            }
            if (rx.which_body == sbb_Frame_error_tag && rx.request_id == wanted)
            {
                gotResult = wanted;
                error = rx.body.error.code;
            }
            if (rx.which_body == sbb_Frame_samples_tag && rx.request_id == wanted)
            {
                if (rx.body.samples.index != 0 || rx.body.samples.trigger_sample != 6 || total)
                {
                    return 0;
                }
                if (rx.body.samples.data.size != 60)
                {
                    return 0;
                }

                for (unsigned i = 0; i < 60; i += 2)
                {
                    values[total++] =
                        (uint16_t)(rx.body.samples.data.bytes[i] |
                                   ((uint16_t)rx.body.samples.data.bytes[i + 1] << 8));
                }
                complete = rx.body.samples.last;
            }
        }
        at = end + 1;
    }
    memmove(bytes, bytes + at, length - at);
    length -= at;
    return 1;
}

static int send(void)
{
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t size;
    uint16_t n;
    tx.request_id = ++ids;
    wanted = ids;
    gotResult = 0;
    if (message_codec_encode(&tx, raw, sizeof raw, &size) ||
        message_codec_frame(raw, size, wire, sizeof wire, &n))
    {
        return 0;
    }
    simUsbInject(wire, n);
    return 1;
}

static int waitReply(void)
{
    uint64_t deadline = hal_time_us() + 2000000;

    while (hal_time_us() < deadline)
    {
        if (!receive())
        {
            return 0;
        }
        if (gotResult == wanted)
        {
            return error == ERR_OK;
        }
        delay_us(100);
    }
    return 0;
}

static int hello(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    info = 0;
    if (!send())
    {
        return 0;
    }
    uint64_t deadline = hal_time_us() + 1000000;

    while (!info && hal_time_us() < deadline)
    {
        if (!receive())
        {
            return 0;
        }
        delay_us(100);
    }
    return info;
}

static int fail(int stage)
{
    fprintf(stderr,
            "capture thread stage %d: wanted=%u result=%u error=%u samples=%u complete=%u\n",
            stage,
            wanted,
            gotResult,
            error,
            total,
            complete);
    LogRecord records[32];
    uint16_t count;
    uint32_t next;
    if (diagnostics_read(0, records, 32, &count, &next) == ERR_OK)
    {
        for (unsigned i = 0; i < count; ++i)
        {
            fprintf(stderr,
                    "log %u source=%u code=%04x args=%d,%d\n",
                    records[i].time_ms,
                    records[i].source,
                    records[i].message_id,
                    records[i].arg0,
                    records[i].arg1);
        }
    }
    simReset();
    return stage;
}

int main(void)
{
    simReset();
    if (simSetClockDivisor(FIXTURE_CLOCK_DIVISOR) != ERR_OK)
    {
        return 20;
    }
    uint8_t power[16] = {0};
    power[4] = 0x0a;
    power[5] = 0x50;
    power[8] = 6;
    power[9] = 0x40;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, power, sizeof power);
    simAddBackboneExpanders();
    firmware_start_package(capture_fixture_sbp, sizeof capture_fixture_sbp);
    if (!hello())
    {
        return fail(1);
    }
    /* Observe Runtime readiness through Flow; no cross-thread row table read. */
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_subscribe_tag;
    tx.body.subscribe.network = 0x202;
    if (!send() || !waitReply())
    {
        return fail(2);
    }
    uint64_t deadline = hal_time_us() + 2000000;

    while (!prepared && hal_time_us() < deadline)
    {
        if (!receive())
        {
            return fail(2);
        }
        delay_us(100);
    }
    if (!prepared)
    {
        return fail(2);
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_capture_tag;
    tx.body.capture = (sbb_Capture){.rows = 4,
                                    .rate_hz = 1000,
                                    .duration_ms = 30,
                                    .trigger_row = 2,
                                    .trigger_kind = 1,
                                    .pre_percent = 20};
    if (!send() || !waitReply())
    {
        return fail(3);
    }
    delay_us(20000);
    simSetRowLevel(2, 1);
    deadline = hal_time_us() + 2000000;

    while (!complete && hal_time_us() < deadline)
    {
        if (!receive())
        {
            return fail(4);
        }
        delay_us(100);
    }
    if (!complete || total != 30)
    {
        return fail(5);
    }

    for (unsigned i = 0; i < 30; ++i)
    {
        int conditionMatches;
        if (i < 6)
        {
            conditionMatches = (values[i] != (0)) != 0;
        }
        else
        {
            conditionMatches = (values[i] != (4)) != 0;
        }
        if (conditionMatches)
        {
            return fail(6);
        }
    }
    delay_us(5000);
    simSetRowLevel(2, 0);
    complete = 0;
    total = 0;
    if (!send() || !waitReply())
    {
        return fail(7);
    }
    simUsbConnect(0);
    deadline = hal_time_us() + 1000000;

    while (hal_sampler_quiescent() != ERR_OK && hal_time_us() < deadline)
    {
        delay_us(100);
    }
    if (hal_sampler_quiescent() != ERR_OK)
    {
        return fail(8);
    }
    simReset();
    puts("Threaded USB capture, exact trigger window and disconnect cleanup passed");
    return 0;
}
