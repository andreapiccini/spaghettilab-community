/**
 * @file diagnostics.c
 * @brief The minimal log: a ring of 4096 LogRecord (64 KB, D58).
 *
 * Backlog: LOG-01 / HLT-02. Records live in HAL big memory (PSRAM on
 * ESP32), leaving internal RAM for DMA and execution stacks. No ISR logs here.
 * The write index always grows (u32); position = index % 4096. Everything not
 * declared in the header stays static.
 */
#include <stddef.h>
#include <string.h>

#include "decisions.h"
#include "hal_storage.h"
#include "system_tables.h"
#include "diagnostics.h"
#include "diagnostics_private.h"
#include "error_codes.h"
#include "hal_platform_services.h"

_Static_assert(sizeof(LogRecord) == 16, "LogRecord must be 16 bytes (manual 7.5)");
_Static_assert(DIAGNOSTICS_RING_RECORDS * sizeof(LogRecord) == D58_LOG_RING_BYTES,
               "log ring size is D58");

static LogRecord *ring;
static uint32_t write_index; /* index of the next record to write */
static uint32_t lost_count;
static uint16_t valid_count;
static uint8_t levels[DIAGNOSTICS_LEVEL_SOURCES];
static uint8_t boot_bits;
static HalLock *lock;

/* Backlog: LOG-01. Sources 0-30 have their own level; the rest share 31. */
static uint8_t levelSlot(uint8_t source)
{
    if (source < DIAGNOSTICS_LEVEL_SOURCES - 1u)
    {
        return source;
    }
    else
    {
        return (uint8_t)(DIAGNOSTICS_LEVEL_SOURCES - 1u);
    }
}

/* Backlog: LOG-01. */
static ErrorCode initialize(uint32_t boot_count)
{
    lock = NULL;
    ring = NULL;
    diagnostics_black_box_forget();
    if (hal_lock_create(&lock) != ERR_OK)
    {
        return SYS_OUT_OF_MEMORY;
    }
    if (hal_big_alloc(D58_LOG_RING_BYTES, (void **)&ring) != ERR_OK)
    {
        lock = NULL;
        return SYS_OUT_OF_MEMORY;
    }
    (void)hal_lock(lock);
    write_index = 0;
    lost_count = 0;
    valid_count = 0;
    memset(levels, LOG_INFO, sizeof levels);
    boot_bits = (uint8_t)((boot_count & 0x3Fu) << 2);
    (void)hal_unlock(lock);
    ErrorCode err = diagnostics_reload_levels();
    if (err == ERR_OK)
    {
        ErrorCode retained = diagnostics_black_box_open(lock, boot_count);
        if (retained == SYS_OUT_OF_MEMORY)
        {
            return retained;
        }
        if (retained != ERR_OK)
        {
            diagnostics_log(LOG_WARNING, LOG_SOURCE_DIAGNOSTICS, retained, 0, 0);
        }
    }
    return err;
}

/* Backlog: LOG-01. Filter, stamp, write; never returns an error. */
void diagnostics_log(LogLevel level, uint8_t source, uint16_t message_id, int32_t arg0,
                     int32_t arg1)
{
    if ((unsigned)level > LOG_DEBUG || !lock)
    {
        return;
    }
    hal_lock(lock);
    if ((uint8_t)level > levels[levelSlot(source)])
    {
        hal_unlock(lock);
        return;
    }
    const LogRecord record = {
        .time_ms = (uint32_t)(hal_time_us() / 1000u),
        .message_id = message_id,
        .source = source,
        .level_boot = (uint8_t)(boot_bits | ((uint8_t)level & 3u)),
        .arg0 = arg0,
        .arg1 = arg1,
    };
    if (valid_count == DIAGNOSTICS_RING_RECORDS)
    {
        if (lost_count != UINT32_MAX)
        {
            ++lost_count;
        }
    }
    else
    {
        ++valid_count;
    }
    ring[write_index % DIAGNOSTICS_RING_RECORDS] = record;
    ++write_index;
    diagnostics_black_box_append(&record);
    hal_unlock(lock);
}

/* Backlog: LOG-01. */
ErrorCode diagnostics_set_level(uint8_t source, LogLevel level)
{
    if ((unsigned)level > LOG_DEBUG)
    {
        return SYS_INVALID_VALUE;
    }
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(lock);
    levels[levelSlot(source)] = (uint8_t)level;
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    if (source == 7u)
    {
        hal_deadline_trace_request(level >= LOG_INFO);
    }
#endif
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    if (source == 30u)
    {
        hal_causal_registry_mode(level == LOG_DEBUG);
    }
    if (source == 7u)
    {
        hal_causal_request(level >= LOG_INFO);
    }
#endif
    hal_unlock(lock);
    return ERR_OK;
}

#if (defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE) ||                                     \
    (defined(SBB_DIAG_TIMER_PERF) && SBB_DIAG_TIMER_PERF) ||                                       \
    (defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE)
ErrorCode diagnostics_profile_level(uint8_t source, LogLevel *level)
{
    if (!level)
    {
        return SYS_INVALID_VALUE;
    }
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(lock);
    *level = (LogLevel)levels[levelSlot(source)];
    hal_unlock(lock);
    return ERR_OK;
}
#endif

/* Backlog: LOG-01. */
ErrorCode diagnostics_read_detailed(uint32_t from_index, LogRecord *records, uint16_t max,
                                    uint16_t *count, uint32_t *next_index, uint32_t *missed)
{
    if ((!records && max) || !count || !next_index || !missed || !lock)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(lock);
    uint32_t distance = write_index - from_index;
    *count = 0;
    *missed = 0;
    *next_index = from_index;
    if (distance < 0x80000000u)
    {
        if (distance > valid_count)
        {
            *missed = distance - valid_count;
            distance = valid_count;
        }
        uint32_t index = write_index - distance;

        while (index != write_index && *count < max)
        {
            records[(*count)++] = ring[index % DIAGNOSTICS_RING_RECORDS];
            ++index;
        }
        *next_index = index;
    }
    hal_unlock(lock);
    return ERR_OK;
}

ErrorCode diagnostics_read(uint32_t from_index, LogRecord *records, uint16_t max, uint16_t *count,
                           uint32_t *next_index)
{
    uint32_t missed;
    return diagnostics_read_detailed(from_index, records, max, count, next_index, &missed);
}

ErrorCode diagnostics_window(uint32_t *oldest, uint32_t *next, uint32_t *overwritten)
{
    if (!lock || !oldest || !next || !overwritten)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(lock);
    *oldest = write_index - valid_count;
    *next = write_index;
    *overwritten = lost_count;
    hal_unlock(lock);
    return ERR_OK;
}

ErrorCode diagnostics_set_levels(const uint8_t bytes[DIAGNOSTICS_LEVEL_SOURCES])
{
    if (!bytes)
    {
        return SYS_INVALID_VALUE;
    }

    for (unsigned i = 0; i < DIAGNOSTICS_LEVEL_SOURCES; ++i)
    {
        if (bytes[i] > LOG_DEBUG)
        {
            return SYS_INVALID_VALUE;
        }
    }
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(lock);
    memcpy(levels, bytes, sizeof levels);
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_request(bytes[7] >= LOG_INFO);
#endif
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_registry_mode(bytes[30] == LOG_DEBUG);
    hal_causal_request(bytes[7] >= LOG_INFO);
#endif
    hal_unlock(lock);
    return ERR_OK;
}

/* Backlog: LOG-01. */
ErrorCode diagnostics_lost(uint32_t *lost)
{
    if (lost == NULL)
    {
        return SYS_INVALID_VALUE;
    }
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(lock);
    *lost = lost_count;
    hal_unlock(lock);
    return ERR_OK;
}

ErrorCode diagnostics_reload_levels(void)
{
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t bytes[DIAGNOSTICS_LEVEL_SOURCES];
    uint16_t size = 0;
    ErrorCode err = hal_kv_get(SETTING_LOG_LEVELS, bytes, sizeof bytes, &size);
    uint8_t valid = err == ERR_OK && size == sizeof bytes;

    for (unsigned i = 0; valid && i < sizeof bytes; ++i)
    {
        if (bytes[i] > LOG_DEBUG)
        {
            valid = 0;
        }
    }
    if (!valid)
    {
        memset(bytes, LOG_INFO, sizeof bytes);
    }
    hal_lock(lock);
    memcpy(levels, bytes, sizeof levels);
    hal_unlock(lock);
    return ERR_OK;
}

ErrorCode diagnostics_init(uint8_t boot_count)
{
    return initialize(boot_count);
}

ErrorCode diagnostics_boot_init(void)
{
    uint8_t bytes[4] = {0};
    uint16_t size = 0;
    ErrorCode read = hal_kv_get(SETTING_BOOT_COUNT, bytes, sizeof bytes, &size);
    uint32_t count = 0;
    if (read == ERR_OK && size == 4)
    {
        for (unsigned i = 0; i < 4; ++i)
        {
            count |= (uint32_t)bytes[i] << (8 * i);
        }
    }
    else if (read == ERR_OK)
    {
        read = SYS_INVALID_VALUE;
    }
    if (count != UINT32_MAX)
    {
        ++count;
    }
    ErrorCode persisted = ERR_OK;
    if (read == ERR_OK || read == HAL_UNKNOWN_ID)
    {
        for (unsigned i = 0; i < 4; ++i)
        {
            bytes[i] = (uint8_t)(count >> (8 * i));
        }
        persisted = hal_kv_set(SETTING_BOOT_COUNT, bytes, sizeof bytes);
    }
    ErrorCode err = initialize(count);
    if (err != ERR_OK)
    {
        return err;
    }
    if (read != ERR_OK && read != HAL_UNKNOWN_ID)
    {
        diagnostics_log(LOG_WARNING, LOG_SOURCE_DIAGNOSTICS, read, SETTING_BOOT_COUNT, 0);
    }
    if (persisted != ERR_OK)
    {
        diagnostics_log(LOG_WARNING, LOG_SOURCE_DIAGNOSTICS, persisted, SETTING_BOOT_COUNT, 0);
    }
    ResetReason reason = RESET_POWER_ON;
    (void)hal_reset_reason(&reason);
    diagnostics_log(LOG_INFO, LOG_SOURCE_SYSTEM, LOG_MSG_BOOT, reason, (int32_t)count);
    return ERR_OK;
}
