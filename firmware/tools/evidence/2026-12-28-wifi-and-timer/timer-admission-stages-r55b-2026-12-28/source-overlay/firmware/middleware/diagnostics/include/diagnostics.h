/**
 * @file diagnostics.h
 * @brief Public interface of the diagnostics module: the minimal log.
 *
 * Backlog: FND-01 (empty module), LOG-01 (log ring). Manual 9.11.1 "Log",
 * 7.5 "Record di log", 7.9 "Sorgenti del log" / "Messaggi del log".
 *
 * diagnostics remains a leaf: common/generated, platform services, system,
 * storage and checksum only; no dependency on higher-level controllers.
 */
#pragma once

#include <stdint.h>

#include "error_code.h"

/** Log level, bits 0-1 of LogRecord.level_boot. Backlog: LOG-01. */
typedef enum
{
    LOG_ERROR,
    LOG_WARNING,
    LOG_INFO,
    LOG_DEBUG
} LogLevel;

/** One log record, 16 bytes (manual 7.5). Backlog: LOG-01. */
typedef struct
{
    uint32_t time_ms;    /**< ms since power-on */
    uint16_t message_id; /**< catalogue error code or 0x8000+ / 0xF0xx */
    uint8_t source;      /**< LogSource (system_tables.h) or 0x80 + protothread */
    uint8_t level_boot;  /**< bits 0-1 level, bits 2-7 boot_count modulo 64 */
    int32_t arg0;
    int32_t arg1;
} LogRecord;

/** Records in the ring: 64 KB / 16 B (D58). */
#define DIAGNOSTICS_RING_RECORDS 4096u
/** Entries of the level table; sources >= 0x80 (protothreads) and other
 *  sources above 30 share the last entry. Backlog: LOG-01. */
#define DIAGNOSTICS_LEVEL_SOURCES 32u

/** Empty the ring, all levels to LOG_INFO. Backlog: LOG-01. */
ErrorCode diagnostics_init(uint8_t boot_count);

/** Write one record if the level is enabled for the source. Never fails and
 *  never blocks for long: a full ring overwrites the oldest record and counts
 *  it as lost (rule G1). Backlog: LOG-01. */
void diagnostics_log(LogLevel level, uint8_t source, uint16_t message_id, int32_t arg0,
                     int32_t arg1);

/** Highest level written for the source. Backlog: LOG-01. */
ErrorCode diagnostics_set_level(uint8_t source, LogLevel level);
#if (defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE) ||                                     \
    (defined(SBB_DIAG_TIMER_PERF) && SBB_DIAG_TIMER_PERF) ||                                       \
    (defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE)
/** Temporary read-only profile gate. Same source mapping as set_level;
 * no NVS access. Output is unchanged on failure. */
ErrorCode diagnostics_profile_level(uint8_t source, LogLevel *level);
#endif

/**
 * Copy up to max records in order, starting at index from_index (indexes
 * are modulo u32; readers stay within half the cursor range). If from_index is older
 * than the oldest record still in the ring, copying starts at the oldest.
 * *count = 0 when there is nothing new; *next_index = index to pass next
 * time. Backlog: LOG-01.
 */
ErrorCode diagnostics_read(uint32_t from_index, LogRecord *records, uint16_t max, uint16_t *count,
                           uint32_t *next_index);

/** Total records overwritten in the bounded ring, independently of reader
 * cursors (saturates at UINT32_MAX). Backlog: LOG-01/LOG-03. */
ErrorCode diagnostics_lost(uint32_t *lost);

/** Startup/Comm only: leaf-level NVS reload; invalid/missing table uses INFO. */
ErrorCode diagnostics_reload_levels(void);

#include "hal_system.h"
/** LOG-02: normal firmware startup with a durable full-width boot counter. */
ErrorCode diagnostics_boot_init(void);
ErrorCode diagnostics_black_box_cause(ErrorCode cause, int32_t detail);
ErrorCode diagnostics_read_black_box(LogRecord *records, uint16_t max, uint16_t *count,
                                     ResetReason *reason, uint16_t *boot_count);

typedef struct
{
    uint32_t boot_count;
    uint32_t generation;
    ResetReason reason;
    ErrorCode cause;
    ErrorCode cleanup_error;
    int32_t detail; /**< -1 when the hardware reset supplies no failing part. */
    uint16_t total;
    uint8_t isolation_confirmed;
} BlackBoxInfo;

/** Immutable last-crash snapshot; offset is chronological, count <= max. */
ErrorCode diagnostics_read_black_box_page(uint16_t offset, LogRecord *records, uint16_t max,
                                          uint16_t *count, BlackBoxInfo *info);
/** Factory reset only: serialize with logging, disable RTC writes until boot. */
ErrorCode diagnostics_retained_clear(void);

/** LOG-03: validate all 32 levels before one atomic table replacement. */
ErrorCode diagnostics_set_levels(const uint8_t levels[DIAGNOSTICS_LEVEL_SOURCES]);
/** Cursor distance is modulo u32, valid within half its range. */
ErrorCode diagnostics_read_detailed(uint32_t from_index, LogRecord *records, uint16_t max,
                                    uint16_t *count, uint32_t *next_index, uint32_t *missed);
ErrorCode diagnostics_window(uint32_t *oldest, uint32_t *next, uint32_t *overwritten);
