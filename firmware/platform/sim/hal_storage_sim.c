/**
 * @file hal_storage_sim.c
 * @brief Simulated HAL "storage": partitions as arrays sized like the real
 *        flash layout, key-value store of 64 entries, boot slots and the
 *        retained zone. Backlog: HAL-02.
 *
 * Partition sizes: manual 11 "scelte_implementazione" section "Memoria
 * persistente (flash 4 MB)". Erased flash reads 0xFF. Everything here
 * survives simRestart(); simReset() erases it (power-on of a new board).
 * The retained zone survives simRestart() only.
 */
#include <stdlib.h>
#include <stdatomic.h>
#include <string.h>

#include "error_codes.h"
#include "hal_storage.h"
#include "hal_radio.h"
#include "sim_control.h"
#include "sim_private.h"

#define PARTITION_COUNT 6
#define SECTOR 4096u
#define KV_ENTRIES 64
#define KV_MAX_VALUE 64
#define RETAINED_BYTES 4096

static const uint32_t partitionSize[PARTITION_COUNT] = {
    128u * 1024u,  /* PARTITION_PKG_0 */
    128u * 1024u,  /* PARTITION_PKG_1 */
    64u * 1024u,   /* PARTITION_TOPOLOGY */
    16u * 1024u,   /* PARTITION_BLACKBOX */
    1536u * 1024u, /* PARTITION_FW_0 */
    1536u * 1024u, /* PARTITION_FW_1 */
};

typedef struct
{
    uint8_t used;
    uint16_t key;
    uint16_t len;
    uint8_t value[KV_MAX_VALUE];
} KvEntry;

static uint8_t *partitions[PARTITION_COUNT];
static KvEntry kv[KV_ENTRIES];
static uint8_t retained[RETAINED_BYTES];
static _Atomic uint8_t bootSlot;
static _Atomic uint8_t bootTrial;
static _Atomic uint8_t bootTrialFailed;
static uint8_t selectedSlot;
static uint8_t selectedTrial;
static uint8_t selectionPending;
static uint8_t rollbackSlot;
static uint8_t failWrite;
static void (*afterPackageWrite)(void *);
static void *afterPackageWriteContext;
static uint8_t failErase;
static uint8_t failKv;
static _Atomic uint32_t kvFailureCountdown;
static _Atomic uint32_t topologyAfterWrite;
static _Atomic uint32_t topologyMapFailures;

static void finalizeReset(void);

/* Backlog: HAL-02. power_on = 1: erase everything; 0: restart (a trial
 * boot that was not confirmed falls back, like the bootloader). */
void simStorageReset(int power_on)
{
    finalizeReset();
    afterPackageWrite = NULL;
    afterPackageWriteContext = NULL;
    failWrite = failErase = failKv = 0;
    topologyAfterWrite = topologyMapFailures = 0;
    atomic_store(&kvFailureCountdown, 0);
    if (power_on)
    {
        for (unsigned i = 0; i < PARTITION_COUNT; i++)
        {
            if (partitions[i] != NULL)
            {
                memset(partitions[i], 0xFF, partitionSize[i]);
            }
        }
        memset(kv, 0, sizeof kv);
        memset(retained, 0, sizeof retained);
        bootSlot = bootTrial = bootTrialFailed = 0;
        selectedSlot = selectedTrial = selectionPending = rollbackSlot = 0;
    }
    else if (selectionPending)
    {
        rollbackSlot = bootSlot;
        bootSlot = selectedSlot;
        bootTrial = selectedTrial && bootSlot != rollbackSlot;
        selectionPending = 0;
        bootTrialFailed = 0;
    }
    else if (bootTrial)
    {
        bootTrial = 0;
        bootTrialFailed = 1;
        bootSlot = rollbackSlot;
    }
}

static ErrorCode partition(PartitionId part, uint8_t **data)
{
    if ((unsigned)part >= PARTITION_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    if (partitions[part] == NULL)
    {
        partitions[part] = malloc(partitionSize[part]);
        if (partitions[part] == NULL)
        {
            return HAL_IO;
        }
        memset(partitions[part], 0xFF, partitionSize[part]);
    }
    *data = partitions[part];
    return ERR_OK;
}

static ErrorCode checkRange(PartitionId part, uint32_t offset, uint32_t len)
{
    if ((uint64_t)offset + len > partitionSize[part])
    {
        return HAL_INVALID_PARAM;
    }
    return ERR_OK;
}

ErrorCode hal_storage_read(PartitionId part, uint32_t offset, uint8_t *data, uint32_t len)
{
    uint8_t *p;
    ErrorCode err = partition(part, &p);
    if (err == ERR_OK)
    {
        err = checkRange(part, offset, len);
    }
    if (err == ERR_OK && data == NULL)
    {
        err = HAL_INVALID_PARAM;
    }
    if (err == ERR_OK)
    {
        memcpy(data, p + offset, len);
    }
    return err;
}

/* Backlog: HAL-02. Like NOR flash: a write can only clear bits. */
ErrorCode hal_storage_write(PartitionId part, uint32_t offset, const uint8_t *data, uint32_t len)
{
    if (failWrite)
    {
        failWrite = 0;
        return HAL_IO;
    }
    uint8_t *p;
    ErrorCode err = partition(part, &p);
    if (err == ERR_OK)
    {
        err = checkRange(part, offset, len);
    }
    if (err == ERR_OK && data == NULL)
    {
        err = HAL_INVALID_PARAM;
    }
    if (err == ERR_OK)
    {
        for (uint32_t i = 0; i < len; i++)
        {
            p[offset + i] &= data[i];
        }
        if (part == PARTITION_TOPOLOGY)
        {
            uint32_t failures = atomic_exchange(&topologyAfterWrite, 0);
            if (failures)
            {
                atomic_store(&topologyMapFailures, failures);
            }
        }
    }
    if (err == ERR_OK && (part == PARTITION_PKG_0 || part == PARTITION_PKG_1) && afterPackageWrite)
    {
        void (*callback)(void *) = afterPackageWrite;
        void *context = afterPackageWriteContext;
        afterPackageWrite = NULL;
        afterPackageWriteContext = NULL;
        callback(context);
    }
    return err;
}

ErrorCode hal_storage_erase(PartitionId part, uint32_t offset, uint32_t len)
{
    if (failErase)
    {
        failErase = 0;
        return HAL_IO;
    }
    uint8_t *p;
    ErrorCode err = partition(part, &p);
    if (err == ERR_OK)
    {
        err = checkRange(part, offset, len);
    }
    if (err == ERR_OK && (offset % SECTOR != 0 || len % SECTOR != 0))
    {
        err = HAL_INVALID_PARAM;
    }
    if (err == ERR_OK)
    {
        memset(p + offset, 0xFF, len);
    }
    return err;
}

ErrorCode hal_storage_map(PartitionId part, const uint8_t **data, uint32_t *size)
{
    if (part == PARTITION_TOPOLOGY)
    {
        uint32_t failures = atomic_load(&topologyMapFailures);

        while (failures)
        {
            if (atomic_compare_exchange_weak(&topologyMapFailures, &failures, failures - 1))
            {
                return HAL_IO;
            }
        }
    }
    uint8_t *p;
    ErrorCode err = partition(part, &p);
    if (err == ERR_OK)
    {
        if (data == NULL || size == NULL)
        {
            return HAL_INVALID_PARAM;
        }
        *data = p;
        *size = partitionSize[part];
    }
    return err;
}

#if defined(SBB_EXPERIMENT_INACTIVE_MAP_RELEASE) && SBB_EXPERIMENT_INACTIVE_MAP_RELEASE
ErrorCode hal_storage_release_map(PartitionId part)
{
    uint8_t *bytes;
    return partition(part, &bytes); /* No MMU mapping resource in SIM. */
}
#endif

static KvEntry *kvFind(uint16_t key)
{
    for (unsigned i = 0; i < KV_ENTRIES; i++)
    {
        if (kv[i].used && kv[i].key == key)
        {
            return &kv[i];
        }
    }
    return NULL;
}

/* Backlog: HAL-02. Missing key -> HAL_UNKNOWN_ID. */
ErrorCode hal_kv_get(uint16_t key, uint8_t *data, uint16_t max, uint16_t *len)
{
    if (key == 0x0070)
    {
        return HAL_NOT_SUPPORTED; /* protected radio store only */
    }
    KvEntry *e = kvFind(key);
    if (e == NULL)
    {
        return HAL_UNKNOWN_ID;
    }
    if (data == NULL || len == NULL || max < e->len)
    {
        return HAL_INVALID_PARAM;
    }
    memcpy(data, e->value, e->len);
    *len = e->len;
    return ERR_OK;
}

ErrorCode hal_kv_set(uint16_t key, const uint8_t *data, uint16_t len)
{
    if (key == 0x0070)
    {
        return HAL_NOT_SUPPORTED; /* never a plaintext fallback */
    }
    if (failKv)
    {
        failKv = 0;
        return HAL_IO;
    }
    if (len > KV_MAX_VALUE || (data == NULL && len > 0))
    {
        return HAL_INVALID_PARAM;
    }
    KvEntry *e = kvFind(key);

    for (unsigned i = 0; e == NULL && i < KV_ENTRIES; i++)
    {
        if (!kv[i].used)
        {
            e = &kv[i];
        }
    }
    if (e == NULL)
    {
        return SYS_OUT_OF_MEMORY;
    }
    /* Test-only scheduled failure, consumed only by otherwise-valid sets. */
    uint32_t countdown = atomic_load(&kvFailureCountdown);

    while (countdown)
    {
        if (atomic_compare_exchange_weak(&kvFailureCountdown, &countdown, countdown - 1))
        {
            if (countdown == 1)
            {
                return HAL_IO;
            }
            break;
        }
    }
    e->used = 1;
    e->key = key;
    e->len = len;
    if (len > 0)
    {
        memcpy(e->value, data, len);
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
    memset(kv, 0, sizeof kv);
    return ERR_OK;
}

ErrorCode hal_kv_reset_settings(void)
{
    ErrorCode radio = hal_radio_secret_erase();
    if (radio != ERR_OK)
    {
        return radio;
    }
    if (failKv)
    {
        failKv = 0;
        return HAL_IO;
    }

    for (unsigned i = 0; i < KV_ENTRIES; ++i)
    {
        if (kv[i].used && (kv[i].key < 0x60 || kv[i].key > 0x6f))
        {
            memset(&kv[i], 0, sizeof kv[i]);
        }
    }
    return ERR_OK;
}

static ErrorCode bootSelect(uint8_t slot, uint8_t trial)
{
    if (slot > 1)
    {
        return HAL_INVALID_PARAM;
    }
    /* D79 / SDK5.5 rollback-enabled OTA: switching images always starts a
     * verification boot. trial=0 is not an implicit confirmation. */
    (void)trial;
    selectedSlot = slot;
    selectedTrial = 1;
    selectionPending = 1;
    return ERR_OK;
}

ErrorCode hal_boot_confirm(void)
{
    if (bootTrial)
    {
        bootTrial = 0;
        bootTrialFailed = 0;
    }
    return ERR_OK;
}

ErrorCode hal_boot_info(uint8_t *slot, uint8_t *trial, uint8_t *last_trial_failed)
{
    if (slot == NULL || trial == NULL || last_trial_failed == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    *slot = bootSlot;
    *trial = bootTrial;
    *last_trial_failed = bootTrialFailed;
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

/* PRG-01/03: failure is returned before changing persistent data. */
void simStorageAfterNextPackageWrite(void (*callback)(void *), void *context)
{
    afterPackageWrite = callback;
    afterPackageWriteContext = context;
}

void simStorageFailNext(uint8_t write, uint8_t erase, uint8_t kvWrite)
{
    failWrite = write;
    failErase = erase;
    failKv = kvWrite;
}

ErrorCode simStorageFailKvAfter(uint32_t successfulWrites)
{
    if (successfulWrites == UINT32_MAX)
    {
        return HAL_INVALID_PARAM;
    }
    atomic_store(&kvFailureCountdown, successfulWrites + 1);
    return ERR_OK;
}

/** TOP-02: write succeeds, then the requested number of topology map calls
 * fail. This distinguishes a lost readback from a write that never happened. */
void simTopologyFailAfterWrite(uint32_t mapFailures)
{
    atomic_store(&topologyMapFailures, 0);
    atomic_store(&topologyAfterWrite, mapFailures);
}

/* Same ownership engine as target. Deterministic SDK completion is advanced
 * by poll; this models waiting and errors, not ESP scheduling or SDK timing. */
#include "../storage_core/finalize.inc"
static uint64_t finalizeReadyAt;
static uint32_t finalizeDelay;
static ErrorCode finalizeCreateError;

static ErrorCode finalizeEnsureWorker(void)
{
    ErrorCode err = finalizeCreateError;
    finalizeCreateError = ERR_OK;
    return err;
}

static void finalizeNotify(void)
{
    finalizeReadyAt = hal_time_us() + finalizeDelay;
}

static void finalizeProgress(void)
{
    if (hal_time_us() >= finalizeReadyAt)
    {
        finalizeExecute();
    }
}

static void finalizeReset(void)
{
    atomic_store(&finalize_state, FINAL_IDLE);
    finalizeDelay = 0;
    finalizeCreateError = ERR_OK;
}

void simBootFinalizeDelay(uint32_t delay_us)
{
    finalizeDelay = delay_us;
}

void simBootFinalizeFailCreate(ErrorCode error)
{
    finalizeCreateError = error;
}

/* Both backends share the same bounded admission/finish contract. */
#include "../storage_fence.inc"
