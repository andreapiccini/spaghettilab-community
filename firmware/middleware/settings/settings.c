/** SET-01 cache/validation core. Runtime/Safety never read NVS on a round. */
#include <math.h>
#include <string.h>
#include "settings.h"
#include "health_supervisor.h"
#include "system_tables.h"
#include "hal_storage.h"
#include "hal_system.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "error_codes.h"
#include "diagnostics.h"
#define MAX_SETTINGS 32u
#define MAX_VALUE 32u

static struct
{
    uint8_t value[MAX_VALUE];
    uint16_t size;
    uint8_t dirty;
    ErrorCode readError;
} cache[MAX_SETTINGS];

static HalLock *cache_lock;
static HalLock *write_lock;
static uint8_t initialized;
static uint32_t generation;

uint32_t settings_generation(void)
{
    return generation;
}

static int find(uint16_t key)
{
    for (unsigned i = 0; i < setting_count; ++i)
    {
        if (setting_table[i].id == key)
        {
            return (int)i;
        }
    }
    return -1;
}

static uint32_t get32(const uint8_t *v, unsigned size)
{
    uint32_t n = 0;

    for (unsigned i = 0; i < size; ++i)
    {
        n |= (uint32_t)v[i] << (8 * i);
    }
    return n;
}

static void put32(uint8_t *v, uint32_t n, unsigned size)
{
    for (unsigned i = 0; i < size; ++i)
    {
        v[i] = (uint8_t)(n >> (8 * i));
    }
}

static uint8_t textValid(const uint8_t *v, unsigned n)
{
    for (unsigned i = 0; i < n;)
    {
        uint32_t c = v[i++];
        if (!c)
        {
            return 0;
        }
        if (c < 128)
        {
            continue;
        }
        unsigned extra;
        uint32_t minimum;
        if (c >= 0xc2 && c <= 0xdf)
        {
            extra = 1;
            minimum = 0x80;
            c &= 31;
        }
        else if (c >= 0xe0 && c <= 0xef)
        {
            extra = 2;
            minimum = 0x800;
            c &= 15;
        }
        else if (c >= 0xf0 && c <= 0xf4)
        {
            extra = 3;
            minimum = 0x10000;
            c &= 7;
        }
        else
        {
            return 0;
        }
        if (extra > n - i)
        {
            return 0;
        }

        while (extra--)
        {
            if ((v[i] & 0xc0) != 0x80)
            {
                return 0;
            }
            c = (c << 6) | (v[i++] & 63);
        }
        if (c < minimum || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff))
        {
            return 0;
        }
    }
    return 1;
}

ErrorCode settings_validate(uint16_t key, const uint8_t *v, uint16_t n)
{
    int i = find(key);
    if (i < 0)
    {
        return SYS_KEY_NOT_ALLOWED;
    }
    const SettingInfo *s = &setting_table[i];
    if ((n && !v) || n > MAX_VALUE)
    {
        return SYS_INVALID_VALUE;
    }
    if (s->type == SETTING_TYPE_TEXT)
    {
        if (n <= s->size && textValid(v, n))
        {
            return ERR_OK;
        }
        else
        {
            return SYS_INVALID_VALUE;
        }
    }
    if (n != s->size)
    {
        return SYS_INVALID_VALUE;
    }
    if (s->type == SETTING_TYPE_BYTES)
    {
        if (key == SETTING_LOG_LEVELS)
        {
            for (unsigned j = 0; j < n; ++j)
            {
                if (v[j] > LOG_DEBUG)
                {
                    return SYS_INVALID_VALUE;
                }
            }
        }
        return ERR_OK;
    }
    if (s->type == SETTING_TYPE_F32)
    {
        uint32_t bits = get32(v, 4);
        float f;
        memcpy(&f, &bits, 4);
        if (isfinite(f) && f >= (float)s->min / 1000 && f <= (float)s->max / 1000)
        {
            return ERR_OK;
        }
        else
        {
            return SYS_INVALID_VALUE;
        }
    }
    uint32_t value = get32(v, n);
    if (key == SETTING_CAN_NODE_ID && !(value >= 1 && value <= 125) && value != 255)
    {
        return SYS_INVALID_VALUE;
    }
    if (key == SETTING_PACKAGE_ACTIVE_SLOT && value != 0 && value != 1 && value != 255)
    {
        return SYS_INVALID_VALUE;
    }
    if (value < (uint64_t)s->min || value > (uint64_t)s->max)
    {
        return SYS_INVALID_VALUE;
    }
    if (key == SETTING_USER_CURRENT_LIMIT_MA)
    {
        uint16_t fixed;
        uint16_t matrix;
        ErrorCode err = hal_board_limits(&fixed, &matrix);
        if (err != ERR_OK)
        {
            return err;
        }
        if (value > fixed)
        {
            return SYS_INVALID_VALUE;
        }
    }
    return ERR_OK;
}

static void defaults(unsigned i)
{
    const SettingInfo *s = &setting_table[i];
    memset(cache[i].value, 0, MAX_VALUE);
    cache[i].size = s->size;
    cache[i].dirty = 0;
    cache[i].readError = ERR_OK;
    if (s->type == SETTING_TYPE_TEXT)
    {
        cache[i].size = 0;
    }
    else if (s->type == SETTING_TYPE_BYTES)
    {
        uint8_t n = 0;
        const uint8_t *v = setting_default_bytes(s->id, &n);
        if (v && n == s->size)
        {
            memcpy(cache[i].value, v, n);
        }
        if (s->id == SETTING_LOG_LEVELS)
        {
            memset(cache[i].value, LOG_INFO, s->size);
        }
    }
    else if (s->type == SETTING_TYPE_F32)
    {
        float f = (float)s->def / 1000;
        uint32_t bits;
        memcpy(&bits, &f, 4);
        put32(cache[i].value, bits, 4);
    }
    else
    {
        put32(cache[i].value, (uint32_t)s->def, s->size);
    }
}

ErrorCode settings_init(void)
{
    initialized = 0;
    cache_lock = write_lock = NULL;
    if (++generation == 0)
    {
        ++generation;
    }
    if (setting_count > MAX_SETTINGS)
    {
        return SYS_OUT_OF_MEMORY;
    }
    ErrorCode err = hal_lock_create(&cache_lock);
    if (err == ERR_OK)
    {
        err = hal_lock_create(&write_lock);
    }
    if (err != ERR_OK)
    {
        return err;
    }

    for (unsigned i = 0; i < setting_count; ++i)
    {
        if (setting_table[i].size > MAX_VALUE)
        {
            return SYS_INVALID_VALUE;
        }
        defaults(i);
        uint8_t bytes[MAX_VALUE];
        uint16_t n = 0;
        err = hal_kv_get(setting_table[i].id, bytes, sizeof bytes, &n);
        if (err == ERR_OK)
        {
            err = settings_validate(setting_table[i].id, bytes, n);
        }
        if (err == ERR_OK)
        {
            memcpy(cache[i].value, bytes, n);
            cache[i].size = n;
        }
        else if (err != HAL_UNKNOWN_ID)
        {
            cache[i].readError = err;
            diagnostics_log(LOG_WARNING, LOG_SOURCE_SETTINGS, err, setting_table[i].id, 0);
        }
    }
    initialized = 1;
    return ERR_OK;
}

ErrorCode settings_read(uint16_t key, uint8_t *value, uint16_t max, uint16_t *len)
{
    int i = find(key);
    if (i < 0)
    {
        return SYS_KEY_NOT_ALLOWED;
    }
    if (!initialized || !value || !len)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t bytes[MAX_VALUE];
    uint16_t n;
    hal_lock(cache_lock);
    n = cache[i].size;
    memcpy(bytes, cache[i].value, n);
    hal_unlock(cache_lock);
    if (max < n)
    {
        return SYS_INVALID_VALUE;
    }
    memcpy(value, bytes, n);
    *len = n;
    return ERR_OK;
}

static uint8_t permitted(const SettingInfo *s, OwnerId who)
{
    if (who == SETTINGS_FACTORY_OWNER)
    {
        return s->writer == WRITER_FACTORY;
    }
    if (s->writer == WRITER_FACTORY)
    {
        return 0;
    }
    if (who == OWNER_FLOW)
    {
        return (s->writer == WRITER_FLOW || s->writer == WRITER_SYSTEM_FLOW) &&
               s->id != SETTING_NEXT_BOOT_SAFE;
    }
    return who < 0x20; /* trusted module owners; never PT/CAN identities */
}

ErrorCode settings_authorize(uint16_t key, OwnerId who)
{
    int i = find(key);
    if (i >= 0 && permitted(&setting_table[i], who))
    {
        return ERR_OK;
    }
    else
    {
        return SYS_KEY_NOT_ALLOWED;
    }
}

ErrorCode settings_write(uint16_t key, const uint8_t *value, uint16_t len, OwnerId who)
{
    int i = find(key);
    if (i < 0 || !permitted(&setting_table[i], who))
    {
        return SYS_KEY_NOT_ALLOWED;
    }
    if (!initialized)
    {
        return HAL_INVALID_PARAM;
    }
    if (who == OWNER_FLOW && (key == SETTING_VPORT_SOURCE || key == SETTING_USER_CURRENT_LIMIT_MA))
    {
        return SYS_KEY_NOT_ALLOWED;
    }
    ErrorCode err = settings_validate(key, value, len);
    if (err != ERR_OK)
    {
        return err;
    }
    uint8_t copy[MAX_VALUE];
    if (len)
    {
        memcpy(copy, value, len);
    }
    hal_lock(write_lock);
    err = hal_kv_set(key, copy, len);
    if (err == ERR_OK)
    {
        hal_lock(cache_lock);
        memcpy(cache[i].value, copy, len);
        cache[i].size = len;
        cache[i].dirty = 1;
        cache[i].readError = ERR_OK;
        hal_unlock(cache_lock);
    }
    hal_unlock(write_lock);
    return err;
}

ErrorCode settings_comm_round(void)
{
    if (!initialized)
    {
        return HAL_INVALID_PARAM;
    }

    for (unsigned i = 0; i < setting_count; ++i)
    {
        hal_lock(cache_lock);
        uint8_t dirty = cache[i].dirty;
        cache[i].dirty = 0;
        hal_unlock(cache_lock);
        if (!dirty)
        {
            continue;
        }
        uint8_t bytes[4];
        put32(bytes, setting_table[i].id, 4);
        ErrorCode err = internal_bus_publish(TOPIC_SETTINGS_CHANGED, LOG_SOURCE_SETTINGS, bytes, 4);
        if (err != ERR_OK)
        {
            hal_lock(cache_lock);
            cache[i].dirty = 1;
            hal_unlock(cache_lock);
            return err;
        }
    }
    return ERR_OK;
}

ErrorCode settings_factory_reset(void)
{
    if (!initialized)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(write_lock);
    ErrorCode err = ERR_OK;
    const PartitionId erased[] = {
        PARTITION_TOPOLOGY,
        PARTITION_BLACKBOX,
    };

    for (unsigned part = 0; err == ERR_OK && part < sizeof erased / sizeof erased[0]; ++part)
    {
        const uint8_t *mapped;
        uint32_t size;
        err = hal_storage_map(erased[part], &mapped, &size);

        for (uint32_t offset = 0; err == ERR_OK && offset < size; offset += 4096)
        {
            if (health_supervisor_is_stopping())
            {
                err = SYS_WATCHDOG;
                break;
            }
            err = hal_storage_erase(erased[part], offset, 4096);
            if (err == ERR_OK)
            {
                health_supervisor_heartbeat(PART_COMM);
            }
        }
    }
    if (err == ERR_OK)
    {
        err = hal_kv_reset_settings();
    }
    if (err == ERR_OK)
    {
        err = health_supervisor_clear_retained();
    }

    /* On partial failure, reconcile cache with what is actually persisted.
     * Calibration is untouched by the HAL, including unknown 0x0064..6F. */
    for (unsigned i = 0; i < setting_count; ++i)
    {
        uint16_t key = setting_table[i].id;
        if (key >= 0x60 && key <= 0x6f)
        {
            continue;
        }
        uint8_t bytes[MAX_VALUE];
        uint16_t size = 0;
        ErrorCode read = hal_kv_get(key, bytes, sizeof bytes, &size);
        if (read == ERR_OK)
        {
            read = settings_validate(key, bytes, size);
        }
        hal_lock(cache_lock);
        defaults(i);
        if (read == ERR_OK)
        {
            memcpy(cache[i].value, bytes, size);
            cache[i].size = size;
        }
        if (read == HAL_UNKNOWN_ID)
        {
            cache[i].readError = ERR_OK;
        }
        else
        {
            cache[i].readError = read;
        }
        cache[i].dirty = 1;
        hal_unlock(cache_lock);
    }
    hal_unlock(write_lock);
    return err;
}

/* Cached provenance: missing keys legitimately use defaults; corrupt/unreadable
 * persistence must not turn a crash counter into an apparently healthy zero. */
ErrorCode settings_read_state(uint16_t key)
{
    int i = find(key);
    if (i < 0)
    {
        return SYS_KEY_NOT_ALLOWED;
    }
    if (!initialized)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(cache_lock);
    ErrorCode err = cache[i].readError;
    hal_unlock(cache_lock);
    return err;
}
