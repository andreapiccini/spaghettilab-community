/** CAN-01: Cyphal/CAN Classic, bounded transfers and persistent identity. */
#pragma once
#include "error_code.h"
#include "hal_comm.h"
typedef void (*CanHandler)(uint8_t source_node, const uint8_t *payload, uint16_t len,
                           uint8_t transfer_id);
/** Startup only; all transport processing/callbacks run in CAN context.
 * publish/request/respond are thread-safe and copy their payloads before return.
 * A timed-out request calls its handler with NULL/0 and its transfer id.
 * Serialized payloads are at most 602 B: the 600 B Flow frame plus the
 * Tunnel DSDL array length. Up to eight requests and eight outstanding served
 * replies are tracked; respond must use a received request within one second.
 * Response priority matches that request; excess requests are dropped/logged.
 * Handlers must not block. No handler executes with the transport lock held. */
/** Startup only, before tasks, including Recovery where CAN stays disabled. */
void can_bridge_startup_reset(void);
ErrorCode can_bridge_init(HalQueue *can_queue);
ErrorCode can_bridge_on_frame(const CanFrame *frame);
ErrorCode can_bridge_round(void);
/** Comm only: persist identity changes without writing NVS from CAN. */
ErrorCode can_bridge_comm_round(void);
ErrorCode can_bridge_publish(uint16_t subject, uint8_t priority, const uint8_t *payload,
                             uint16_t len);
ErrorCode can_bridge_subscribe(uint16_t subject, uint16_t extent, CanHandler handler);
ErrorCode can_bridge_unsubscribe(uint16_t subject);
ErrorCode can_bridge_request(uint8_t node, uint16_t service, uint8_t priority,
                             const uint8_t *payload, uint16_t len, uint32_t timeout_ms,
                             CanHandler on_reply);
ErrorCode can_bridge_serve(uint16_t service, uint16_t extent, CanHandler on_request);
ErrorCode can_bridge_respond(uint8_t node, uint16_t service, uint8_t transfer_id,
                             const uint8_t *payload, uint16_t len);
ErrorCode can_bridge_node_id(uint8_t *node);

/** Locked status snapshot supplied by Comm; standard Cyphal health/mode. */
void can_bridge_status(uint8_t health, uint8_t mode, uint16_t topology_version);

/** CAN-03: a subject callback also carries the port and immutable subscription
 * lifetime captured at reassembly. Rebinding flushes partial old transfers. */
typedef void (*CanPortHandler)(uint8_t source, uint16_t port, uint32_t lifetime,
                               const uint8_t *payload, uint16_t len, uint8_t transfer_id);
ErrorCode can_bridge_subscribe_port(uint16_t subject, uint16_t extent, CanPortHandler handler,
                                    uint32_t lifetime);
/** Board index is 0..31 in topology discovery, node is 1..125. Configuration
 * must bind the expected source explicitly; frames never choose their owner. */
ErrorCode can_bridge_bind_source(uint8_t board_index, uint8_t node);
ErrorCode can_bridge_listen(uint16_t can_channel, uint16_t network);
ErrorCode can_bridge_forget_all(void);

ErrorCode can_bridge_unsubscribe_port(uint16_t subject, uint32_t lifetime);
ErrorCode can_bridge_unbind_source(uint8_t board_index);

/** TOP-01: cancellation suppresses the callback; a later reply cannot satisfy
 * a new identity query. Suspended sources keep configured routes for a
 * confirmed same-UID return; forget_all explicitly removes those routes. */
ErrorCode can_bridge_cancel_request(uint8_t node, uint16_t service);

/** DEV-04: same bounded RPC admission, returning the assigned wire transfer id.
 * Callers publish correlation metadata under their own lock before callbacks
 * can observe it. Failure leaves transfer_id untouched. */
ErrorCode can_bridge_request_tagged(uint8_t node, uint16_t service, uint8_t priority,
                                    const uint8_t *payload, uint16_t len, uint32_t timeout_ms,
                                    CanHandler on_reply, uint8_t *transfer_id);

/** DEV-04 opt-in duplicate notification. It never admits a second operation:
 * replay handlers may only return a cached result for this source/transfer id.
 * Callbacks run in CAN context outside the transport lock. */
typedef void (*CanReplayHandler)(uint8_t source, uint8_t transfer_id);
ErrorCode can_bridge_serve_replay(uint16_t service, uint16_t extent, CanHandler on_request,
                                  CanReplayHandler on_repeat);
/** Repeat the immutable eight-byte DeviceCommand with its original transfer id,
 * priority and deadline. At most D35 attempts including initial admission. */
ErrorCode can_bridge_retry_command(uint8_t node, uint8_t transfer_id);

/** DEV-04 startup/node-change resynchronization guard. */
uint8_t can_bridge_commands_ready(void);

/** DEV-04 absolute local deadline, avoiding millisecond rounding extensions. */
ErrorCode can_bridge_request_until(uint8_t node, uint16_t service, uint8_t priority,
                                   const uint8_t *payload, uint16_t len, uint64_t deadline_us,
                                   CanHandler on_reply, uint8_t *transfer_id);

/** DEV-04 server permit generation, captured by the CAN callback. A stale
 * Runtime reply/cleanup cannot consume a new request's same source/TID. */
uint32_t can_bridge_response_token(uint8_t node, uint16_t service, uint8_t transfer_id);
ErrorCode can_bridge_respond_tagged(uint8_t node, uint16_t service, uint8_t transfer_id,
                                    uint32_t token, const uint8_t *payload, uint16_t len);
void can_bridge_abandon_response(uint8_t node, uint16_t service, uint8_t transfer_id,
                                 uint32_t token);

/** Local timestamp of the request's first CAN frame, fenced by permit token. */
uint64_t can_bridge_response_received_at(uint8_t node, uint16_t service, uint8_t transfer_id,
                                         uint32_t token);

/** CAN-04 management routes are independent of committed topology and device
 * compatibility: Flow must reach a confirmed board to configure/update it.
 * Discovery supplies only validated GetInfo identities. Board indices 1..31
 * are stable inventory slots, not CAN node IDs. Lifetime changes on identity
 * confirmation after loss/reboot/move, never on a topology version change.
 * Lookups are snapshots; consumers must recheck lifetime before dispatch/reply.
 * A route expires at three seconds even before discovery runs its loss round. */
typedef struct
{
    uint64_t unique_id;
    uint64_t confirmed_at_us;
    uint32_t lifetime;
    uint8_t node;
} CanManagementPeer;

ErrorCode can_bridge_confirm_management_peer(uint8_t board_index, uint64_t unique_id, uint8_t node,
                                             uint64_t last_seen_us);
void can_bridge_forget_management_peer(uint8_t board_index);
ErrorCode can_bridge_management_peer(uint64_t unique_id, CanManagementPeer *peer);
ErrorCode can_bridge_management_source(uint8_t node, CanManagementPeer *peer);

/** CAN-04: 3.001 s wire-ID resynchronization after boot/local node changes. */
uint8_t can_bridge_tunnels_ready(void);
/** Cancels only the still-active assigned TID; never a newer same-node RPC. */
ErrorCode can_bridge_cancel_request_tagged(uint8_t node, uint16_t service, uint8_t transfer_id);

/** CAN callback only: immutable HAL arrival time of the currently dispatched
 * message's first frame. Invalid outside its matching source/subject callback.
 * Permits management consumers to fence pre-GetInfo queued announcements. */
ErrorCode can_bridge_message_received_at(uint8_t source, uint16_t subject, uint64_t *at_us);

/** Network common clock is separate from local monotonic timeout time. BUSY
 * until initialized; decoding returns local origin and synchronization freshness. */
ErrorCode can_bridge_common_time(uint64_t local_us, uint64_t *common_us);
ErrorCode can_bridge_origin_time(uint16_t wire_ms, uint64_t *local_us, uint8_t *fresh);
