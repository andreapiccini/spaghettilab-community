/** CAN-03: explicit source ownership, bounded mapping and fenced Bus commits. */
#include <string.h>
#include "can_private.h"
#include "internal_bus.h"
#include "hal_platform_services.h"
#include "diagnostics.h"
#include "system_tables.h"
#include "error_codes.h"
#include "spaghetti/Value_1_0.h"
#include "spaghetti/Event_1_0.h"

typedef struct
{
    uint64_t since;
    uint32_t generation;
    uint16_t proofMs;
    uint8_t node;
    uint8_t bound : 1;
    uint8_t lost : 1;
    uint8_t clockProven : 1;
    uint8_t clockExpired : 1;
} CanSource;

_Static_assert(sizeof(CanSource) == 16, "clock proof must preserve the bounded source table");

typedef struct
{
    ReceivedTopic scope;
    uint32_t token;
    uint32_t sourceGeneration;
    uint16_t network;
    uint8_t enabled;
    uint8_t kind;
    uint8_t format;
} Listener;

typedef struct
{
    HalLock *lock;
    CanSource sources[32];
    Listener listeners[INTERNAL_BUS_TOPICS];
    uint16_t channels[1000];
    uint32_t serial;
    uint32_t epoch;
    uint32_t mapping;
    uint32_t dropped;
    uint64_t last_report;
    uint64_t clockChecked;
    uint8_t reported;
    /* Mirrors sources[].node!=0, including the unbound invalidation interval.
     * Update only with the node replacement under receiver.lock. */
    uint32_t sourceMask;
} ReceiverState;

static ReceiverState *receiver_state;
#define receiver (*receiver_state)
static void arrived(uint8_t source, uint16_t port, uint32_t token, const uint8_t *data,
                    uint16_t size, uint8_t tid);

/* Called with receiver.lock. A full-width maintenance boundary prevents the
 * compact millisecond proof stamp from becoming fresh again after65536ms. */
static void clockSweepLocked(uint64_t now)
{
    uint8_t gap =
        now < receiver.clockChecked || now - receiver.clockChecked >= CAN_CLOCK_DOMAIN_LEASE_US;

    for (unsigned i = 0; i < 32; i++)
    {
        if (receiver.sources[i].clockProven &&
            (gap || (uint16_t)(now / 1000 - receiver.sources[i].proofMs) >=
                        CAN_CLOCK_DOMAIN_LEASE_US / 1000))
        {
            receiver.sources[i].clockProven = 0;
            receiver.sources[i].clockExpired = 1;
        }
    }
    receiver.clockChecked = now;
}

static uint32_t nextToken(void)
{
    if (++receiver.serial == 0)
    {
        ++receiver.serial;
    }
    return receiver.serial;
}

static void countDrop(void)
{
    hal_lock(receiver.lock);
    if (receiver.dropped < UINT32_MAX)
    {
        receiver.dropped++;
    }
    hal_unlock(receiver.lock);
}

static uint8_t configured(const Topic *topic, const Listener *listener)
{
    return topic->role == TOPIC_ROLE_RECEIVED && topic->owner == OWNER_CAN &&
           topic->can_channel == listener->scope.can_channel &&
           topic->source_board == listener->scope.source_board;
}

/* Caller owns receiver lock. These Bus/transport functions never call handlers. */
static ErrorCode refreshLocked(Listener *listener)
{
    Topic topic;
    uint32_t epoch;
    uint32_t version;
    ErrorCode err = internal_bus_sharing_state(listener->network, &topic, &epoch, &version);
    if (err != ERR_OK || !configured(&topic, listener))
    {
        if (err != ERR_OK)
        {
            return err;
        }
        else
        {
            return PRG_STATE_NOT_ALLOWED;
        }
    }
    CanSource *source = &receiver.sources[topic.source_board];
    if (!source->bound)
    {
        return CAN_BOARD_LOST;
    }
    uint32_t token = nextToken();
    err = can_bridge_subscribe_port((uint16_t)(1000 + topic.can_channel), 12, arrived, token);
    if (err == ERR_OK)
    {
        listener->token = token;
        listener->sourceGeneration = source->generation;
        listener->scope.program_epoch = epoch;
        listener->scope.sharing_version = version;
        listener->kind = topic.kind;
        listener->format = topic.format;
    }
    return err;
}

ErrorCode can_receive_init(void)
{
    receiver_state = NULL;
    ErrorCode err = hal_big_alloc(sizeof *receiver_state, (void **)&receiver_state);
    if (err != ERR_OK)
    {
        return err;
    }
    memset(receiver_state, 0, sizeof *receiver_state);
    receiver.clockChecked = hal_time_us();
    (void)internal_bus_sharing_generation(&receiver.epoch, &receiver.mapping);
    return hal_lock_create(&receiver.lock);
}

static ErrorCode bindSource(uint8_t board, uint8_t node, uint8_t force, uint8_t proven, uint64_t at,
                            uint32_t expected)
{
    if (!receiver_state || !bridge.lock || !receiver.lock || board >= 32 || node > 125)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(receiver.lock);
    CanSource *source = &receiver.sources[board];
    if (force && (!source->bound || source->node != node || source->generation != expected))
    {
        hal_unlock(receiver.lock);
        return HAL_BUSY;
    }
    if (!force && ((source->bound && source->node == node) || (!source->bound && !node)))
    {
        hal_unlock(receiver.lock);
        return ERR_OK;
    }
    if (node)
    {
        for (unsigned i = 0; i < 32; i++)
        {
            if (i != board && receiver.sources[i].bound && receiver.sources[i].node == node)
            {
                hal_unlock(receiver.lock);
                return BUS_ALREADY_DECLARED;
            }
        }
    }
    uint64_t since;
    if (at + 1 > source->since)
    {
        since = at + 1;
    }
    else
    {
        since = source->since;
    }
    uint32_t generation = nextToken();
    *source = (CanSource){.since = since,
                          .generation = generation,
                          .node = node,
                          .clockProven = proven,
                          .proofMs = (uint16_t)(at / 1000)};
    if (node)
    {
        receiver.sourceMask |= UINT32_C(1) << board;
    }
    else
    {
        receiver.sourceMask &= ~(UINT32_C(1) << board);
    }
    hal_unlock(receiver.lock);
    /* The unbound interval rejects new deliveries. Invalidate before publishing
     * the new source; callbacks may reenter binding safely while quality wakes. */
    (void)internal_bus_invalidate_source(board);
    hal_lock(receiver.lock);
    source = &receiver.sources[board];
    uint8_t superseded = source->generation != generation;
    if (!superseded)
    {
        source->bound = node != 0;
    }

    for (unsigned i = 0; i < INTERNAL_BUS_TOPICS; i++)
    {
        Listener *listener = &receiver.listeners[i];
        if (!listener->enabled || listener->scope.source_board != board)
        {
            continue;
        }
        if (!source->bound)
        {
            (void)can_bridge_unsubscribe_port((uint16_t)(1000 + listener->scope.can_channel),
                                              listener->token);
            listener->token = nextToken();
            listener->sourceGeneration = source->generation;
        }
        else if (refreshLocked(listener) != ERR_OK)
        {
            (void)can_bridge_unsubscribe_port((uint16_t)(1000 + listener->scope.can_channel),
                                              listener->token);
            receiver.channels[listener->scope.can_channel] = 0;
            listener->enabled = 0;
        }
    }
    hal_unlock(receiver.lock);
    if (superseded)
    {
        return HAL_BUSY;
    }
    else
    {
        return ERR_OK;
    }
}

ErrorCode can_bridge_bind_source(uint8_t board, uint8_t node)
{
    uint8_t local;
    if (!node || can_bridge_node_id(&local) != ERR_OK || local == node)
    {
        return SYS_INVALID_VALUE;
    }
    return bindSource(board, node, 0, 0, hal_time_us(), 0);
}

ErrorCode can_bridge_unbind_source(uint8_t board)
{
    return bindSource(board, 0, 0, 0, hal_time_us(), 0);
}

/* Proof acquisition starts a new RX/Bus lifetime before making the node
 * usable. No bridge lock is held while quality callbacks can reenter binding. */
ErrorCode can_receive_clock_domain(uint8_t node, uint8_t compatible, uint64_t receivedAt)
{
    if (!receiver_state || !receiver.lock)
    {
        return HAL_BUSY;
    }

    for (unsigned board = 0; board < 32; board++)
    {
        hal_lock(receiver.lock);
        clockSweepLocked(hal_time_us());
        CanSource source = receiver.sources[board];
        if (!source.bound || source.node != node || receivedAt + 1 < source.since ||
            (source.clockProven &&
             (uint16_t)((uint16_t)(receivedAt / 1000) - source.proofMs) >= 32768))
        {
            hal_unlock(receiver.lock);
            continue;
        }
        if (compatible && source.clockProven)
        {
            uint16_t stamp = (uint16_t)(receivedAt / 1000);
            if ((uint16_t)(stamp - source.proofMs) < 32768)
            {
                receiver.sources[board].proofMs = stamp;
            }
            hal_unlock(receiver.lock);
            continue;
        }
        hal_unlock(receiver.lock);
        if (compatible || source.clockProven)
        {
            ErrorCode err =
                bindSource((uint8_t)board, node, 1, compatible, receivedAt, source.generation);
            if (err != ERR_OK)
            {
                return err;
            }
        }
    }
    return ERR_OK;
}

ErrorCode can_bridge_listen(uint16_t channel, uint16_t network)
{
    if (!receiver_state || !bridge.lock || !receiver.lock || channel > 999 || channel == 990)
    {
        return SYS_INVALID_VALUE;
    }
    Topic topic;
    uint32_t epoch;
    uint32_t version;
    uint8_t local;
    ErrorCode err = internal_bus_sharing_state(network, &topic, &epoch, &version);
    if (err != ERR_OK)
    {
        return err;
    }
    if (topic.owner != OWNER_CAN)
    {
        return BUS_NOT_OWNER;
    }
    if (topic.role != TOPIC_ROLE_RECEIVED || topic.can_channel != channel ||
        topic.source_board >= 32)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    err = internal_bus_find(network, &local);
    if (err != ERR_OK)
    {
        return err;
    }
    Listener candidate = {.scope = {.program_epoch = epoch,
                                    .sharing_version = version,
                                    .can_channel = channel,
                                    .source_board = topic.source_board},
                          .network = network,
                          .enabled = 1,
                          .kind = topic.kind,
                          .format = topic.format};
    hal_lock(receiver.lock);
    CanSource *source = &receiver.sources[topic.source_board];
    if (!source->bound)
    {
        err = CAN_BOARD_LOST;
    }
    else if (receiver.listeners[local].enabled && receiver.listeners[local].network == network &&
             receiver.listeners[local].scope.program_epoch == epoch &&
             receiver.listeners[local].scope.sharing_version == version &&
             receiver.listeners[local].scope.source_board == topic.source_board &&
             receiver.listeners[local].scope.can_channel == channel &&
             receiver.listeners[local].sourceGeneration == source->generation)
    {
        hal_unlock(receiver.lock);
        return ERR_OK;
    }
    else
    {
        unsigned occupied = receiver.channels[channel];
        if (occupied && occupied != (unsigned)local + 1)
        {
            Listener *previous = &receiver.listeners[occupied - 1];
            Topic oldTopic;
            uint32_t oldEpoch;
            uint32_t oldVersion;
            ErrorCode live =
                internal_bus_sharing_state(previous->network, &oldTopic, &oldEpoch, &oldVersion);
            if (live == ERR_OK && configured(&oldTopic, previous) &&
                oldEpoch == previous->scope.program_epoch &&
                oldVersion == previous->scope.sharing_version)
            {
                err = BUS_ALREADY_DECLARED;
            }
            else
            {
                previous->enabled = 0;
                receiver.channels[channel] = 0;
                (void)can_bridge_unsubscribe_port((uint16_t)(1000 + channel), previous->token);
            }
        }
        if (err != ERR_OK)
        {
            hal_unlock(receiver.lock);
            return err;
        }
        Listener old = receiver.listeners[local];
        candidate.token = nextToken();
        candidate.sourceGeneration = source->generation;
        err = can_bridge_subscribe_port((uint16_t)(1000 + channel), 12, arrived, candidate.token);
        if (err == ERR_OK)
        {
            if (old.enabled && old.scope.can_channel != channel)
            {
                receiver.channels[old.scope.can_channel] = 0;
                (void)can_bridge_unsubscribe_port((uint16_t)(1000 + old.scope.can_channel),
                                                  old.token);
            }
            receiver.listeners[local] = candidate;
            receiver.channels[channel] = (uint16_t)local + 1;
        }
    }
    hal_unlock(receiver.lock);
    return err;
}

ErrorCode can_bridge_forget_all(void)
{
    if (!receiver_state || !bridge.lock || !receiver.lock)
    {
        return HAL_INVALID_PARAM;
    }

    for (unsigned i = 0; i < INTERNAL_BUS_TOPICS; i++)
    {
        Listener old;
        hal_lock(receiver.lock);
        old = receiver.listeners[i];
        receiver.listeners[i].enabled = 0;
        if (old.enabled)
        {
            receiver.channels[old.scope.can_channel] = 0;
        }
        hal_unlock(receiver.lock);
        if (old.enabled)
        {
            (void)can_bridge_unsubscribe_port((uint16_t)(1000 + old.scope.can_channel), old.token);
            (void)internal_bus_received_unreachable(old.network, &old.scope);
        }
    }
    return ERR_OK;
}

static void arrived(uint8_t node, uint16_t port, uint32_t token, const uint8_t *data, uint16_t size,
                    uint8_t tid)
{
    (void)tid;
    if (!receiver_state || port < 1000 || port > 1999 || port == 1990)
    {
        return;
    }
    unsigned channel = port - 1000;
    Listener listener;
    CanSource source;
    hal_lock(receiver.lock);
    unsigned slot = receiver.channels[channel];
    if (!slot)
    {
        hal_unlock(receiver.lock);
        return;
    }
    clockSweepLocked(hal_time_us());
    listener = receiver.listeners[slot - 1];
    source = receiver.sources[listener.scope.source_board];
    hal_unlock(receiver.lock);
    if (!listener.enabled || listener.token != token || !source.bound || !source.clockProven ||
        source.node != node || source.generation != listener.sourceGeneration)
    {
        countDrop();
        return;
    }
    uint8_t value[8];
    uint8_t length;
    uint16_t time_ms;
    Quality quality = QUALITY_GOOD;
    if (listener.kind == TOPIC_KIND_EVENT || listener.format == TOPIC_FORMAT_BYTES)
    {
        if (size < 4 || size > 11 || !data[0] || data[0] > 8 || size != 3u + data[0])
        {
            countDrop();
            return;
        }
        spaghetti_Event_1_0 event;
        size_t bytes = size;
        if (spaghetti_Event_1_0_deserialize_(&event, data, &bytes) < 0 ||
            event.data.count != data[0] ||
            (listener.format != TOPIC_FORMAT_BYTES && event.data.count != 4))
        {
            countDrop();
            return;
        }
        length = (uint8_t)event.data.count;
        memcpy(value, event.data.elements, length);
        time_ms = event.time_ms;
    }
    else
    {
        spaghetti_Value_1_0 sample;
        size_t bytes = size;
        if (size != 7 || spaghetti_Value_1_0_deserialize_(&sample, data, &bytes) < 0 ||
            sample.quality > QUALITY_UNREACHABLE)
        {
            countDrop();
            return;
        }
        length = 4;
        memcpy(value, &sample.value, 4);
        time_ms = sample.time_ms;
        quality = (Quality)sample.quality;
    }
    hal_lock(bridge.lock);
    uint64_t last = bridge.peers[source.node];
    hal_unlock(bridge.lock);
    if (!last)
    {
        last = source.since;
    }
    if (hal_time_us() + 1 - last >= 3000000)
    {
        quality = QUALITY_UNREACHABLE;
    }
    uint64_t origin;
    uint64_t receivedAt;
    uint8_t clockFresh;
    if (can_bridge_message_received_at(node, port, &receivedAt) != ERR_OK ||
        receivedAt + 1 < source.since ||
        can_clock_network_origin(time_ms, receivedAt, &origin, &clockFresh) != ERR_OK)
    {
        countDrop();
        return;
    }
    if (!clockFresh && quality == QUALITY_GOOD)
    {
        quality = QUALITY_STALE;
    }
    ErrorCode err = internal_bus_publish_received(
        listener.network, &listener.scope, value, length, origin, quality);
    if (err != ERR_OK)
    {
        countDrop();
    }
}
#if defined(SBB_DIAG_RX_COMPARE) && SBB_DIAG_RX_COMPARE
static __attribute__((noinline)) void receiveRoundReference(void)
{
    if (!receiver_state || !receiver.lock)
    {
        return;
    }
    uint32_t expired = 0;
    hal_lock(receiver.lock);
    clockSweepLocked(hal_time_us());

    for (unsigned board = 0; board < 32; board++)
    {
        if (receiver.sources[board].clockExpired)
        {
            expired |= UINT32_C(1) << board;
        }
    }
    hal_unlock(receiver.lock);

    /* Expiry must also retire cached GOOD values and previously captured Bus
     * scopes. Reuse the normal lifetime transition, outside the receiver lock:
     * quality wake callbacks may reenter binding. A newer proof/rebind wins via
     * the generation check and clears clock_expired in its replacement state. */
    for (unsigned board = 0; board < 32; board++)
    {
        if (expired & (UINT32_C(1) << board))
        {
            hal_lock(receiver.lock);
            CanSource source = receiver.sources[board];
            hal_unlock(receiver.lock);
            if (source.bound && source.clockExpired)
            {
                (void)bindSource(
                    (uint8_t)board, source.node, 1, 0, hal_time_us(), source.generation);
            }
        }
    }
    uint32_t epoch;
    uint32_t mapping;
    (void)internal_bus_sharing_generation(&epoch, &mapping);
    uint8_t epochChanged = epoch != receiver.epoch;
    if (epochChanged)
    {
        for (unsigned i = 0; i < INTERNAL_BUS_TOPICS; i++)
        {
            hal_lock(receiver.lock);
            Listener old = receiver.listeners[i];
            uint8_t remove = old.enabled && old.scope.program_epoch != epoch;
            if (remove)
            {
                receiver.listeners[i].enabled = 0;
                if (receiver.channels[old.scope.can_channel] == i + 1)
                {
                    receiver.channels[old.scope.can_channel] = 0;
                }
            }
            hal_unlock(receiver.lock);
            if (remove)
            {
                (void)can_bridge_unsubscribe_port((uint16_t)(1000 + old.scope.can_channel),
                                                  old.token);
            }
        }
        receiver.epoch = epoch;
    }
    uint8_t mappingChanged = epochChanged || mapping != receiver.mapping;
    receiver.mapping = mapping;
    CanSource sources[32];
    uint64_t last_seen[32];
    uint8_t newLoss[32] = {0};
    uint8_t anyLoss = 0;
    hal_lock(receiver.lock);
    memcpy(sources, receiver.sources, sizeof sources);
    hal_unlock(receiver.lock);
    hal_lock(bridge.lock);

    for (unsigned board = 0; board < 32; board++)
    {
        if (sources[board].bound)
        {
            last_seen[board] = bridge.peers[sources[board].node];
        }
        else
        {
            last_seen[board] = 0;
        }
    }
    hal_unlock(bridge.lock);
    uint64_t now = hal_time_us() + 1;
    hal_lock(receiver.lock);

    for (unsigned board = 0; board < 32; board++)
    {
        CanSource *source = &sources[board];
        if (!source->bound || receiver.sources[board].generation != source->generation)
        {
            continue;
        }
        uint64_t last;
        if (last_seen[board])
        {
            last = last_seen[board];
        }
        else
        {
            last = source->since;
        }
        uint8_t lost = now - last >= 3000000;
        newLoss[board] = lost && !receiver.sources[board].lost;
        anyLoss |= newLoss[board];
        receiver.sources[board].lost = lost;
    }
    hal_unlock(receiver.lock);
    /* The common path is 32 small lease checks. Scan mappings only at a
     * topology/lease transition, not 32*256 lock acquisitions on every frame. */
    if (mappingChanged || anyLoss)
    {
        for (unsigned i = 0; i < INTERNAL_BUS_TOPICS; i++)
        {
            Listener listener;
            hal_lock(receiver.lock);
            listener = receiver.listeners[i];
            hal_unlock(receiver.lock);
            if (!listener.enabled)
            {
                continue;
            }
            unsigned board = listener.scope.source_board;
            if (newLoss[board] && listener.sourceGeneration == sources[board].generation)
            {
                (void)internal_bus_received_unreachable(listener.network, &listener.scope);
            }
            if (!mappingChanged)
            {
                continue;
            }
            Topic topic;
            uint32_t current_epoch;
            uint32_t version;
            ErrorCode err =
                internal_bus_sharing_state(listener.network, &topic, &current_epoch, &version);
            if (err == ERR_OK && configured(&topic, &listener) &&
                current_epoch == listener.scope.program_epoch &&
                version == listener.scope.sharing_version)
            {
                continue;
            }
            hal_lock(receiver.lock);
            Listener *current = &receiver.listeners[i];
            uint8_t suspended =
                err == ERR_OK && configured(&topic, &listener) && !receiver.sources[board].bound;
            if (!suspended && current->enabled && current->token == listener.token &&
                refreshLocked(current) != ERR_OK)
            {
                current->enabled = 0;
                receiver.channels[current->scope.can_channel] = 0;
                (void)can_bridge_unsubscribe_port((uint16_t)(1000 + current->scope.can_channel),
                                                  current->token);
            }
            hal_unlock(receiver.lock);
        }
    }
    now = hal_time_us();
    uint32_t dropped = 0;
    hal_lock(receiver.lock);
    if (receiver.dropped && (!receiver.reported || now - receiver.last_report >= 1000000))
    {
        dropped = receiver.dropped;
        receiver.dropped = 0;
        receiver.last_report = now;
        receiver.reported = 1;
    }
    hal_unlock(receiver.lock);
    if (dropped)
    {
        int32_t selectedArg0;
        if (dropped > INT32_MAX)
        {
            selectedArg0 = INT32_MAX;
        }
        else
        {
            selectedArg0 = (int32_t)dropped;
        }
        diagnostics_log(LOG_WARNING, LOG_SOURCE_CAN_BRIDGE, BUS_NOT_OWNER, selectedArg0, 0);
    }
}

#endif
#if defined(SBB_DIAG_RX_COMPARE) && SBB_DIAG_RX_COMPARE
#define RX_OPTIMIZED_NAME static __attribute__((noinline)) void receive_round_optimized
#else
#define RX_OPTIMIZED_NAME void can_receive_round
#endif
RX_OPTIMIZED_NAME(void)
{
    if (!receiver_state || !receiver.lock)
    {
        return;
    }
    uint32_t expired = 0;
    hal_lock(receiver.lock);
    uint64_t checked = hal_time_us();
    if (receiver.sourceMask)
    {
        clockSweepLocked(checked);

        for (unsigned board = 0; board < 32; board++)
        {
            if (receiver.sources[board].clockExpired)
            {
                expired |= UINT32_C(1) << board;
            }
        }
    }
    else
    {
        receiver.clockChecked = checked;
    }
    hal_unlock(receiver.lock);
    /* Expiry must also retire cached GOOD values and previously captured Bus
     * scopes. Reuse the normal lifetime transition, outside the receiver lock:
     * quality wake callbacks may reenter binding. A newer proof/rebind wins via
     * the generation check and clears clock_expired in its replacement state. */
    if (expired)
    {
        for (unsigned board = 0; board < 32; board++)
        {
            if (expired & (UINT32_C(1) << board))
            {
                hal_lock(receiver.lock);
                CanSource source = receiver.sources[board];
                hal_unlock(receiver.lock);
                if (source.bound && source.clockExpired)
                {
                    (void)bindSource(
                        (uint8_t)board, source.node, 1, 0, hal_time_us(), source.generation);
                }
            }
        }
    }
    uint32_t epoch;
    uint32_t mapping;
    (void)internal_bus_sharing_generation(&epoch, &mapping);
    uint8_t epochChanged = epoch != receiver.epoch;
    if (epochChanged)
    {
        for (unsigned i = 0; i < INTERNAL_BUS_TOPICS; i++)
        {
            hal_lock(receiver.lock);
            Listener old = receiver.listeners[i];
            uint8_t remove = old.enabled && old.scope.program_epoch != epoch;
            if (remove)
            {
                receiver.listeners[i].enabled = 0;
                if (receiver.channels[old.scope.can_channel] == i + 1)
                {
                    receiver.channels[old.scope.can_channel] = 0;
                }
            }
            hal_unlock(receiver.lock);
            if (remove)
            {
                (void)can_bridge_unsubscribe_port((uint16_t)(1000 + old.scope.can_channel),
                                                  old.token);
            }
        }
        receiver.epoch = epoch;
    }
    uint8_t mappingChanged = epochChanged || mapping != receiver.mapping;
    receiver.mapping = mapping;
    CanSource sources[32];
    hal_lock(receiver.lock);
    if (!receiver.sourceMask && !mappingChanged && !receiver.dropped)
    {
        hal_unlock(receiver.lock);
        return;
    }
    memcpy(sources, receiver.sources, sizeof sources);
    hal_unlock(receiver.lock);
    uint64_t last_seen[32];
    uint8_t newLoss[32] = {0};
    uint8_t anyLoss = 0;
    hal_lock(bridge.lock);

    for (unsigned board = 0; board < 32; board++)
    {
        if (sources[board].bound)
        {
            last_seen[board] = bridge.peers[sources[board].node];
        }
        else
        {
            last_seen[board] = 0;
        }
    }
    hal_unlock(bridge.lock);
    uint64_t now = hal_time_us() + 1;
    hal_lock(receiver.lock);

    for (unsigned board = 0; board < 32; board++)
    {
        CanSource *source = &sources[board];
        if (!source->bound || receiver.sources[board].generation != source->generation)
        {
            continue;
        }
        uint64_t last;
        if (last_seen[board])
        {
            last = last_seen[board];
        }
        else
        {
            last = source->since;
        }
        uint8_t lost = now - last >= 3000000;
        newLoss[board] = lost && !receiver.sources[board].lost;
        anyLoss |= newLoss[board];
        receiver.sources[board].lost = lost;
    }
    hal_unlock(receiver.lock);
    /* The common path is 32 small lease checks. Scan mappings only at a
     * topology/lease transition, not 32*256 lock acquisitions on every frame. */
    if (mappingChanged || anyLoss)
    {
        for (unsigned i = 0; i < INTERNAL_BUS_TOPICS; i++)
        {
            Listener listener;
            hal_lock(receiver.lock);
            listener = receiver.listeners[i];
            hal_unlock(receiver.lock);
            if (!listener.enabled)
            {
                continue;
            }
            unsigned board = listener.scope.source_board;
            if (newLoss[board] && listener.sourceGeneration == sources[board].generation)
            {
                (void)internal_bus_received_unreachable(listener.network, &listener.scope);
            }
            if (!mappingChanged)
            {
                continue;
            }
            Topic topic;
            uint32_t current_epoch;
            uint32_t version;
            ErrorCode err =
                internal_bus_sharing_state(listener.network, &topic, &current_epoch, &version);
            if (err == ERR_OK && configured(&topic, &listener) &&
                current_epoch == listener.scope.program_epoch &&
                version == listener.scope.sharing_version)
            {
                continue;
            }
            hal_lock(receiver.lock);
            Listener *current = &receiver.listeners[i];
            uint8_t suspended =
                err == ERR_OK && configured(&topic, &listener) && !receiver.sources[board].bound;
            if (!suspended && current->enabled && current->token == listener.token &&
                refreshLocked(current) != ERR_OK)
            {
                current->enabled = 0;
                receiver.channels[current->scope.can_channel] = 0;
                (void)can_bridge_unsubscribe_port((uint16_t)(1000 + current->scope.can_channel),
                                                  current->token);
            }
            hal_unlock(receiver.lock);
        }
    }
    now = hal_time_us();
    uint32_t dropped = 0;
    hal_lock(receiver.lock);
    if (receiver.dropped && (!receiver.reported || now - receiver.last_report >= 1000000))
    {
        dropped = receiver.dropped;
        receiver.dropped = 0;
        receiver.last_report = now;
        receiver.reported = 1;
    }
    hal_unlock(receiver.lock);
    if (dropped)
    {
        int32_t selectedArg02;
        if (dropped > INT32_MAX)
        {
            selectedArg02 = INT32_MAX;
        }
        else
        {
            selectedArg02 = (int32_t)dropped;
        }
        diagnostics_log(LOG_WARNING, LOG_SOURCE_CAN_BRIDGE, BUS_NOT_OWNER, selectedArg02, 0);
    }
}

#undef RX_OPTIMIZED_NAME
#if defined(SBB_DIAG_RX_COMPARE) && SBB_DIAG_RX_COMPARE
/* Diagnostic-only selector: both algorithms remain on the CAN context.
 * No callbacks/logging under receiver.lock; production has no selector. */
static struct
{
    uint32_t rounds;
    uint8_t fast;
    uint8_t seen;
} receiveCompare;

void can_receive_round(void)
{
    if ((receiveCompare.rounds++ & 127u) == 0)
    {
        LogLevel level;
        if (diagnostics_profile_level(LOG_SOURCE_TOPOLOGY_DISCOVERY, &level) == ERR_OK)
        {
            uint8_t fast = level >= LOG_INFO;
            if (!receiveCompare.seen || fast != receiveCompare.fast)
            {
                receiveCompare.fast = fast;
                receiveCompare.seen = 1;
                diagnostics_log(LOG_INFO, LOG_SOURCE_CAN_BRIDGE, LOG_MSG_RX_COMPARE_MODE, fast, 1);
            }
        }
    }
    if (receiveCompare.fast)
    {
        receive_round_optimized();
    }
    else
    {
        receiveRoundReference();
    }
}
#endif
