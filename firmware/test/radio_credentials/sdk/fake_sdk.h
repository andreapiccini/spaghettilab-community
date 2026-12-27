#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL -1
#define ESP_ERR_NVS_NOT_FOUND 0x1102
#define ESP_ERR_NVS_INVALID_LENGTH 0x110c
#define ESP_PARTITION_TYPE_DATA 1
#define ESP_PARTITION_SUBTYPE_DATA_NVS 2
#define NVS_READWRITE 1
typedef int esp_efuse_block_t;
#define EFUSE_BLK_KEY0 4
#define ESP_EFUSE_KEY_PURPOSE_HMAC_UP 8
typedef int hmac_key_id_t;
typedef unsigned nvs_handle_t;

typedef struct
{
    uint8_t eky[32];
    uint8_t tky[32];
} nvs_sec_cfg_t;

typedef struct
{
    unsigned size;
} esp_partition_t;

const esp_partition_t *esp_partition_find_first(int type, int subtype, const char *label);
int esp_efuse_get_key_purpose(esp_efuse_block_t block);
bool esp_efuse_get_key_dis_read(esp_efuse_block_t block);
bool esp_efuse_get_key_dis_write(esp_efuse_block_t block);
bool esp_efuse_get_keypurpose_dis_write(esp_efuse_block_t block);
esp_err_t esp_hmac_calculate(hmac_key_id_t key, const void *message, size_t len, uint8_t out[32]);
esp_err_t nvs_flash_secure_init_partition(const char *label, nvs_sec_cfg_t *cfg);
esp_err_t nvs_flash_deinit_partition(const char *label);
esp_err_t nvs_flash_erase_partition(const char *label);
esp_err_t nvs_open_from_partition(const char *label, const char *ns, int mode,
                                  nvs_handle_t *handle);
void nvs_close(nvs_handle_t handle);
esp_err_t nvs_get_blob(nvs_handle_t handle, const char *key, void *out, size_t *size);
esp_err_t nvs_set_blob(nvs_handle_t handle, const char *key, const void *data, size_t size);
esp_err_t nvs_commit(nvs_handle_t handle);
/* No eFuse write, default-NVS init, plaintext init or key-generation APIs are
 * provided. Production code referencing one would fail this policy harness. */
