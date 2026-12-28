/** Flow transport; comm owns receive/link/subscription state. COM-02..06.
 * send/reply_result/dropped are callable from any context. Frame pointers
 * passed to handlers are valid only until the handler returns. */
#pragma once
#include <stdint.h>
#include "error_code.h"
#include "hal_comm.h"
#include "flow.pb.h"

typedef enum
{
    CHANNEL_USB,
    CHANNEL_CAN_TUNNEL,
    CHANNEL_WIFI,
    CHANNEL_BLE,
    CHANNEL_COUNT
} FlowChannel;

static inline uint8_t flow_channel_is_radio(FlowChannel channel)
{
    return channel == CHANNEL_WIFI || channel == CHANNEL_BLE;
}

static inline uint8_t flow_channel_is_gateway(FlowChannel channel)
{
    return channel == CHANNEL_USB || flow_channel_is_radio(channel);
}

/** Unsigned raw budget on CAN/radio: leaves security, CRC and COBS room for
 * a radio gateway without changing advertised application/storage capacities. */
#define FLOW_RADIO_RAW_MAX 558u

typedef enum
{
    PRIORITY_REPLY,
    PRIORITY_FAULT,
    PRIORITY_STOPPED,
    PRIORITY_STATUS,
    PRIORITY_EVENT,
    PRIORITY_VALUES,
    PRIORITY_LOG
} FlowPriority;

typedef void (*FlowHandler)(FlowChannel channel, const sbb_Frame *request);
typedef void (*LinkHook)(uint8_t linked);

/** App-owned loader admission is checked before cached replies and chunk ACKs.
 * Callbacks do not perform IO or renew permissions. Bind once during startup. */
typedef struct
{
    ErrorCode (*check)(FlowChannel channel, const sbb_Frame *request);
    void (*ack)(sbb_Ack *receipt);
    void (*result)(sbb_Result *receipt);
} FlowLoaderPolicy;

void flow_channel_set_loader_policy(const FlowLoaderPolicy *policy);

/** COM-02: startup once per boot, before other modules register handlers. */
ErrorCode flow_channel_init(HalQueue *comm_queue);
ErrorCode flow_channel_on_usb(const UsbEvent *event);
ErrorCode flow_channel_round(void);
ErrorCode flow_channel_register(uint16_t body_tag, FlowHandler handler);
ErrorCode flow_channel_reply_result(FlowChannel channel, uint32_t request_id, ErrorCode code,
                                    uint32_t position);
/** COM-03/CAN-04: copies encoded data; caller may reuse frame on return. */
ErrorCode flow_channel_send(FlowChannel channel, const sbb_Frame *frame, FlowPriority priority);
ErrorCode flow_channel_dropped(uint32_t *count);
/** Bounded shared encoding scratch for task-owned producers. Acquire clears
 * one Frame and locks it; pair every success with send_acquired or release.
 * Do not block, call Flow again or keep its pointer after unlocking. A send
 * copies encoded bytes even on retained traffic; rebuild on queue-full retry. */
sbb_Frame *flow_channel_frame_acquire(void);
ErrorCode flow_channel_send_acquired(FlowChannel channel, FlowPriority priority, uint32_t epoch,
                                     uint8_t retain);
void flow_channel_frame_release(void);

/** COM-05: register hooks during startup; a physical disconnect clears
 * accumulated bytes, remembered requests and Flow subscriptions. */
ErrorCode flow_channel_on_link(LinkHook hook);
ErrorCode flow_channel_linked(uint8_t *linked);
/** Atomic link/owner snapshot: only physical USB or authenticated radio Flow. */
uint8_t flow_channel_gateway_linked(void);

/** Session-scoped traffic. A retained Samples packet cannot be evicted; at
 * most one is queued so higher-priority replies keep space. Retry queue-full. */
/** Non-blocking invalidation token, advanced at session retirement start.
 * Does not signal completion of cleanup or replace locked TX access. */
uint32_t flow_channel_epoch(void);
ErrorCode flow_channel_send_session(FlowChannel channel, const sbb_Frame *frame,
                                    FlowPriority priority, uint32_t epoch, uint8_t retain);
uint8_t flow_channel_retained_pending(uint32_t epoch);

/** Any queued/partial TX bytes in this session (for orderly restart). */
uint8_t flow_channel_tx_pending(uint32_t epoch);

/** Startup binding; applied after deduplication, before a registered handler. */
typedef ErrorCode (*FlowRequestGuard)(const sbb_Frame *request);
void flow_channel_set_request_guard(FlowRequestGuard guard);

/** DBG-03: query one nonzero StoppedAt.sequence in a session. Completion
 * means all bytes accepted by HAL; pending includes partially sent frames. */
ErrorCode flow_channel_stop_state(uint8_t pt, uint32_t epoch, uint32_t sequence,
                                  uint8_t *pending_stop, uint8_t *delivered);

/** TOP-03: reliable notification pages retry priority eviction until the whole
 * page reaches HAL; independent of the retained Samples lease. */
ErrorCode flow_channel_diff_state(uint32_t epoch, uint32_t snapshot, uint8_t offset,
                                  uint8_t *pending, uint8_t *delivered);

/** CAN-04. Bind at startup, after Flow initialization, before contexts run.
 * Foreign USB requests preserve the original raw protobuf bytes. A successful
 * send reserves the request until on_tunnel_reply/tunnel_failed, in Comm.
 * The CAN adapter, not Flow, resolves and validates board identities. */
typedef ErrorCode (*TunnelSend)(uint64_t board, const uint8_t *frame_bytes, uint16_t len);
ErrorCode flow_channel_set_tunnel(TunnelSend send);
/** Endpoint output, called by Comm without a Flow lock. A ticket identifies
 * one immutable queued packet within epoch. Return ERR_OK only on delivery;
 * otherwise the packet stays queued and may be offered again. Notifications
 * require an acknowledgement from the USB-facing peer, not just CAN enqueue.
 * Calls for different tickets may interleave to preserve priority. */
typedef ErrorCode (*TunnelTransmit)(uint8_t node, const uint8_t *frame_bytes, uint16_t len,
                                    uint64_t ticket, uint32_t epoch);
void flow_channel_set_tunnel_transmit(TunnelTransmit transmit);
/** Comm only, after validating source identity/lifetime in the CAN adapter.
 * Empty bytes close/reset this owner's virtual session. Another active owner
 * receives HAL_BUSY. The first valid request opens a virtual link, including
 * ReadRows without a separate remote Hello. Never forwards a second hop. */
ErrorCode flow_channel_on_tunnel(uint8_t from_node, const uint8_t *frame_bytes, uint16_t len);
/** Comm only. Deliver a correlated foreign reply or release a failed transport
 * attempt. Failures are not cached as completed remote operations: a retry
 * can still retrieve a remote reply without repeating its side effects. */
ErrorCode flow_channel_on_tunnel_reply(uint64_t board, const uint8_t *frame_bytes, uint16_t len,
                                       uint32_t epoch);
ErrorCode flow_channel_tunnel_failed(uint64_t board, uint32_t request_id, uint32_t epoch,
                                     ErrorCode error);
FlowChannel flow_channel_active_channel(void);
uint8_t flow_channel_tunnel_node(void);

/** CAN-04 reverse notifications are never dispatched as commands. The source
 * UID must be in target_board. Eight explicit receipts survive queue eviction
 * and remain queryable until released; only DELIVERED authorizes a CAN ACK. */
typedef enum
{
    FLOW_DELIVERY_PENDING = 1,
    FLOW_DELIVERY_DELIVERED,
    FLOW_DELIVERY_EVICTED
} FlowDelivery;

ErrorCode flow_channel_on_tunnel_notification(uint64_t board, const uint8_t *raw, uint16_t len,
                                              uint32_t epoch, uint64_t *ticket);
ErrorCode flow_channel_delivery_state(uint32_t epoch, uint64_t ticket, FlowDelivery *state);
void flow_channel_release_delivery(uint32_t epoch, uint64_t ticket);
/** Comm only: a virtual notification's USB-facing peer acknowledged delivery.
 * Retires that CAN packet even if a newer higher-priority packet is selected. */
ErrorCode flow_channel_tunnel_delivered(uint32_t epoch, uint64_t ticket);
/** Tunnel-only Ping with request_id zero refreshes the existing virtual link
 * without occupying the client's request-id namespace or reply cache. */
ErrorCode flow_channel_tunnel_touch(uint8_t node);

/** Comm only: validates an incoming tunnel frame/controller without opening a
 * session or running a handler. Used before acknowledging deferred receipt. */
ErrorCode flow_channel_validate_tunnel(uint8_t node, const uint8_t *raw, uint16_t len);

/** Row status uses the shared encoder scratch; no full-Frame allocation. */
ErrorCode flow_channel_reply_rows(FlowChannel channel, uint32_t id, const sbb_RowsState *rows,
                                  uint32_t epoch);

/** FW-02 Comm: one boot outcome, retried after eviction/session loss until
 * fully delivered. Delivery survives logical session reset, not Flow init. */
ErrorCode flow_channel_boot_notice(ErrorCode error, uint32_t epoch);
ErrorCode flow_channel_boot_notice_state(uint32_t epoch, uint8_t *pending, uint8_t *delivered);

/** Comm lifecycle: quarantine radio commands during factory reset/committed update, retaining
 * only this owner's keys long enough to sign/drain its final Result. */
void flow_channel_retire_radio(uint32_t epoch, uint32_t request_id);
void flow_channel_retire_radio_finish(uint32_t epoch, uint32_t request_id);

/** Immutable local startup identity; unknown clears out and returns zero. */
uint8_t flow_channel_boot_identity(uint8_t out[16]);
uint64_t flow_local_id(void);
