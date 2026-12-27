/** Platform-private common stream bookkeeping. No SDK, security or Flow code. */
#pragma once
#include "hal_radio.h"
#define RADIO_RX_EVENTS 16u
#define RADIO_TX_BYTES 1024u
void radioCoreReset(void); /* simulator only, after HAL allocations are reset */
ErrorCode radio_core_enable(uint8_t on);
ErrorCode radio_core_status(uint8_t *enabled);
ErrorCode radio_core_start(RadioTransport transport, const RadioConfig *config,
                           uint32_t *operation);
ErrorCode radio_core_wait(RadioTransport transport, uint32_t operation);
ErrorCode radio_core_ready(RadioTransport transport, uint32_t operation);
ErrorCode radio_core_attach(RadioTransport transport, uint32_t operation, uint32_t *generation);
ErrorCode radio_core_detach(RadioTransport transport, uint32_t operation, uint32_t generation);
ErrorCode radio_core_error(RadioTransport transport, uint32_t operation, ErrorCode error);
ErrorCode radio_core_feed(RadioTransport transport, uint32_t operation, uint32_t generation,
                          const uint8_t *bytes, uint16_t length);
ErrorCode radio_core_send(RadioTransport transport, uint32_t generation, const uint8_t *bytes,
                          uint16_t length, uint16_t *sent);
ErrorCode radio_core_receive(RadioEvent *event);
ErrorCode radio_core_link_status(RadioTransport transport, RadioStatus *status);
ErrorCode radio_core_configuration(RadioTransport transport, uint32_t operation,
                                   RadioConfig *config);
ErrorCode radio_core_tx_peek(RadioTransport transport, uint32_t generation, uint8_t *bytes,
                             uint16_t capacity, uint16_t *length);
ErrorCode radio_core_tx_consume(RadioTransport transport, uint32_t generation, uint16_t length);

ErrorCode radio_core_tx_pending(RadioTransport transport, uint32_t generation, uint16_t *bytes);
