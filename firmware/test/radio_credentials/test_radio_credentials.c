#include <string.h>
#include "unity.h"
#include "hal_radio.h"
#include "hal_storage.h"
#include "sim_control.h"
#include "error_codes.h"
#include "radio_entropy.h"
static uint8_t key[32];
static uint8_t out[64];

void setUp(void)
{
    simReset();

    for (unsigned i = 0; i < 32; i++)
    {
        key[i] = (uint8_t)(i + 11);
    }
    memset(out, 0xcc, sizeof out);
}

void tearDown(void)
{
}

static void zero(unsigned n)
{
    for (unsigned i = 0; i < n; i++)
    {
        TEST_ASSERT_EQUAL_UINT8(0, out[i]);
    }
}

static void test_protected_store_separate_from_plain_kv_and_restart(void)
{
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(out));
    zero(32);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_set(key));
    uint16_t len = 0;
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_kv_get(0x70, out, sizeof out, &len));
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_kv_set(0x70, key, 32));
    simRestart();
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_get(out));
    TEST_ASSERT_EQUAL_MEMORY(key, out, 32);
    simReset();
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(out));
    zero(32);
}

static void test_missing_root_or_old_partition_fail_closed_and_erase_idempotent(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_set(key));
    simRadioSecureAvailable(1, 0);
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_radio_secret_get(out));
    zero(32);
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_radio_secret_set(key));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_erase());
    simRadioSecureAvailable(1, 1);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(out));
    simRadioSecureAvailable(0, 0);
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_radio_secret_get(out));
    zero(32);
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_radio_secret_set(key));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_erase());
}

static void test_factory_reset_revokes_radio_preserves_all_calibration(void)
{
    uint8_t value = 0xa7;

    for (unsigned key = 0x60; key <= 0x6f; key++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(key, &value, 1));
    }
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_set(key));
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(0x11, &value, 1));
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_reset_settings());
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(out));
    zero(32);
    uint16_t len = 0;

    for (unsigned key = 0x60; key <= 0x6f; key++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(key, out, sizeof out, &len));
        TEST_ASSERT_EQUAL(1, len);
        TEST_ASSERT_EQUAL(value, out[0]);
    }
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_kv_get(0x11, out, sizeof out, &len));
}

static void test_revoke_failure_and_later_settings_failure(void)
{
    uint8_t cal = 99;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(0x63, &cal, 1));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_set(key));
    simRadioSecretFailNext(0, 0, 1);
    TEST_ASSERT_EQUAL(HAL_IO, hal_kv_reset_settings());
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_get(out));
    TEST_ASSERT_EQUAL_MEMORY(key, out, 32);
    simStorageFailNext(0, 0, 1);
    TEST_ASSERT_EQUAL(HAL_IO, hal_kv_reset_settings());
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(out));
    zero(32);
    uint16_t len = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(0x63, out, sizeof out, &len));
    TEST_ASSERT_EQUAL(cal, out[0]);
}

static void test_faults_clear_output_and_unknown_commit_outcome(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_set(key));
    simRadioSecretFailNext(1, 0, 0);
    TEST_ASSERT_EQUAL(HAL_IO, hal_radio_secret_get(out));
    zero(32);
    simRadioSecretFailNext(0, 1, 0);
    key[0] ^= 1;
    TEST_ASSERT_EQUAL(HAL_IO, hal_radio_secret_set(key));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_get(out));
    TEST_ASSERT_NOT_EQUAL(key[0], out[0]);
    simRadioSecretFailNext(0, 2, 0);
    TEST_ASSERT_EQUAL(HAL_IO, hal_radio_secret_set(key));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_get(out));
    TEST_ASSERT_EQUAL_MEMORY(key, out, 32);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_erase());
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(out));
    zero(32);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_set(key));
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_erase_all());
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(out));
}

static void start(void)
{
    RadioConfig cfg = {.port = 3333};
    strcpy(cfg.ssid, "radio-test");
    strcpy(cfg.password, "temporary-test-code");
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_enable(1));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_connect(RADIO_WIFI, &cfg));
}

static void test_entropy_requires_active_rf_and_survives_restart_without_reuse(void)
{
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_radio_random(out, 32));
    zero(32);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_enable(1));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_radio_random(out, 32));
    zero(32);
    start();
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_random(out, 32));
    uint8_t previous[32];
    memcpy(previous, out, 32);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_random(out, 32));
    TEST_ASSERT_TRUE(memcmp(previous, out, 32));
    memcpy(previous, out, 32);
    simRestart();
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_radio_random(out, 32));
    zero(32);
    start();
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_random(out, 32));
    TEST_ASSERT_TRUE(memcmp(previous, out, 32));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_enable(0));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_radio_random(out, 32));
    zero(32);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_radio_random(NULL, 1));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_radio_random(out, 0));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_radio_random(out, 65));
}

static _Atomic uint32_t rf;
static _Atomic uint32_t wanted;
static unsigned entropyMode;
static unsigned entropyCalls;

static void readTestEntropy(uint8_t *bytes, uint16_t len, void *unused)
{
    (void)unused;
    entropyCalls++;
    memset(bytes, 0xa5, len);
    if (entropyMode == 1)
    {
        atomic_store(&rf, 0); /* RF stops during read */
    }
    if (entropyMode == 2)
    {
        atomic_store(&wanted, 0); /* logical disable */
    }
    if (entropyMode == 3)
    {
        atomic_store(&rf, 12);
        atomic_store(&wanted, 12);
    } /* stop/start new op */
}

static void test_actual_entropy_fence_discards_stop_and_restart_races(void)
{
    entropyCalls = 0;
    entropyMode = 0;
    atomic_store(&rf, 0);
    atomic_store(&wanted, 11);
    TEST_ASSERT_EQUAL(HAL_BUSY, radio_entropy_fill(&rf, &wanted, out, 64, readTestEntropy, NULL));
    zero(64);
    TEST_ASSERT_EQUAL(0, entropyCalls);

    for (entropyMode = 1; entropyMode <= 3; entropyMode++)
    {
        atomic_store(&rf, 11);
        atomic_store(&wanted, 11);
        TEST_ASSERT_EQUAL(HAL_BUSY,
                          radio_entropy_fill(&rf, &wanted, out, 64, readTestEntropy, NULL));
        zero(64);
    }
    entropyMode = 0;
    atomic_store(&rf, 12);
    atomic_store(&wanted, 12);
    TEST_ASSERT_EQUAL(ERR_OK, radio_entropy_fill(&rf, &wanted, out, 64, readTestEntropy, NULL));

    for (unsigned i = 0; i < 64; i++)
    {
        TEST_ASSERT_EQUAL_UINT8(0xa5, out[i]);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_actual_entropy_fence_discards_stop_and_restart_races);
    RUN_TEST(test_protected_store_separate_from_plain_kv_and_restart);
    RUN_TEST(test_missing_root_or_old_partition_fail_closed_and_erase_idempotent);
    RUN_TEST(test_factory_reset_revokes_radio_preserves_all_calibration);
    RUN_TEST(test_revoke_failure_and_later_settings_failure);
    RUN_TEST(test_faults_clear_output_and_unknown_commit_outcome);
    RUN_TEST(test_entropy_requires_active_rf_and_survives_restart_without_reuse);
    return UNITY_END();
}
