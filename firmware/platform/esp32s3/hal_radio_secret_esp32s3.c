/** RAD-04: explicit encrypted radio-only NVS, no eFuse writes or default-NVS
 * initialization. Hardware provisioning is a separate physical factory step. */
#include <string.h>
#include "esp_efuse.h"
#include "esp_hmac.h"
#include "esp_partition.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "hal_radio.h"
#include "hmac_sha256.h"
#include "error_codes.h"
/* Dedicated factory root, not whichever HMAC block happens to exist. */
#define RADIO_HMAC_KEY_ID 3
static const char label[] = "radio_sec";
static nvs_handle_t handle;
static uint8_t ready;

static const esp_partition_t *partition(void)
{
    return esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_NVS, label);
}

static ErrorCode openSecure(void)
{
    if (ready)
    {
        return ERR_OK;
    }
    if (!partition())
    {
        return HAL_NOT_SUPPORTED;
    }
    esp_efuse_block_t block = (esp_efuse_block_t)(EFUSE_BLK_KEY0 + RADIO_HMAC_KEY_ID);
    if (esp_efuse_get_key_purpose(block) != ESP_EFUSE_KEY_PURPOSE_HMAC_UP ||
        !esp_efuse_get_key_dis_read(block) || !esp_efuse_get_key_dis_write(block) ||
        !esp_efuse_get_keypurpose_dis_write(block))
    {
        return HAL_NOT_SUPPORTED;
    }
    nvs_sec_cfg_t cfg = {0};
    const char enc[] = "SBB-RADIO-NVS-XTS-ENCRYPTION-v1";
    const char tweak[] = "SBB-RADIO-NVS-XTS-TWEAK-v1";
    esp_err_t err =
        esp_hmac_calculate((hmac_key_id_t)RADIO_HMAC_KEY_ID, enc, sizeof enc - 1, cfg.eky);
    if (err == ESP_OK)
    {
        err =
            esp_hmac_calculate((hmac_key_id_t)RADIO_HMAC_KEY_ID, tweak, sizeof tweak - 1, cfg.tky);
    }
    if (err == ESP_OK)
    {
        err = nvs_flash_secure_init_partition(label, &cfg);
    }
    crypto_wipe(&cfg, sizeof cfg);
    if (err != ESP_OK)
    {
        return HAL_IO;
    }
    err = nvs_open_from_partition(label, "sbb", NVS_READWRITE, &handle);
    if (err != ESP_OK)
    {
        (void)nvs_flash_deinit_partition(label);
        return HAL_IO;
    }
    ready = 1;
    return ERR_OK;
}

ErrorCode hal_radio_secret_get(uint8_t psk[32])
{
    if (!psk)
    {
        return HAL_INVALID_PARAM;
    }
    memset(psk, 0, 32);
    ErrorCode err = openSecure();
    if (err != ERR_OK)
    {
        return err;
    }
    size_t size = 32;
    esp_err_t e = nvs_get_blob(handle, "k0070", psk, &size);
    if (e != ESP_OK || size != 32)
    {
        crypto_wipe(psk, 32);
        if (e == ESP_ERR_NVS_NOT_FOUND)
        {
            return HAL_UNKNOWN_ID;
        }
        else
        {
            return HAL_IO;
        }
    }
    return ERR_OK;
}

ErrorCode hal_radio_secret_set(const uint8_t psk[32])
{
    if (!psk)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = openSecure();
    if (err != ERR_OK)
    {
        return err;
    }
    esp_err_t e = nvs_set_blob(handle, "k0070", psk, 32);
    if (e == ESP_OK)
    {
        e = nvs_commit(handle);
    }
    /* On any partial write/commit failure callers must not continue a pairing
     * with their candidate key. Revoke explicitly before enabling radio again. */
    if (e == ESP_OK)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}

ErrorCode hal_radio_secret_erase(void)
{
    if (ready)
    {
        nvs_close(handle);
        ready = 0;
        handle = 0;
    }
    if (!partition())
    {
        return ERR_OK;
    }
    /* Erasure needs no root or successful decryption. Never erase default nvs
     * to recover a missing/corrupt radio partition. */
    if (nvs_flash_erase_partition(label) == ESP_OK)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}
