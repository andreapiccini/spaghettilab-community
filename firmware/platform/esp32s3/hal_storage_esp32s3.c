/**
 * @file hal_storage_esp32s3.c
 * @brief HAL "storage" on ESP32-S3: raw partitions, NVS key-value store,
 *        OTA boot slots and the retained RTC zone. Backlog: HAL-10.
 *
 * Partitions: partitions.csv. Flash bits only go from 1 to 0: erase before
 * writing. Keys: namespace "sbb", key "k" + 4 hex digits (k0011).
 */
#include <stdio.h>
#include <string.h>

#include "esp_attr.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "nvs.h"
#include "nvs_flash.h"

#include "error_codes.h"
#include "hal_storage.h"
#include "hal_radio.h"

#define RETAINED_BYTES 4096
#define PARTITION_COUNT 6

static const char *const partition_label[PARTITION_COUNT] = {
    [PARTITION_PKG_0] = "pkg_0",
    [PARTITION_PKG_1] = "pkg_1",
    [PARTITION_TOPOLOGY] = "topology",
    [PARTITION_BLACKBOX] = "blackbox",
    [PARTITION_FW_0] = "fw_0",
    [PARTITION_FW_1] = "fw_1",
};

#if defined(SBB_EXPERIMENT_INACTIVE_MAP_RELEASE) && SBB_EXPERIMENT_INACTIVE_MAP_RELEASE
static esp_partition_mmap_handle_t handles[PARTITION_COUNT];
static uint8_t mapped[PARTITION_COUNT];

ErrorCode hal_storage_release_map(PartitionId part)
{
    if ((unsigned)part >= PARTITION_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    if (mapped[part])
    {
        esp_partition_munmap(handles[part]);
        mapped[part] = 0;
        handles[part] = 0;
    }
    return ERR_OK;
}
#endif

/* Survives a restart (not a power cycle). */
static RTC_NOINIT_ATTR uint8_t retained[RETAINED_BYTES];

static nvs_handle_t kv_handle;
static int kv_ready;

static const esp_partition_t *find(PartitionId part)
{
    if ((unsigned)part >= PARTITION_COUNT)
    {
        return NULL;
    }
    return esp_partition_find_first(
        ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, partition_label[part]);
}

static ErrorCode check(const esp_partition_t *p, uint32_t offset, uint32_t len)
{
    if (p == NULL)
    {
        return HAL_UNKNOWN_ID;
    }
    if ((uint64_t)offset + len > p->size)
    {
        return HAL_INVALID_PARAM;
    }
    return ERR_OK;
}

/* Backlog: HAL-10. */
ErrorCode hal_storage_read(PartitionId part, uint32_t offset, uint8_t *data, uint32_t len)
{
    const esp_partition_t *p = find(part);
    ErrorCode err = check(p, offset, len);
    if (err != ERR_OK)
    {
        return err;
    }
    if (data == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    if (esp_partition_read(p, offset, data, len) == ESP_OK)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}

/* Backlog: HAL-10. The range must have been erased before. */
ErrorCode hal_storage_write(PartitionId part, uint32_t offset, const uint8_t *data, uint32_t len)
{
    const esp_partition_t *p = find(part);
    ErrorCode err = check(p, offset, len);
    if (err != ERR_OK)
    {
        return err;
    }
    if (data == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    if (esp_partition_write(p, offset, data, len) == ESP_OK)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}

/* Backlog: HAL-10. offset and len multiples of 4096. */
ErrorCode hal_storage_erase(PartitionId part, uint32_t offset, uint32_t len)
{
    const esp_partition_t *p = find(part);
    ErrorCode err = check(p, offset, len);
    if (err != ERR_OK)
    {
        return err;
    }
    if (offset % 4096u != 0 || len % 4096u != 0)
    {
        return HAL_INVALID_PARAM;
    }
    if (esp_partition_erase_range(p, offset, len) == ESP_OK)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}

/* Backlog: HAL-10. Read-only mapping through the cache; map again after a
 * write. One mapping per partition is kept (the previous one is released). */
ErrorCode hal_storage_map(PartitionId part, const uint8_t **data, uint32_t *size)
{
#if !defined(SBB_EXPERIMENT_INACTIVE_MAP_RELEASE) || !SBB_EXPERIMENT_INACTIVE_MAP_RELEASE
    static esp_partition_mmap_handle_t handles[PARTITION_COUNT];
    static uint8_t mapped[PARTITION_COUNT];
#endif
    const esp_partition_t *p = find(part);
    if (p == NULL)
    {
        return HAL_UNKNOWN_ID;
    }
    if (data == NULL || size == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    if (mapped[part])
    {
        esp_partition_munmap(handles[part]);
        mapped[part] = 0;
    }
    const void *ptr = NULL;
    if (esp_partition_mmap(p, 0, p->size, ESP_PARTITION_MMAP_DATA, &ptr, &handles[part]) != ESP_OK)
    {
        return HAL_IO;
    }
    mapped[part] = 1;
    *data = ptr;
    *size = p->size;
    return ERR_OK;
}

static ErrorCode kvOpen(void)
{
    if (kv_ready)
    {
        return ERR_OK;
    }
    esp_err_t e = nvs_flash_init();
    /* Corrupt/full/version-mismatched NVS is a recovery error. Automatic
     * partition erase would destroy factory calibration. */
    if (e != ESP_OK || nvs_open("sbb", NVS_READWRITE, &kv_handle) != ESP_OK)
    {
        return HAL_IO;
    }
    kv_ready = 1;
    return ERR_OK;
}

static void kvName(uint16_t key, char name[6])
{
    snprintf(name, 6, "k%04X", (unsigned)key);
}

/* Backlog: HAL-10. Missing key -> HAL_UNKNOWN_ID. */
ErrorCode hal_kv_get(uint16_t key, uint8_t *data, uint16_t max, uint16_t *len)
{
    if (key == 0x0070)
    {
        return HAL_NOT_SUPPORTED; /* protected radio store only */
    }
    ErrorCode err = kvOpen();
    if (err != ERR_OK)
    {
        return err;
    }
    if (data == NULL || len == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    char name[6];
    kvName(key, name);
    size_t size = max;
    esp_err_t e = nvs_get_blob(kv_handle, name, data, &size);
    if (e == ESP_ERR_NVS_NOT_FOUND)
    {
        return HAL_UNKNOWN_ID;
    }
    if (e == ESP_ERR_NVS_INVALID_LENGTH)
    {
        return HAL_INVALID_PARAM;
    }
    if (e != ESP_OK)
    {
        return HAL_IO;
    }
    *len = (uint16_t)size;
    return ERR_OK;
}

ErrorCode hal_kv_set(uint16_t key, const uint8_t *data, uint16_t len)
{
    if (key == 0x0070)
    {
        return HAL_NOT_SUPPORTED; /* never a plaintext fallback */
    }
    ErrorCode err = kvOpen();
    if (err != ERR_OK)
    {
        return err;
    }
    if (data == NULL && len > 0)
    {
        return HAL_INVALID_PARAM;
    }
    char name[6];
    kvName(key, name);
    if (nvs_set_blob(kv_handle, name, data, len) != ESP_OK || nvs_commit(kv_handle) != ESP_OK)
    {
        return HAL_IO;
    }
    return ERR_OK;
}

ErrorCode hal_kv_erase_all(void)
{
    ErrorCode radio = hal_radio_secret_erase();
    if (radio != ERR_OK)
    {
        return radio;
    }
    ErrorCode err = kvOpen();
    if (err != ERR_OK)
    {
        return err;
    }
    if ((nvs_erase_all(kv_handle) == ESP_OK && nvs_commit(kv_handle) == ESP_OK))
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}

static uint8_t calibrationName(const char *name)
{
    if (strlen(name) != 5 || name[0] != 'k')
    {
        return 0;
    }
    unsigned key = 0;

    for (unsigned i = 1; i < 5; ++i)
    {
        char c = name[i];
        unsigned digit;
        if (c >= '0' && c <= '9')
        {
            digit = (unsigned)(c - '0');
        }
        else if (c >= 'a' && c <= 'f')
        {
            digit = (unsigned)(c - 'a' + 10);
        }
        else if (c >= 'A' && c <= 'F')
        {
            digit = (unsigned)(c - 'A' + 10);
        }
        else
        {
            return 0;
        }
        key = 16 * key + digit;
    }
    return key >= 0x60 && key <= 0x6f;
}

ErrorCode hal_kv_reset_settings(void)
{
    ErrorCode radio = hal_radio_secret_erase();
    if (radio != ERR_OK)
    {
        return radio;
    }
    ErrorCode err = kvOpen();
    if (err != ERR_OK)
    {
        return err;
    }

    /* Release the iterator before erasing. Reacquire on each deletion instead
     * of keeping an invalidated iterator or a finite-sized list of keys. */
    for (;;)
    {
        nvs_iterator_t it = NULL;
        nvs_entry_info_t info;
        uint8_t found = 0;
        esp_err_t e = nvs_entry_find("nvs", "sbb", NVS_TYPE_ANY, &it);

        while (e == ESP_OK)
        {
            e = nvs_entry_info(it, &info);
            if (e != ESP_OK)
            {
                break;
            }
            if (!calibrationName(info.key))
            {
                found = 1;
                break;
            }
            e = nvs_entry_next(&it);
        }
        nvs_release_iterator(it);
        if (e != ESP_OK && e != ESP_ERR_NVS_NOT_FOUND)
        {
            return HAL_IO;
        }
        if (!found)
        {
            return ERR_OK;
        }
        if (nvs_erase_key(kv_handle, info.key) != ESP_OK || nvs_commit(kv_handle) != ESP_OK)
        {
            return HAL_IO;
        }
    }
}

/* Backlog: HAL-10. trial = 1: the image must call hal_boot_confirm before
 * the next restart, otherwise the bootloader rolls back. */
ErrorCode storage_boot_select_private(uint8_t slot, uint8_t trial)
{
    if (slot > 1)
    {
        return HAL_INVALID_PARAM;
    }
    (void)trial; /* with CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE every new
                    image starts as "pending verify" */
    PartitionId selectedPart;
    if (slot == 0)
    {
        selectedPart = PARTITION_FW_0;
    }
    else
    {
        selectedPart = PARTITION_FW_1;
    }
    const esp_partition_t *p = find(selectedPart);
    if (p == NULL)
    {
        return HAL_UNKNOWN_ID;
    }
    esp_err_t selected = esp_ota_set_boot_partition(p);
    /* A failed SDK image validation never selects the partition. Preserve
     * genuine I/O/selection failures as HAL_IO instead of disguising them. */
    if (selected == ESP_ERR_OTA_VALIDATE_FAILED)
    {
        return FW_INVALID_IMAGE;
    }
    if (selected == ESP_OK)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}

ErrorCode hal_boot_confirm(void)
{
    esp_err_t e = esp_ota_mark_app_valid_cancel_rollback();
    if ((e == ESP_OK))
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}

ErrorCode hal_boot_info(uint8_t *slot, uint8_t *trial, uint8_t *last_trial_failed)
{
    if (slot == NULL || trial == NULL || last_trial_failed == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    const esp_partition_t *running = esp_ota_get_running_partition();
    const esp_partition_t *fw1 = find(PARTITION_FW_1);
    if ((fw1 != NULL && running != NULL && running->address == fw1->address))
    {
        *slot = 1;
    }
    else
    {
        *slot = 0;
    }
    esp_ota_img_states_t state;
    if ((esp_ota_get_state_partition(running, &state) == ESP_OK &&
         state == ESP_OTA_IMG_PENDING_VERIFY))
    {
        *trial = 1;
    }
    else
    {
        *trial = 0;
    }
    PartitionId selectedPart2;
    if (*slot)
    {
        selectedPart2 = PARTITION_FW_0;
    }
    else
    {
        selectedPart2 = PARTITION_FW_1;
    }
    const esp_partition_t *other = find(selectedPart2);
    if ((other != NULL && esp_ota_get_state_partition(other, &state) == ESP_OK &&
         (state == ESP_OTA_IMG_INVALID || state == ESP_OTA_IMG_ABORTED)))
    {
        *last_trial_failed = 1;
    }
    else
    {
        *last_trial_failed = 0;
    }
    return ERR_OK;
}

ErrorCode hal_retained(uint8_t **zone, uint32_t *size)
{
    if (zone == NULL || size == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    *zone = retained;
    *size = RETAINED_BYTES;
    return ERR_OK;
}

/* Both backends share the same bounded admission/finish contract. */
#include "../storage_fence.inc"
