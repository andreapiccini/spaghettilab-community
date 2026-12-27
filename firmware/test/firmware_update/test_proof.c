/** FW-04 proof: actual flash/NVS and simulated slot reboot, no CAN mocks. */
#include <string.h>
#include "unity.h"
#include "firmware_proof.h"
#include "sim_control.h"
#include "crc32.h"
#include "error_codes.h"
static FirmwareWriter writer;
static FirmwareManifest image;
static FirmwareProof proof;
static uint8_t bytes[10240];
static uint8_t output[36];

void setUp(void)
{
    simReset();
    memset(&writer, 0, sizeof writer);
    memset(&image, 0, sizeof image);

    for (unsigned i = 0; i < sizeof bytes; i++)
    {
        bytes[i] = (uint8_t)(i * 13u + 9u);
    }
    image.size = sizeof bytes;
    strcpy(image.hardware, "backbone");
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, bytes, sizeof bytes);
    sha256_final(&sha, image.sha256);
    memset(output, 0xcc, sizeof output);
}

void tearDown(void)
{
}

static void candidate(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_prepare(&writer, image.size, image.sha256));
    ErrorCode err;

    do
    {
        err = firmware_writer_erase(&writer);
    } while (err == HAL_BUSY);
    TEST_ASSERT_EQUAL(ERR_OK, err);

    for (unsigned at = 0; at < sizeof bytes; at += 256)
    {
        TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_chunk(&writer, at / 256, bytes + at, 256));
    }

    do
    {
        err = firmware_writer_end(&writer);
    } while (err == HAL_BUSY);
    TEST_ASSERT_EQUAL(ERR_OK, err);
}

static void record(void)
{
    candidate();
    TEST_ASSERT_EQUAL(ERR_OK, firmwareProofSave(&writer));
}

static void boot(uint8_t confirm)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_slot(1, 1));
    simRestart();
    if (confirm)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_boot_confirm());
    }
}

static void test_absent_record_cannot_prove_even_matching_flash(void)
{
    candidate();
    boot(1);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_init(&proof));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_round(&proof, 1));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_query(&proof, &image, output));
}

static void test_selected_but_not_running_and_trial_do_not_prove(void)
{
    record();
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_init(&proof));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_round(&proof, 1));
    boot(0);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_init(&proof));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_round(&proof, 1));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_query(&proof, &image, output));
    TEST_ASSERT_EQUAL_HEX8(0xcc, output[0]);
}

static void test_full_readback_waits_for_health_and_is_bounded(void)
{
    record();
    boot(1);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_init(&proof));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_round(&proof, 0));
    TEST_ASSERT_EQUAL(0, proof.offset);
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_round(&proof, 1));
    TEST_ASSERT_EQUAL(4096, proof.offset);
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_query(&proof, &image, output));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_round(&proof, 1));
    TEST_ASSERT_EQUAL(8192, proof.offset);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_round(&proof, 1));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_query(&proof, &image, output));
    TEST_ASSERT_EQUAL_HEX8(0, output[0]);
    TEST_ASSERT_EQUAL_HEX8(40, output[1]);
    TEST_ASSERT_EQUAL_MEMORY(image.sha256, output + 4, 32);
    image.size--;
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_query(&proof, &image, output));
    image.size++;
    image.sha256[0] ^= 1;
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_query(&proof, &image, output));
}

static void test_rollback_cannot_prove_prefix_of_old_running_image(void)
{
    /* Old slot deliberately has the same bytes: hashing a prefix alone would lie. */
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_erase(PARTITION_FW_0, 0, 12288));
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_FW_0, 0, bytes, sizeof bytes));
    record();
    boot(0);
    simRestart();
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_init(&proof));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_round(&proof, 1));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_query(&proof, &image, output));
}

static void test_running_flash_corruption_fails_full_readback(void)
{
    record();
    boot(1);
    uint8_t zero = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_FW_1, 17, &zero, 1));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_init(&proof));
    ErrorCode err;

    do
    {
        err = firmware_proof_round(&proof, 1);
    } while (err == HAL_BUSY);
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, err);
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, firmware_proof_query(&proof, &image, output));
}

static void test_invalid_torn_and_reserved_records_cannot_prove(void)
{
    record();
    uint8_t stored[48];
    uint16_t size = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(FW_PROOF_KEY, stored, sizeof stored, &size));
    stored[12] ^= 1;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(FW_PROOF_KEY, stored, 48));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_init(&proof));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_round(&proof, 1));
    stored[12] ^= 1;
    stored[6] = 1;
    uint32_t crc = crc32_update(0, stored, 44);

    for (unsigned i = 0; i < 4; i++)
    {
        stored[44 + i] = (uint8_t)(crc >> (8 * i));
    }
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(FW_PROOF_KEY, stored, 48));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_init(&proof));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_round(&proof, 1));
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(FW_PROOF_KEY, stored, 13));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_init(&proof));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_round(&proof, 1));
    uint8_t oversized[64] = {0};
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(FW_PROOF_KEY, oversized, sizeof oversized));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_init(&proof));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_round(&proof, 1));
}

static void test_unverified_active_slot_and_nvs_failure_prevent_record(void)
{
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, firmwareProofSave(&writer));
    candidate();
    simStorageFailNext(0, 0, 1);
    TEST_ASSERT_NOT_EQUAL(ERR_OK, firmwareProofSave(&writer));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_init(&proof));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_round(&proof, 1));
    writer.slot = 0;
    writer.partition = PARTITION_FW_0;
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, firmwareProofSave(&writer));
}

/* Ending maintenance is not proof acceptance. A cached READY proof must
 * still be rejected by the unchanged fresh boot/slot query. */
static void test_terminal_work_signal_cannot_bypass_fresh_boot_query(void)
{
    record();
    boot(1);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_init(&proof));
    TEST_ASSERT_TRUE(firmware_proof_needs_round(&proof));
    ErrorCode err;

    do
    {
        err = firmware_proof_round(&proof, 1);
    } while (err == HAL_BUSY);
    TEST_ASSERT_EQUAL(ERR_OK, err);
    TEST_ASSERT_FALSE(firmware_proof_needs_round(&proof));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_proof_query(&proof, &image, output));
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_slot(0, 0));
    simRestart();
    memset(output, 0xcc, sizeof output);
    TEST_ASSERT_FALSE(firmware_proof_needs_round(&proof));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_query(&proof, &image, output));

    for (unsigned i = 0; i < sizeof output; i++)
    {
        TEST_ASSERT_EQUAL_HEX8(0xcc, output[i]);
    }
    /* The original explicit round contract also remains unchanged. */
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_proof_round(&proof, 1));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_terminal_work_signal_cannot_bypass_fresh_boot_query);
    RUN_TEST(test_absent_record_cannot_prove_even_matching_flash);
    RUN_TEST(test_selected_but_not_running_and_trial_do_not_prove);
    RUN_TEST(test_full_readback_waits_for_health_and_is_bounded);
    RUN_TEST(test_rollback_cannot_prove_prefix_of_old_running_image);
    RUN_TEST(test_running_flash_corruption_fails_full_readback);
    RUN_TEST(test_invalid_torn_and_reserved_records_cannot_prove);
    RUN_TEST(test_unverified_active_slot_and_nvs_failure_prevent_record);
    return UNITY_END();
}
