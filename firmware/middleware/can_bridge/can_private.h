/** CAN-01: all fields protected by transport lock unless called *_locked. */
#pragma once
#include "can_bridge.h"
#include "can_ids.h"
#include "canard.h"
#include "o1heap.h"
/*192 received application subjects plus protocol services. Startup uses fourteen
 * distinct subscriptions; RPCs add response subscriptions. The old200 total
 * silently left fewer than192 application slots once all modules were active. */
#define CAN_SUBSCRIPTIONS (192u + 20u)
#define CAN_PAYLOAD_MAX 602u
#define CAN_REQUESTS 8u
#define CAN_SESSIONS 256u
typedef struct {
 struct CanardRxSubscription rx;
 CanHandler handler; /* Generic message monitor may coexist with a port handler. */
 /* Request replay and message port callbacks are mutually exclusive by kind. */
 union {CanReplayHandler replay_handler;CanPortHandler port_handler;};
 uint32_t lifetime;uint8_t kind;
} CanSubscription;
/* Private metadata, not a wire layout. Three kinds, five-bit TID and one live
 * bit fit one byte; preserve all256 sessions without redundant byte fields. */
typedef struct {uint16_t port;uint8_t node;uint8_t kind:2,tid:5,used:1;} CanSession;
_Static_assert(sizeof(CanSession)==4,"CAN session metadata layout must remain bounded");
typedef struct {uint64_t deadline;CanHandler handler;uint16_t service;uint8_t node,tid,used,priority,attempts;uint8_t command[8];} CanPending;
typedef struct {uint64_t deadline,received_at;uint32_t serial;uint16_t service;uint8_t node,tid,priority,used;} CanResponse;
extern struct CanBridge {
 HalLock *lock;O1HeapInstance *heap;struct CanardInstance instance;struct CanardTxQueue tx;
 CanSubscription *subscriptions[CAN_SUBSCRIPTIONS];CanSession sessions[CAN_SESSIONS];CanPending pending[CAN_REQUESTS];CanResponse replies[CAN_REQUESTS];
 void *clock_state;
 void *management_routes,*tunnel_history;uint32_t management_serial;uint64_t tunnel_ready_after;
 void *command_history;uint64_t command_ready_after;uint32_t reply_serial;
 uint8_t uid[16],node,persist_node,persist_pending;uint32_t persist_version;
 uint64_t boot,heartbeat_due,peers[126];uint64_t tx_evicted,tx_expired;uint8_t heartbeat_sent;uint16_t topology_version;
 uint8_t probe_node,probe_tid,probe_active,probe_attempts;uint64_t probe_deadline;
} bridge;
ErrorCode can_push_locked(uint8_t kind,uint8_t node,uint16_t port,uint8_t priority,uint8_t tid,const uint8_t *data,uint16_t size,uint64_t deadline);
ErrorCode can_subscribe_locked(uint8_t kind,uint16_t port,uint16_t extent,CanHandler handler);
uint8_t can_next_tid_locked(uint8_t kind,uint8_t node,uint16_t port,uint8_t *tid);
void can_identity_receive(const struct CanardRxTransfer *transfer);
void can_identity_round(void);
ErrorCode can_identity_init(void);

unsigned can_evict_lower_locked(uint8_t priority);

ErrorCode can_signals_init(void);
void can_signals_round(void);
void can_purge_signals_locked(void);

ErrorCode can_receive_init(void);
void can_receive_round(void);

void can_purge_request_locked(uint8_t node,uint16_t service);

ErrorCode can_command_tid_ready_locked(uint8_t node,uint8_t tid);
void can_command_tid_used_locked(uint8_t node,uint8_t tid);
uint64_t can_command_guard_us(void);
unsigned can_response_permit_locked(uint8_t node,uint16_t service,uint8_t tid,uint8_t priority,uint8_t *created);

void can_management_init(void);

void can_tunnel_startup_reset(void);
ErrorCode can_tunnel_init(void);
void can_tunnel_comm_round(void);
ErrorCode can_identity_comm_round(void);

ErrorCode can_tunnel_tid_ready_locked(uint8_t node,uint8_t tid);
void can_tunnel_tid_used_locked(uint8_t node,uint8_t tid);
uint64_t can_tunnel_guard_us(void);

ErrorCode can_clock_network_init(void);
void can_clock_network_round(void);
/* Caller owns BridgeLock; validated peers timestamp has just changed. */
void can_clock_network_peers_changed_locked(void);
void can_clock_network_receive(const struct CanardRxTransfer *transfer);
ErrorCode can_clock_network_send_locked(uint64_t deadline,struct CanardMutableFrame *frame);
void can_purge_subject_locked(uint16_t subject);
void can_advance_tid_locked(uint8_t kind,uint8_t node,uint16_t port);

uint8_t can_clock_network_ready(void);
ErrorCode can_clock_network_stamp(uint64_t origin,uint16_t *wire,uint64_t *deadline,uint8_t *fresh);
ErrorCode can_clock_network_origin(uint16_t wire,uint64_t received_at,uint64_t *local,uint8_t *fresh);
ErrorCode can_publish_until(uint16_t subject,uint8_t priority,const uint8_t *data,uint16_t size,uint64_t deadline);

uint8_t can_clock_network_accept_frame_locked(const CanFrame *frame);

/* Snapshot lease and boot/phase fence. The guard exceeds the lease plus a
 *100ms old snapshot admission lifetime and10ms D34 delivery budget. */
#define CAN_CLOCK_DOMAIN_LEASE_US UINT64_C(3000000)
#define CAN_CLOCK_DOMAIN_GUARD_US UINT64_C(3200000)
ErrorCode can_receive_clock_domain(uint8_t node,uint8_t compatible,uint64_t received_at);
