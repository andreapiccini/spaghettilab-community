/* DEC-WIFI-SYSTEM-PRECEDENCE-20261224, experimental/defaultOFF. The SDK keeps
 * ownership/lifetime of every task; no handles or credentials are retained. */
#if defined(SBB_EXPERIMENT_WIFI_TASK_PRIORITY) && SBB_EXPERIMENT_WIFI_TASK_PRIORITY
#include <stdint.h>
#include <string.h>
#include "esp_idf_version.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#if ESP_IDF_VERSION != ESP_IDF_VERSION_VAL(5, 5, 4)
#error "Review WiFi task priority mapping against the new SDK before enabling"
#endif
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
static struct
{
    uint32_t matches;
    uint32_t created;
    uint32_t lastPriority;
} sbb_wifi_priority_diag;

_Static_assert(sizeof sbb_wifi_priority_diag <= 12, "WiFi priority bench metadata");
#endif
extern BaseType_t __real_xTaskCreatePinnedToCore(TaskFunction_t, const char *, uint32_t, void *,
                                                 UBaseType_t, TaskHandle_t *, BaseType_t);

BaseType_t __wrap_xTaskCreatePinnedToCore(TaskFunction_t entry, const char *name, uint32_t stack,
                                          void *arg, UBaseType_t priority, TaskHandle_t *handle,
                                          BaseType_t core)
{
    uint8_t selected = name && strcmp(name, "wifi") == 0 && priority == 23 && core == 0;
    UBaseType_t chosen;
    if (selected)
    {
        chosen = 3;
    }
    else
    {
        chosen = priority;
    }
    BaseType_t result =
        __real_xTaskCreatePinnedToCore(entry, name, stack, arg, chosen, handle, core);
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
    /* Only the serialized SDK WiFi creator writes these optional counters. */
    if (selected)
    {
        if (sbb_wifi_priority_diag.matches < UINT32_MAX)
        {
            ++sbb_wifi_priority_diag.matches;
        }
        if (result == pdPASS)
        {
            if (sbb_wifi_priority_diag.created < UINT32_MAX)
            {
                ++sbb_wifi_priority_diag.created;
            }
            sbb_wifi_priority_diag.lastPriority = (uint32_t)chosen;
        }
    }
#endif
    return result;
}
#endif
