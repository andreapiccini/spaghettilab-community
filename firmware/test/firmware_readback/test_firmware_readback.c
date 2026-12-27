/** Actual writer; controlled mapping contract, real SIM flash/slot/CRC. */
#include <string.h>
#include "unity.h"
#include "hal_storage.h"
#include "sim_control.h"
#include "firmware_writer.h"
#include "error_codes.h"
static ErrorCode observe_map(PartitionId, const uint8_t **, uint32_t *);
#define hal_storage_map observe_map
#ifndef FIRMWARE_WRITER_SOURCE
#define FIRMWARE_WRITER_SOURCE "../../middleware/firmware_update/firmware_writer.c"
#endif
#include FIRMWARE_WRITER_SOURCE
#undef hal_storage_map
static FirmwareWriter writer;
static uint8_t image[12289];
static uint8_t view[12289];
static uint8_t digest[32];
static unsigned maps;
static unsigned failMode;
static uint32_t previousOffset;

static ErrorCode observe_map(PartitionId part, const uint8_t **bytes, uint32_t *size)
{
    TEST_ASSERT_EQUAL(PARTITION_FW_1, part);
    TEST_ASSERT_EQUAL(FW_WRITER_VERIFYING, writer.state);
    const uint8_t *actual;
    uint32_t n;
    ErrorCode err = hal_storage_map(part, &actual, &n);
    if (err)
    {
        return err;
    }
    ++maps;
    previousOffset = writer.verifyOffset;
    if (failMode == 1)
    {
        return HAL_IO;
    }
    memcpy(view, actual, sizeof view);
    if (failMode == 2)
    {
        *bytes = NULL;
    }
    else
    {
        *bytes = view;
    }
    if (failMode == 3)
    {
        *size = writer.size - 1;
    }
    else
    {
        *size = sizeof view;
    }
    return ERR_OK;
}

void setUp(void)
{
    simReset();
    firmware_writer_cancel(&writer);
    maps = failMode = previousOffset = 0;

    for (unsigned i = 0; i < sizeof image; i++)
    {
        image[i] = (uint8_t)(i * 13u + 5u);
    }
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, image, sizeof image);
    sha256_final(&sha, digest);
}

void tearDown(void)
{
}

static void bootOld(void)
{
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_info(&slot, &trial, &failed));
    TEST_ASSERT_EQUAL(0, slot);
    TEST_ASSERT_FALSE(trial);
}

static void upload(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_prepare(&writer, sizeof image, digest));
    ErrorCode err;

    do
    {
        err = firmware_writer_erase(&writer);
    } while (err == HAL_BUSY);
    TEST_ASSERT_EQUAL(ERR_OK, err);
    {
        unsigned offset = 0;
        unsigned index = 0;

        for (; offset < sizeof image; offset += 512, index++)
        {
            unsigned n = sizeof image - offset;
            if (n > 512)
            {
                n = 512;
            }
            TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_chunk(&writer, index, image + offset, n));
        }
    }
}

static void test_fresh_view_each_round_budget_and_final_tail(void)
{
    upload();

    for (unsigned i = 0; i < 3; i++)
    {
        TEST_ASSERT_EQUAL(HAL_BUSY, firmware_writer_end(&writer));
        TEST_ASSERT_EQUAL((i + 1) * 4096, writer.verifyOffset);
        TEST_ASSERT_EQUAL(i * 4096, previousOffset);
        memset(view, 0, sizeof view); /* expired view cannot be retained */
    }
    TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_end(&writer));
    TEST_ASSERT_EQUAL(4, maps);
    TEST_ASSERT_EQUAL(sizeof image, writer.verifyOffset);
    TEST_ASSERT_EQUAL(FW_WRITER_VERIFIED, writer.state);
    bootOld();
}

static void test_transport_sha_failure_precedes_mapping(void)
{
    digest[0] ^= 1;
    upload();
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, firmware_writer_end(&writer));
    TEST_ASSERT_EQUAL(0, maps);
    bootOld();
}

static void test_stored_corruption_after_first_round_detected(void)
{
    upload();
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_writer_end(&writer));
    uint8_t zero = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_FW_1, 8192, &zero, 1));
    ErrorCode err;

    do
    {
        err = firmware_writer_end(&writer);
    } while (err == HAL_BUSY);
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, err);
    TEST_ASSERT_EQUAL(FW_WRITER_EMPTY, writer.state);
    bootOld();
}

static void test_mapping_errors_null_and_short_view_fail_closed(void)
{
    for (unsigned mode = 1; mode <= 3; mode++)
    {
        upload();
        failMode = mode;
        TEST_ASSERT_EQUAL(HAL_IO, firmware_writer_end(&writer));
        TEST_ASSERT_EQUAL(FW_WRITER_EMPTY, writer.state);
        failMode = 0;
        bootOld();
    }
}

static void test_cancel_reupload_changed_image_gets_new_view(void)
{
    upload();
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_writer_end(&writer));
    firmware_writer_cancel(&writer);

    for (unsigned i = 0; i < sizeof image; i++)
    {
        image[i] ^= 0x5a;
    }
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, image, sizeof image);
    sha256_final(&sha, digest);
    upload();
    ErrorCode err;

    do
    {
        err = firmware_writer_end(&writer);
    } while (err == HAL_BUSY);
    TEST_ASSERT_EQUAL(ERR_OK, err);
    bootOld();
}

static void test_invalid_verification_offset_rejected_before_map(void)
{
    upload();
    writer.state = FW_WRITER_VERIFYING;
    writer.verifyOffset = writer.size + 1;
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, firmware_writer_end(&writer));
    TEST_ASSERT_EQUAL(0, maps);
    bootOld();
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_fresh_view_each_round_budget_and_final_tail);
    RUN_TEST(test_transport_sha_failure_precedes_mapping);
    RUN_TEST(test_stored_corruption_after_first_round_detected);
    RUN_TEST(test_mapping_errors_null_and_short_view_fail_closed);
    RUN_TEST(test_cancel_reupload_changed_image_gets_new_view);
    RUN_TEST(test_invalid_verification_offset_rejected_before_map);
    return UNITY_END();
}
