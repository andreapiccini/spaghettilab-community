/**
 * @file hal_storage.h
 * @brief HAL family "storage": partitions, key-value store, boot slots and
 *        the zone kept across restarts.
 *
 * Backlog: HAL-01 (interface), HAL-02 (sim), HAL-10 (micro).
 */
#pragma once

#include "error_code.h"
#include "hal_types.h"

ErrorCode hal_storage_read(PartitionId part, uint32_t offset, uint8_t *data, uint32_t len);
ErrorCode hal_storage_write(PartitionId part, uint32_t offset, const uint8_t *data, uint32_t len);
/** offset and len must be multiples of 4096. */
ErrorCode hal_storage_erase(PartitionId part, uint32_t offset, uint32_t len);

/** One bounded storage operation. Admission reserves only this call; completion
 * always follows successful admission, including SDK failure. Callbacks run
 * with caches enabled and without a storage-owned application lock. */
typedef struct
{
    ErrorCode (*begin)(void *context);
    void (*end)(void *context, ErrorCode result);
    void *context;
} HalStorageFence;

ErrorCode hal_storage_write_fenced(PartitionId part, uint32_t offset, const uint8_t *data,
                                   uint32_t len, const HalStorageFence *fence);
ErrorCode hal_storage_erase_fenced(PartitionId part, uint32_t offset, uint32_t len,
                                   const HalStorageFence *fence);

/** Read the partition as an array; map again after a write. */
ErrorCode hal_storage_map(PartitionId part, const uint8_t **data, uint32_t *size);
#if defined(SBB_EXPERIMENT_INACTIVE_MAP_RELEASE) && SBB_EXPERIMENT_INACTIVE_MAP_RELEASE
/** Owner must retire ALL readers first. Invalidates prior mapped pointers;
 * does not erase/change bytes. Idempotent; map again before any future read.
 * ProgramManager serializes package ownership; not a new concurrency lock. */
ErrorCode hal_storage_release_map(PartitionId part);
#endif
/** Key0x0070 is radio-secret-only: generic KV get/set reject it. */
ErrorCode hal_kv_get(uint16_t key, uint8_t *data, uint16_t max, uint16_t *len);
ErrorCode hal_kv_set(uint16_t key, const uint8_t *data, uint16_t len);
ErrorCode hal_kv_erase_all(void);
/** Factory reset: never erase calibration keys 0x0060..0x006F, including
 * on power loss or partial failure. Revoke the separate radio secret store
 * first; abort on revocation failure. Other keys may be partially reset on error. */
ErrorCode hal_kv_reset_settings(void);
/** Select the next boot; boot_info continues to describe the running image.
 * D79: ESP32-S3 always enables rollback verification for a selected OTA image;
 * trial=0 does not bypass confirmation. SIM switches follow that policy. */
ErrorCode hal_boot_slot(uint8_t slot, uint8_t trial);
/** DEC-OTA-FINALIZE-20261216: one irrevocable job, copied record <=48B.
 * Start returns ERR_OK only after ownership is accepted. No cancellation.
 * The caller must retain its update lease until a terminal poll or restart.
 * Poll returns HAL_BUSY while pending, ERR_OK with the operation result once,
 * HAL_UNKNOWN_ID for stale/consumed tokens. No SDK work is performed by poll
 * on target. Synchronous boot selection returns HAL_BUSY until consumption. */
ErrorCode hal_boot_finalize_start(uint8_t slot, uint8_t trial, uint16_t key, const uint8_t *record,
                                  uint16_t length, uint32_t *token);
ErrorCode hal_boot_finalize_poll(uint32_t token, ErrorCode *result);
ErrorCode hal_boot_confirm(void);
ErrorCode hal_boot_info(uint8_t *slot, uint8_t *trial, uint8_t *last_trial_failed);
/** Memory zone that survives a restart (not a power cycle). */
ErrorCode hal_retained(uint8_t **zone, uint32_t *size);
