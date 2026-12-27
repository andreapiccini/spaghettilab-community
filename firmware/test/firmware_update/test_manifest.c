/** FW-03/04 canonical standard-Cyphal filename and bounded flash reads. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "firmware_manifest.h"
#include "firmware_writer.h"
#include "error_codes.h"
static FirmwareManifest m;
static char path[FW_IMAGE_PATH_MAX + 1];
static uint16_t path_length;

void setUp(void)
{
    test_reset_all();
    memset(&m, 0, sizeof m);
    m.size = 10240;
    strcpy(m.hardware, "backbone");
    strcpy(m.version, "1.2.3");

    for (unsigned i = 0; i < 32; i++)
    {
        m.sha256[i] = (uint8_t)i;
    }
    memset(path, 0xcc, sizeof path);
    path_length = 0;
}

void tearDown(void)
{
}

static void build(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, firmware_manifest_path(&m, path, sizeof path, &path_length));
}

static void test_golden_path_matches_stable_wire_contract(void)
{
    build();
    TEST_ASSERT_EQUAL_STRING(
        "sbb-fw1/backbone/312e322e33/002800/000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f.bin",
        path);
    TEST_ASSERT_EQUAL(strlen(path), path_length);
    FirmwareManifest result;
    TEST_ASSERT_EQUAL(ERR_OK, firmware_manifest_parse((uint8_t *)path, path_length, &result));
    TEST_ASSERT_EQUAL_MEMORY(&m, &result, sizeof m);
}

static void test_maximum_path_and_empty_version_roundtrip(void)
{
    m.size = FIRMWARE_SLOT_BYTES;
    memset(m.hardware, 'a', 23);
    m.hardware[23] = 0;
    memset(m.version, 'v', 15);
    m.version[15] = 0;
    build();
    TEST_ASSERT_EQUAL(FW_IMAGE_PATH_MAX, path_length);
    FirmwareManifest result;
    TEST_ASSERT_EQUAL(ERR_OK, firmware_manifest_parse((uint8_t *)path, path_length, &result));
    TEST_ASSERT_EQUAL_MEMORY(&m, &result, sizeof m);
    memset(m.version, 0, sizeof m.version);
    build();
    TEST_ASSERT_NOT_NULL(strstr(path, "/-/"));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_manifest_parse((uint8_t *)path, path_length, &result));
    TEST_ASSERT_EQUAL_MEMORY(&m, &result, sizeof m);
}

static void test_version_bytes_are_hex_not_path_syntax(void)
{
    strcpy(m.version, "v/1\xc3\xa8");
    build();
    TEST_ASSERT_NOT_NULL(strstr(path, "/762f31c3a8/"));
    FirmwareManifest result;
    TEST_ASSERT_EQUAL(ERR_OK, firmware_manifest_parse((uint8_t *)path, path_length, &result));
    TEST_ASSERT_EQUAL_STRING(m.version, result.version);
}

static void test_invalid_manifest_never_overwrites_output(void)
{
    char before[sizeof path];
    memcpy(before, path, sizeof path);
    m.size = 0;
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,
                      firmware_manifest_path(&m, path, sizeof path, &path_length));
    m.size = FIRMWARE_SLOT_BYTES + 1;
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,
                      firmware_manifest_path(&m, path, sizeof path, &path_length));
    m.size = 1;
    strcpy(m.hardware, "wrong/board");
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,
                      firmware_manifest_path(&m, path, sizeof path, &path_length));
    memset(m.hardware, 'a', sizeof m.hardware);
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,
                      firmware_manifest_path(&m, path, sizeof path, &path_length));
    strcpy(m.hardware, "backbone");
    memset(m.version, 'x', sizeof m.version);
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,
                      firmware_manifest_path(&m, path, sizeof path, &path_length));
    TEST_ASSERT_EQUAL_MEMORY(before, path, sizeof path);
    TEST_ASSERT_EQUAL(0, path_length);
}

static void test_small_output_capacity_and_every_truncation_are_rejected(void)
{
    build();
    char small[sizeof path];
    memset(small, 0x55, sizeof small);
    uint16_t size = 77;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, firmware_manifest_path(&m, small, path_length, &size));
    TEST_ASSERT_EQUAL(77, size);

    for (unsigned i = 0; i < sizeof small; i++)
    {
        TEST_ASSERT_EQUAL(0x55, (uint8_t)small[i]);
    }
    FirmwareManifest result;
    FirmwareManifest before;
    memset(&before, 0xa5, sizeof before);
    result = before;

    for (uint16_t n = 0; n < path_length; n++)
    {
        TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, firmware_manifest_parse((uint8_t *)path, n, &result));
        TEST_ASSERT_EQUAL_MEMORY(&before, &result, sizeof result);
    }
}

static void test_noncanonical_names_and_embedded_nul_version_rejected(void)
{
    build();
    FirmwareManifest result;
    char copy[sizeof path];
    memcpy(copy, path, sizeof copy);
    copy[0] = 'x';
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,
                      firmware_manifest_parse((uint8_t *)copy, path_length, &result));
    memcpy(copy, path, sizeof copy);
    copy[8] = 'B';
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,
                      firmware_manifest_parse((uint8_t *)copy, path_length, &result));
    char *version = strchr(path + 8, '/') + 1;
    unsigned offset = (unsigned)(version - path);
    memcpy(copy, path, sizeof copy);
    copy[offset] = '0';
    copy[offset + 1] = '0';
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,
                      firmware_manifest_parse((uint8_t *)copy, path_length, &result));
    memcpy(copy, path, sizeof copy);
    char *size = strchr(copy + offset, '/') + 1;
    memcpy(size, "000000", 6);
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,
                      firmware_manifest_parse((uint8_t *)copy, path_length, &result));
    memcpy(copy, path, sizeof copy);
    char *hash = strrchr(copy, '/') + 1;
    hash[20] = 'A';
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,
                      firmware_manifest_parse((uint8_t *)copy, path_length, &result));
    memcpy(copy, path, sizeof copy);
    copy[path_length - 1] = 'x';
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,
                      firmware_manifest_parse((uint8_t *)copy, path_length, &result));
}

static void test_file_reads_exact_image_with_bounded_blocks_and_eof(void)
{
    uint8_t image[10240];

    for (unsigned i = 0; i < sizeof image; i++)
    {
        image[i] = (uint8_t)(i * 13 + 31);
    }
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_FW_1, 0, image, sizeof image));
    build();
    uint8_t guard[FW_IMAGE_READ_BYTES + 2];
    uint16_t length;
    memset(guard, 0xa5, sizeof guard);

    for (uint32_t offset = 0; offset < sizeof image; offset += FW_IMAGE_READ_BYTES)
    {
        TEST_ASSERT_EQUAL(
            ERR_OK,
            firmware_manifest_read(
                &m, PARTITION_FW_1, (uint8_t *)path, path_length, offset, guard + 1, &length));
        TEST_ASSERT_EQUAL(FW_IMAGE_READ_BYTES, length);
        TEST_ASSERT_EQUAL_MEMORY(image + offset, guard + 1, length);
        TEST_ASSERT_EQUAL(0xa5, guard[0]);
        TEST_ASSERT_EQUAL(0xa5, guard[sizeof guard - 1]);
    }
    TEST_ASSERT_EQUAL(
        ERR_OK,
        firmware_manifest_read(
            &m, PARTITION_FW_1, (uint8_t *)path, path_length, sizeof image, guard + 1, &length));
    TEST_ASSERT_EQUAL(0, length);
    TEST_ASSERT_EQUAL(ERR_OK,
                      firmware_manifest_read(&m,
                                             PARTITION_FW_1,
                                             (uint8_t *)path,
                                             path_length,
                                             sizeof image - 1,
                                             guard + 1,
                                             &length));
    TEST_ASSERT_EQUAL(1, length);
    TEST_ASSERT_EQUAL(image[sizeof image - 1], guard[1]);
}

static void test_file_name_partition_and_offset_fences(void)
{
    build();
    uint8_t bytes[FW_IMAGE_READ_BYTES];
    uint16_t length = 88;
    TEST_ASSERT_EQUAL(
        FW_INVALID_IMAGE,
        firmware_manifest_read(
            &m, PARTITION_FW_1, (uint8_t *)path, path_length, m.size + 1, bytes, &length));
    TEST_ASSERT_EQUAL(0, length);
    TEST_ASSERT_EQUAL(
        FW_INVALID_IMAGE,
        firmware_manifest_read(
            &m, PARTITION_FW_1, (uint8_t *)path, path_length, UINT64_MAX, bytes, &length));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      firmware_manifest_read(
                          &m, PARTITION_TOPOLOGY, (uint8_t *)path, path_length, 0, bytes, &length));
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,
                      firmware_manifest_read(
                          &m, PARTITION_FW_1, (uint8_t *)path, path_length - 1, 0, bytes, &length));
    path[path_length - 5] ^= 1;
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE,
                      firmware_manifest_read(
                          &m, PARTITION_FW_1, (uint8_t *)path, path_length, 0, bytes, &length));
    TEST_ASSERT_EQUAL(0, length);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_golden_path_matches_stable_wire_contract);
    RUN_TEST(test_maximum_path_and_empty_version_roundtrip);
    RUN_TEST(test_version_bytes_are_hex_not_path_syntax);
    RUN_TEST(test_invalid_manifest_never_overwrites_output);
    RUN_TEST(test_small_output_capacity_and_every_truncation_are_rejected);
    RUN_TEST(test_noncanonical_names_and_embedded_nul_version_rejected);
    RUN_TEST(test_file_reads_exact_image_with_bounded_blocks_and_eof);
    RUN_TEST(test_file_name_partition_and_offset_fences);
    return UNITY_END();
}
