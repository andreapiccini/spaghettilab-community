/** Explicit SDK-artifact audit: actual Flow/Runtime/writer + SIM storage only.
 * Usage: firmware_image_artifact <ESP32-S3 .bin>. Never flashes hardware. */
#include <stdio.h>
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "entry.h"
#include "firmware_update.h"
#include "mode_manager.h"
#include "hal_storage.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "sim_control.h"
#include "message_codec.h"
#include "sha256.h"
#include "crc32.h"
#include "error_codes.h"
#include "decisions.h"
static FILE *artifact;
static uint32_t artifactSize;
static uint32_t artifactChunks;
static uint8_t artifactDigest[32];
static sbb_Frame tx;
static sbb_Frame rx;
static uint8_t power[16];
static uint8_t input[2048];
static unsigned input_len;
static uint32_t serial;
static uint32_t wanted;
static uint32_t seen;
static uint32_t next_index;
static uint16_t body;
static uint16_t error;

static void pump(void)
{
    for (unsigned n = 0; n < 12; ++n)
    {
        simStep(CONTEXT_COMM);
    }
    input_len += simUsbTake(input + input_len, sizeof input - input_len);
    unsigned at = 0;

    while (at < input_len)
    {
        unsigned end = at;

        while (end < input_len && input[end])
        {
            ++end;
        }
        if (end == input_len)
        {
            break;
        }
        if (end > at)
        {
            uint8_t raw[600];
            uint16_t size;
            TEST_ASSERT_EQUAL(ERR_OK,
                              message_codec_unframe(input + at, end - at, raw, sizeof raw, &size));
            TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, size, &rx));
            if (rx.request_id == wanted)
            {
                seen = wanted;
                body = rx.which_body;
                if (body == sbb_Frame_result_tag)
                {
                    error = (uint16_t)rx.body.result.error;
                }
                if (body == sbb_Frame_ack_tag)
                {
                    next_index = rx.body.ack.next_index;
                }
            }
        }
        at = end + 1;
    }
    memmove(input, input + at, input_len - at);
    input_len -= at;
    TEST_ASSERT_LESS_THAN(sizeof input, input_len);
}

static void step(void)
{
    simAdvanceUs(1000);

    for (unsigned n = 0; n < 4; ++n)
    {
        simStep(CONTEXT_SAFETY);
        simStep(CONTEXT_RUNTIME);
    }
    simStep(CONTEXT_CAN);
    simStep(CONTEXT_SYSTEM);
    pump();
}

static void drive(uint32_t us)
{
    for (uint32_t n = 0; n < us; n += 1000)
    {
        step();
    }
}

static void send(void)
{
    wanted = ++serial;
    seen = body = 0;
    error = 0xffff;
    next_index = 0;
    tx.request_id = wanted;
    uint8_t raw[600];
    uint8_t wire[620];
    uint16_t size;
    uint16_t length;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &size));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, size, wire, sizeof wire, &length));
    simUsbInject(wire, length);
    pump();
}

static void await(uint16_t expected, uint32_t timeout)
{
    uint64_t deadline = hal_time_us() + timeout;

    while (seen != wanted && hal_time_us() < deadline)
    {
        step();
    }
    TEST_ASSERT_EQUAL(wanted, seen);
    TEST_ASSERT_EQUAL(expected, body);
}

static void begin(const char *hardware)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_firmware_begin_tag;
    tx.body.firmware_begin.total_size = artifactSize;
    memcpy(tx.body.firmware_begin.sha256, artifactDigest, 32);
    snprintf(
        tx.body.firmware_begin.hardware, sizeof tx.body.firmware_begin.hardware, "%s", hardware);
    /* Leave the optional client version label empty; no execution is claimed. */
    send();
    await(sbb_Frame_result_tag, 2000000);
}

static void ready(void)
{
    begin(FIRMWARE_HARDWARE);
    TEST_ASSERT_EQUAL(ERR_OK, error);
    BoardMode mode;
    TEST_ASSERT_EQUAL(ERR_OK, mode_manager_current(&mode));
    TEST_ASSERT_EQUAL(BOARD_MODE_UPDATING, mode);

    for (unsigned row = 0; row < 16; ++row)
    {
        TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(row));
    }
}

static void chunks(uint32_t count)
{
    {
        uint32_t index = 0;
        uint32_t offset = 0;

        for (; index < count; ++index)
        {
            uint32_t n = artifactSize - offset;
            if (n > 512)
            {
                n = 512;
            }
            memset(&tx, 0, sizeof tx);
            tx.which_body = sbb_Frame_firmware_chunk_tag;
            tx.body.firmware_chunk.index = index;
            tx.body.firmware_chunk.data.size = n;
            TEST_ASSERT_EQUAL(n, fread(tx.body.firmware_chunk.data.bytes, 1, n, artifact));
            tx.body.firmware_chunk.crc32 = crc32_update(0, tx.body.firmware_chunk.data.bytes, n);
            send();
            await(sbb_Frame_ack_tag, 1000000);
            TEST_ASSERT_EQUAL(index + 1, next_index);
            offset += n;
            step(); /* Device time progresses during the transfer. */
        }
    }
}

static void boot(uint8_t wantedSlot, uint8_t wantedTrial)
{
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_info(&slot, &trial, &failed));
    TEST_ASSERT_EQUAL(wantedSlot, slot);
    TEST_ASSERT_EQUAL(wantedTrial, trial);
    TEST_ASSERT_FALSE(failed);
}

void setUp(void)
{
    test_reset_all();
    rewind(artifact);
    input_len = serial = wanted = seen = body = 0;
    memset(power, 0, sizeof power);
    power[4] = 0x0a;
    power[5] = 0x50;
    power[8] = 6;
    power[9] = 0x40;
    TEST_ASSERT_EQUAL(ERR_OK, simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, power, sizeof power));
    TEST_ASSERT_EQUAL(ERR_OK, simAddBackboneExpanders());
    firmware_start();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();
    await(sbb_Frame_info_tag, 1000000);
}

void tearDown(void)
{
    simReset();
}

static void test_sdk_binary_upload_full_readback_and_selected_trial(void)
{
    ready();
    chunks(artifactChunks);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_firmware_end_tag;
    send();
    await(sbb_Frame_result_tag, 2000000);
    TEST_ASSERT_EQUAL(ERR_OK, error);
    boot(0, 0);
    TEST_ASSERT_FALSE(simRestartRequested());
    Sha256 sha;
    sha256_init(&sha);
    uint8_t bytes[512];
    uint8_t stored_digest[32];

    for (uint32_t at = 0; at < artifactSize;)
    {
        uint32_t n = artifactSize - at;
        if (n > sizeof bytes)
        {
            n = sizeof bytes;
        }
        TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_FW_1, at, bytes, n));
        sha256_update(&sha, bytes, n);
        at += n;
    }
    sha256_final(&sha, stored_digest);
    TEST_ASSERT_EQUAL_MEMORY(artifactDigest, stored_digest, 32);
    printf("ARTIFACT_TRANSFER_OK bytes=%lu chunks=%lu requests=%lu readback_sha256=",
           (unsigned long)artifactSize,
           (unsigned long)artifactChunks,
           (unsigned long)serial);

    for (unsigned i = 0; i < 32; ++i)
    {
        printf("%02x", stored_digest[i]);
    }
    puts(" physical_boot=not_tested");
    uint64_t deadline = hal_time_us() + 200000;

    while (!simRestartRequested() && hal_time_us() < deadline)
    {
        step();
    }
    TEST_ASSERT_TRUE(simRestartRequested());
    simRestart();
    boot(1, 1);
}

static void test_sdk_binary_wrong_hardware_does_not_erase_or_select(void)
{
    uint8_t marker[8] = {0};
    uint8_t stored[8];
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_FW_1, 0, marker, sizeof marker));
    begin("different");
    TEST_ASSERT_EQUAL(FW_HARDWARE_MISMATCH, error);
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_FW_1, 0, stored, sizeof stored));
    TEST_ASSERT_EQUAL_MEMORY(marker, stored, sizeof marker);
    TEST_ASSERT_FALSE(firmware_update_active());
    TEST_ASSERT_FALSE(simRestartRequested());
    boot(0, 0);
}

static void test_sdk_binary_disconnect_halfway_keeps_original_boot(void)
{
    ready();
    chunks((artifactChunks + 1) / 2);
    simUsbConnect(0);
    drive(100000);
    TEST_ASSERT_FALSE(firmware_update_active());
    TEST_ASSERT_FALSE(simRestartRequested());
    boot(0, 0);
    BoardMode mode;
    TEST_ASSERT_EQUAL(ERR_OK, mode_manager_current(&mode));
    TEST_ASSERT_EQUAL(BOARD_MODE_IDLE, mode);
    simRestart();
    boot(0, 0);
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        fprintf(stderr,
                "Usage: %s <compiled ESP32-S3 .bin>; simulation only, no physical boot\n",
                argv[0]);
        return 2;
    }
    artifact = fopen(argv[1], "rb");
    if (!artifact)
    {
        perror(argv[1]);
        return 2;
    }
    if (fseek(artifact, 0, SEEK_END))
    {
        fclose(artifact);
        return 2;
    }
    long size = ftell(artifact);
    if (size < 24 || size > 1536L * 1024)
    {
        fclose(artifact);
        return 2;
    }
    artifactSize = (uint32_t)size;
    artifactChunks = (artifactSize + 511) / 512;
    rewind(artifact);
    Sha256 sha;
    sha256_init(&sha);
    uint8_t bytes[512];

    for (uint32_t at = 0; at < artifactSize;)
    {
        uint32_t n = artifactSize - at;
        if (n > sizeof bytes)
        {
            n = sizeof bytes;
        }
        if (fread(bytes, 1, n, artifact) != n)
        {
            fclose(artifact);
            return 2;
        }
        if (!at && (bytes[0] != 0xe9 || bytes[12] != 9 || bytes[13] != 0))
        {
            fprintf(
                stderr,
                "Expected ESP32-S3 image header; validate independently with esptool image_info.\n");
            fclose(artifact);
            return 2;
        }
        sha256_update(&sha, bytes, n);
        at += n;
    }
    sha256_final(&sha, artifactDigest);
    UNITY_BEGIN();
    RUN_TEST(test_sdk_binary_upload_full_readback_and_selected_trial);
    RUN_TEST(test_sdk_binary_wrong_hardware_does_not_erase_or_select);
    RUN_TEST(test_sdk_binary_disconnect_halfway_keeps_original_boot);
    int result = UNITY_END();
    fclose(artifact);
    return result;
}
