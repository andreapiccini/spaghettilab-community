/** DBG-01: real Comm/Runtime/Safety/System threads and framed USB commands. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "entry.h"
#include "program_manager.h"
#include "mode_manager.h"
#include "diagnostics.h"
#include "message_codec.h"
#include "sha256.h"
#include "crc32.h"
#include "isa.h"
#include "internal_bus.h"
#include "sim_control.h"
#include "debug_runtime_sbp.h"
static uint32_t expectedPt;
static uint32_t expectedPc;
static uint32_t expectedReason;
static sbb_Frame tx;
static sbb_Frame rx;
static sbb_Frame decoded;
static uint32_t ids;
static unsigned used;
static uint8_t bytes[8192];
static uint8_t stopped;

static void delay(unsigned ms)
{
    struct timespec t = {ms / 1000, (ms % 1000) * 1000000};
    nanosleep(&t, NULL);
}

static int send(void)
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
    simUsbInject(wire, n);
    return 1;
}

static int take(uint32_t wanted, unsigned timeout)
{
    uint64_t end_time = hal_time_us() + (uint64_t)timeout * 1000;

    while (hal_time_us() < end_time)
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
            uint8_t raw[600];
            uint16_t n;
            if (message_codec_unframe(bytes + at, end - at, raw, sizeof raw, &n) ||
                message_codec_decode(raw, n, &decoded))
            {
                return 0;
            }
            at = end + 1;
            if (decoded.which_body == sbb_Frame_stopped_at_tag)
            {
                if (decoded.body.stopped_at.protothread != expectedPt ||
                    decoded.body.stopped_at.reason != expectedReason ||
                    (expectedPc != UINT32_MAX && decoded.body.stopped_at.position != expectedPc))
                {
                    return 0;
                }
                stopped = 1;
            }
            if ((wanted && decoded.request_id == wanted) || (!wanted && stopped))
            {
                rx = decoded;
                memmove(bytes, bytes + at, used - at);
                used -= at;
                return 1;
            }
        }
        memmove(bytes, bytes + at, used - at);
        used -= at;
        delay(1);
    }
    return 0;
}

static int readCount(uint16_t network, uint32_t *value)
{
    uint8_t data[8];
    uint8_t len;
    uint64_t timestamp;
    Quality quality;
    if (internal_bus_read(network, data, &len, &timestamp, &quality) || len != 4)
    {
        return 0;
    }
    memcpy(value, data, 4);
    return 1;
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
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    if (!send() || !take(ids, 1000) || rx.which_body != sbb_Frame_info_tag)
    {
        return 1;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_begin_tag;
    tx.body.load_begin.total_size = sizeof debug_runtime_sbp;
    tx.body.load_begin.isa_major = 1;
    tx.body.load_begin.api_level = 1;
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, debug_runtime_sbp, sizeof debug_runtime_sbp);
    sha256_final(&sha, tx.body.load_begin.sha256);
    if (!send() || !take(ids, 1000) || rx.which_body != sbb_Frame_result_tag || !rx.body.result.ok)
    {
        return 9;
    }
    if (sizeof debug_runtime_sbp > 512)
    {
        return 10;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_chunk_tag;
    tx.body.load_chunk.data.size = sizeof debug_runtime_sbp;
    memcpy(tx.body.load_chunk.data.bytes, debug_runtime_sbp, sizeof debug_runtime_sbp);
    tx.body.load_chunk.crc32 = crc32_update(0, debug_runtime_sbp, sizeof debug_runtime_sbp);
    if (!send() || !take(ids, 1000) || rx.which_body != sbb_Frame_ack_tag)
    {
        return 11;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_end_tag;
    if (!send() || !take(ids, 1000) || rx.which_body != sbb_Frame_result_tag || !rx.body.result.ok)
    {
        return 12;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_start_tag;
    if (!send())
    {
        return 13;
    }
    uint32_t first;
    uint32_t second;
    uint32_t after;
    uint64_t deadline = hal_time_us() + 1000000;

    while ((!readCount(0x100, &first) || !readCount(0x101, &second)) && hal_time_us() < deadline)
    {
        delay(1);
    }
    if (!readCount(0x100, &first) || !readCount(0x101, &second))
    {
        ProgramExecution execution;
        program_manager_execution(&execution);
        BoardMode mode;
        mode_manager_current(&mode);
        fprintf(stderr,
                "No publications: mode=%u loaded=%u executing=%u busy=%u reset=%u watchdog=%u\n",
                mode,
                execution.loaded,
                execution.executing,
                execution.busy,
                simRestartRequested(),
                simWatchdogFired());
        LogRecord logs[32];
        uint16_t n;
        uint32_t next;
        diagnostics_read(0, logs, 32, &n, &next);

        for (unsigned i = 0; i < n; i++)
        {
            fprintf(stderr,
                    "Log %x %ld %ld\n",
                    logs[i].message_id,
                    (long)logs[i].arg0,
                    (long)logs[i].arg1);
        }
        return 14;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_breakpoint_tag;
    const uint8_t condition[] = {
        OP_PUSH_I8,
        10,
        OP_LOAD_L,
        0,
        OP_LT_I,
        OP_HALT,
    };
    tx.body.breakpoint.condition.size = sizeof condition;
    memcpy(tx.body.breakpoint.condition.bytes, condition, sizeof condition);
    tx.body.breakpoint.count = 3;
    if (!send() || !take(ids, 1000) || rx.which_body != sbb_Frame_result_tag || !rx.body.result.ok)
    {
        return 2;
    }
    if (!stopped && !take(0, 1000))
    {
        return 3;
    }
    delay(10);
    if (!readCount(0x100, &first) || !readCount(0x101, &second))
    {
        return 4;
    }

    for (unsigned i = 0; i < 12; i++)
    {
        delay(100);
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_ping_tag;
        if (!send() || !take(ids, 1000) || rx.which_body != sbb_Frame_pong_tag)
        {
            return 5;
        }
    }
    if (!readCount(0x100, &after) || after != first)
    {
        return 6;
    }
    if (!readCount(0x101, &after) || after <= second || simWatchdogFired() || simRestartRequested())
    {
        return 7;
    }
    /* Step LOAD_L, inspect its exact single pushed cell, then Continue. */
    stopped = 0;
    expectedPc = 2;
    expectedReason = 1;
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_step_tag;
    if (!send() || !take(ids, 1000) || rx.which_body != sbb_Frame_result_tag || !rx.body.result.ok)
    {
        return 15;
    }
    if (!stopped && !take(0, 1000))
    {
        return 16;
    }
    uint32_t snapshot = 0;

    for (unsigned offset = 0; offset < 256; offset += 32)
    {
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_read_variables_tag;
        tx.body.read_variables.snapshot = snapshot;
        tx.body.read_variables.offset = offset;
        tx.body.read_variables.count = 32;
        if (!send() || !take(ids, 1000) || rx.which_body != sbb_Frame_variables_tag)
        {
            return 17;
        }
        const sbb_Variables *v = &rx.body.variables;
        if (!offset)
        {
            snapshot = v->snapshot;
        }
        if (!snapshot || v->snapshot != snapshot || v->position != 2 || !(v->debug_flags & 1) ||
            v->offset != offset || v->next_offset != offset + 32 || v->total_globals != 256 ||
            v->globals_count != 32 || v->stack_count != 1 || v->stack[0] != first ||
            v->locals[0] != first)
        {
            return 18;
        }
    }
    stopped = 0;
    expectedPc = 0;
    expectedReason = 0;
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_resume_tag;
    if (!send() || !take(ids, 1000) || rx.which_body != sbb_Frame_result_tag || !rx.body.result.ok)
    {
        return 19;
    }
    if (!stopped && !take(0, 1000))
    {
        return 20;
    }
    if (!readCount(0x100, &after) || after != first + 1)
    {
        return 21;
    }
    first = after;
    /* Pause the other PT at a Runtime boundary, leaving system contexts live. */
    expectedPt = 1;
    expectedPc = UINT32_MAX;
    expectedReason = 2;
    stopped = 0;
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_pause_tag;
    tx.body.pause.protothread = 1;
    if (!send() || !take(ids, 1000) || rx.which_body != sbb_Frame_result_tag || !rx.body.result.ok)
    {
        return 22;
    }
    if (!stopped && !take(0, 1000))
    {
        return 23;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_variables_tag;
    tx.body.read_variables.protothread = 1;
    if (!send() || !take(ids, 1000) || rx.which_body != sbb_Frame_variables_tag ||
        !(rx.body.variables.debug_flags & 1))
    {
        return 24;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_ping_tag;
    if (!send() || !take(ids, 1000) || rx.which_body != sbb_Frame_pong_tag || simWatchdogFired() ||
        simRestartRequested())
    {
        return 25;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_resume_tag;
    tx.body.resume.protothread = 1;
    if (!send() || !take(ids, 1000) || rx.which_body != sbb_Frame_result_tag || !rx.body.result.ok)
    {
        return 26;
    }
    simUsbConnect(0);
    delay(100);
    if (!readCount(0x100, &after) || after <= first)
    {
        return 8;
    }
    simReset();
    puts(
        "Threaded conditional breakpoint, single step, resume/re-hit, 256 frozen globals, independent pause and live watchdog passed; disconnect resumed execution");
    return 0;
}
