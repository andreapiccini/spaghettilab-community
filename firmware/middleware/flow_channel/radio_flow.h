#pragma once
#include "flow_channel.h"
/** Startup only, no allocation/RF. Private Comm-owned radio integration. */
ErrorCode flow_radio_init(void);
/** Physical USB control handler; no radio peer may configure or pair. */
void flow_radio_control(FlowChannel channel, const sbb_Frame *frame);

/** Comm only. Receive/handshake/MAC precedes any owner or dispatch mutation. */
void flow_radio_round(void);
void flow_radio_close_all(void);
void flow_radio_close(FlowChannel channel);
/** Called by Comm TX clear, with TX lock held: no HAL, Frame or callbacks. */
void flow_radio_clear_tx(void);
ErrorCode flow_radio_send(FlowChannel channel, uint64_t ticket, uint32_t epoch, const uint8_t *raw,
                          uint16_t length, uint16_t *accepted, uint8_t *pin);
/** Private dispatch boundary. Only radio_flow may pass MAC-verified bytes. */
sbb_Frame *flow_receive_scratch(void);
ErrorCode flow_channel_on_radio(FlowChannel channel, const uint8_t *raw, uint16_t len);
void flow_channel_radio_lost(FlowChannel channel);
