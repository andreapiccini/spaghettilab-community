/** FW-01 inactive-slot writer tests. Flow/lifecycle integration follows. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "firmware_update.h"
#include "firmware_writer.h"
#include "error_codes.h"
#include "sim_control.h"
static FirmwareWriter writer;
static uint8_t image[10240];
static uint8_t digest[32];

void setUp(void)
{
    test_reset_all();
    firmware_writer_cancel(&writer);

    for (unsigned i = 0; i < sizeof image; i++)
    {
        image[i] = (uint8_t)(i * 37u + 19u);
    }
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, image, sizeof image);
    sha256_final(&sha, digest);
}

void tearDown(void)
{
}

static void bootUnchanged(void)
{
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_info(&slot, &trial, &failed));
    TEST_ASSERT_EQUAL(0, slot);
    TEST_ASSERT_EQUAL(0, trial);
}

static void prepare(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_prepare(&writer, sizeof image, digest));
    TEST_ASSERT_EQUAL(1, writer.slot);
    TEST_ASSERT_EQUAL(FW_WRITER_PREPARED, writer.state);
}

static ErrorCode erase_all(void)
{
    ErrorCode error;
    unsigned calls = 0;

    do
    {
        error = firmware_writer_erase(&writer);
        TEST_ASSERT_LESS_OR_EQUAL_UINT32(384, ++calls);
    } while (error == HAL_BUSY);
    return error;
}

static ErrorCode verifyAll(void)
{
    ErrorCode error;
    unsigned calls = 0;

    do
    {
        error = firmware_writer_end(&writer);
        TEST_ASSERT_LESS_OR_EQUAL_UINT32(384, ++calls);
    } while (error == HAL_BUSY);
    return error;
}

static void upload(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, erase_all());
    {
        uint32_t offset = 0;
        uint32_t index = 0;

        for (; offset < sizeof image; offset += 512, index++)
        {
            TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_chunk(&writer, index, image + offset, 512));
        }
    }
}

static void test_init(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, firmware_update_init());
}

static void test_valid_image_and_active_slot_preserved(void)
{
    uint8_t marker[8] = {0};
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_FW_0, 0, marker, sizeof marker));
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_FW_1, 0, marker, sizeof marker));
    prepare();
    uint8_t readback[8];
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_FW_1, 0, readback, sizeof readback));
    TEST_ASSERT_EQUAL_MEMORY(marker, readback, sizeof marker); /* prepare never erases */
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, firmware_writer_chunk(&writer, 0, image, 512));
    upload();
    TEST_ASSERT_EQUAL(ERR_OK, verifyAll());
    TEST_ASSERT_EQUAL(FW_WRITER_VERIFIED, writer.state);
    bootUnchanged();
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_FW_0, 0, readback, sizeof readback));
    TEST_ASSERT_EQUAL_MEMORY(marker, readback, sizeof marker);
    uint8_t all[sizeof image];
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_FW_1, 0, all, sizeof all));
    TEST_ASSERT_EQUAL_MEMORY(image, all, sizeof image);
}

static void test_bad_hash_discarded(void)
{
    digest[0] ^= 1;
    prepare();
    upload();
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, verifyAll());
    TEST_ASSERT_EQUAL(FW_WRITER_EMPTY, writer.state);
    bootUnchanged();
}

static void test_incomplete_discarded(void)
{
    prepare();
    TEST_ASSERT_EQUAL(ERR_OK, erase_all());
    TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_chunk(&writer, 0, image, 512));
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, verifyAll());
    bootUnchanged();
}

static void test_bounds_and_order(void)
{
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, firmware_writer_prepare(&writer, 0, digest));
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,
                      firmware_writer_prepare(&writer, FIRMWARE_SLOT_BYTES + 1, digest));
    prepare();
    TEST_ASSERT_EQUAL(ERR_OK, erase_all());
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, firmware_writer_chunk(&writer, 1, image, 512));
    TEST_ASSERT_EQUAL(FW_WRITER_EMPTY, writer.state);
    bootUnchanged();
}

static void test_trial_rollback_slot_protected(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_slot(1, 1));
    simRestart();
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED,
                      firmware_writer_prepare(&writer, sizeof image, digest));
    TEST_ASSERT_EQUAL(FW_WRITER_EMPTY, writer.state);
}

static void test_flash_corruption_detected(void)
{
    prepare();
    upload();
    uint8_t zero = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_FW_1, 0, &zero, 1));
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, verifyAll());
    bootUnchanged();
}

static void test_cancel_and_opposite_slot(void)
{
    prepare();
    TEST_ASSERT_EQUAL(ERR_OK, erase_all());
    TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_chunk(&writer, 0, image, 512));
    firmware_writer_cancel(&writer);
    bootUnchanged();
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, firmware_writer_end(&writer));
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_slot(1, 1));
    simRestart();
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_confirm());
    TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_prepare(&writer, sizeof image, digest));
    TEST_ASSERT_EQUAL(0, writer.slot);
    TEST_ASSERT_EQUAL(PARTITION_FW_0, writer.partition);
}

static void test_storage_failures_do_not_select_candidate(void)
{
    prepare();
    simStorageFailNext(0, 1, 0);
    TEST_ASSERT_EQUAL(HAL_IO, firmware_writer_erase(&writer));
    TEST_ASSERT_EQUAL(FW_WRITER_EMPTY, writer.state);
    bootUnchanged();
    prepare();
    TEST_ASSERT_EQUAL(ERR_OK, erase_all());
    simStorageFailNext(1, 0, 0);
    TEST_ASSERT_EQUAL(HAL_IO, firmware_writer_chunk(&writer, 0, image, 512));
    TEST_ASSERT_EQUAL(FW_WRITER_EMPTY, writer.state);
    bootUnchanged();
}

static void test_chunk_limits_and_short_final_chunk(void)
{
    prepare();
    TEST_ASSERT_EQUAL(ERR_OK, erase_all());
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, firmware_writer_chunk(&writer, 0, image, 513));
    prepare();
    TEST_ASSERT_EQUAL(ERR_OK, erase_all());
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, firmware_writer_chunk(&writer, 0, image, 0));
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, image, 513);
    sha256_final(&sha, digest);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_prepare(&writer, 513, digest));
    TEST_ASSERT_EQUAL(ERR_OK, erase_all());
    TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_chunk(&writer, 0, image, 512));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_chunk(&writer, 1, image + 512, 1));
    TEST_ASSERT_EQUAL(ERR_OK, verifyAll());
    bootUnchanged();
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_init);
    RUN_TEST(test_valid_image_and_active_slot_preserved);
    RUN_TEST(test_bad_hash_discarded);
    RUN_TEST(test_incomplete_discarded);
    RUN_TEST(test_bounds_and_order);
    RUN_TEST(test_trial_rollback_slot_protected);
    RUN_TEST(test_flash_corruption_detected);
    RUN_TEST(test_cancel_and_opposite_slot);
    RUN_TEST(test_storage_failures_do_not_select_candidate);
    RUN_TEST(test_chunk_limits_and_short_final_chunk);
    return UNITY_END();
}
