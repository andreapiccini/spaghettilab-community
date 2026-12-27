/** CAN-01: libcanard v4, o1heap 16 KiB, bounded RPCs and HAL backpressure. */
#include <string.h>
#include "can_private.h"
#include "hal_platform_services.h"
#include "error_codes.h"
#include "can_ids.h"
#include "decisions.h"
#include "diagnostics.h"
#include "system_tables.h"
struct CanBridge bridge;

static struct
{
    uint64_t at;
    uint16_t subject;
    uint8_t source;
    uint8_t active;
} message_callback;

ErrorCode can_bridge_message_received_at(uint8_t source, uint16_t subject, uint64_t *at)
{
    if (!at || !message_callback.active || message_callback.source != source ||
        message_callback.subject != subject)
    {
        return HAL_INVALID_PARAM;
    }
    *at = message_callback.at;
    return ERR_OK;
}

static void *allocate(void *reference, size_t size)
{
    return o1heapAllocate(reference, size);
}

static void deallocate(void *reference, size_t size, void *pointer)
{
    (void)size;
    o1heapFree(reference, pointer);
}

ErrorCode can_push_locked(uint8_t kind, uint8_t node, uint16_t port, uint8_t priority, uint8_t tid,
                          const uint8_t *data, uint16_t size, uint64_t deadline)
{
    int conditionMatches;
    conditionMatches = (priority > 7) != 0;
    if (!conditionMatches)
    {
        conditionMatches = (size > CAN_PAYLOAD_MAX) != 0;
    }
    if (!conditionMatches)
    {
        conditionMatches = (!data) != 0;
        if (conditionMatches)
        {
            conditionMatches = (size) != 0;
        }
    }
    if (!conditionMatches)
    {
        conditionMatches = (tid > 31) != 0;
    }
    if (!conditionMatches)
    {
        if (kind == CanardTransferKindMessage)
        {
            conditionMatches = (port > 8191) != 0;
        }
        else
        {
            conditionMatches = (port > 511) != 0;
            if (!conditionMatches)
            {
                conditionMatches = (node < 1) != 0;
            }
            if (!conditionMatches)
            {
                conditionMatches = (node > 125) != 0;
            }
        }
    }
    if (conditionMatches)
    {
        return SYS_INVALID_VALUE;
    }
    CanardNodeID selectedRemoteNodeId;
    if (kind == CanardTransferKindMessage)
    {
        selectedRemoteNodeId = CANARD_NODE_ID_UNSET;
    }
    else
    {
        selectedRemoteNodeId = node;
    }
    struct CanardTransferMetadata metadata = {.priority = priority,
                                              .transfer_kind = kind,
                                              .port_id = port,
                                              .remote_node_id = selectedRemoteNodeId,
                                              .transfer_id = tid};
    int32_t result;

    do
    {
        result = canardTxPush(&bridge.tx,
                              &bridge.instance,
                              deadline,
                              &metadata,
                              (struct CanardPayload){.data = data, .size = size},
                              hal_time_us(),
                              &bridge.txExpired);
        if (result != -CANARD_ERROR_OUT_OF_MEMORY)
        {
            break;
        }
        unsigned dropped = can_evict_lower_locked(priority);
        if (!dropped)
        {
            break;
        }
        bridge.txEvicted += dropped;
    } while (1);
    if (result >= 0)
    {
        return ERR_OK;
    }
    else
    {
        if (result == -CANARD_ERROR_OUT_OF_MEMORY)
        {
            return CAN_QUEUE_FULL;
        }
        else
        {
            return SYS_INVALID_VALUE;
        }
    }
}

uint8_t can_next_tid_locked(uint8_t kind, uint8_t node, uint16_t port, uint8_t *tid)
{
    if (!tid || (kind != CanardTransferKindMessage && kind != CanardTransferKindRequest &&
                 kind != CanardTransferKindResponse))
    {
        return 0;
    }
    CanSession *empty = NULL;

    for (unsigned i = 0; i < CAN_SESSIONS; i++)
    {
        CanSession *s = &bridge.sessions[i];
        if (!s->used)
        {
            if (!empty)
            {
                empty = s;
            }
            continue;
        }
        if (s->kind == kind && s->node == node && s->port == port)
        {
            *tid = s->tid;
            return 1;
        }
    }
    if (!empty)
    {
        return 0;
    }
    *empty = (CanSession){.kind = kind, .node = node, .port = port, .used = 1};
    *tid = 0;
    return 1;
}

void can_advance_tid_locked(uint8_t kind, uint8_t node, uint16_t port)
{
    for (unsigned i = 0; i < CAN_SESSIONS; i++)
    {
        CanSession *s = &bridge.sessions[i];
        if (s->used && s->kind == kind && s->node == node && s->port == port)
        {
            s->tid = (s->tid + 1) & 31;
            return;
        }
    }
}

ErrorCode can_subscribe_locked(uint8_t kind, uint16_t port, uint16_t extent, CanHandler handler)
{
    int conditionMatches2;
    conditionMatches2 = (extent > CAN_PAYLOAD_MAX) != 0;
    if (!conditionMatches2)
    {
        if (kind == CanardTransferKindMessage)
        {
            conditionMatches2 = (port > 8191) != 0;
        }
        else
        {
            conditionMatches2 = (port > 511) != 0;
        }
    }
    if (conditionMatches2)
    {
        return SYS_INVALID_VALUE;
    }
    unsigned slot = 0;

    for (; slot < CAN_SUBSCRIPTIONS; slot++)
    {
        if (bridge.subscriptions[slot] && bridge.subscriptions[slot]->kind == kind &&
            bridge.subscriptions[slot]->rx.port_id == port)
        {
            CanSubscription *s = bridge.subscriptions[slot];
            if (s->rx.extent != extent)
            {
                return SYS_INVALID_VALUE;
            }
            s->handler = handler;
            return ERR_OK;
        }
    }

    for (slot = 0; slot < CAN_SUBSCRIPTIONS && bridge.subscriptions[slot]; slot++)
    {
    }
    if (slot == CAN_SUBSCRIPTIONS)
    {
        return CAN_QUEUE_FULL;
    }
    CanSubscription *s;
    ErrorCode err = hal_big_alloc(sizeof *s, (void **)&s);
    if (err != ERR_OK)
    {
        return err;
    }
    memset(s, 0, sizeof *s);
    s->kind = kind;
    s->handler = handler;
    if (canardRxSubscribe(
            &bridge.instance, kind, port, extent, CAN_TRANSFER_ID_TIMEOUT_US, &s->rx) < 0)
    {
        hal_big_free(s);
        return SYS_INVALID_VALUE;
    }
    s->rx.user_reference = s;
    bridge.subscriptions[slot] = s;
    return ERR_OK;
}

ErrorCode can_bridge_subscribe(uint16_t subject, uint16_t extent, CanHandler handler)
{
    if (!bridge.lock || !handler || subject == CAN_CLOCK_DOMAIN_SUBJECT)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(bridge.lock);
    ErrorCode err = can_subscribe_locked(CanardTransferKindMessage, subject, extent, handler);
    hal_unlock(bridge.lock);
    return err;
}

ErrorCode can_bridge_subscribe_port(uint16_t subject, uint16_t extent, CanPortHandler handler,
                                    uint32_t lifetime)
{
    if (!bridge.lock || !handler || !lifetime || subject == CAN_CLOCK_DOMAIN_SUBJECT)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(bridge.lock);
    CanSubscription *sub = NULL;

    for (unsigned i = 0; i < CAN_SUBSCRIPTIONS; i++)
    {
        if (bridge.subscriptions[i] && bridge.subscriptions[i]->kind == CanardTransferKindMessage &&
            bridge.subscriptions[i]->rx.port_id == subject)
        {
            sub = bridge.subscriptions[i];
            break;
        }
    }
    CanHandler selectedHandler;
    if (sub)
    {
        selectedHandler = sub->handler;
    }
    else
    {
        selectedHandler = NULL;
    }
    ErrorCode err =
        can_subscribe_locked(CanardTransferKindMessage, subject, extent, selectedHandler);
    if (err == ERR_OK)
    {
        if (!sub)
        {
            for (unsigned i = 0; i < CAN_SUBSCRIPTIONS; i++)
            {
                if (bridge.subscriptions[i] &&
                    bridge.subscriptions[i]->kind == CanardTransferKindMessage &&
                    bridge.subscriptions[i]->rx.port_id == subject)
                {
                    sub = bridge.subscriptions[i];
                    break;
                }
            }
        }
        if (sub->lifetime != lifetime)
        {
            canardRxUnsubscribe(&bridge.instance, CanardTransferKindMessage, subject);
            (void)canardRxSubscribe(&bridge.instance,
                                    CanardTransferKindMessage,
                                    subject,
                                    extent,
                                    CAN_TRANSFER_ID_TIMEOUT_US,
                                    &sub->rx);
            sub->rx.user_reference = sub;
        }
        sub->portHandler = handler;
        sub->lifetime = lifetime;
    }
    hal_unlock(bridge.lock);
    return err;
}

ErrorCode can_bridge_unsubscribe_port(uint16_t subject, uint32_t lifetime)
{
    if (!bridge.lock || !lifetime)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(bridge.lock);
    ErrorCode err = HAL_UNKNOWN_ID;

    for (unsigned i = 0; i < CAN_SUBSCRIPTIONS; i++)
    {
        CanSubscription *sub = bridge.subscriptions[i];
        if (!sub || sub->kind != CanardTransferKindMessage || sub->rx.port_id != subject)
        {
            continue;
        }
        if (sub->lifetime != lifetime)
        {
            err = PRG_STATE_NOT_ALLOWED;
            break;
        }
        sub->portHandler = NULL;
        sub->lifetime = 0;
        err = ERR_OK;
        if (!sub->handler)
        {
            canardRxUnsubscribe(&bridge.instance, CanardTransferKindMessage, subject);
            bridge.subscriptions[i] = NULL;
            hal_big_free(sub);
        }
        break;
    }
    hal_unlock(bridge.lock);
    return err;
}

ErrorCode can_bridge_serve_replay(uint16_t service, uint16_t extent, CanHandler handler,
                                  CanReplayHandler repeat)
{
    if (!bridge.lock || !handler || service == 430 || service == CAN_CLOCK_WITNESS_SERVICE ||
        service == CAN_TIME_MASTER_INFO_SERVICE)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(bridge.lock);
    ErrorCode err = can_subscribe_locked(CanardTransferKindRequest, service, extent, handler);
    if (err == ERR_OK)
    {
        for (unsigned i = 0; i < CAN_SUBSCRIPTIONS; i++)
        {
            CanSubscription *sub = bridge.subscriptions[i];
            if (sub && sub->kind == CanardTransferKindRequest && sub->rx.port_id == service)
            {
                sub->replayHandler = repeat;
                break;
            }
        }
    }
    hal_unlock(bridge.lock);
    return err;
}

ErrorCode can_bridge_serve(uint16_t service, uint16_t extent, CanHandler handler)
{
    return can_bridge_serve_replay(service, extent, handler, NULL);
}

ErrorCode can_bridge_unsubscribe(uint16_t subject)
{
    if (!bridge.lock || subject == 7509 ||
        (subject == CAN_TIME_SYNC_SUBJECT || subject == CAN_CLOCK_DOMAIN_SUBJECT))
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(bridge.lock);
    ErrorCode err = HAL_UNKNOWN_ID;

    for (unsigned i = 0; i < CAN_SUBSCRIPTIONS; i++)
    {
        CanSubscription *s = bridge.subscriptions[i];
        if (!s || s->kind != CanardTransferKindMessage || s->rx.port_id != subject)
        {
            continue;
        }
        if (s->portHandler)
        {
            s->handler = NULL;
        }
        else
        {
            canardRxUnsubscribe(&bridge.instance, CanardTransferKindMessage, subject);
            bridge.subscriptions[i] = NULL;
            hal_big_free(s);
        }
        err = ERR_OK;
        break;
    }
    hal_unlock(bridge.lock);
    return err;
}

ErrorCode can_bridge_publish(uint16_t subject, uint8_t priority, const uint8_t *data, uint16_t size)
{
    return can_publish_until(subject, priority, data, size, hal_time_us() + 1000000);
}

ErrorCode can_publish_until(uint16_t subject, uint8_t priority, const uint8_t *data, uint16_t size,
                            uint64_t deadline)
{
    if (!bridge.lock)
    {
        return HAL_INVALID_PARAM;
    }
    uint64_t now = hal_time_us();
    if ((subject == CAN_TIME_SYNC_SUBJECT || subject == CAN_CLOCK_DOMAIN_SUBJECT) ||
        subject > 8191 || priority > 7 || size > CAN_PAYLOAD_MAX || (!data && size) ||
        deadline <= now || deadline - now > 1000000)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(bridge.lock);
    uint8_t tid;
    ErrorCode err = CAN_QUEUE_FULL;
    if (can_next_tid_locked(CanardTransferKindMessage, 0, subject, &tid))
    {
        err = can_push_locked(
            CanardTransferKindMessage, 0, subject, priority, tid, data, size, deadline);
        if (err == ERR_OK)
        {
            can_advance_tid_locked(CanardTransferKindMessage, 0, subject);
        }
    }
    hal_unlock(bridge.lock);
    return err;
}

ErrorCode can_bridge_request_until(uint8_t node, uint16_t service, uint8_t priority,
                                   const uint8_t *data, uint16_t size, uint64_t deadline,
                                   CanHandler handler, uint8_t *transfer_id)
{
    uint64_t now = hal_time_us();
    if (!transfer_id)
    {
        return SYS_INVALID_VALUE;
    }
    if (service == CAN_CLOCK_WITNESS_SERVICE || !bridge.lock || !handler || deadline <= now ||
        deadline - now > 60000000u || node < 1 || node > 125 || service > 511 || priority > 7 ||
        size > CAN_PAYLOAD_MAX || (!data && size))
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(bridge.lock);
    unsigned slot = 0;
    ErrorCode err = ERR_OK;

    for (unsigned i = 0; i < CAN_REQUESTS; i++)
    {
        if (bridge.pending[i].used && bridge.pending[i].node == node &&
            bridge.pending[i].service == service)
        {
            err = HAL_BUSY;
        }
    }

    while (slot < CAN_REQUESTS && bridge.pending[slot].used)
    {
        slot++;
    }
    if (err == ERR_OK && slot == CAN_REQUESTS)
    {
        err = CAN_QUEUE_FULL;
    }
    if (err == ERR_OK)
    {
        err = can_subscribe_locked(CanardTransferKindResponse, service, CAN_PAYLOAD_MAX, NULL);
    }
    uint8_t tid = 0;
    if (err == ERR_OK && !can_next_tid_locked(CanardTransferKindRequest, node, service, &tid))
    {
        err = CAN_QUEUE_FULL;
    }
    if (err == ERR_OK && service == CAN_DEVICE_COMMAND_SERVICE)
    {
        err = can_command_tid_ready_locked(node, tid);
    }
    if (err == ERR_OK && service == 200)
    {
        err = can_tunnel_tid_ready_locked(node, tid);
    }
    if (err == ERR_OK)
    {
        err = can_push_locked(
            CanardTransferKindRequest, node, service, priority, tid, data, size, deadline);
    }
    if (err == ERR_OK)
    {
        if (service == 200)
        {
            can_tunnel_tid_used_locked(node, tid);
        }
        *transfer_id = tid;
        can_advance_tid_locked(CanardTransferKindRequest, node, service);
        bridge.pending[slot] = (CanPending){.deadline = deadline,
                                            .handler = handler,
                                            .service = service,
                                            .node = node,
                                            .tid = tid,
                                            .used = 1,
                                            .priority = priority};
        if (service == CAN_DEVICE_COMMAND_SERVICE)
        {
            can_command_tid_used_locked(node, tid);
            if (size == 8)
            {
                memcpy(bridge.pending[slot].command, data, 8);
                bridge.pending[slot].attempts = 1;
            }
        }
    }
    hal_unlock(bridge.lock);
    return err;
}

ErrorCode can_bridge_request_tagged(uint8_t node, uint16_t service, uint8_t priority,
                                    const uint8_t *data, uint16_t size, uint32_t timeout_ms,
                                    CanHandler handler, uint8_t *transfer_id)
{
    if (!timeout_ms || timeout_ms > 60000)
    {
        return SYS_INVALID_VALUE;
    }
    return can_bridge_request_until(node,
                                    service,
                                    priority,
                                    data,
                                    size,
                                    hal_time_us() + (uint64_t)timeout_ms * 1000u,
                                    handler,
                                    transfer_id);
}

ErrorCode can_bridge_request(uint8_t node, uint16_t service, uint8_t priority, const uint8_t *data,
                             uint16_t size, uint32_t timeout_ms, CanHandler handler)
{
    uint8_t transfer_id;
    return can_bridge_request_tagged(
        node, service, priority, data, size, timeout_ms, handler, &transfer_id);
}

ErrorCode can_bridge_cancel_request(uint8_t node, uint16_t service)
{
    if (!bridge.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(bridge.lock);
    ErrorCode err = HAL_UNKNOWN_ID;

    for (unsigned i = 0; i < CAN_REQUESTS; i++)
    {
        if (bridge.pending[i].used && bridge.pending[i].node == node &&
            bridge.pending[i].service == service)
        {
            bridge.pending[i].used = 0;
            err = ERR_OK;
        }
    }
    can_purge_request_locked(node, service);
    hal_unlock(bridge.lock);
    return err;
}

ErrorCode can_bridge_respond_tagged(uint8_t node, uint16_t service, uint8_t tid, uint32_t token,
                                    const uint8_t *data, uint16_t size)
{
    if (!bridge.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(bridge.lock);
    unsigned slot = 0;

    for (; slot < CAN_REQUESTS; slot++)
    {
        CanResponse *r = &bridge.replies[slot];
        if (r->used && r->node == node && r->service == service && r->tid == tid &&
            (!token || r->serial == token) && hal_time_us() < r->deadline)
        {
            break;
        }
    }
    ErrorCode err = HAL_UNKNOWN_ID;
    if (slot < CAN_REQUESTS)
    {
        err = can_push_locked(CanardTransferKindResponse,
                              node,
                              service,
                              bridge.replies[slot].priority,
                              tid,
                              data,
                              size,
                              hal_time_us() + 1000000);
        if (err == ERR_OK)
        {
            bridge.replies[slot].used = 0;
        }
    }
    hal_unlock(bridge.lock);
    return err;
}

ErrorCode can_bridge_respond(uint8_t node, uint16_t service, uint8_t tid, const uint8_t *data,
                             uint16_t size)
{
    return can_bridge_respond_tagged(node, service, tid, 0, data, size);
}

uint32_t can_bridge_response_token(uint8_t node, uint16_t service, uint8_t tid)
{
    if (!bridge.lock)
    {
        return 0;
    }
    uint32_t token = 0;
    hal_lock(bridge.lock);

    for (unsigned i = 0; i < CAN_REQUESTS; i++)
    {
        const CanResponse *r = &bridge.replies[i];
        if (r->used && r->node == node && r->service == service && r->tid == tid &&
            hal_time_us() < r->deadline)
        {
            token = r->serial;
            break;
        }
    }
    hal_unlock(bridge.lock);
    return token;
}

void can_bridge_abandon_response(uint8_t node, uint16_t service, uint8_t tid, uint32_t token)
{
    if (!bridge.lock || !token)
    {
        return;
    }
    hal_lock(bridge.lock);

    for (unsigned i = 0; i < CAN_REQUESTS; i++)
    {
        CanResponse *r = &bridge.replies[i];
        if (r->used && r->node == node && r->service == service && r->tid == tid &&
            r->serial == token)
        {
            r->used = 0;
            break;
        }
    }
    hal_unlock(bridge.lock);
}

ErrorCode can_bridge_node_id(uint8_t *node)
{
    if (!bridge.lock || !node)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(bridge.lock);
    *node = bridge.node;
    hal_unlock(bridge.lock);
    return ERR_OK;
}

void can_bridge_startup_reset(void)
{
    memset(&message_callback, 0, sizeof message_callback);
    memset(&bridge, 0, sizeof bridge);
    can_tunnel_startup_reset();
}

ErrorCode can_bridge_init(HalQueue *queue)
{
    memset(&message_callback, 0, sizeof message_callback);
    memset(&bridge, 0, sizeof bridge);
    can_management_init();
    if (!queue)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = hal_lock_create(&bridge.lock);
    void *arena = NULL;
    if (err == ERR_OK)
    {
        err = hal_big_alloc(16384 + O1HEAP_ALIGNMENT - 1, &arena);
    }
    if (err != ERR_OK)
    {
        return err;
    }
    uintptr_t address =
        ((uintptr_t)arena + O1HEAP_ALIGNMENT - 1) & ~(uintptr_t)(O1HEAP_ALIGNMENT - 1);
    bridge.heap = o1heapInit((void *)address, 16384);
    if (!bridge.heap)
    {
        return SYS_OUT_OF_MEMORY;
    }
    struct CanardMemoryResource resource = {
        .user_reference = bridge.heap, .allocate = allocate, .deallocate = deallocate};
    bridge.instance = canardInit(resource);
    bridge.tx = canardTxInit(128, 8, resource);
    bridge.boot = hal_time_us();
    bridge.tunnelReadyAfter = bridge.boot + can_tunnel_guard_us();
    bridge.commandReadyAfter = bridge.boot + can_command_guard_us();
    err = can_identity_init();
    if (err == ERR_OK)
    {
        err = can_signals_init();
    }
    if (err == ERR_OK)
    {
        err = can_receive_init();
    }
    if (err == ERR_OK)
    {
        err = can_clock_network_init();
    }
    if (err == ERR_OK)
    {
        err = can_tunnel_init();
    }
    if (err == ERR_OK)
    {
        err = hal_can_set_receiver(queue);
    }
    return err;
}

ErrorCode can_bridge_on_frame(const CanFrame *frame)
{
    if (!bridge.lock || !frame || frame->len > 8 || frame->id > 0x1fffffff)
    {
        return SYS_INVALID_VALUE;
    }
    uint64_t receivedNow = hal_time_us();
    /* D36 applies to queued frames too, not only to a newly admitted RPC. The
     * timestamp comes from our HAL, never from an untrusted remote clock. */
    if ((frame->id & (1u << 25)) && ((frame->id >> 14) & 511) == CAN_DEVICE_COMMAND_SERVICE &&
        frame->timestamp_us <= receivedNow &&
        receivedNow - frame->timestamp_us >= (uint64_t)D36_REMOTE_COMMAND_TIMEOUT_MS * 1000u)
    {
        return ERR_OK;
    }
    struct CanardRxTransfer transfer;
    struct CanardRxSubscription *subscription = NULL;
    struct CanardFrame incoming = {.extended_can_id = frame->id,
                                   .payload = {.data = frame->data, .size = frame->len}};
    if ((frame->id & (1u << 25)) && ((frame->id >> 14) & 511) == 200 &&
        frame->timestamp_us <= receivedNow && receivedNow - frame->timestamp_us >= 1000000u)
    {
        return ERR_OK;
    }
    CanReplayHandler repeat = NULL;
    uint8_t replayNode = 0;
    uint8_t replayTid = 0;
    uint32_t replayPermit = 0;
    CanHandler handler = NULL;
    CanPortHandler portHandler = NULL;
    uint32_t lifetime = 0;
    uint8_t deliver = 1;
    ErrorCode rejected = CAN_QUEUE_FULL;
    hal_lock(bridge.lock);
    if (!can_clock_network_accept_frame_locked(frame))
    {
        hal_unlock(bridge.lock);
        return ERR_OK;
    }
    if ((frame->id & (1u << 25)) && ((frame->id >> 14) & 511) == 200 &&
        frame->timestamp_us < bridge.tunnelReadyAfter)
    {
        hal_unlock(bridge.lock);
        return ERR_OK;
    }
    /* A collision probe uses a temporary source id without changing our saved
     * identity. Accept only its addressed response in that temporary context. */
    uint8_t original = bridge.instance.node_id;
    if (bridge.probeActive && (frame->id & (1u << 25)) && !(frame->id & (1u << 24)) &&
        ((frame->id >> 7) & 127) == bridge.probeNode)
    {
        bridge.instance.node_id = bridge.probeNode;
    }
    int8_t accepted = canardRxAccept(
        &bridge.instance, frame->timestamp_us, &incoming, 0, &transfer, &subscription);
    bridge.instance.node_id = original;
    if (accepted == 1)
    {
        int conditionMatches3;
        conditionMatches3 = (transfer.metadata.transfer_kind != CanardTransferKindMessage) != 0;
        if (conditionMatches3)
        {
            conditionMatches3 = (transfer.metadata.port_id == CAN_DEVICE_COMMAND_SERVICE) != 0;
            if (!conditionMatches3)
            {
                conditionMatches3 = (transfer.metadata.port_id == 200) != 0;
            }
        }
        if (conditionMatches3)
        {
            conditionMatches3 = (transfer.timestamp_usec <= receivedNow) != 0;
        }
        if (conditionMatches3)
        {
            if (transfer.metadata.port_id == 200)
            {
                conditionMatches3 = (receivedNow - transfer.timestamp_usec >= (1000000u)) != 0;
            }
            else
            {
                conditionMatches3 = (receivedNow - transfer.timestamp_usec >=
                                     ((uint64_t)D36_REMOTE_COMMAND_TIMEOUT_MS * 1000u)) != 0;
            }
        }
        if (conditionMatches3)
        {
            deliver = 0;
            rejected = IO_TIMEOUT;
        }
        if (transfer.metadata.transfer_kind == CanardTransferKindResponse && deliver)
        {
            for (unsigned i = 0; i < CAN_REQUESTS; i++)
            {
                CanPending *p = &bridge.pending[i];
                if (p->used && p->node == transfer.metadata.remote_node_id &&
                    p->service == transfer.metadata.port_id &&
                    p->tid == transfer.metadata.transfer_id && hal_time_us() < p->deadline)
                {
                    handler = p->handler;
                    p->used = 0;
                    can_purge_request_locked(p->node, p->service);
                    break;
                }
            }
        }
        else if (subscription && subscription->user_reference)
        {
            handler = ((CanSubscription *)subscription->user_reference)->handler;
        }
        if (transfer.metadata.transfer_kind == CanardTransferKindMessage && subscription &&
            subscription->user_reference)
        {
            CanSubscription *sub = subscription->user_reference;
            portHandler = sub->portHandler;
            lifetime = sub->lifetime;
        }
        if (transfer.metadata.transfer_kind == CanardTransferKindRequest && deliver)
        {
            uint8_t created;
            unsigned slot = can_response_permit_locked(transfer.metadata.remote_node_id,
                                                       transfer.metadata.port_id,
                                                       transfer.metadata.transfer_id,
                                                       transfer.metadata.priority,
                                                       &created);
            if (slot == CAN_REQUESTS)
            {
                deliver = 0;
            }
            else if (created)
            {
                bridge.replies[slot].receivedAt = transfer.timestamp_usec;
            }
        }
    }
    /* A duplicate's payload has deliberately not been delivered by libcanard.
     * Only opt-in cached-response handlers see its source/TID, never a command. */
    if (accepted == 0 && subscription && subscription->user_reference && frame->len &&
        (frame->id & (1u << 25)) && (frame->id & (1u << 24)) &&
        (frame->data[frame->len - 1] & 0x40))
    {
        CanSubscription *sub = subscription->user_reference;
        replayNode = (uint8_t)(frame->id & 127);
        if (sub->kind == CanardTransferKindRequest && sub->replayHandler && replayNode &&
            replayNode != bridge.node && ((frame->id >> 7) & 127) == bridge.node)
        {
            replayTid = frame->data[frame->len - 1] & 31;
            uint8_t created;
            unsigned slot = can_response_permit_locked(
                replayNode, sub->rx.port_id, replayTid, (uint8_t)(frame->id >> 26), &created);
            if (slot < CAN_REQUESTS)
            {
                repeat = sub->replayHandler;
                if (created)
                {
                    replayPermit = bridge.replies[slot].serial;
                }
            }
        }
    }
    hal_unlock(bridge.lock);
    if (repeat)
    {
        repeat(replayNode, replayTid);
        if (replayPermit)
        {
            hal_lock(bridge.lock);

            for (unsigned i = 0; i < CAN_REQUESTS; i++)
            {
                if (bridge.replies[i].used && bridge.replies[i].serial == replayPermit)
                {
                    bridge.replies[i].used = 0;
                }
            }
            hal_unlock(bridge.lock);
        }
    }
    if (accepted < 0)
    {
        if (accepted == -CANARD_ERROR_OUT_OF_MEMORY)
        {
            return SYS_OUT_OF_MEMORY;
        }
        else
        {
            return SYS_INVALID_VALUE;
        }
    }
    if (accepted == 1)
    {
        message_callback.active =
            deliver && transfer.metadata.transfer_kind == CanardTransferKindMessage;
        message_callback.source = transfer.metadata.remote_node_id;
        message_callback.subject = transfer.metadata.port_id;
        message_callback.at = transfer.timestamp_usec;
        if (deliver)
        {
            can_identity_receive(&transfer);
            can_clock_network_receive(&transfer);
        }
        else
        {
            diagnostics_log(LOG_WARNING,
                            LOG_SOURCE_CAN_BRIDGE,
                            rejected,
                            transfer.metadata.port_id,
                            transfer.metadata.remote_node_id);
        }
        if (deliver && portHandler)
        {
            portHandler(transfer.metadata.remote_node_id,
                        transfer.metadata.port_id,
                        lifetime,
                        transfer.payload.data,
                        (uint16_t)transfer.payload.size,
                        transfer.metadata.transfer_id);
        }
        if (deliver && handler)
        {
            handler(transfer.metadata.remote_node_id,
                    transfer.payload.data,
                    (uint16_t)transfer.payload.size,
                    transfer.metadata.transfer_id);
        }
        message_callback.active = 0;
        hal_lock(bridge.lock);
        o1heapFree(bridge.heap, transfer.payload.data);
        hal_unlock(bridge.lock);
    }
    return ERR_OK;
}

static int8_t sendFrame(void *reference, CanardMicrosecond deadline,
                        struct CanardMutableFrame *frame)
{
    (void)reference;
    ErrorCode err;
    if (!(frame->extended_can_id & (1u << 25)) &&
        ((frame->extended_can_id >> 8) & 8191) == CAN_TIME_SYNC_SUBJECT)
    {
        err = can_clock_network_send_locked(deadline, frame);
    }
    else
    {
        err = hal_can_send_until(
            frame->extended_can_id, frame->payload.data, (uint8_t)frame->payload.size, deadline, 0);
    }
    if (err == ERR_OK)
    {
        return 1;
    }
    else
    {
        if (err == HAL_QUEUE_FULL || err == HAL_BUSY || err == CAN_QUEUE_FULL)
        {
            return 0;
        }
        else
        {
            return -1;
        }
    }
}
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
/* Temporary elapsed-time samples, not pure CPU time. CAN owns this state. */
static struct
{
    uint64_t last;
    uint32_t wall[6];
    uint32_t rounds;
    uint32_t samples;
    uint32_t sequence;
    uint8_t enabled;
} canBridgeTiming;

_Static_assert(sizeof canBridgeTiming <= 48, "bounded temporary CAN timing state");

static void canBridgeTimingMark(unsigned phase, uint64_t *at)
{
    uint64_t now = hal_time_us();
    uint64_t delta = now - *at;
    if (delta > UINT32_MAX - canBridgeTiming.wall[phase])
    {
        canBridgeTiming.wall[phase] = UINT32_MAX;
    }
    else
    {
        canBridgeTiming.wall[phase] += (uint32_t)delta;
    }
    *at = now;
}

static void canBridgeTimingReport(uint64_t now)
{
    uint64_t span = now - canBridgeTiming.last;
    if (span < 2000000u)
    {
        return;
    }
    uint8_t valid = span <= INT32_MAX && canBridgeTiming.rounds <= INT32_MAX &&
                    canBridgeTiming.samples <= INT32_MAX;

    for (unsigned i = 0; i < 6; i++)
    {
        if (canBridgeTiming.wall[i] > INT32_MAX)
        {
            valid = 0;
        }
    }
    canBridgeTiming.sequence = (canBridgeTiming.sequence + 1u) & 0x07ffffffu;
    int32_t selectedArg1;
    if (valid)
    {
        selectedArg1 = (int32_t)span;
    }
    else
    {
        selectedArg1 = 0;
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_CAN_BRIDGE,
                    LOG_MSG_CAN_PHASE_WINDOW,
                    (int32_t)(canBridgeTiming.sequence * 2u + 1u),
                    selectedArg1);
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_CAN_BRIDGE,
                    LOG_MSG_CAN_PHASE_RATE,
                    (int32_t)(canBridgeTiming.sequence * 2u + 1u),
                    128);
    int32_t selectedArg0;
    if (valid)
    {
        selectedArg0 = (int32_t)canBridgeTiming.rounds;
    }
    else
    {
        selectedArg0 = -1;
    }
    int32_t selectedArg12;
    if (valid)
    {
        selectedArg12 = (int32_t)canBridgeTiming.samples;
    }
    else
    {
        selectedArg12 = -1;
    }
    diagnostics_log(
        LOG_INFO, LOG_SOURCE_CAN_BRIDGE, LOG_MSG_CAN_PHASE_COUNTS, selectedArg0, selectedArg12);

    for (unsigned i = 0; i < 6; i++)
    {
        int32_t selectedArg13;
        if (valid)
        {
            selectedArg13 = (int32_t)canBridgeTiming.wall[i];
        }
        else
        {
            selectedArg13 = -1;
        }
        diagnostics_log(LOG_INFO,
                        LOG_SOURCE_CAN_BRIDGE,
                        LOG_MSG_CAN_PHASE_WALL,
                        (int32_t)(canBridgeTiming.sequence * 16u + 8u + i),
                        selectedArg13);
        canBridgeTiming.wall[i] = 0;
    }
    canBridgeTiming.last = now;
    canBridgeTiming.rounds = canBridgeTiming.samples = 0;
}
#endif
ErrorCode can_bridge_round(void)
{
    if (!bridge.lock)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    uint8_t timingSample = (canBridgeTiming.rounds++ & 127u) == 0;
    /* The same-image bench gate changes observation only, never CAN work. */
    if (timingSample)
    {
        LogLevel level;
        uint8_t enabled =
            diagnostics_profile_level(LOG_SOURCE_CAN_BRIDGE, &level) == ERR_OK && level >= LOG_INFO;
        if (enabled != canBridgeTiming.enabled)
        {
            canBridgeTiming.enabled = enabled;
            canBridgeTiming.last = 0;
            canBridgeTiming.samples = 0;

            for (unsigned i = 0; i < 6; i++)
            {
                canBridgeTiming.wall[i] = 0;
            }
            if (enabled)
            {
                canBridgeTiming.rounds = 1;
            }
        }
        timingSample = enabled;
    }
    uint64_t timingAt;
    if (timingSample)
    {
        timingAt = hal_time_us();
    }
    else
    {
        timingAt = 0;
    }
    if (timingSample && !canBridgeTiming.last)
    {
        canBridgeTiming.last = timingAt;
    }
#endif
    can_clock_network_round();
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    if (timingSample)
    {
        canBridgeTimingMark(0, &timingAt);
    }
#endif
    can_receive_round();
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    if (timingSample)
    {
        canBridgeTimingMark(1, &timingAt);
    }
#endif
    can_signals_round();
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    if (timingSample)
    {
        canBridgeTimingMark(2, &timingAt);
    }
#endif
    can_identity_round();
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    if (timingSample)
    {
        canBridgeTimingMark(3, &timingAt);
    }
#endif

    /* Scan under one acquisition, but never retain the lock across a callback:
     * it may cancel/reuse later slots, which must be checked afresh in order. */
    hal_lock(bridge.lock);

    for (unsigned i = 0; i < CAN_REQUESTS; i++)
    {
        if (bridge.pending[i].used && hal_time_us() >= bridge.pending[i].deadline)
        {
            CanPending expired = bridge.pending[i];
            bridge.pending[i].used = 0;
            hal_unlock(bridge.lock);
            expired.handler(expired.node, NULL, 0, expired.tid);
            hal_lock(bridge.lock);
        }
    }
    hal_unlock(bridge.lock);
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    if (timingSample)
    {
        canBridgeTimingMark(4, &timingAt);
    }
#endif
    uint64_t lost = 0;
    uint64_t failed = 0;
    hal_lock(bridge.lock);
    lost = bridge.txEvicted + bridge.txExpired;
    bridge.txEvicted = bridge.txExpired = 0;

    for (unsigned budget = 0; budget < 32; budget++)
    {
        if (canardTxPoll(
                &bridge.tx, &bridge.instance, hal_time_us(), NULL, sendFrame, &lost, &failed) <= 0)
        {
            break;
        }
    }
    hal_unlock(bridge.lock);
    if (lost || failed)
    {
        diagnostics_log(
            LOG_WARNING, LOG_SOURCE_CAN_BRIDGE, CAN_QUEUE_FULL, (int32_t)lost, (int32_t)failed);
    }
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    if (timingSample)
    {
        canBridgeTimingMark(5, &timingAt);
        ++canBridgeTiming.samples;
        canBridgeTimingReport(timingAt);
    }
#endif
    return ERR_OK;
}

ErrorCode can_bridge_comm_round(void)
{
    ErrorCode err = can_identity_comm_round();
    can_tunnel_comm_round();
    return err;
}

ErrorCode can_bridge_cancel_request_tagged(uint8_t node, uint16_t service, uint8_t tid)
{
    if (!bridge.lock || tid > 31)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = HAL_UNKNOWN_ID;
    hal_lock(bridge.lock);

    for (unsigned i = 0; i < CAN_REQUESTS; i++)
    {
        if (bridge.pending[i].used && bridge.pending[i].node == node &&
            bridge.pending[i].service == service && bridge.pending[i].tid == tid)
        {
            bridge.pending[i].used = 0;
            can_purge_request_locked(node, service);
            err = ERR_OK;
            break;
        }
    }
    hal_unlock(bridge.lock);
    return err;
}
