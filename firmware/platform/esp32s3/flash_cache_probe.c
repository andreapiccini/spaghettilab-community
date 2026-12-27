/* SDK diagnostic only. Original SDK cache function and protections retained. */
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdatomic.h>
#include <string.h>
#include "esp_timer.h"

typedef struct
{
    uint32_t version;
    uint32_t calls;
    uint32_t flushed;
    uint32_t sumUs;
    uint32_t max_us;
    uint32_t maxAddr;
    uint32_t max_size;
    uint32_t maxStart;
    uint32_t maxEnd;
    uint32_t trueMax;
    uint32_t falseMax;
    uint32_t resetUs;
} FlashCacheProbe;

volatile FlashCacheProbe sbb_flash_cache_probe[2];
atomic_uint sbb_flash_cache_epoch;
_Static_assert(sizeof(sbb_flash_cache_probe) + sizeof(sbb_flash_cache_epoch) <= 128,
               "bounded cache observer");

void hal_flash_cache_probe_reset(void)
{
    uint32_t epoch = (atomic_load(&sbb_flash_cache_epoch) | 1u) + 1u;
    volatile FlashCacheProbe *p = &sbb_flash_cache_probe[(epoch >> 1) & 1u];
    memset((void *)p, 0, sizeof *p);
    p->version = 1;
    p->resetUs = (uint32_t)esp_timer_get_time();
    atomic_store_explicit(&sbb_flash_cache_epoch, epoch, memory_order_release);
}

void hal_flash_cache_probe_freeze(void)
{
    atomic_fetch_or_explicit(&sbb_flash_cache_epoch, 1u, memory_order_release);
}

bool __real_spi_flash_check_and_flush_cache(size_t, size_t);

bool __wrap_spi_flash_check_and_flush_cache(size_t address, size_t length)
{
    uint32_t epoch = atomic_load_explicit(&sbb_flash_cache_epoch, memory_order_acquire);
    uint32_t before = (uint32_t)esp_timer_get_time();
    bool result = __real_spi_flash_check_and_flush_cache(address, length);
    uint32_t after = (uint32_t)esp_timer_get_time();
    uint32_t span = after - before;
    if (!(epoch & 1u) &&
        epoch == atomic_load_explicit(&sbb_flash_cache_epoch, memory_order_acquire))
    {
        volatile FlashCacheProbe *p = &sbb_flash_cache_probe[(epoch >> 1) & 1u];
        ++p->calls;
        p->flushed += result;
        p->sumUs += span;
        if (span > p->max_us)
        {
            p->max_us = span;
            p->maxAddr = address;
            p->max_size = length;
            p->maxStart = before;
            p->maxEnd = after;
        }
        if (result)
        {
            if (span > p->trueMax)
            {
                p->trueMax = span;
            }
        }
        else if (span > p->falseMax)
        {
            p->falseMax = span;
        }
    }
    return result;
}
