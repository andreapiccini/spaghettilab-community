/** RAD-02: asynchronous Wi-Fi driver and nonblocking TCP stream.
 * No Flow dispatcher and no persistent credentials here. SDK callbacks only
 * publish bounded state; the worker owns SDK/netif/socket lifecycle. */
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "hmac_sha256.h"
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal_radio.h"
#include "hal_platform_services.h"
#include "radio_socket.h"
#include "radio_entropy.h"
#include "radio_ble.h"
#include "error_codes.h"

typedef struct
{
    _Atomic uint32_t wanted;
    _Atomic uint32_t active;
    _Atomic uint32_t entropyOperation;
    atomic_uchar ipReady;
    atomic_uchar reconnect;
    _Atomic(esp_netif_t *) netif;
    uint8_t initialized;
    uint8_t wifiEventRegistered;
    uint8_t ipEventRegistered;
    esp_event_handler_instance_t wifiEvent;
    esp_event_handler_instance_t ipEvent;
    RadioConfig config;
    RadioSocket socket;
    uint64_t connectDeadline;
    uint64_t retryAt;
} WifiBackend;

_Static_assert(sizeof(WifiBackend) <= HAL_RADIO_BACKEND_PSRAM_MAX, "WiFi backend PSRAM bound");
static _Atomic(WifiBackend *) backend;
#if defined(SBB_DIAG_POWER_FRESHNESS) && SBB_DIAG_POWER_FRESHNESS
/* WiFi worker only; debugger consumes after the functional window. Low32
 * timestamps are interpreted against the saved64bit fault/clock reference. */
static struct
{
    uint32_t head;
    uint32_t count;
    uint32_t entries[64][2];
} sbb_radio_lifecycle_trace;

_Static_assert(sizeof sbb_radio_lifecycle_trace <= 520, "WiFi bench phase ring");

static void wifi_trace_mark(uint32_t marker)
{
    uint32_t slot = sbb_radio_lifecycle_trace.head;
    sbb_radio_lifecycle_trace.entries[slot][0] = (uint32_t)esp_timer_get_time();
    sbb_radio_lifecycle_trace.entries[slot][1] = marker;
    sbb_radio_lifecycle_trace.head = (slot + 1u) % 64u;
    if (sbb_radio_lifecycle_trace.count < 64u)
    {
        ++sbb_radio_lifecycle_trace.count;
    }
}

#define WIFI_TRACE_MARK(n) wifi_trace_mark(n)
#else
#define WIFI_TRACE_MARK(n) ((void)0)
#endif
#if defined(SBB_DIAG_RADIO_START_REASON) && SBB_DIAG_RADIO_START_REASON
static void radioDiagDisconnected(uint32_t reason);
#endif
static void wifiEvent(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    WifiBackend *b = atomic_load(&backend);
    uint32_t operation = (uint32_t)(uintptr_t)arg;
    if (!b || atomic_load(&b->active) != operation || atomic_load(&b->wanted) != operation)
    {
        return;
    }
    if (base == WIFI_EVENT && (id == WIFI_EVENT_STA_STOP || id == WIFI_EVENT_AP_STOP))
    {
        atomic_store(&b->entropyOperation, 0);
        atomic_store(&b->ipReady, 0);
    }
    else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED)
    {
#if defined(SBB_DIAG_RADIO_START_REASON) && SBB_DIAG_RADIO_START_REASON
        if (data)
        {
            radioDiagDisconnected(((const wifi_event_sta_disconnected_t *)data)->reason);
        }
#endif
        atomic_store(&b->ipReady, 0);
        atomic_store(&b->reconnect, 1);
    }
    else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP && data)
    {
        const ip_event_got_ip_t *event = data;
        if (event->esp_netif == atomic_load(&b->netif))
        {
            atomic_store(&b->ipReady, 1);
        }
    }
}

static void stop(WifiBackend *b)
{
    WIFI_TRACE_MARK(0x110);
    atomic_store(&b->entropyOperation, 0);
    atomic_store(&b->active, 0);
    radio_socket_close(&b->socket);
    if (b->wifiEventRegistered)
    {
        WIFI_TRACE_MARK(0x111);
        (void)esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, b->wifiEvent);
        WIFI_TRACE_MARK(0x211);
        b->wifiEventRegistered = 0;
    }
    if (b->ipEventRegistered)
    {
        WIFI_TRACE_MARK(0x112);
        (void)esp_event_handler_instance_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, b->ipEvent);
        WIFI_TRACE_MARK(0x212);
        b->ipEventRegistered = 0;
    }
    if (b->initialized)
    {
        WIFI_TRACE_MARK(0x113);
        (void)esp_wifi_stop();
        WIFI_TRACE_MARK(0x213);
        WIFI_TRACE_MARK(0x114);
        (void)esp_wifi_deinit();
        WIFI_TRACE_MARK(0x214);
        b->initialized = 0;
    }
    esp_netif_t *netif = atomic_exchange(&b->netif, NULL);
    if (netif)
    {
        WIFI_TRACE_MARK(0x115);
        esp_netif_destroy_default_wifi(netif);
        WIFI_TRACE_MARK(0x215);
    }
    atomic_store(&b->ipReady, 0);
    atomic_store(&b->reconnect, 0);
    memset(&b->config, 0, sizeof b->config);
    WIFI_TRACE_MARK(0x210);
}
#if defined(SBB_DIAG_RADIO_START_REASON) && SBB_DIAG_RADIO_START_REASON
#include "esp_heap_caps.h"
#include "esp_attr.h"

/* Private bench metadata only. The radio worker owns all fields except the
 * bounded failure slots, uniquely reserved by the atomic fetch-add. */
static struct
{
    atomic_uint capturing;
    atomic_uint failures;
    volatile uint32_t step;
    volatile uint32_t size[4];
    volatile uint32_t caps[4];
    volatile uint32_t dmaBefore;
    volatile uint32_t dmaLargest;
    volatile uint32_t dmaMinimum;
    volatile int32_t sdkError;
    volatile int32_t hal_error;
    volatile int32_t callbackError;
    atomic_uint disconnectedReason;
    atomic_uint disconnectedCount;
} sbb_radio_start_diag;

_Static_assert(sizeof(sbb_radio_start_diag) <= 80, "Radio bench metadata budget");

static void radioDiagDisconnected(uint32_t reason)
{
    atomic_store(&sbb_radio_start_diag.disconnectedReason, reason);
    atomic_fetch_add(&sbb_radio_start_diag.disconnectedCount, 1);
}

static void IRAM_ATTR radioAllocFailed(size_t size, uint32_t caps, const char *function)
{
    (void)function;
    if (!atomic_load_explicit(&sbb_radio_start_diag.capturing, memory_order_relaxed))
    {
        return;
    }
    unsigned n = atomic_fetch_add_explicit(&sbb_radio_start_diag.failures, 1, memory_order_relaxed);
    if (n < 4)
    {
        sbb_radio_start_diag.size[n] = (uint32_t)size;
        sbb_radio_start_diag.caps[n] = caps;
    }
}

static inline void radio_diag_note(uint32_t step)
{
    sbb_radio_start_diag.step = step;
    WIFI_TRACE_MARK(0x100u | step);
}

static inline esp_err_t radio_diag_sdk(esp_err_t error)
{
    sbb_radio_start_diag.sdkError = error;
    WIFI_TRACE_MARK(0x200u | sbb_radio_start_diag.step);
    return error;
}

#define RADIO_NOTE(n) radio_diag_note(n)
#define RADIO_SDK(n, expression) (radio_diag_note(n), radio_diag_sdk(expression))
#define RADIO_START_IMPL radio_start_observed
#else
#define RADIO_NOTE(n) ((void)0)
#define RADIO_SDK(n, expression) (expression)
#define RADIO_START_IMPL start
#endif
static ErrorCode RADIO_START_IMPL(WifiBackend *b, uint32_t operation)
{
    ErrorCode err = radio_core_configuration(RADIO_WIFI, operation, &b->config);
    if (err != ERR_OK)
    {
        return err;
    }
    /* Do not erase existing settings/calibration on NVS initialization errors. */
    if (RADIO_SDK(2, nvs_flash_init()) != ESP_OK)
    {
        return HAL_IO;
    }
    static uint8_t networkInitialized;
    if (!networkInitialized)
    {
        if (RADIO_SDK(3, esp_netif_init()) != ESP_OK)
        {
            return HAL_IO;
        }
        esp_err_t event = RADIO_SDK(4, esp_event_loop_create_default());
        if (event != ESP_OK && event != ESP_ERR_INVALID_STATE)
        {
            return HAL_IO;
        }
        networkInitialized = 1;
    }
    /* The default helpers assert/abort on allocation or attach failure. Keep
     * radio admission recoverable instead of resetting the whole controller. */
    esp_netif_config_t netif_config;
    if (b->config.wifi_station)
    {
        netif_config = (esp_netif_config_t)ESP_NETIF_DEFAULT_WIFI_STA();
    }
    else
    {
        netif_config = (esp_netif_config_t)ESP_NETIF_DEFAULT_WIFI_AP();
    }
    RADIO_NOTE(5);
    esp_netif_t *netif = esp_netif_new(&netif_config);
    if (!netif)
    {
        return SYS_OUT_OF_MEMORY;
    }
    atomic_store(&b->netif, netif);
    atomic_store(&b->active, operation);
    esp_err_t attached;
    if (b->config.wifi_station)
    {
        attached = RADIO_SDK(6, esp_netif_attach_wifi_station(netif));
    }
    else
    {
        attached = RADIO_SDK(6, esp_netif_attach_wifi_ap(netif));
    }
    if (attached != ESP_OK)
    {
        return HAL_IO;
    }
    esp_err_t handlers;
    if (b->config.wifi_station)
    {
        handlers = RADIO_SDK(7, esp_wifi_set_default_wifi_sta_handlers());
    }
    else
    {
        handlers = RADIO_SDK(7, esp_wifi_set_default_wifi_ap_handlers());
    }
    if (handlers != ESP_OK)
    {
        return HAL_IO;
    }
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    if (RADIO_SDK(8, esp_wifi_init(&init)) != ESP_OK)
    {
        return HAL_IO;
    }
    b->initialized = 1;
    if (RADIO_SDK(9, esp_wifi_set_storage(WIFI_STORAGE_RAM)) != ESP_OK)
    {
        return HAL_IO;
    }
    if (RADIO_SDK(10,
                  esp_event_handler_instance_register(WIFI_EVENT,
                                                      ESP_EVENT_ANY_ID,
                                                      wifiEvent,
                                                      (void *)(uintptr_t)operation,
                                                      &b->wifiEvent)) != ESP_OK)
    {
        return HAL_IO;
    }
    b->wifiEventRegistered = 1;
    if (RADIO_SDK(10,
                  esp_event_handler_instance_register(IP_EVENT,
                                                      IP_EVENT_STA_GOT_IP,
                                                      wifiEvent,
                                                      (void *)(uintptr_t)operation,
                                                      &b->ipEvent)) != ESP_OK)
    {
        return HAL_IO;
    }
    b->ipEventRegistered = 1;
    wifi_config_t config = {0};
    size_t ssid = strlen(b->config.ssid);
    size_t password = strlen(b->config.password);
    if (b->config.wifi_station)
    {
        memcpy(config.sta.ssid, b->config.ssid, ssid);
        memcpy(config.sta.password, b->config.password, password);
        config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
        config.sta.pmf_cfg.capable = true;
    }
    else
    {
        memcpy(config.ap.ssid, b->config.ssid, ssid);
        memcpy(config.ap.password, b->config.password, password);
        config.ap.ssid_len = (uint8_t)ssid;
        config.ap.channel = 1;
        config.ap.max_connection = 1;
        config.ap.authmode = WIFI_AUTH_WPA2_PSK;
        config.ap.pmf_cfg.capable = true;
    }
    atomic_store(&b->reconnect, b->config.wifi_station);
    atomic_store(&b->ipReady, !b->config.wifi_station);
    int conditionMatches;
    if (b->config.wifi_station)
    {
        conditionMatches = (RADIO_SDK(11, esp_wifi_set_mode(WIFI_MODE_STA)) != ESP_OK) != 0;
    }
    else
    {
        conditionMatches = (RADIO_SDK(11, esp_wifi_set_mode(WIFI_MODE_AP)) != ESP_OK) != 0;
    }
    if (!conditionMatches)
    {
        if (b->config.wifi_station)
        {
            conditionMatches =
                (RADIO_SDK(12, esp_wifi_set_config(WIFI_IF_STA, &config)) != ESP_OK) != 0;
        }
        else
        {
            conditionMatches =
                (RADIO_SDK(12, esp_wifi_set_config(WIFI_IF_AP, &config)) != ESP_OK) != 0;
        }
    }
    if (conditionMatches)
    {
        return HAL_IO;
    }
    /* Keep RF entropy continuously available while issuing pairing/session
     * randomness; station modem sleep could otherwise gate the high-speed ADC. */
    if (b->config.wifi_station && RADIO_SDK(13, esp_wifi_set_ps(WIFI_PS_NONE)) != ESP_OK)
    {
        return HAL_IO;
    }
    if (RADIO_SDK(14, esp_wifi_start()) != ESP_OK)
    {
        return HAL_IO;
    }
    atomic_store(&b->entropyOperation, operation);
    memset(&config, 0, sizeof config);
    uint64_t now = (uint64_t)esp_timer_get_time();
    b->connectDeadline = now + 30000000u;
    b->retryAt = now;
    return ERR_OK;
}

static uint8_t addressReady(WifiBackend *b)
{
    if (!atomic_load(&b->ipReady))
    {
        return 0;
    }
    if (!b->config.wifi_station)
    {
        return 1;
    }
    wifi_ap_record_t access;
    esp_netif_ip_info_t info;
    esp_netif_t *netif = atomic_load(&b->netif);
    return netif && esp_wifi_sta_get_ap_info(&access) == ESP_OK &&
           !strncmp((const char *)access.ssid, b->config.ssid, 32) &&
           esp_netif_get_ip_info(netif, &info) == ESP_OK && info.ip.addr != 0;
}
#if defined(SBB_DIAG_RADIO_START_REASON) && SBB_DIAG_RADIO_START_REASON
static ErrorCode start(WifiBackend *b, uint32_t operation)
{
    const uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT | MALLOC_CAP_DMA;
    atomic_store(&sbb_radio_start_diag.capturing, 0);
    atomic_store(&sbb_radio_start_diag.failures, 0);
    sbb_radio_start_diag.step = 1;
    sbb_radio_start_diag.sdkError = ESP_OK;
    sbb_radio_start_diag.hal_error = ERR_OK;
    atomic_store(&sbb_radio_start_diag.disconnectedReason, 0);
    atomic_store(&sbb_radio_start_diag.disconnectedCount, 0);
    sbb_radio_start_diag.dmaBefore = heap_caps_get_free_size(caps);
    sbb_radio_start_diag.dmaLargest = heap_caps_get_largest_free_block(caps);
    sbb_radio_start_diag.callbackError = heap_caps_register_failed_alloc_callback(radioAllocFailed);
    atomic_store(&sbb_radio_start_diag.capturing, 1);
    ErrorCode error = radio_start_observed(b, operation);
    atomic_store(&sbb_radio_start_diag.capturing, 0);
    sbb_radio_start_diag.hal_error = error;
    sbb_radio_start_diag.dmaMinimum = heap_caps_get_minimum_free_size(caps);
    return error;
}
#endif
static void worker(void *arg)
{
    WifiBackend *b = arg;
    uint32_t attempted = 0;

    for (;;)
    {
        uint32_t wanted = atomic_load(&b->wanted);
        if (wanted != attempted)
        {
            stop(b);
            attempted = wanted;
            if (wanted)
            {
                ErrorCode err = start(b, wanted);
                if (err != ERR_OK)
                {
                    stop(b);
                    (void)radio_core_error(RADIO_WIFI, wanted, err);
                }
            }
        }
        if (wanted && atomic_load(&b->active) == wanted && atomic_load(&b->wanted) == wanted)
        {
            uint64_t now = (uint64_t)esp_timer_get_time();
            if (b->config.wifi_station && atomic_load(&b->reconnect) && now >= b->retryAt)
            {
                atomic_store(&b->reconnect, 0);
                (void)esp_wifi_connect();
                b->retryAt = now + 1000000u;
            }
            if (addressReady(b))
            {
                if (b->socket.listener < 0)
                {
                    ErrorCode err = radio_socket_start(&b->socket, wanted, b->config.port, 0);
                    if (err != ERR_OK)
                    {
                        stop(b);
                        (void)radio_core_error(RADIO_WIFI, wanted, err);
                    }
                }
                else
                {
                    ErrorCode err = radio_socket_pump(&b->socket);
                    if (err != ERR_OK && err != HAL_BUSY)
                    {
                        stop(b);
                        (void)radio_core_error(RADIO_WIFI, wanted, err);
                    }
                }
            }
            else
            {
                if (b->socket.listener >= 0)
                {
                    (void)radio_core_wait(RADIO_WIFI, wanted);
                    radio_socket_close(&b->socket);
                    b->connectDeadline = now + 30000000u;
                }
                if (now >= b->connectDeadline)
                {
                    stop(b);
                    (void)radio_core_error(RADIO_WIFI, wanted, HAL_TIMEOUT);
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(2));
    }
}

static ErrorCode ensureWorker(void)
{
    if (atomic_load(&backend))
    {
        return ERR_OK;
    }
    WifiBackend *created = NULL;
    ErrorCode err = hal_big_alloc(sizeof *created, (void **)&created);
    if (err != ERR_OK)
    {
        return err;
    }
    memset(created, 0, sizeof *created);
    radio_socket_init(&created->socket);
    /* Lifecycle is Comm-owned. Worker may run immediately using its private arg;
     * SDK callbacks cannot occur before connect publishes an operation. */
    if (xTaskCreatePinnedToCore(worker, "radio_wifi", 4096, created, 3, NULL, 0) != pdPASS)
    {
        (void)hal_big_free(created);
        return SYS_OUT_OF_MEMORY;
    }
    atomic_store(&backend, created);
    return ERR_OK;
}

ErrorCode hal_radio_enable(uint8_t on)
{
    ErrorCode err = radio_core_enable(on);
    if (err != ERR_OK)
    {
        return err;
    }
    if (!on)
    {
        WifiBackend *b = atomic_load(&backend);
        if (b)
        {
            atomic_store(&b->wanted, 0);
            atomic_store(&b->entropyOperation, 0);
        }
        radio_ble_disable();
    }
    return err;
}

ErrorCode hal_radio_status(uint8_t *enabled)
{
    return radio_core_status(enabled);
}

ErrorCode hal_radio_connect(RadioTransport kind, const RadioConfig *config)
{
    if ((unsigned)kind >= RADIO_TRANSPORT_COUNT)
    {
        return HAL_INVALID_PARAM;
    }
    if (kind == RADIO_BLE)
    {
        return radio_ble_connect();
    }
    uint8_t enabled = 0;
    (void)radio_core_status(&enabled);
    if (!enabled)
    {
        return HAL_FORBIDDEN;
    }
    ErrorCode created = ensureWorker();
    if (created != ERR_OK)
    {
        return created;
    }
    WifiBackend *b = atomic_load(&backend);
    if (!b)
    {
        return HAL_BUSY;
    }
    uint32_t operation = 0;
    ErrorCode err = radio_core_start(kind, config, &operation);
    if (err == ERR_OK)
    {
        atomic_store(&b->wanted, operation);
    }
    return err;
}

ErrorCode hal_radio_send(RadioTransport kind, uint32_t generation, const uint8_t *bytes,
                         uint16_t size, uint16_t *sent)
{
    return radio_core_send(kind, generation, bytes, size, sent);
}

ErrorCode hal_radio_receive(RadioEvent *event)
{
    return radio_core_receive(event);
}

ErrorCode hal_radio_link_status(RadioTransport kind, RadioStatus *status)
{
    return radio_core_link_status(kind, status);
}

ErrorCode hal_radio_disconnect(RadioTransport kind, uint32_t generation)
{
    if ((unsigned)kind >= RADIO_TRANSPORT_COUNT)
    {
        return HAL_INVALID_PARAM;
    }
    if (kind == RADIO_BLE)
    {
        return radio_ble_disconnect(generation);
    }
    WifiBackend *b = atomic_load(&backend);
    if (!b)
    {
        return HAL_BUSY;
    }
    return radio_core_detach(kind, atomic_load(&b->wanted), generation);
}

static void readEntropy(uint8_t *bytes, uint16_t len, void *context)
{
    (void)context;
    esp_fill_random(bytes, len);
}

ErrorCode hal_radio_random(uint8_t *bytes, uint16_t len)
{
    if (!bytes || !len || len > 64)
    {
        return HAL_INVALID_PARAM;
    }
    crypto_wipe(bytes, len);
    WifiBackend *b = atomic_load(&backend);
    if (b && radio_entropy_fill(&b->entropyOperation, &b->wanted, bytes, len, readEntropy, NULL) ==
                 ERR_OK)
    {
        return ERR_OK;
    }
    return radio_ble_random(bytes, len);
}

ErrorCode hal_radio_tx_pending(RadioTransport kind, uint32_t generation, uint16_t *bytes)
{
    return radio_core_tx_pending(kind, generation, bytes);
}

ErrorCode hal_radio_pairing_key(const uint8_t psk[32])
{
    return radio_ble_key(psk);
}
