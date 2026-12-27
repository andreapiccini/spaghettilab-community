#include "psram_integrity_esp32s3.h"
#include <stdint.h>
#include "esp_heap_caps.h"
#include "esp_cache.h"
#include "esp_timer.h"

/* No application payload exported. Single System writer, debugger reads only
 * with both cores halted after electrical outputs have been isolated. */
volatile struct
{
    uint32_t version;
    uint32_t pages;
    uint32_t cycles;
    uint32_t mismatches;
    uint32_t cacheErrors;
    uint32_t allocationErrors;
    uint32_t firstBadWord;
    uint32_t maxRoundUs;
    uint64_t started_us;
    uint64_t last_us;
    uint32_t reserved[4];
} psramIntegrityDiag;

_Static_assert(sizeof(psramIntegrityDiag) == 64, "bounded observer");
static uint32_t *storage;
static uint64_t nextUs;

static uint32_t pattern(uint32_t word, uint32_t generation)
{
    uint32_t x = word ^ (generation * UINT32_C(0x9e3779b9)) ^ UINT32_C(0x6d2b79f5);
    x ^= x >> 16;
    x *= UINT32_C(0x7feb352d);
    x ^= x >> 15;
    x *= UINT32_C(0x846ca68b);
    return x ^ (x >> 16);
}

void psramIntegrityRound(void)
{
    uint64_t now = (uint64_t)esp_timer_get_time();
    if (now < nextUs || psramIntegrityDiag.mismatches || psramIntegrityDiag.cacheErrors ||
        psramIntegrityDiag.allocationErrors)
    {
        return;
    }
    nextUs = now + 100000;
    if (!storage)
    {
        psramIntegrityDiag.version = 1;
        storage = heap_caps_aligned_alloc(64, 4096, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!storage)
        {
            psramIntegrityDiag.allocationErrors = 1;
            return;
        }
        psramIntegrityDiag.started_us = now;
    }
    const uint32_t page = psramIntegrityDiag.pages % 4u;
    const uint32_t generation = psramIntegrityDiag.cycles + 1u;
    uint32_t *words = storage + page * 256u;

    for (uint32_t i = 0; i < 256; ++i)
    {
        words[i] = pattern(page * 256u + i, generation);
    }
    if (esp_cache_msync(
            words, 1024, ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_INVALIDATE) != ESP_OK)
    {
        psramIntegrityDiag.cacheErrors++;
        return;
    }
    /* Volatile reads force actual loads after writeback/invalidation. */
    const volatile uint32_t *check = words;

    for (uint32_t i = 0; i < 256; ++i)
    {
        if (check[i] != pattern(page * 256u + i, generation))
        {
            if (!psramIntegrityDiag.mismatches)
            {
                psramIntegrityDiag.firstBadWord = page * 256u + i;
            }
            psramIntegrityDiag.mismatches++;
        }
    }
    psramIntegrityDiag.pages++;
    if (page == 3u)
    {
        psramIntegrityDiag.cycles++;
    }
    psramIntegrityDiag.last_us = (uint64_t)esp_timer_get_time();
    uint32_t elapsed = (uint32_t)(psramIntegrityDiag.last_us - now);
    if (elapsed > psramIntegrityDiag.maxRoundUs)
    {
        psramIntegrityDiag.maxRoundUs = elapsed;
    }
}
