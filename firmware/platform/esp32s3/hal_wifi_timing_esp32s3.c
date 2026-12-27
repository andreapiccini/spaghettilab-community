/* Temporary SDK5.5.4 bench observer: no credential contents, computation or
 * scheduling change. Only the single SDK wifi task writes these statistics. */
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static struct
{
    uint64_t lastStartUs;
    uint64_t maxStartUs;
    uint32_t calls;
    uint32_t last_us;
    uint32_t max_us;
    uint32_t lastPriority;
} sbb_wifi_derivation_diag;

_Static_assert(sizeof sbb_wifi_derivation_diag <= 32, "WiFi duration metadata");
extern int __real_pbkdf2_sha1(const char *, const uint8_t *, size_t, int, uint8_t *, size_t);

int __wrap_pbkdf2_sha1(const char *passphrase, const uint8_t *ssid, size_t ssid_len, int iterations,
                       uint8_t *buf, size_t buflen)
{
    const char *name = pcTaskGetName(NULL);
    if (!name || strcmp(name, "wifi") != 0)
    {
        return __real_pbkdf2_sha1(passphrase, ssid, ssid_len, iterations, buf, buflen);
    }
    uint32_t priority = uxTaskPriorityGet(NULL);
    uint64_t start = (uint64_t)esp_timer_get_time();
    if (sbb_wifi_derivation_diag.calls < UINT32_MAX)
    {
        ++sbb_wifi_derivation_diag.calls;
    }
    sbb_wifi_derivation_diag.lastStartUs = start;
    sbb_wifi_derivation_diag.last_us = UINT32_MAX;
    sbb_wifi_derivation_diag.lastPriority = priority;
    int result = __real_pbkdf2_sha1(passphrase, ssid, ssid_len, iterations, buf, buflen);
    uint64_t elapsed = (uint64_t)esp_timer_get_time() - start;
    uint32_t duration;
    if (elapsed > UINT32_MAX)
    {
        duration = UINT32_MAX;
    }
    else
    {
        duration = (uint32_t)elapsed;
    }
    sbb_wifi_derivation_diag.last_us = duration;
    if (duration > sbb_wifi_derivation_diag.max_us)
    {
        sbb_wifi_derivation_diag.max_us = duration;
        sbb_wifi_derivation_diag.maxStartUs = start;
    }
    return result;
}
#endif
