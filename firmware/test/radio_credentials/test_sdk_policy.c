/** Compile the ACTUAL ESP secret implementation against a narrow SDK boundary.
 * Proves guard/initialization/erase policy, not hardware AES or eFuse behavior. */
#include <string.h>
#include "unity.h"
#include "fake_sdk.h"
#include "hal_radio.h"
#include "hmac_sha256.h"
#include "error_codes.h"
static uint8_t present = 1;
static uint8_t readProtected = 1;
static uint8_t write_protected = 1;
static uint8_t purposeProtected = 1;
static int purpose = ESP_EFUSE_KEY_PURPOSE_HMAC_UP;
static int failHmac;
static int failInit;
static int failOpen;
static int failRead;
static int failCommit;
static int failErase;
static unsigned hmacCalls;
static unsigned initCalls;
static unsigned eraseCalls;
static unsigned deinitCalls;
static unsigned stored;
static unsigned stored_size;
static uint8_t key[32];
static uint8_t value[40];
static uint8_t output[32];
static nvs_sec_cfg_t seen;

static void label(const char *s)
{
    TEST_ASSERT_EQUAL_STRING("radio_sec", s);
}

const esp_partition_t *esp_partition_find_first(int type, int subtype, const char *s)
{
    static esp_partition_t p = {24576};
    label(s);
    TEST_ASSERT_EQUAL(1, type);
    TEST_ASSERT_EQUAL(2, subtype);
    if (present)
    {
        return &p;
    }
    else
    {
        return NULL;
    }
}

int esp_efuse_get_key_purpose(esp_efuse_block_t b)
{
    TEST_ASSERT_EQUAL(EFUSE_BLK_KEY0 + 3, b);
    return purpose;
}

bool esp_efuse_get_key_dis_read(esp_efuse_block_t b)
{
    TEST_ASSERT_EQUAL(EFUSE_BLK_KEY0 + 3, b);
    return readProtected;
}

bool esp_efuse_get_key_dis_write(esp_efuse_block_t b)
{
    TEST_ASSERT_EQUAL(EFUSE_BLK_KEY0 + 3, b);
    return write_protected;
}

bool esp_efuse_get_keypurpose_dis_write(esp_efuse_block_t b)
{
    TEST_ASSERT_EQUAL(EFUSE_BLK_KEY0 + 3, b);
    return purposeProtected;
}

esp_err_t esp_hmac_calculate(hmac_key_id_t k, const void *m, size_t n, uint8_t out[32])
{
    TEST_ASSERT_EQUAL(3, k);
    hmacCalls++;
    if (failHmac)
    {
        return ESP_FAIL;
    }
    HmacSha256 h;
    uint8_t root[32];
    memset(root, 0x47, 32);
    hmac_sha256_init(&h, root, 32);
    hmac_sha256_update(&h, m, (uint32_t)n);
    hmac_sha256_final(&h, out);
    return ESP_OK;
}

esp_err_t nvs_flash_secure_init_partition(const char *s, nvs_sec_cfg_t *cfg)
{
    label(s);
    TEST_ASSERT_NOT_NULL(cfg);
    seen = *cfg;
    initCalls++;
    if (failInit)
    {
        return ESP_FAIL;
    }
    else
    {
        return ESP_OK;
    }
}

esp_err_t nvs_flash_deinit_partition(const char *s)
{
    label(s);
    deinitCalls++;
    return ESP_OK;
}

esp_err_t nvs_flash_erase_partition(const char *s)
{
    label(s);
    eraseCalls++;
    if (failErase)
    {
        return ESP_FAIL;
    }
    stored = 0;
    memset(value, 0, sizeof value);
    return ESP_OK;
}

esp_err_t nvs_open_from_partition(const char *s, const char *ns, int mode, nvs_handle_t *h)
{
    label(s);
    TEST_ASSERT_EQUAL_STRING("sbb", ns);
    TEST_ASSERT_EQUAL(NVS_READWRITE, mode);
    *h = 77;
    if (failOpen)
    {
        return ESP_FAIL;
    }
    else
    {
        return ESP_OK;
    }
}

void nvs_close(nvs_handle_t h)
{
    TEST_ASSERT_EQUAL(77, h);
}

esp_err_t nvs_get_blob(nvs_handle_t h, const char *s, void *out, size_t *n)
{
    TEST_ASSERT_EQUAL(77, h);
    TEST_ASSERT_EQUAL_STRING("k0070", s);
    if (!stored)
    {
        return ESP_ERR_NVS_NOT_FOUND;
    }
    if (failRead)
    {
        memset(out, 0xa7, *n);
        return ESP_FAIL;
    }
    if (*n < stored_size)
    {
        return ESP_ERR_NVS_INVALID_LENGTH;
    }
    memcpy(out, value, stored_size);
    *n = stored_size;
    return ESP_OK;
}

esp_err_t nvs_set_blob(nvs_handle_t h, const char *s, const void *data, size_t n)
{
    TEST_ASSERT_EQUAL(77, h);
    TEST_ASSERT_EQUAL_STRING("k0070", s);
    TEST_ASSERT_EQUAL(32, n);
    memcpy(value, data, n);
    stored = 1;
    stored_size = (unsigned)n;
    return ESP_OK;
}

esp_err_t nvs_commit(nvs_handle_t h)
{
    TEST_ASSERT_EQUAL(77, h);
    if (failCommit)
    {
        return ESP_FAIL;
    }
    else
    {
        return ESP_OK;
    }
}

void setUp(void)
{
    present = 1;
    failErase = 0;
    (void)hal_radio_secret_erase();
    readProtected = write_protected = purposeProtected = 1;
    purpose = ESP_EFUSE_KEY_PURPOSE_HMAC_UP;
    failHmac = failInit = failOpen = failRead = failCommit = failErase = 0;
    hmacCalls = initCalls = eraseCalls = deinitCalls = 0;
    stored = 0;
    stored_size = 32;
    memset(&seen, 0, sizeof seen);
    memset(output, 0xcc, sizeof output);

    for (unsigned i = 0; i < 32; i++)
    {
        key[i] = (uint8_t)i;
    }
}

void tearDown(void)
{
}

static void cleared(void)
{
    for (unsigned i = 0; i < 32; i++)
    {
        TEST_ASSERT_EQUAL_UINT8(0, output[i]);
    }
}

static void test_each_root_guard_precedes_hmac_or_flash(void)
{
    present = 0;
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_radio_secret_get(output));
    cleared();
    present = 1;
    purpose = 0;
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_radio_secret_set(key));
    purpose = ESP_EFUSE_KEY_PURPOSE_HMAC_UP;
    readProtected = 0;
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_radio_secret_get(output));
    cleared();
    readProtected = 1;
    write_protected = 0;
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_radio_secret_set(key));
    write_protected = 1;
    purposeProtected = 0;
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_radio_secret_set(key));
    TEST_ASSERT_EQUAL(0, hmacCalls);
    TEST_ASSERT_EQUAL(0, initCalls);
    TEST_ASSERT_EQUAL(0, eraseCalls);
}

static void test_derived_keys_and_secure_partition_only(void)
{
    /* Independent Python hmac fixture: root=32bytes0x47, exact ASCII domains. */
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_set(key));
    TEST_ASSERT_EQUAL(2, hmacCalls);
    TEST_ASSERT_EQUAL(1, initCalls);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_get(output));
    TEST_ASSERT_EQUAL_MEMORY(key, output, 32);
    TEST_ASSERT_EQUAL(2, hmacCalls);
    TEST_ASSERT_EQUAL(0, eraseCalls);
    const uint8_t enc[32] = {
        0xee, 0x79, 0xff, 0x0a, 0x0b, 0xee, 0xc0, 0x60, 0x10, 0xa6, 0x0e,
        0xe0, 0xbc, 0x39, 0x89, 0x05, 0x50, 0x14, 0x97, 0x2c, 0xac, 0x10,
        0x92, 0x6c, 0xd8, 0x3a, 0x29, 0x4d, 0x35, 0xac, 0x8c, 0xeb,
    };
    const uint8_t tweak[32] = {
        0x42, 0x50, 0xcb, 0x44, 0x86, 0x2d, 0x0a, 0xd1, 0xbb, 0x2f, 0xb8,
        0x8b, 0xb4, 0xd0, 0x1a, 0xa3, 0x01, 0x20, 0xc0, 0xaf, 0xb2, 0x27,
        0x72, 0x38, 0x83, 0x1b, 0x0e, 0x50, 0x19, 0x80, 0x47, 0x58,
    };
    TEST_ASSERT_EQUAL_MEMORY(enc, seen.eky, 32);
    TEST_ASSERT_EQUAL_MEMORY(tweak, seen.tky, 32);
}

static void test_sdk_failures_never_erase_and_reads_wipe(void)
{
    failHmac = 1;
    TEST_ASSERT_EQUAL(HAL_IO, hal_radio_secret_get(output));
    cleared();
    TEST_ASSERT_EQUAL(0, initCalls);
    failHmac = 0;
    failInit = 1;
    TEST_ASSERT_EQUAL(HAL_IO, hal_radio_secret_get(output));
    cleared();
    failInit = 0;
    failOpen = 1;
    TEST_ASSERT_EQUAL(HAL_IO, hal_radio_secret_set(key));
    TEST_ASSERT_EQUAL(1, deinitCalls);
    failOpen = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_set(key));
    failRead = 1;
    TEST_ASSERT_EQUAL(HAL_IO, hal_radio_secret_get(output));
    cleared();
    failRead = 0;
    stored_size = 31;
    TEST_ASSERT_EQUAL(HAL_IO, hal_radio_secret_get(output));
    cleared();
    stored_size = 40;
    TEST_ASSERT_EQUAL(HAL_IO, hal_radio_secret_get(output));
    cleared();
    TEST_ASSERT_EQUAL(0, eraseCalls);
}

static void test_revoke_needs_no_root_and_reports_failure(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_set(key));
    readProtected = 0;
    purpose = 0;
    failErase = 1;
    TEST_ASSERT_EQUAL(HAL_IO, hal_radio_secret_erase());
    failErase = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_erase());
    TEST_ASSERT_EQUAL(0, stored);
    unsigned n = eraseCalls;
    present = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_erase());
    TEST_ASSERT_EQUAL(n, eraseCalls);
}

static void test_missing_and_commit_failure(void)
{
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(output));
    cleared();
    failCommit = 1;
    TEST_ASSERT_EQUAL(HAL_IO, hal_radio_secret_set(key));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_get(output));
    TEST_ASSERT_EQUAL_MEMORY(key, output, 32);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_erase());
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(output));
    cleared();
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_each_root_guard_precedes_hmac_or_flash);
    RUN_TEST(test_derived_keys_and_secure_partition_only);
    RUN_TEST(test_sdk_failures_never_erase_and_reads_wipe);
    RUN_TEST(test_revoke_needs_no_root_and_reports_failure);
    RUN_TEST(test_missing_and_commit_failure);
    return UNITY_END();
}
