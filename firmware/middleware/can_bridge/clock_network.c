/** Network clock binding. All state under bridge.lock; no IRQ uses this state.
 * Common time never replaces HAL monotonic time. A cold physical Flow owner
 * inherits a mapped witness, or surveys every live peer before creating time.
 */
#include <math.h>
#include <string.h>
#include "can_private.h"
#include "clock_core.h"
#include "hal_platform_services.h"
#include "flow_channel.h"
#include "error_codes.h"
#include "decisions.h"
#include "spaghetti/ClockWitness_1_0.h"
#include "spaghetti/ClockDomain_1_0.h"
#include "uavcan/time/GetSynchronizationMasterInfo_0_1.h"
#define CLOCK_BOOT_GUARD_US UINT64_C(3000000)
#define CLOCK_CENSUS_US UINT64_C(32000000)
#define CLOCK_PEER_LEASE_US UINT64_C(3000000)
#define CLOCK_QUERY_US UINT64_C(100000)
/* Standard period max1s; reserve100ms for admission/arbitration variation. */
#define CLOCK_PUBLISH_US UINT64_C(900000)

typedef struct
{
    CanClock core;
    uint64_t censusAt;
    uint64_t nextQuery;
    uint64_t challenge;
    uint64_t nextPublish;
    uint64_t readyAt;
    uint64_t domainAt;
    int64_t domainPhase;
    uint32_t queuedTicket;
    uint32_t hal_ticket;
    uint8_t verified[16];
    uint8_t known[16];
    uint8_t queryNode;
    uint8_t queryTid;
    uint8_t queryPending : 1;
    uint8_t domainValid : 1;
    uint8_t announced : 1;
    uint8_t lowerOwner;
    uint8_t queuedTid;
    uint8_t querySequence;
    uint8_t scanNode;
} ClockNetwork;

_Static_assert(sizeof(ClockNetwork) <= 224, "clock binding state must remain bounded");

static ClockNetwork *clockState(void)
{
    return bridge.clockState;
}

/* A phase discontinuity changes the interpretation of queued16-bit stamps.
 * Discard encoded Canard items and fence old HAL/RX lifetimes without changing
 * immutable local sample origins or local timers. Caller owns bridge.lock. */
static void fenceEpochLocked(ClockNetwork *s, uint64_t now)
{
    if (s->core.pending)
    {
        (void)can_clock_reject_tx(&s->core, s->core.pending);
    }
    s->core.previousTxValid = 0;
    can_purge_signals_locked();
    can_purge_subject_locked(CAN_TIME_SYNC_SUBJECT);
    s->queuedTicket = 0;
    s->readyAt = now + CAN_CLOCK_DOMAIN_GUARD_US;
    s->nextPublish = now;
    s->domainPhase = s->core.phase;
    s->domainValid = 1;
    s->announced = 0;
    s->domainAt = 0;
    memset(s->verified, 0, sizeof s->verified);
}

static uint8_t physicalOwner(void)
{
    return flow_channel_gateway_linked();
}

static uint8_t bit(const uint8_t *map, unsigned n)
{
    return (map[n / 8] >> (n % 8)) & 1;
}

static void set(uint8_t *map, unsigned n)
{
    map[n / 8] |= (uint8_t)(1u << (n % 8));
}

ErrorCode can_clock_network_init(void)
{
    ClockNetwork *s;
    ErrorCode err = hal_big_alloc(sizeof *s, (void **)&s);
    if (err != ERR_OK)
    {
        return err;
    }
    memset(s, 0, sizeof *s);
    can_clock_init(&s->core, bridge.node);
    s->censusAt = bridge.boot + CLOCK_BOOT_GUARD_US;
    bridge.clockState = s;
    err = can_subscribe_locked(CanardTransferKindMessage, CAN_TIME_SYNC_SUBJECT, 8, NULL);
    if (err == ERR_OK)
    {
        err = can_subscribe_locked(CanardTransferKindMessage, CAN_CLOCK_DOMAIN_SUBJECT, 9, NULL);
    }
    if (err == ERR_OK)
    {
        err = can_subscribe_locked(CanardTransferKindRequest, CAN_CLOCK_WITNESS_SERVICE, 9, NULL);
    }
    if (err == ERR_OK)
    {
        err = can_subscribe_locked(
            CanardTransferKindResponse, CAN_CLOCK_WITNESS_SERVICE, CAN_PAYLOAD_MAX, NULL);
    }
    if (err == ERR_OK)
    {
        err =
            can_subscribe_locked(CanardTransferKindRequest, CAN_TIME_MASTER_INFO_SERVICE, 1, NULL);
    }
    return err;
}

uint8_t can_clock_network_ready(void)
{
    if (!bridge.lock)
    {
        return 0;
    }
    hal_lock(bridge.lock);
    ClockNetwork *s = clockState();
    uint8_t ready = s && s->core.mapped && s->announced && !bridge.probeActive &&
                    hal_time_us() >= s->readyAt &&
                    hal_time_us() - bridge.boot >= CAN_CLOCK_DOMAIN_GUARD_US;
    hal_unlock(bridge.lock);
    return ready;
}

ErrorCode can_bridge_common_time(uint64_t local, uint64_t *common)
{
    if (!bridge.lock || !common)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(bridge.lock);
    ClockNetwork *s = clockState();
    ErrorCode err;
    if (s)
    {
        err = can_clock_common(&s->core, local, common);
    }
    else
    {
        err = HAL_BUSY;
    }
    hal_unlock(bridge.lock);
    return err;
}

ErrorCode can_clock_network_stamp(uint64_t origin, uint16_t *wire, uint64_t *deadline,
                                  uint8_t *fresh)
{
    if (!bridge.lock || !wire || !deadline || !fresh)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(bridge.lock);
    ClockNetwork *s = clockState();
    uint64_t now = hal_time_us();
    uint64_t sample;
    uint64_t common;
    uint64_t limit;
    ErrorCode err;
    if (s && now >= s->readyAt)
    {
        err = can_clock_common(&s->core, origin, &sample);
    }
    else
    {
        err = HAL_BUSY;
    }
    if (err == ERR_OK)
    {
        err = can_clock_common(&s->core, now, &common);
    }
    if (err == ERR_OK)
    {
        uint64_t ms = sample / 1000;
        if (sample > common || origin > now || ms > UINT64_MAX / 1000 - 32768)
        {
            err = SYS_INVALID_VALUE;
        }
        else
        {
            err = can_clock_local(&s->core, (ms + 32768) * 1000, &limit);
        }
        /* Allow the bounded witness snapshot RTT plus the declared D34
         * delivery budget; actual clock/ISR accuracy is a hardware gate. */
        uint64_t guard = CLOCK_QUERY_US + (uint64_t)D34_CAN_FAST_LATENCY_MS * 1000u;
        if (err == ERR_OK)
        {
            if (limit <= guard || limit - guard <= now)
            {
                err = SYS_INVALID_VALUE;
            }
            else
            {
                *wire = (uint16_t)ms;
                if (limit - guard - now < 1000000)
                {
                    *deadline = limit - guard;
                }
                else
                {
                    *deadline = now + 1000000;
                }
                *fresh = can_clock_fresh(&s->core, now);
            }
        }
    }
    hal_unlock(bridge.lock);
    return err;
}

ErrorCode can_clock_network_origin(uint16_t wire, uint64_t receivedAt, uint64_t *local,
                                   uint8_t *fresh)
{
    if (!bridge.lock || !local || !fresh)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(bridge.lock);
    uint64_t now = hal_time_us();
    ClockNetwork *s = clockState();
    ErrorCode err;
    if (receivedAt > now)
    {
        err = HAL_INVALID_PARAM;
    }
    else
    {
        if (!s || receivedAt < s->readyAt)
        {
            err = HAL_BUSY;
        }
        else
        {
            err = can_clock_decode_ms(&s->core, wire, receivedAt, local);
        }
    }
    if (err == ERR_OK)
    {
        /* Expansion alone can produce a plausible future timestamp. Compare
         * against original RX, never delayed processing time. Retain bounded
         * bootstrap uncertainty without relabeling its origin or quality GOOD. */
        if (*local > receivedAt && *local - receivedAt > CAN_CLOCK_SNAPSHOT_US)
        {
            err = COM_INVALID_MESSAGE;
        }
        else
        {
            *fresh = can_clock_fresh(&s->core, now) && *local <= receivedAt;
        }
    }
    hal_unlock(bridge.lock);
    return err;
}

ErrorCode can_bridge_origin_time(uint16_t wire, uint64_t *local, uint8_t *fresh)
{
    return can_clock_network_origin(wire, hal_time_us(), local, fresh);
}

static void announceDomainLocked(ClockNetwork *s, uint64_t now, uint8_t force)
{
    if (!s || !s->core.mapped || bridge.probeActive)
    {
        return;
    }
    uint8_t stable = now >= s->readyAt && now - bridge.boot >= CAN_CLOCK_DOMAIN_GUARD_US;
    if (!force && now < s->domainAt && (s->announced || !stable))
    {
        return;
    }
    if (force && s->domainAt && now < s->domainAt - 1000000 + CLOCK_QUERY_US)
    {
        return;
    }
    uint64_t common;
    if (can_clock_common(&s->core, now, &common) != ERR_OK || common > CAN_CLOCK_WIRE_MAX)
    {
        return;
    }
    spaghetti_ClockDomain_1_0 domain = {.common_microsecond = common, .stable = stable};
    uint8_t bytes[8];
    uint8_t tid;
    size_t n = sizeof bytes;
    if (spaghetti_ClockDomain_1_0_serialize_(&domain, bytes, &n) < 0 ||
        !can_next_tid_locked(CanardTransferKindMessage, 0, CAN_CLOCK_DOMAIN_SUBJECT, &tid))
    {
        return;
    }
    if (can_push_locked(CanardTransferKindMessage,
                        0,
                        CAN_CLOCK_DOMAIN_SUBJECT,
                        CAN_CLOCK_DOMAIN_PRIORITY,
                        tid,
                        bytes,
                        (uint16_t)n,
                        now + CLOCK_QUERY_US) == ERR_OK)
    {
        can_advance_tid_locked(CanardTransferKindMessage, 0, CAN_CLOCK_DOMAIN_SUBJECT);
        s->domainAt = now + 1000000;
        if (domain.stable)
        {
            s->announced = 1;
        }
    }
}

static void witnessTimeout(uint8_t node, const uint8_t *data, uint16_t size, uint8_t tid)
{
    (void)size;
    (void)data;
    hal_lock(bridge.lock);
    ClockNetwork *s = clockState();
    if (s && s->queryPending && s->queryNode == node && s->queryTid == tid)
    {
        s->queryPending = 0;
        s->nextQuery = hal_time_us() + CLOCK_QUERY_US;
    }
    hal_unlock(bridge.lock);
}

void can_clock_network_receive(const struct CanardRxTransfer *t)
{
    uint64_t now = hal_time_us();
    const struct CanardTransferMetadata *m = &t->metadata;
    if (m->transfer_kind == CanardTransferKindMessage && m->port_id == CAN_TIME_SYNC_SUBJECT)
    {
        if (t->payload.size != 7)
        {
            return;
        }
        hal_lock(bridge.lock);
        ClockNetwork *s = clockState();
        if (s)
        {
            uint8_t mapped = s->core.mapped;
            ErrorCode accepted = can_clock_receive(&s->core,
                                                   m->remote_node_id,
                                                   m->transfer_id,
                                                   t->payload.data,
                                                   t->timestamp_usec,
                                                   hal_time_us());
            int conditionMatches;
            conditionMatches = (accepted == ERR_OK) != 0;
            if (conditionMatches)
            {
                conditionMatches = (mapped) != 0;
            }
            if (conditionMatches)
            {
                conditionMatches = (s->domainValid) != 0;
            }
            if (conditionMatches)
            {
                if (s->core.phase >= s->domainPhase)
                {
                    conditionMatches = (((uint64_t)s->core.phase - (uint64_t)s->domainPhase) >
                                        CAN_CLOCK_SNAPSHOT_US) != 0;
                }
                else
                {
                    conditionMatches = (((uint64_t)s->domainPhase - (uint64_t)s->core.phase) >
                                        CAN_CLOCK_SNAPSHOT_US) != 0;
                }
            }
            if (conditionMatches)
            {
                fenceEpochLocked(s, now);
            }
            if (s->core.mapped && !s->domainValid)
            {
                s->domainPhase = s->core.phase;
                s->domainValid = 1;
            }
            if (!s->core.mapped && m->remote_node_id != bridge.node &&
                (accepted == ERR_OK || accepted == HAL_BUSY))
            {
                set(s->known, m->remote_node_id);
            }
        }
        hal_unlock(bridge.lock);
        return;
    }
    if (m->transfer_kind == CanardTransferKindMessage && m->port_id == CAN_CLOCK_DOMAIN_SUBJECT)
    {
        if (t->payload.size != 8 || ((const uint8_t *)t->payload.data)[7] & 0xfe ||
            m->remote_node_id < 1 || m->remote_node_id > 125 || m->remote_node_id == bridge.node ||
            t->timestamp_usec > now || now - t->timestamp_usec >= CLOCK_QUERY_US)
        {
            return;
        }
        spaghetti_ClockDomain_1_0 domain;
        size_t n = t->payload.size;
        if (spaghetti_ClockDomain_1_0_deserialize_(&domain, t->payload.data, &n) < 0)
        {
            return;
        }
        uint8_t compatible = 0;
        hal_lock(bridge.lock);
        ClockNetwork *s = clockState();
        uint64_t current;
        if (s)
        {
            set(s->known, m->remote_node_id);
            if (can_clock_common(&s->core, t->timestamp_usec, &current) == ERR_OK)
            {
                uint64_t delta;
                if (current >= domain.common_microsecond)
                {
                    delta = current - domain.common_microsecond;
                }
                else
                {
                    delta = domain.common_microsecond - current;
                }
                compatible = domain.stable && t->timestamp_usec >= s->readyAt &&
                             delta <= CAN_CLOCK_SNAPSHOT_US;
                if (domain.common_microsecond > current && delta > CAN_CLOCK_SNAPSHOT_US)
                {
                    s->verified[m->remote_node_id / 8] &= (uint8_t)~(1u << (m->remote_node_id % 8));
                }
            }
        }
        hal_unlock(bridge.lock);
        (void)can_receive_clock_domain(m->remote_node_id, compatible, t->timestamp_usec);
        return;
    }
    if (m->transfer_kind == CanardTransferKindMessage && m->port_id == 7509 &&
        m->remote_node_id > 0 && m->remote_node_id <= 125)
    {
        hal_lock(bridge.lock);
        ClockNetwork *s = clockState();
        if (s && m->remote_node_id != bridge.node && bridge.peers[m->remote_node_id] == now + 1)
        {
            set(s->known, m->remote_node_id);
        }
        hal_unlock(bridge.lock);
        return;
    }
    if (m->transfer_kind == CanardTransferKindRequest && m->port_id == CAN_CLOCK_WITNESS_SERVICE)
    {
        if (t->payload.size != 8 || t->timestamp_usec > now ||
            now - t->timestamp_usec >= CLOCK_QUERY_US)
        {
            return;
        }
        spaghetti_ClockWitness_Request_1_0 request;
        size_t n = t->payload.size;
        if (spaghetti_ClockWitness_Request_1_0_deserialize_(&request, t->payload.data, &n) < 0)
        {
            return;
        }
        spaghetti_ClockWitness_Response_1_0 reply = {.challenge = request.challenge,
                                                     .authority = physicalOwner()};
        hal_lock(bridge.lock);
        ClockNetwork *s = clockState();

        for (unsigned i = 0; i < 8; i++)
        {
            reply.unique_id |= (uint64_t)bridge.uid[i] << (8 * i);
        }
        uint64_t common = 0;
        if (s && can_clock_common(&s->core, now, &common) == ERR_OK && common <= CAN_CLOCK_WIRE_MAX)
        {
            reply.mapped = true;
            reply.common_microsecond = common;
        }
        announceDomainLocked(s, now, 1);
        hal_unlock(bridge.lock);
        uint8_t bytes[24];
        n = sizeof bytes;
        if (spaghetti_ClockWitness_Response_1_0_serialize_(&reply, bytes, &n) >= 0)
        {
            (void)can_bridge_respond(
                m->remote_node_id, CAN_CLOCK_WITNESS_SERVICE, m->transfer_id, bytes, (uint16_t)n);
        }
        return;
    }
    if (m->transfer_kind == CanardTransferKindResponse && m->port_id == CAN_CLOCK_WITNESS_SERVICE)
    {
        if (t->payload.size != 24 || ((const uint8_t *)t->payload.data)[23] & 0xfc ||
            t->timestamp_usec > now || now - t->timestamp_usec >= CLOCK_QUERY_US)
        {
            return;
        }
        spaghetti_ClockWitness_Response_1_0 reply;
        size_t n = t->payload.size;
        if (spaghetti_ClockWitness_Response_1_0_deserialize_(&reply, t->payload.data, &n) < 0 ||
            !reply.unique_id || (!reply.mapped && reply.common_microsecond))
        {
            return;
        }
        CanManagementPeer known;
        uint8_t knownUid = can_bridge_management_source(m->remote_node_id, &known) == ERR_OK;
        if (knownUid && known.unique_id != reply.unique_id)
        {
            return;
        }
        hal_lock(bridge.lock);
        ClockNetwork *s = clockState();
        if (s && s->queryPending && s->queryNode == m->remote_node_id &&
            s->queryTid == m->transfer_id && s->challenge == reply.challenge &&
            now >= s->nextQuery - CLOCK_QUERY_US && now < s->nextQuery)
        {
            s->queryPending = 0;
            s->nextQuery = now + CLOCK_QUERY_US;
            if (reply.mapped && !s->core.mapped)
            {
                /* Snapshot inheritance, not a precision TX observation. Subsequent
                 * standard7168 messages establish the phase of other nodes. */
                (void)can_clock_inherit_epoch(
                    &s->core, t->timestamp_usec, reply.common_microsecond);
                set(s->verified, m->remote_node_id);
            }
            else if (reply.mapped)
            {
                uint64_t current;
                if (can_clock_common(&s->core, t->timestamp_usec, &current) == ERR_OK &&
                    reply.common_microsecond > current &&
                    reply.common_microsecond - current > CAN_CLOCK_SNAPSHOT_US &&
                    can_clock_advance_epoch(
                        &s->core, t->timestamp_usec, reply.common_microsecond) == ERR_OK)
                {
                    /* Already admitted old-domain values have <=1s original
                     * lifetimes. Purge Canard and wait beyond that lifetime
                     * before admitting new-domain values. HAL deadlines remain
                     * authoritative; this is not physical timing certification. */
                    fenceEpochLocked(s, now);
                }
                set(s->verified, m->remote_node_id);
            }
            else if (!reply.mapped)
            {
                set(s->verified, m->remote_node_id);
                if (!s->core.mapped && reply.authority && m->remote_node_id < bridge.node &&
                    (!s->lowerOwner || m->remote_node_id < s->lowerOwner))
                {
                    s->lowerOwner = m->remote_node_id;
                    s->nextQuery = now + CAN_CLOCK_PERIOD_US;
                }
            }
        }
        hal_unlock(bridge.lock);
        return;
    }
    if (m->transfer_kind == CanardTransferKindRequest &&
        m->port_id == CAN_TIME_MASTER_INFO_SERVICE && !t->payload.size)
    {
        uavcan_time_GetSynchronizationMasterInfo_Response_0_1 reply = {.error_variance = INFINITY};
        reply.time_system.value = uavcan_time_TimeSystem_0_1_MONOTONIC_SINCE_BOOT;
        uint8_t bytes
            [uavcan_time_GetSynchronizationMasterInfo_Response_0_1_SERIALIZATION_BUFFER_SIZE_BYTES_];
        size_t n = sizeof bytes;
        if (uavcan_time_GetSynchronizationMasterInfo_Response_0_1_serialize_(&reply, bytes, &n) >=
            0)
        {
            (void)can_bridge_respond(m->remote_node_id,
                                     CAN_TIME_MASTER_INFO_SERVICE,
                                     m->transfer_id,
                                     bytes,
                                     (uint16_t)n);
        }
    }
}

/* Caller owns bridge.lock and Canard frame. Exactly one single-frame clock
 * publication can be pending. Results are consumed even after owner/node loss. */
ErrorCode can_clock_network_send_locked(uint64_t deadline, struct CanardMutableFrame *frame)
{
    ClockNetwork *s = clockState();
    if (!s || !s->queuedTicket || s->hal_ticket || !s->core.publisher ||
        s->core.pending != s->queuedTicket || frame->payload.size != 8 ||
        (((uint8_t *)frame->payload.data)[7] & 31) != s->queuedTid ||
        (frame->extended_can_id & 127) != s->core.local)
    {
        return HAL_FORBIDDEN;
    }
    ErrorCode err = hal_can_send_until(
        frame->extended_can_id, frame->payload.data, 8, deadline, s->queuedTicket);
    if (err == ERR_OK)
    {
        s->hal_ticket = s->queuedTicket;
        s->queuedTicket = 0;
    }
    else if (err != HAL_QUEUE_FULL && err != HAL_BUSY)
    {
        (void)can_clock_reject_tx(&s->core, s->queuedTicket);
        s->queuedTicket = 0;
    }
    return err;
}

/* Only the one admitted witness can allocate response reassembly. Old,
 * unrelated or wrong-TID responses cannot fill the fixed Canard arena. */
uint8_t can_clock_network_accept_frame_locked(const CanFrame *frame)
{
    uint32_t id = frame->id;
    if (!(id & (1u << 25)) || (id & (1u << 24)) || ((id >> 14) & 511) != CAN_CLOCK_WITNESS_SERVICE)
    {
        return 1;
    }
    ClockNetwork *s = clockState();
    uint64_t now = hal_time_us();
    return s && s->queryPending && frame->len && ((id >> 7) & 127) == bridge.node &&
           (id & 127) == s->queryNode && (frame->data[frame->len - 1] & 31) == s->queryTid &&
           now >= s->nextQuery - CLOCK_QUERY_US && now < s->nextQuery;
}

/* One internal query stream, spaced at least100ms between admissions, gives
 * every five-bit TID a >=3.2s reuse interval (greater than Cyphal's2s horizon).
 * It avoids retaining up to125 destination sessions merely for bootstrap. */
static ErrorCode requestWitness(uint8_t node, const uint8_t bytes[8], uint64_t now, uint8_t *tid)
{
    hal_lock(bridge.lock);
    ClockNetwork *s = clockState();
    unsigned slot = CAN_REQUESTS;
    ErrorCode err = ERR_OK;

    for (unsigned i = 0; i < CAN_REQUESTS; i++)
    {
        if (!bridge.pending[i].used && slot == CAN_REQUESTS)
        {
            slot = i;
        }
        if (bridge.pending[i].used && bridge.pending[i].node == node &&
            bridge.pending[i].service == CAN_CLOCK_WITNESS_SERVICE)
        {
            err = HAL_BUSY;
        }
    }
    if (!s || slot == CAN_REQUESTS)
    {
        err = CAN_QUEUE_FULL;
    }
    if (hal_time_us() >= now + CLOCK_QUERY_US)
    {
        err = IO_TIMEOUT;
    }
    if (err == ERR_OK)
    {
        /* RPC nonce/own deadline fence the response. Retain one receive session,
         * not a permanent source session for every bootstrap witness. */
        for (unsigned i = 0; i < CAN_SUBSCRIPTIONS; i++)
        {
            CanSubscription *sub = bridge.subscriptions[i];
            if (sub && sub->kind == CanardTransferKindResponse &&
                sub->rx.port_id == CAN_CLOCK_WITNESS_SERVICE)
            {
                canardRxUnsubscribe(
                    &bridge.instance, CanardTransferKindResponse, CAN_CLOCK_WITNESS_SERVICE);
                (void)canardRxSubscribe(&bridge.instance,
                                        CanardTransferKindResponse,
                                        CAN_CLOCK_WITNESS_SERVICE,
                                        CAN_PAYLOAD_MAX,
                                        CAN_TRANSFER_ID_TIMEOUT_US,
                                        &sub->rx);
                sub->rx.user_reference = sub;
                break;
            }
        }
        *tid = s->querySequence;
        err = can_push_locked(CanardTransferKindRequest,
                              node,
                              CAN_CLOCK_WITNESS_SERVICE,
                              CAN_CLOCK_WITNESS_PRIORITY,
                              *tid,
                              bytes,
                              8,
                              now + CLOCK_QUERY_US);
        if (err == ERR_OK)
        {
            bridge.pending[slot] = (CanPending){.deadline = now + CLOCK_QUERY_US,
                                                .handler = witnessTimeout,
                                                .service = CAN_CLOCK_WITNESS_SERVICE,
                                                .node = node,
                                                .tid = *tid,
                                                .priority = CAN_CLOCK_WITNESS_PRIORITY,
                                                .used = 1};
            s->querySequence = (s->querySequence + 1) & 31;
            if (node == 125)
            {
                s->scanNode = 1;
            }
            else
            {
                s->scanNode = node + 1;
            }
            s->nextQuery = now + CLOCK_QUERY_US;
        }
    }
    hal_unlock(bridge.lock);
    return err;
}

void can_clock_network_round(void)
{
    uint8_t owner = physicalOwner();
    uint8_t queryNode = 0;
    uint8_t cancelNode = 0;
    uint64_t challenge = 0;
    uint64_t now = hal_time_us();
    CanState bus;
    hal_can_state(&bus);
    hal_lock(bridge.lock);
    now = hal_time_us();
    ClockNetwork *s = clockState();
    if (!s)
    {
        hal_unlock(bridge.lock);
        return;
    }
    if (s->core.local != bridge.node)
    {
        (void)can_clock_publisher(&s->core, 0);
        s->core.local = bridge.node;
        s->core.masterValid = s->core.pairValid = s->core.goodValid = 0;
        fenceEpochLocked(s, now);
        memset(s->verified, 0, sizeof s->verified);
        s->known[bridge.node / 8] &= (uint8_t)~(1u << (bridge.node % 8));
        s->lowerOwner = 0;
        s->censusAt = now + CLOCK_BOOT_GUARD_US;
    }
    if (s->hal_ticket)
    {
        uint64_t at;
        ErrorCode status;
        ErrorCode polled = hal_can_tx_result(s->hal_ticket, &at, &status);
        if (polled != HAL_BUSY)
        {
            /* An IRQ can finish after the round's initial time sample. Read
             * time after consuming the result so a real completion is not
             * mistaken for a future timestamp and left pending forever. */
            now = hal_time_us();
            uint64_t selectedAt;
            if (polled == ERR_OK)
            {
                selectedAt = at;
            }
            else
            {
                selectedAt = 0;
            }
            ErrorCode selectedStatus;
            if (polled == ERR_OK)
            {
                selectedStatus = status;
            }
            else
            {
                selectedStatus = HAL_IO;
            }
            ErrorCode completed =
                can_clock_complete_tx(&s->core, s->hal_ticket, selectedAt, now, selectedStatus);
            if (completed != ERR_OK && s->core.pending == s->hal_ticket)
            {
                (void)can_clock_reject_tx(&s->core, s->hal_ticket);
            }
            s->hal_ticket = 0;
        }
    }
    if (s->queuedTicket &&
        (now >= s->core.pendingAt + CLOCK_QUERY_US || !owner || bridge.probeActive))
    {
        can_purge_subject_locked(CAN_TIME_SYNC_SUBJECT);
        (void)can_clock_reject_tx(&s->core, s->queuedTicket);
        s->queuedTicket = 0;
    }
    if (!owner || bridge.probeActive)
    {
        (void)can_clock_publisher(&s->core, 0);
        if (s->queryPending)
        {
            cancelNode = s->queryNode;
            s->queryPending = 0;
        }
    }
    else if (s->core.mapped)
    {
        (void)can_clock_publisher(&s->core, 1);
    }
    if (owner && !bridge.probeActive && now >= s->censusAt &&
        now - bridge.boot >= CLOCK_BOOT_GUARD_US && bus != CAN_BUS_OFF)
    {
        if (now - s->censusAt >= CLOCK_CENSUS_US)
        {
            memset(s->verified, 0, sizeof s->verified);
            s->lowerOwner = 0;
            s->censusAt = now;
        }
        uint8_t all = 1;

        for (unsigned i = 1; i <= 125; i++)
        {
            if (i != bridge.node && bridge.peers[i] &&
                now + 1 - bridge.peers[i] < CLOCK_PEER_LEASE_US)
            {
                set(s->known, i);
            }
        }
        /* An observed but unanswered peer may retain an epoch. Losing its
         * Heartbeat must not turn a failed query into permission to reset time. */
        if (s->lowerOwner && !s->queryPending && now >= s->nextQuery)
        {
            s->verified[s->lowerOwner / 8] &= (uint8_t)~(1u << (s->lowerOwner % 8));
            s->lowerOwner = 0;
        }
        /* A silent lower address must not starve a mapped surviving peer at
         * another address. Silence blocks epoch creation, not other queries. */
        unsigned start;
        if (s->scanNode)
        {
            start = s->scanNode;
        }
        else
        {
            start = 1;
        }
        /* Equal maps cannot contain an unverified known peer. Preserve the
         * original circular search for every difference, under the same lock. */
        if (memcmp(s->known, s->verified, sizeof s->known) != 0)
        {
            for (unsigned offset = 0; offset < 125; offset++)
            {
                unsigned i = 1 + (start - 1 + offset) % 125;
                if (bit(s->known, i) && !bit(s->verified, i))
                {
                    all = 0;
                    if (!queryNode)
                    {
                        queryNode = (uint8_t)i;
                    }
                }
            }
        }
        if (!s->core.mapped && all && !s->queryPending && !s->lowerOwner)
        {
            if (can_clock_establish_epoch(&s->core, now, now) == ERR_OK)
            {
                (void)can_clock_publisher(&s->core, 1);
            }
            queryNode = 0;
        }
        else if (queryNode && !s->queryPending && now >= s->nextQuery && s->challenge != UINT64_MAX)
        {
            s->queryNode = queryNode;
            s->queryTid = 255;
            s->nextQuery = now + CLOCK_QUERY_US;
            s->queryPending = 1;
            challenge = ++s->challenge;
        }
        else
        {
            queryNode = 0;
        }
    }
    if (s->core.mapped && !s->domainValid)
    {
        s->domainPhase = s->core.phase;
        s->domainValid = 1;
    }
    announceDomainLocked(s, now, 0);
    if (s->core.publisher && !s->core.pending && !s->hal_ticket && now >= s->nextPublish)
    {
        uint8_t bytes[7];
        uint8_t tid;
        uint32_t ticket;
        if (can_next_tid_locked(CanardTransferKindMessage, 0, CAN_TIME_SYNC_SUBJECT, &tid) &&
            can_clock_prepare_tx(&s->core, now, tid, bytes, &ticket) == ERR_OK)
        {
            ErrorCode err = can_push_locked(CanardTransferKindMessage,
                                            0,
                                            CAN_TIME_SYNC_SUBJECT,
                                            CAN_TIME_SYNC_PRIORITY,
                                            tid,
                                            bytes,
                                            7,
                                            now + CLOCK_QUERY_US);
            if (err == ERR_OK)
            {
                can_advance_tid_locked(CanardTransferKindMessage, 0, CAN_TIME_SYNC_SUBJECT);
                s->queuedTicket = ticket;
                s->queuedTid = tid;
                s->nextPublish = now + CLOCK_PUBLISH_US;
            }
            else
            {
                (void)can_clock_reject_tx(&s->core, ticket);
                s->nextPublish = now + CLOCK_QUERY_US;
            }
        }
    }
    hal_unlock(bridge.lock);
    if (cancelNode)
    {
        (void)can_bridge_cancel_request(cancelNode, CAN_CLOCK_WITNESS_SERVICE);
    }
    if (queryNode)
    {
        spaghetti_ClockWitness_Request_1_0 request = {.challenge = challenge};
        uint8_t bytes[8];
        uint8_t tid = 0;
        size_t n = sizeof bytes;
        (void)spaghetti_ClockWitness_Request_1_0_serialize_(&request, bytes, &n);
        ErrorCode err = requestWitness(queryNode, bytes, now, &tid);
        hal_lock(bridge.lock);
        s = clockState();
        if (s && s->queryPending && s->challenge == challenge)
        {
            s->queryTid = tid;
            if (err != ERR_OK)
            {
                s->queryPending = 0;
                s->nextQuery = now + CLOCK_QUERY_US;
            }
        }
        hal_unlock(bridge.lock);
    }
}
