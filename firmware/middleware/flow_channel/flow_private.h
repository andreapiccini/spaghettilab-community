/** Internal transport helpers. Backlog: COM-02..06. */
#pragma once
#include "flow_channel.h"
#include "internal_bus.h"
ErrorCode flow_tx_init(void);
#if defined(SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM) && SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM
/** Startup rollback before contexts can use this channel; never a live reset. */
void flow_tx_abort_init(void);
#endif
ErrorCode flow_tx_flush(void);
void flow_tx_clear(void);
ErrorCode flow_tx_reply_status(FlowChannel channel, uint32_t id, ErrorCode *status);
ErrorCode flow_reply_error(FlowChannel channel, uint32_t id, ErrorCode code);
ErrorCode flow_reply_ack(FlowChannel channel, uint32_t id, uint32_t next);
ErrorCode flow_bridge_init(void);
void flow_bridge_clear(void);
void flow_bridge_round(uint8_t linked);
void flow_handle_subscribe(FlowChannel channel, const sbb_Frame *request);
void flow_handle_write(FlowChannel channel, const sbb_Frame *request);

ErrorCode flow_tx_begin(FlowChannel channel, uint32_t request_id); /* COM-04 */

void flow_handle_black_box(FlowChannel channel, const sbb_Frame *request);

ErrorCode flow_black_box_init(void);

typedef struct
{
    uint32_t evicted;
    uint32_t deliveredLoss;
    uint32_t pendingLoss;
    uint8_t pending;
} FlowLogTxState;

ErrorCode flow_tx_log_state(FlowLogTxState *state);
ErrorCode flow_logs_init(void);
void flow_logs_round(uint8_t linked);

ErrorCode flow_tx_begin_target(FlowChannel channel, uint32_t id, uint64_t board);
ErrorCode flow_tx_external_reply(const sbb_Frame *frame, const uint8_t *raw, uint16_t len,
                                 uint64_t board, uint32_t epoch, uint8_t remember);
ErrorCode flow_tunnel_transmit(uint8_t node, const uint8_t *raw, uint16_t len, uint64_t ticket,
                               uint32_t epoch);
uint64_t flow_local_id(void);

ErrorCode flow_tx_unremembered(FlowChannel channel, const sbb_Frame *frame);

ErrorCode flow_tx_notification(const sbb_Frame *frame, const uint8_t *raw, uint16_t len,
                               uint32_t epoch, uint64_t *ticket);

/** Shared reply scratch; acquire clears it, send copies/encodes then unlocks. */
sbb_Frame *flow_reply_acquire(void);
ErrorCode flow_reply_send(FlowChannel channel, FlowPriority priority, uint32_t epoch);

ErrorCode flow_tx_boot_notice(FlowChannel channel, const sbb_Frame *frame, uint32_t epoch);

void flow_tx_retire(FlowChannel channel, uint32_t request_id);
