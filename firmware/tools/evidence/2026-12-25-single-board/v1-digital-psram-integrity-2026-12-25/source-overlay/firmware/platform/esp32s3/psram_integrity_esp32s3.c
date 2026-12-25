#include "psram_integrity_esp32s3.h"
#include <stdint.h>
#include "esp_heap_caps.h"
#include "esp_cache.h"
#include "esp_timer.h"

/* No application payload exported. Single System writer, debugger reads only
 * with both cores halted after electrical outputs have been isolated. */
volatile struct {
    uint32_t version, pages, cycles, mismatches;
    uint32_t cache_errors, allocation_errors, first_bad_word, max_round_us;
    uint64_t started_us, last_us;
    uint32_t reserved[4];
} psram_integrity_diag;
_Static_assert(sizeof(psram_integrity_diag) == 64, "bounded observer");
static uint32_t *storage;
static uint64_t next_us;

static uint32_t pattern(uint32_t word, uint32_t generation)
{
    uint32_t x = word ^ (generation * UINT32_C(0x9e3779b9)) ^ UINT32_C(0x6d2b79f5);
    x ^= x >> 16; x *= UINT32_C(0x7feb352d);
    x ^= x >> 15; x *= UINT32_C(0x846ca68b);
    return x ^ (x >> 16);
}

void psram_integrity_round(void)
{
    uint64_t now = (uint64_t)esp_timer_get_time();
    if (now < next_us || psram_integrity_diag.mismatches ||
        psram_integrity_diag.cache_errors || psram_integrity_diag.allocation_errors) return;
    next_us = now + 100000;
    if (!storage) {
        psram_integrity_diag.version = 1;
        storage = heap_caps_aligned_alloc(64, 16384, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!storage) { psram_integrity_diag.allocation_errors = 1; return; }
        psram_integrity_diag.started_us = now;
    }
    const uint32_t page = psram_integrity_diag.pages % 16u;
    const uint32_t generation = psram_integrity_diag.cycles + 1u;
    uint32_t *words = storage + page * 256u;
    for (uint32_t i = 0; i < 256; ++i) words[i] = pattern(page * 256u + i, generation);
    if (esp_cache_msync(words, 1024, ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_INVALIDATE) != ESP_OK) {
        psram_integrity_diag.cache_errors++; return;
    }
    /* Volatile reads force actual loads after writeback/invalidation. */
    const volatile uint32_t *check = words;
    for (uint32_t i = 0; i < 256; ++i) {
        if (check[i] != pattern(page * 256u + i, generation)) {
            if (!psram_integrity_diag.mismatches) psram_integrity_diag.first_bad_word = page * 256u + i;
            psram_integrity_diag.mismatches++;
        }
    }
    psram_integrity_diag.pages++;
    if (page == 15u) psram_integrity_diag.cycles++;
    psram_integrity_diag.last_us = (uint64_t)esp_timer_get_time();
    uint32_t elapsed = (uint32_t)(psram_integrity_diag.last_us - now);
    if (elapsed > psram_integrity_diag.max_round_us) psram_integrity_diag.max_round_us = elapsed;
}
