#pragma once
#include <stdatomic.h>
#include "hal_radio.h"
/** Comm-owned admission/credentials, SDK lifecycle belongs to private worker. */
ErrorCode radio_ble_connect(void);
void radio_ble_disable(void);
ErrorCode radio_ble_disconnect(uint32_t generation);
ErrorCode radio_ble_key(const uint8_t psk[32]);
ErrorCode radio_ble_random(uint8_t *bytes, uint16_t length);
