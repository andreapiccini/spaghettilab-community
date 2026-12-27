#pragma once
#include <stdint.h>
#include "error_code.h"
#define RADIO_BLE_FRAGMENT_MAX 244u
#define RADIO_BLE_SERVICE_UUID "8f6e0001-52d3-4f4a-9e43-535042424c45"
#define RADIO_BLE_RX_UUID "8f6e0002-52d3-4f4a-9e43-535042424c45"
#define RADIO_BLE_TX_UUID "8f6e0003-52d3-4f4a-9e43-535042424c45"
/** Separate20-bit SMP credential; never replaces128-bit Flow pairing. */
ErrorCode radio_ble_passkey(const uint8_t psk[32], uint64_t uid, uint32_t *pin);
