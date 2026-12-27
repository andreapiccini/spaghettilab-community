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

typedef struct
{
    struct CanardRxSubscription rx;
    CanHandler handler; /* Generic message monitor may coexist with a port handler. */

    /* Request replay and message port callbacks are mutually exclusive by kind. */
    union
    {
        CanReplayHandler replayHandler;
        CanPortHandler portHandler;
    };

    uint32_t lifetime;
    uint8_t kind;
} CanSubscription;

/* Private metadata, not a wire layout. Three kinds, five-bit TID and one live
 * bit fit one byte; preserve all256 sessions without redundant byte fields. */
typedef struct
{
    uint16_t port;
    uint8_t node;
    uint8_t kind : 2;
    uint8_t tid : 5;
    uint8_t used : 1;
} CanSession;

_Static_assert(sizeof(CanSession) == 4, "CAN session metadata layout must remain bounded");

typedef struct
{
    uint64_t deadline;
    CanHandler handler;
    uint16_t service;
    uint8_t node;
    uint8_t tid;
    uint8_t used;
    uint8_t priority;
    uint8_t attempts;
    uint8_t command[8];
} CanPending;

typedef struct
{
    uint64_t deadline;
    uint64_t receivedAt;
    uint32_t serial;
    uint16_t service;
    uint8_t node;
    uint8_t tid;
    uint8_t priority;
    uint8_t used;
} CanResponse;

extern struct CanBridge
{
    HalLock *lock;
    O1HeapInstance *heap;
    struct CanardInstance instance;
    struct CanardTxQueue tx;
    CanSubscription *subscriptions[CAN_SUBSCRIPTIONS];
    CanSession sessions[CAN_SESSIONS];
    CanPending pending[CAN_REQUESTS];
    CanResponse replies[CAN_REQUESTS];
    void *clockState;
    void *managementRoutes;
    void *tunnelHistory;
    uint32_t managementSerial;
    uint64_t tunnelReadyAfter;
    void *commandHistory;
    uint64_t commandReadyAfter;
    uint32_t replySerial;
    uint8_t uid[16];
    uint8_t node;
    uint8_t persistNode;
    uint8_t persistPending;
    uint32_t persistVersion;
    uint64_t boot;
    uint64_t heartbeatDue;
    uint64_t peers[126];
    uint64_t txEvicted;
    uint64_t txExpired;
    uint8_t heartbeatSent;
    uint16_t topology_version;
    uint8_t probeNode;
    uint8_t probeTid;
    uint8_t probeActive;
    uint8_t probeAttempts;
    uint64_t probeDeadline;
} bridge;

ErrorCode can_push_locked(uint8_t kind, uint8_t node, uint16_t port, uint8_t priority, uint8_t tid,
                          const uint8_t *data, uint16_t size, uint64_t deadline);
ErrorCode can_subscribe_locked(uint8_t kind, uint16_t port, uint16_t extent, CanHandler handler);
uint8_t can_next_tid_locked(uint8_t kind, uint8_t node, uint16_t port, uint8_t *tid);
void can_identity_receive(const struct CanardRxTransfer *transfer);
void can_identity_round(void);
ErrorCode can_identity_init(void);

unsigned can_evict_lower_locked(uint8_t priority);

ErrorCode can_signals_init(void);
void can_signals_round(void);
void can_purge_signals_locked(void);

ErrorCode can_receive_init(void);
void can_receive_round(void);

void can_purge_request_locked(uint8_t node, uint16_t service);

ErrorCode can_command_tid_ready_locked(uint8_t node, uint8_t tid);
void can_command_tid_used_locked(uint8_t node, uint8_t tid);
uint64_t can_command_guard_us(void);
unsigned can_response_permit_locked(uint8_t node, uint16_t service, uint8_t tid, uint8_t priority,
                                    uint8_t *created);

void can_management_init(void);

void can_tunnel_startup_reset(void);
ErrorCode can_tunnel_init(void);
void can_tunnel_comm_round(void);
ErrorCode can_identity_comm_round(void);

ErrorCode can_tunnel_tid_ready_locked(uint8_t node, uint8_t tid);
void can_tunnel_tid_used_locked(uint8_t node, uint8_t tid);
uint64_t can_tunnel_guard_us(void);

ErrorCode can_clock_network_init(void);
void can_clock_network_round(void);
void can_clock_network_receive(const struct CanardRxTransfer *transfer);
ErrorCode can_clock_network_send_locked(uint64_t deadline, struct CanardMutableFrame *frame);
void can_purge_subject_locked(uint16_t subject);
void can_advance_tid_locked(uint8_t kind, uint8_t node, uint16_t port);

uint8_t can_clock_network_ready(void);
ErrorCode can_clock_network_stamp(uint64_t origin, uint16_t *wire, uint64_t *deadline,
                                  uint8_t *fresh);
ErrorCode can_clock_network_origin(uint16_t wire, uint64_t receivedAt, uint64_t *local,
                                   uint8_t *fresh);
ErrorCode can_publish_until(uint16_t subject, uint8_t priority, const uint8_t *data, uint16_t size,
                            uint64_t deadline);

uint8_t can_clock_network_accept_frame_locked(const CanFrame *frame);

/* Snapshot lease and boot/phase fence. The guard exceeds the lease plus a
 *100ms old snapshot admission lifetime and10ms D34 delivery budget. */
#define CAN_CLOCK_DOMAIN_LEASE_US UINT64_C(3000000)
#define CAN_CLOCK_DOMAIN_GUARD_US UINT64_C(3200000)
ErrorCode can_receive_clock_domain(uint8_t node, uint8_t compatible, uint64_t receivedAt);
