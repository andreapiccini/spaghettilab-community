/**
 * @file hal_storage_sim.c
 * @brief Simulated HAL "storage": partitions as arrays sized like the real
 *        flash layout, key-value store of 64 entries, boot slots and the
 *        retained zone. Backlog: HAL-02.
 *
 * Partition sizes: manual 11 "scelte_implementazione" section "Memoria
 * persistente (flash 4 MB)". Erased flash reads 0xFF. Everything here
 * survives sim_restart(); sim_reset() erases it (power-on of a new board).
 * The retained zone survives sim_restart() only.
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

static const uint32_t partition_size[PARTITION_COUNT] = {
    128u * 1024u,  /* PARTITION_PKG_0 */
    128u * 1024u,  /* PARTITION_PKG_1 */
    64u * 1024u,   /* PARTITION_TOPOLOGY */
    16u * 1024u,   /* PARTITION_BLACKBOX */
    1536u * 1024u, /* PARTITION_FW_0 */
    1536u * 1024u, /* PARTITION_FW_1 */
};

typedef struct {
    uint8_t used;
    uint16_t key;
    uint16_t len;
    uint8_t value[KV_MAX_VALUE];
} KvEntry;

static uint8_t *partitions[PARTITION_COUNT];
static KvEntry kv[KV_ENTRIES];
static uint8_t retained[RETAINED_BYTES];
static _Atomic uint8_t boot_slot, boot_trial, boot_trial_failed;
static uint8_t selected_slot,selected_trial,selection_pending,rollback_slot;
static uint8_t fail_write,fail_erase,fail_kv;
static _Atomic uint32_t kv_failure_countdown;
static _Atomic uint32_t topology_after_write,topology_map_failures;

static void finalize_reset(void);

/* Backlog: HAL-02. power_on = 1: erase everything; 0: restart (a trial
 * boot that was not confirmed falls back, like the bootloader). */
void sim_storage_reset(int power_on)
{
    finalize_reset();
    fail_write=fail_erase=fail_kv=0;topology_after_write=topology_map_failures=0;
    atomic_store(&kv_failure_countdown,0);
    if (power_on) {
        for (unsigned i = 0; i < PARTITION_COUNT; i++) {
            if (partitions[i] != NULL) {
                memset(partitions[i], 0xFF, partition_size[i]);
            }
        }
        memset(kv, 0, sizeof kv);
        memset(retained, 0, sizeof retained);
        boot_slot = boot_trial = boot_trial_failed = 0;
        selected_slot=selected_trial=selection_pending=rollback_slot=0;
    } else if(selection_pending) {
        rollback_slot=boot_slot;boot_slot=selected_slot;
        boot_trial=selected_trial&&boot_slot!=rollback_slot;
        selection_pending=0;boot_trial_failed=0;
    } else if (boot_trial) {
        boot_trial = 0;
        boot_trial_failed = 1;
        boot_slot=rollback_slot;
    }
}

static ErrorCode partition(PartitionId part, uint8_t **data)
{
    if ((unsigned)part >= PARTITION_COUNT) {
        return HAL_UNKNOWN_ID;
    }
    if (partitions[part] == NULL) {
        partitions[part] = malloc(partition_size[part]);
        if (partitions[part] == NULL) {
            return HAL_IO;
        }
        memset(partitions[part], 0xFF, partition_size[part]);
    }
    *data = partitions[part];
    return ERR_OK;
}

static ErrorCode check_range(PartitionId part, uint32_t offset, uint32_t len)
{
    if ((uint64_t)offset + len > partition_size[part]) {
        return HAL_INVALID_PARAM;
    }
    return ERR_OK;
}

ErrorCode hal_storage_read(PartitionId part, uint32_t offset, uint8_t *data,
                           uint32_t len)
{
    uint8_t *p;
    ErrorCode err = partition(part, &p);
    if (err == ERR_OK) {
        err = check_range(part, offset, len);
    }
    if (err == ERR_OK && data == NULL) {
        err = HAL_INVALID_PARAM;
    }
    if (err == ERR_OK) {
        memcpy(data, p + offset, len);
    }
    return err;
}

/* Backlog: HAL-02. Like NOR flash: a write can only clear bits. */
ErrorCode hal_storage_write(PartitionId part, uint32_t offset,
                            const uint8_t *data, uint32_t len)
{
    if(fail_write){fail_write=0;return HAL_IO;}
    uint8_t *p;
    ErrorCode err = partition(part, &p);
    if (err == ERR_OK) {
        err = check_range(part, offset, len);
    }
    if (err == ERR_OK && data == NULL) {
        err = HAL_INVALID_PARAM;
    }
    if (err == ERR_OK) {
        for (uint32_t i = 0; i < len; i++) {
            p[offset + i] &= data[i];
        }
        if(part==PARTITION_TOPOLOGY) {
            uint32_t failures=atomic_exchange(&topology_after_write,0);
            if(failures)atomic_store(&topology_map_failures,failures);
        }
    }
    return err;
}

ErrorCode hal_storage_erase(PartitionId part, uint32_t offset, uint32_t len)
{
    if(fail_erase){fail_erase=0;return HAL_IO;}
    uint8_t *p;
    ErrorCode err = partition(part, &p);
    if (err == ERR_OK) {
        err = check_range(part, offset, len);
    }
    if (err == ERR_OK && (offset % SECTOR != 0 || len % SECTOR != 0)) {
        err = HAL_INVALID_PARAM;
    }
    if (err == ERR_OK) {
        memset(p + offset, 0xFF, len);
    }
    return err;
}

ErrorCode hal_storage_map(PartitionId part, const uint8_t **data,
                          uint32_t *size)
{
    if(part==PARTITION_TOPOLOGY) {
        uint32_t failures=atomic_load(&topology_map_failures);
        while(failures)if(atomic_compare_exchange_weak(&topology_map_failures,&failures,failures-1))return HAL_IO;
    }
    uint8_t *p;
    ErrorCode err = partition(part, &p);
    if (err == ERR_OK) {
        if (data == NULL || size == NULL) {
            return HAL_INVALID_PARAM;
        }
        *data = p;
        *size = partition_size[part];
    }
    return err;
}

#if defined(SBB_EXPERIMENT_INACTIVE_MAP_RELEASE) && SBB_EXPERIMENT_INACTIVE_MAP_RELEASE
ErrorCode hal_storage_release_map(PartitionId part)
{
    uint8_t *bytes;
    return partition(part,&bytes); /* No MMU mapping resource in SIM. */
}
#endif

static KvEntry *kv_find(uint16_t key)
{
    for (unsigned i = 0; i < KV_ENTRIES; i++) {
        if (kv[i].used && kv[i].key == key) {
            return &kv[i];
        }
    }
    return NULL;
}

/* Backlog: HAL-02. Missing key -> HAL_UNKNOWN_ID. */
ErrorCode hal_kv_get(uint16_t key, uint8_t *data, uint16_t max, uint16_t *len)
{
    if(key==0x0070)return HAL_NOT_SUPPORTED; /* protected radio store only */
    KvEntry *e = kv_find(key);
    if (e == NULL) {
        return HAL_UNKNOWN_ID;
    }
    if (data == NULL || len == NULL || max < e->len) {
        return HAL_INVALID_PARAM;
    }
    memcpy(data, e->value, e->len);
    *len = e->len;
    return ERR_OK;
}

ErrorCode hal_kv_set(uint16_t key, const uint8_t *data, uint16_t len)
{
    if(key==0x0070)return HAL_NOT_SUPPORTED; /* never a plaintext fallback */
    if(fail_kv){fail_kv=0;return HAL_IO;}
    if (len > KV_MAX_VALUE || (data == NULL && len > 0)) {
        return HAL_INVALID_PARAM;
    }
    KvEntry *e = kv_find(key);
    for (unsigned i = 0; e == NULL && i < KV_ENTRIES; i++) {
        if (!kv[i].used) {
            e = &kv[i];
        }
    }
    if (e == NULL) {
        return SYS_OUT_OF_MEMORY;
    }
    /* Test-only scheduled failure, consumed only by otherwise-valid sets. */
    uint32_t countdown=atomic_load(&kv_failure_countdown);
    while(countdown)if(atomic_compare_exchange_weak(&kv_failure_countdown,&countdown,countdown-1)) {
        if(countdown==1)return HAL_IO;
        break;
    }
    e->used = 1;
    e->key = key;
    e->len = len;
    if (len > 0) {
        memcpy(e->value, data, len);
    }
    return ERR_OK;
}

ErrorCode hal_kv_erase_all(void)
{
    ErrorCode radio=hal_radio_secret_erase();if(radio!=ERR_OK)return radio;
    memset(kv, 0, sizeof kv);
    return ERR_OK;
}

ErrorCode hal_kv_reset_settings(void)
{
    ErrorCode radio=hal_radio_secret_erase();if(radio!=ERR_OK)return radio;
    if(fail_kv) {fail_kv=0;return HAL_IO;}
    for(unsigned i=0;i<KV_ENTRIES;++i)
        if(kv[i].used && (kv[i].key<0x60 || kv[i].key>0x6f))memset(&kv[i],0,sizeof kv[i]);
    return ERR_OK;
}

static ErrorCode boot_select(uint8_t slot, uint8_t trial)
{
    if (slot > 1) {
        return HAL_INVALID_PARAM;
    }
    /* D79 / SDK5.5 rollback-enabled OTA: switching images always starts a
     * verification boot. trial=0 is not an implicit confirmation. */
    (void)trial;
    selected_slot=slot;selected_trial=1;selection_pending=1;
    return ERR_OK;
}

ErrorCode hal_boot_confirm(void)
{
    if(boot_trial){boot_trial=0;boot_trial_failed=0;}
    return ERR_OK;
}

ErrorCode hal_boot_info(uint8_t *slot, uint8_t *trial,
                        uint8_t *last_trial_failed)
{
    if (slot == NULL || trial == NULL || last_trial_failed == NULL) {
        return HAL_INVALID_PARAM;
    }
    *slot = boot_slot;
    *trial = boot_trial;
    *last_trial_failed = boot_trial_failed;
    return ERR_OK;
}

ErrorCode hal_retained(uint8_t **zone, uint32_t *size)
{
    if (zone == NULL || size == NULL) {
        return HAL_INVALID_PARAM;
    }
    *zone = retained;
    *size = RETAINED_BYTES;
    return ERR_OK;
}

/* PRG-01/03: failure is returned before changing persistent data. */
void sim_storage_fail_next(uint8_t write,uint8_t erase,uint8_t kv_write)
{ fail_write=write;fail_erase=erase;fail_kv=kv_write; }

ErrorCode sim_storage_fail_kv_after(uint32_t successful_writes)
{
    if(successful_writes==UINT32_MAX)return HAL_INVALID_PARAM;
    atomic_store(&kv_failure_countdown,successful_writes+1);return ERR_OK;
}

/** TOP-02: write succeeds, then the requested number of topology map calls
 * fail. This distinguishes a lost readback from a write that never happened. */
void sim_topology_fail_after_write(uint32_t map_failures)
{
 atomic_store(&topology_map_failures,0);atomic_store(&topology_after_write,map_failures);
}

/* Same ownership engine as target. Deterministic SDK completion is advanced
 * by poll; this models waiting and errors, not ESP scheduling or SDK timing. */
#include "../storage_core/finalize.inc"
static uint64_t finalize_ready_at;
static uint32_t finalize_delay;
static ErrorCode finalize_create_error;
static ErrorCode finalize_ensure_worker(void)
{ErrorCode err=finalize_create_error;finalize_create_error=ERR_OK;return err;}
static void finalize_notify(void){finalize_ready_at=hal_time_us()+finalize_delay;}
static void finalize_progress(void){if(hal_time_us()>=finalize_ready_at)finalize_execute();}
static void finalize_reset(void)
{atomic_store(&finalize_state,FINAL_IDLE);finalize_delay=0;finalize_create_error=ERR_OK;}
void sim_boot_finalize_delay(uint32_t delay_us){finalize_delay=delay_us;}
void sim_boot_finalize_fail_create(ErrorCode error){finalize_create_error=error;}
