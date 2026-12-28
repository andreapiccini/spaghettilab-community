/** PRG-01..05: actual comm/runtime threads, host sends only framed USB. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "entry.h"
#include "sim_control.h"
#include "program_manager.h"
#include "message_codec.h"
#include "sha256.h"
#include "crc32.h"
#include "isa.h"
#include "error_codes.h"
#include "counter_sbp.h"
static sbb_Frame tx;
static sbb_Frame rx;
static uint8_t stream[8192];
static unsigned used;
static uint32_t id;
static uint32_t startRequest;
static uint32_t completed;
static ErrorCode completionError;

static int send(void)
{
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t len;
    uint16_t framed;
    tx.request_id = ++id;
    if (message_codec_encode(&tx, raw, sizeof raw, &len) != ERR_OK ||
        message_codec_frame(raw, len, wire, sizeof wire, &framed) != ERR_OK)
    {
        return 0;
    }
    simUsbInject(wire, framed);
    return 1;
}

static int take(uint32_t wanted, unsigned timeout_ms)
{
    uint64_t deadline = hal_time_us() + (uint64_t)timeout_ms * 1000;

    while (hal_time_us() < deadline)
    {
        used += simUsbTake(stream + used, sizeof stream - used);
        unsigned at = 0;

        while (at < used)
        {
            unsigned end = at;

            while (end < used && stream[end])
            {
                end++;
            }
            if (end == used)
            {
                break;
            }
            uint8_t raw[600];
            uint16_t len;
            if (message_codec_unframe(stream + at, end - at, raw, sizeof raw, &len) != ERR_OK ||
                message_codec_decode(raw, len, &rx) != ERR_OK)
            {
                return 0;
            }
            at = end + 1;
            if (startRequest && rx.request_id == startRequest &&
                rx.which_body == sbb_Frame_result_tag)
            {
                completed = startRequest;
                completionError = (ErrorCode)rx.body.result.error;
            }
            if (rx.request_id == wanted)
            {
                memmove(stream, stream + at, used - at);
                used -= at;
                return 1;
            }
        }
        memmove(stream, stream + at, used - at);
        used -= at;
        struct timespec delay = {0, 1000000};
        nanosleep(&delay, NULL);
    }
    return 0;
}

static int maximumUpload(void)
{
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
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_begin_tag;
    tx.body.load_begin.total_size = sizeof bytes;
    tx.body.load_begin.isa_major = 1;
    tx.body.load_begin.api_level = 1;
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, bytes, sizeof bytes);
    sha256_final(&sha, tx.body.load_begin.sha256);
    if (!send() || !take(id, 1000) || rx.which_body != sbb_Frame_result_tag || rx.body.result.error)
    {
        return 0;
    }

    for (unsigned offset = 0; offset < sizeof bytes; offset += 512)
    {
        unsigned n = sizeof bytes - offset;
        if (n > 512)
        {
            n = 512;
        }
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_load_chunk_tag;
        tx.body.load_chunk.index = offset / 512;
        tx.body.load_chunk.data.size = n;
        memcpy(tx.body.load_chunk.data.bytes, bytes + offset, n);
        tx.body.load_chunk.crc32 = crc32_update(0, bytes + offset, n);
        if (!send() || !take(id, 1000) || rx.which_body != sbb_Frame_ack_tag)
        {
            return 0;
        }
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_end_tag;
    if (!send() || !take(id, 3000))
    {
        fprintf(stderr, "Maximum upload: missing End reply\n");
        return 0;
    }
    if (rx.which_body != sbb_Frame_result_tag || rx.body.result.error)
    {
        uint32_t used = 0;
        uint32_t peak = 0;
        simBigMemoryUsage(&used, &peak);
        fprintf(stderr,
                "Maximum upload End: body=%u error=0x%04x position=%u used=%u peak=%u\n",
                (unsigned)rx.which_body,
                (unsigned)rx.body.result.error,
                (unsigned)rx.body.result.position,
                (unsigned)used,
                (unsigned)peak);
        return 0;
    }
    uint32_t used;
    uint32_t peak;
    simBigMemoryUsage(&used, &peak);
    if (peak > 2u * 1024u * 1024u || simWatchdogFired() || simRestartRequested())
    {
        return 0;
    }
    printf("Threaded maximum upload: PSRAM peak=%u bytes; watchdog healthy\n", (unsigned)peak);
    return 1;
}

int main(void)
{
    simReset();
    simSetBigMemoryLimit(2u * 1024u * 1024u);
    uint8_t powerRegs[16] = {0};
    powerRegs[4] = 0x0a;
    powerRegs[5] = 0x50;
    powerRegs[8] = 6;
    powerRegs[9] = 0x40;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, powerRegs, sizeof powerRegs);
    simAddBackboneExpanders();
    firmware_start();
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    if (!send() || !take(id, 1000) || rx.which_body != sbb_Frame_info_tag)
    {
        return 1;
    }
    if (!maximumUpload())
    {
        return 1;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_begin_tag;
    tx.body.load_begin.total_size = sizeof counter_sbp;
    tx.body.load_begin.isa_major = 1;
    tx.body.load_begin.api_level = 1;
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, counter_sbp, sizeof counter_sbp);
    sha256_final(&sha, tx.body.load_begin.sha256);
    if (!send() || !take(id, 1000) || rx.which_body != sbb_Frame_result_tag || rx.body.result.error)
    {
        return 1;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_chunk_tag;
    tx.body.load_chunk.data.size = sizeof counter_sbp;
    memcpy(tx.body.load_chunk.data.bytes, counter_sbp, sizeof counter_sbp);
    tx.body.load_chunk.crc32 = crc32_update(0, counter_sbp, sizeof counter_sbp);
    if (!send() || !take(id, 1000) || rx.which_body != sbb_Frame_ack_tag)
    {
        return 1;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_end_tag;
    if (!send() || !take(id, 1000) || rx.which_body != sbb_Frame_result_tag || rx.body.result.error)
    {
        return 1;
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_start_tag;
    if (!send())
    {
        return 1;
    }
    uint32_t startId = id;
    startRequest = id;
    uint64_t started = hal_time_us();

    for (unsigned i = 0; i < 4; i++)
    {
        struct timespec delay = {1, 0};
        nanosleep(&delay, NULL);
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_ping_tag;
        if (!send() || !take(id, 1000) || rx.which_body != sbb_Frame_pong_tag)
        {
            return 1;
        }
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_read_program_identity_tag;
        tx.body.read_program_identity.request_nonce = i + 1u;
        if (!send() || !take(id, 1000) || rx.which_body != sbb_Frame_program_identity_tag ||
            rx.body.program_identity.request_nonce != i + 1u)
        {
            return 1;
        }
        Sha256 activeSha;
        uint8_t expected[32];
        sha256_init(&activeSha);
        sha256_update(&activeSha, counter_sbp, sizeof counter_sbp);
        sha256_final(&activeSha, expected);
        const sbb_ProgramImageIdentity *active = &rx.body.program_identity.active;
        if (active->availability != sbb_IdentityAvailability_IDENTITY_KNOWN ||
            active->sha256.size != 32 || memcmp(active->sha256.bytes, expected, 32))
        {
            return 1;
        }
    }
    if (completed != startId && !take(startId, 3000))
    {
        return 1;
    }
    if (completed != startId || completionError)
    {
        return 1;
    }
    PackageState state;
    if (program_manager_state(&state) != ERR_OK || state != PACKAGE_ACTIVE)
    {
        return 1;
    }
    if (hal_time_us() - started < 5000000)
    {
        return 1;
    }
    simTriggerAlert();
    if (!take(0, 1000) || rx.which_body != sbb_Frame_fault_tag ||
        rx.body.fault.code != SAF_SHORT_CIRCUIT)
    {
        return 1;
    }
    simReset();
    puts("Threaded upload, five-second commit and automatic Fault delivery passed");
    return 0;
}
