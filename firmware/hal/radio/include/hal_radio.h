/** RAD-02/03: bounded byte streams for the single Flow controller.
 * Lifecycle/configuration belongs to Comm. SDK callbacks use platform-private
 * fenced operations; no callback dispatches Flow or touches flash.
 * Radio is disabled by default. This HAL does NOT authenticate Flow traffic. */
#pragma once
#include "error_code.h"
#include "hal_types.h"
/* Per-platform worker state bound, excluding SDK-owned INTERNAL allocations. */
#define HAL_RADIO_BACKEND_PSRAM_MAX 512u

typedef enum
{
    RADIO_WIFI,
    RADIO_BLE,
    RADIO_TRANSPORT_COUNT
} RadioTransport;

typedef enum
{
    RADIO_OFF,
    RADIO_STARTING,
    RADIO_LISTENING,
    RADIO_CONNECTED,
    RADIO_ERROR
} RadioState;

typedef struct
{
    uint8_t wifi_station;
    char ssid[33];
    char password[65];
    uint16_t port;
} RadioConfig;

typedef enum
{
    RADIO_DATA,
    RADIO_CONNECTED_EVENT,
    RADIO_DISCONNECTED_EVENT
} RadioEventKind;

typedef struct
{
    uint32_t generation;
    uint8_t kind;
    uint8_t transport;
    uint8_t length;
    uint8_t data[64];
} RadioEvent;

typedef struct
{
    uint32_t generation;
    uint8_t state;
    uint8_t connected;
    ErrorCode error;
} RadioStatus;

/** Off by default; on lazily reserves bounded HAL state. Off closes both links
 * and discards queued bytes. It never writes credentials or changes eFuses. */
ErrorCode hal_radio_enable(uint8_t on);
/** Admit asynchronous start. Wi-Fi requires SSID1..32, password8..63, port!=0.
 * BLE configuration is NULL. Existing transport must be disabled first. */
ErrorCode hal_radio_connect(RadioTransport transport, const RadioConfig *config);
/** Queue at most available capacity; *sent reports actual accepted bytes.
 * HAL_BUSY with sent0 is backpressure. Stale generations never transmit. */
ErrorCode hal_radio_send(RadioTransport transport, uint32_t generation, const uint8_t *bytes,
                         uint16_t length, uint16_t *sent);
/** Nonblocking bounded receive; HAL_BUSY means no event. Output unchanged then.
 * A new CONNECTED generation supersedes ALL prior stream bytes of that transport. */
ErrorCode hal_radio_receive(RadioEvent *event);
ErrorCode hal_radio_status(uint8_t *enabled);
ErrorCode hal_radio_link_status(RadioTransport transport, RadioStatus *status);
/** Close exactly that connection. A stale disconnect cannot close a new peer. */
ErrorCode hal_radio_disconnect(RadioTransport transport, uint32_t generation);

/** RAD-04, Comm-owned: bounded true hardware entropy only while a radio RF
 * operation is running. Off/start/stop race -> HAL_BUSY and output wiped.
 * SIM supplies deterministic test bytes, never hardware-quality entropy.
 * len1..64; never turns on ADC entropy or changes analog configuration. */
ErrorCode hal_radio_random(uint8_t *bytes, uint16_t len);
/** One32-byte pairing PSK at logical key0x0070 in a separate encrypted NVS
 * partition. Requires a preprovisioned protected hardware root. Missing root
 * or partition -> HAL_NOT_SUPPORTED; missing PSK -> HAL_UNKNOWN_ID. No
 * automatic eFuse provisioning, plaintext fallback or default-NVS erasure.
 * Getter clears output on every failure. Comm serializes these operations. */
ErrorCode hal_radio_secret_get(uint8_t psk[32]);
ErrorCode hal_radio_secret_set(const uint8_t psk[32]);
/** Revoke the entire radio-only partition, even if root is unavailable.
 * Missing partition is an idempotent success (old OTA layout). Never erases
 * calibration/default NVS. On error callers must keep radio disabled. */
ErrorCode hal_radio_secret_erase(void);

/** Snapshot of bytes still awaiting platform send; no receive/consume. */
ErrorCode hal_radio_tx_pending(RadioTransport transport, uint32_t generation, uint16_t *bytes);

/** Comm only, volatile BLE SMP credential derived from verified pairing PSK.
 * NULL invalidates it. Does not persist, start RF or grant Flow ownership. */
ErrorCode hal_radio_pairing_key(const uint8_t psk[32]);
