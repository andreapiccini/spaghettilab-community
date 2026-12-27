/** LOG-02: transactional RTC ring and four-bank last-crash flash journal.
 * Flash writes happen only at startup. All byte formats are explicitly LE.
 */
#include <string.h>
#include <stdatomic.h>
#include "diagnostics_private.h"
#include "retained_layout.h"
#include "hal_storage.h"
#include "crc32.h"
#include "system_tables.h"
#include "error_codes.h"
#define RTC_MAGIC 0x31524242u   /* BBR1 */
#define META_MAGIC 0x314d4242u  /* BBM1 */
#define FLASH_MAGIC 0x31464242u /* BBF1 */
#define RESET_MAGIC 0x31525348u /* HSR1, health reset capsule */
#define RECORDS RETAINED_BLACKBOX_RECORDS
#define BANK_BYTES 4096u
#define BANKS 4u
#define FLASH_HEADER 64u
#define RTC_HEADER 16u
#define SLOT_BYTES 20u
_Static_assert(RETAINED_BLACKBOX_OFFSET + 2 * RTC_HEADER + RECORDS * SLOT_BYTES == 4096,
               "RTC layout must fit");

typedef struct
{
    uint16_t head;
    uint16_t count;
    uint16_t boot;
    uint16_t sequence;
    uint8_t slot;
    uint8_t valid;
} Ring;

typedef struct
{
    uint32_t boot;
    ErrorCode cause;
    int32_t detail;
    ResetReason reason;
    uint8_t pending;
    uint8_t valid;
    uint32_t fingerprint;
    ErrorCode cleanup_error;
    uint8_t isolated;
    uint8_t hasCapsule;
} Meta;

typedef struct
{
    BlackBoxInfo info;
    uint32_t capsule;
    uint8_t valid;
    uint8_t bank;
    uint8_t capsuleValid;
    LogRecord records[RECORDS];
} Snapshot;

static struct
{
    HalLock *lock;
    uint8_t *zone;
    uint8_t enabled;
    Ring ring;
    Meta meta;
    Snapshot *saved;
} box;

static void put(uint8_t *p, uint64_t n, unsigned width)
{
    for (unsigned i = 0; i < width; ++i)
    {
        p[i] = (uint8_t)(n >> (8 * i));
    }
}

static uint64_t get(const uint8_t *p, unsigned width)
{
    uint64_t n = 0;

    for (unsigned i = 0; i < width; ++i)
    {
        n |= (uint64_t)p[i] << (8 * i);
    }
    return n;
}

static void encode(uint8_t *p, const LogRecord *r)
{
    put(p, r->time_ms, 4);
    put(p + 4, r->message_id, 2);
    p[6] = r->source;
    p[7] = r->level_boot;
    put(p + 8, (uint32_t)r->arg0, 4);
    put(p + 12, (uint32_t)r->arg1, 4);
}

static LogRecord decode(const uint8_t *p)
{
    return (LogRecord){(uint32_t)get(p, 4),
                       (uint16_t)get(p + 4, 2),
                       p[6],
                       p[7],
                       (int32_t)get(p + 8, 4),
                       (int32_t)get(p + 12, 4)};
}

static void commit(uint8_t *to, const uint8_t *bytes, unsigned size, uint32_t magic)
{
    memset(to, 0, 4);
    atomic_thread_fence(memory_order_release);
    memcpy(to + 4, bytes + 4, size - 4);
    atomic_thread_fence(memory_order_release);
    put(to, magic, 4);
}

static Ring header(unsigned slot)
{
    const uint8_t *p = box.zone + RETAINED_BLACKBOX_OFFSET + slot * RTC_HEADER;
    Ring r = {0};
    if (get(p, 4) != RTC_MAGIC || get(p + 12, 4) != crc32_update(0, p + 4, 8))
    {
        return r;
    }
    r = (Ring){(uint16_t)get(p + 4, 2),
               (uint16_t)get(p + 6, 2),
               (uint16_t)get(p + 8, 2),
               (uint16_t)get(p + 10, 2),
               (uint8_t)slot,
               1};
    if (r.head >= RECORDS || r.count > RECORDS)
    {
        r.valid = 0;
    }
    return r;
}

static void saveHeader(void)
{
    uint8_t bytes[RTC_HEADER] = {0};
    Ring *r = &box.ring;
    put(bytes + 4, r->head, 2);
    put(bytes + 6, r->count, 2);
    put(bytes + 8, r->boot, 2);
    put(bytes + 10, r->sequence, 2);
    put(bytes + 12, crc32_update(0, bytes + 4, 8), 4);
    r->slot ^= 1;
    commit(
        box.zone + RETAINED_BLACKBOX_OFFSET + r->slot * RTC_HEADER, bytes, sizeof bytes, RTC_MAGIC);
    r->valid = 1;
}

static Meta loadMeta(void)
{
    const uint8_t *p = box.zone + RETAINED_BOOT_OFFSET;
    Meta m = {0};
    if (get(p, 4) != META_MAGIC || p[4] != 1 || p[5] > 1 || p[6] > RESET_BROWNOUT || p[20] > 1 ||
        p[21] > 1 || get(p + 28, 4) != crc32_update(0, p + 4, 24))
    {
        return m;
    }
    return (Meta){(uint32_t)get(p + 16, 4),
                  (ErrorCode)get(p + 8, 2),
                  (int32_t)get(p + 12, 4),
                  (ResetReason)p[6],
                  p[5],
                  1,
                  (uint32_t)get(p + 24, 4),
                  (ErrorCode)get(p + 22, 2),
                  p[20],
                  p[21]};
}

static void saveMeta(void)
{
    uint8_t bytes[RETAINED_BOOT_BYTES] = {0};
    bytes[4] = 1;
    bytes[5] = box.meta.pending;
    bytes[6] = (uint8_t)box.meta.reason;
    put(bytes + 8, box.meta.cause, 2);
    put(bytes + 12, (uint32_t)box.meta.detail, 4);
    put(bytes + 16, box.meta.boot, 4);
    bytes[20] = box.meta.isolated;
    bytes[21] = box.meta.hasCapsule;
    put(bytes + 22, box.meta.cleanup_error, 2);
    put(bytes + 24, box.meta.fingerprint, 4);
    put(bytes + 28, crc32_update(0, bytes + 4, 24), 4);
    commit(box.zone + RETAINED_BOOT_OFFSET, bytes, sizeof bytes, META_MAGIC);
    box.meta.valid = 1;
}

static uint8_t capsule(BlackBoxInfo *info, uint32_t *fingerprint)
{
    const uint8_t *p = box.zone + RETAINED_RESET_OFFSET;
    if (get(p, 4) != RESET_MAGIC || p[4] != 1 || p[5] >= 5 || p[6] > 1 ||
        get(p + 28, 4) != crc32_update(0, p + 4, 24))
    {
        return 0;
    }
    info->cause = (ErrorCode)get(p + 8, 2);
    info->detail = p[5];
    info->cleanup_error = (ErrorCode)get(p + 10, 2);
    info->isolation_confirmed = p[6];
    *fingerprint = (uint32_t)get(p + 28, 4);
    return 1;
}

static uint16_t collect(uint8_t *records)
{
    Ring r = box.ring;
    if (!r.valid)
    {
        return 0;
    }
    uint16_t copied = 0;

    for (unsigned i = 0; i < r.count; ++i)
    {
        unsigned slot = (r.head + RECORDS - r.count + i) % RECORDS;
        const uint8_t *p = box.zone + RETAINED_BLACKBOX_OFFSET + 2 * RTC_HEADER + slot * SLOT_BYTES;
        uint16_t sequence = (uint16_t)(r.sequence - r.count + i);
        if (get(p + 16, 4) != crc32_update(sequence, p, 16))
        {
            continue;
        }
        memcpy(records + 16 * copied++, p, 16);
    }
    return copied;
}

static uint8_t validFlash(uint8_t *page)
{
    if (get(page, 4) != FLASH_MAGIC || get(page + 4, 2) != 1 || get(page + 6, 2) != FLASH_HEADER ||
        get(page + 16, 4) > RESET_BROWNOUT || get(page + 22, 2) > RECORDS || page[32] > 1 ||
        page[33] > 1)
    {
        return 0;
    }
    unsigned length = FLASH_HEADER + (unsigned)get(page + 22, 2) * 16;
    uint32_t checksum = (uint32_t)get(page + 28, 4);
    put(page + 28, 0, 4);
    uint32_t actual = crc32_update(0, page + 4, length - 4);
    put(page + 28, checksum, 4);
    return actual == checksum;
}

static void loadSnapshot(const uint8_t *page, unsigned bank)
{
    Snapshot *s = box.saved;
    s->valid = 1;
    s->bank = (uint8_t)bank;
    s->capsule = (uint32_t)get(page + 40, 4);
    s->capsuleValid = page[33];
    s->info = (BlackBoxInfo){.boot_count = (uint32_t)get(page + 12, 4),
                             .generation = (uint32_t)get(page + 8, 4),
                             .reason = (ResetReason)get(page + 16, 4),
                             .cause = (ErrorCode)get(page + 20, 2),
                             .total = (uint16_t)get(page + 22, 2),
                             .detail = (int32_t)get(page + 24, 4),
                             .isolation_confirmed = page[32],
                             .cleanup_error = (ErrorCode)get(page + 36, 2)};

    for (unsigned i = 0; i < s->info.total; ++i)
    {
        s->records[i] = decode(page + FLASH_HEADER + 16 * i);
    }
}

static ErrorCode scan(uint8_t *page)
{
    for (unsigned bank = 0; bank < BANKS; ++bank)
    {
        ErrorCode err = hal_storage_read(PARTITION_BLACKBOX, bank * BANK_BYTES, page, BANK_BYTES);
        if (err != ERR_OK)
        {
            return err;
        }
        if (validFlash(page) && (!box.saved->valid || (int32_t)((uint32_t)get(page + 8, 4) -
                                                                box.saved->info.generation) > 0))
        {
            loadSnapshot(page, bank);
        }
    }
    return ERR_OK;
}

static ErrorCode archive(uint8_t *page, BlackBoxInfo info, uint32_t fingerprint, uint8_t hasCapsule)
{
    memset(page, 0, BANK_BYTES);
    info.total = collect(page + FLASH_HEADER);
    if (box.saved->valid)
    {
        info.generation = box.saved->info.generation + 1;
    }
    else
    {
        info.generation = 1;
    }
    put(page + 4, 1, 2);
    put(page + 6, FLASH_HEADER, 2);
    put(page + 8, info.generation, 4);
    put(page + 12, info.boot_count, 4);
    put(page + 16, info.reason, 4);
    put(page + 20, info.cause, 2);
    put(page + 22, info.total, 2);
    put(page + 24, (uint32_t)info.detail, 4);
    page[32] = info.isolation_confirmed;
    page[33] = hasCapsule;
    put(page + 36, info.cleanup_error, 2);
    put(page + 40, fingerprint, 4);
    unsigned length = FLASH_HEADER + info.total * 16;
    put(page + 28, crc32_update(0, page + 4, length - 4), 4);
    unsigned bank;
    if (box.saved->valid)
    {
        bank = (box.saved->bank + 1) % BANKS;
    }
    else
    {
        bank = 0;
    }
    uint32_t offset = bank * BANK_BYTES;
    ErrorCode err = hal_storage_erase(PARTITION_BLACKBOX, offset, BANK_BYTES);
    if (err == ERR_OK)
    {
        err = hal_storage_write(PARTITION_BLACKBOX, offset + 4, page + 4, length - 4);
    }
    if (err == ERR_OK)
    {
        put(page, FLASH_MAGIC, 4);
        err = hal_storage_write(PARTITION_BLACKBOX, offset, page, 4);
    }
    if (err == ERR_OK)
    {
        err = hal_storage_read(PARTITION_BLACKBOX, offset, page, length);
    }
    if (err == ERR_OK && !validFlash(page))
    {
        err = HAL_IO;
    }
    if (err == ERR_OK)
    {
        loadSnapshot(page, bank);
    }
    return err;
}

void diagnostics_black_box_forget(void)
{
    memset(&box, 0, sizeof box);
}

ErrorCode diagnostics_black_box_open(HalLock *lock, uint32_t boot_count)
{
    memset(&box, 0, sizeof box);
    box.lock = lock;
    uint32_t size;
    ErrorCode err = hal_retained(&box.zone, &size);
    if (err != ERR_OK)
    {
        return err;
    }
    if (size < 4096)
    {
        return SYS_OUT_OF_MEMORY;
    }
    err = hal_big_alloc(sizeof *box.saved, (void **)&box.saved);
    if (err != ERR_OK)
    {
        return err;
    }
    memset(box.saved, 0, sizeof *box.saved);
    uint8_t *page = NULL;
    err = hal_big_alloc(BANK_BYTES, (void **)&page);
    if (err != ERR_OK)
    {
        return err;
    }
    ErrorCode scanned = scan(page);
    Ring a = header(0);
    Ring b = header(1);
    if (b.valid && (!a.valid || (int16_t)(b.sequence - a.sequence) > 0))
    {
        box.ring = b;
    }
    else
    {
        box.ring = a;
    }
    box.meta = loadMeta();
    ResetReason reason = RESET_POWER_ON;
    err = hal_reset_reason(&reason);
    uint32_t selectedBootCount;
    if (box.meta.valid)
    {
        selectedBootCount = box.meta.boot;
    }
    else
    {
        selectedBootCount = box.ring.boot;
    }
    BlackBoxInfo info = {.reason = reason, .boot_count = selectedBootCount, .detail = -1};
    uint32_t fingerprint = 0;
    uint8_t hasCapsule = capsule(&info, &fingerprint);
    uint8_t unexpected = reason == RESET_WATCHDOG || reason == RESET_CRASH;
    if (reason == RESET_COMMAND && hasCapsule)
    {
        uint8_t alreadySaved = box.saved->valid && box.saved->capsuleValid &&
                               box.saved->capsule == fingerprint && box.meta.valid &&
                               !box.meta.pending;
        if (!alreadySaved)
        {
            unexpected = 1;
            if (info.cause == SYS_WATCHDOG)
            {
                info.reason = RESET_WATCHDOG;
            }
            else
            {
                info.reason = RESET_CRASH;
            }
        }
    }
    if (box.meta.valid && box.meta.pending)
    {
        unexpected = 1;
        info.reason = box.meta.reason;
        info.cause = box.meta.cause;
        info.detail = box.meta.detail;
        if (box.meta.hasCapsule)
        {
            hasCapsule = 1;
            fingerprint = box.meta.fingerprint;
            info.cleanup_error = box.meta.cleanup_error;
            info.isolation_confirmed = box.meta.isolated;
        }
    }
    if (unexpected && !info.cause && reason == RESET_WATCHDOG)
    {
        info.cause = SYS_WATCHDOG;
    }
    if (err == ERR_OK && unexpected)
    {
        box.meta = (Meta){info.boot_count,
                          info.cause,
                          info.detail,
                          info.reason,
                          1,
                          1,
                          fingerprint,
                          info.cleanup_error,
                          info.isolation_confirmed,
                          hasCapsule};
        saveMeta();
        if (scanned == ERR_OK)
        {
            err = archive(page, info, fingerprint, hasCapsule);
        }
        else
        {
            err = scanned;
        }
    }
    /* Preserve pending crash evidence on a storage failure. New RAM logs still
     * work; RTC logging resumes only after a later startup archives it. */
    if (err == ERR_OK)
    {
        memset(box.zone + RETAINED_BLACKBOX_OFFSET, 0, 2 * RTC_HEADER);
        box.ring = (Ring){.boot = (uint16_t)boot_count};
        saveHeader();
        box.meta = (Meta){.boot = boot_count, .valid = 1};
        saveMeta();
        box.enabled = 1;
    }
    (void)hal_big_free(page);
    if (err != ERR_OK)
    {
        return err;
    }
    else
    {
        return scanned;
    }
}

void diagnostics_black_box_append(const LogRecord *record)
{
    if (!box.enabled)
    {
        return;
    }
    uint8_t *p = box.zone + RETAINED_BLACKBOX_OFFSET + 2 * RTC_HEADER + box.ring.head * SLOT_BYTES;
    uint8_t bytes[SLOT_BYTES];
    encode(bytes, record);
    put(bytes + 16, crc32_update(box.ring.sequence, bytes, 16), 4);
    /* Header commit follows the record commit; a torn slot is rejected by CRC. */
    memcpy(p, bytes, sizeof bytes);
    atomic_thread_fence(memory_order_release);
    box.ring.head = (uint16_t)((box.ring.head + 1) % RECORDS);
    if (box.ring.count < RECORDS)
    {
        ++box.ring.count;
    }
    ++box.ring.sequence;
    saveHeader();
}

ErrorCode diagnostics_black_box_cause(ErrorCode cause, int32_t detail)
{
    if (!box.lock || !box.zone || !cause)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(box.lock);
    if (box.enabled)
    {
        box.meta.cause = cause;
        box.meta.detail = detail;
        if (cause == SYS_WATCHDOG)
        {
            box.meta.reason = RESET_WATCHDOG;
        }
        else
        {
            box.meta.reason = RESET_CRASH;
        }
        box.meta.pending = 1;
        saveMeta();
    }
    hal_unlock(box.lock);
    return ERR_OK;
}

ErrorCode diagnostics_read_black_box_page(uint16_t offset, LogRecord *records, uint16_t max,
                                          uint16_t *count, BlackBoxInfo *info)
{
    if (!box.lock || !count || !info || (!records && max))
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(box.lock);
    *count = 0;
    ErrorCode err;
    if (!box.saved || !box.saved->valid)
    {
        err = HAL_EMPTY;
    }
    else
    {
        if (offset > box.saved->info.total)
        {
            err = SYS_INVALID_VALUE;
        }
        else
        {
            err = ERR_OK;
        }
    }
    if (err == ERR_OK)
    {
        *info = box.saved->info;
        uint16_t n = (uint16_t)(info->total - offset);
        if (n > max)
        {
            n = max;
        }
        if (n)
        {
            memcpy(records, box.saved->records + offset, n * sizeof *records);
        }
        *count = n;
    }
    hal_unlock(box.lock);
    return err;
}

ErrorCode diagnostics_read_black_box(LogRecord *records, uint16_t max, uint16_t *count,
                                     ResetReason *reason, uint16_t *boot_count)
{
    if (!reason || !boot_count)
    {
        return SYS_INVALID_VALUE;
    }
    BlackBoxInfo info;
    uint16_t ignored;
    ErrorCode err = diagnostics_read_black_box_page(0, NULL, 0, &ignored, &info);
    if (err != ERR_OK)
    {
        return err;
    }
    uint16_t start;
    if (info.total > max)
    {
        start = (uint16_t)(info.total - max);
    }
    else
    {
        start = 0;
    }
    err = diagnostics_read_black_box_page(start, records, max, count, &info);
    if (err == ERR_OK)
    {
        *reason = info.reason;
        *boot_count = (uint16_t)info.boot_count;
    }
    return err;
}

ErrorCode diagnostics_retained_clear(void)
{
    if (box.lock)
    {
        hal_lock(box.lock);
    }
    uint8_t *zone;
    uint32_t size;
    ErrorCode err = hal_retained(&zone, &size);
    if (err == ERR_OK)
    {
        box.enabled = 0;
        memset(zone, 0, size);
        if (box.saved)
        {
            box.saved->valid = 0;
        }
    }
    if (box.lock)
    {
        hal_unlock(box.lock);
    }
    return err;
}
