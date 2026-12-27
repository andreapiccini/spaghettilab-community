/** CAN-02: publisher callbacks only enqueue immutable, generation-tagged samples. */
#include <string.h>
#include "can_private.h"
#include "internal_bus.h"
#include "hal_platform_services.h"
#include "diagnostics.h"
#include "system_tables.h"
#include "error_codes.h"
#include "spaghetti/Value_1_0.h"
#include "spaghetti/Event_1_0.h"
#define SIGNAL_QUEUE 32u
#if defined(SBB_EXPERIMENT_COMPACT_BOOKKEEPING) && SBB_EXPERIMENT_COMPACT_BOOKKEEPING
#define COMPACT_RATES 1

typedef struct
{
    uint64_t publication;
    uint64_t time;
    uint32_t epoch;
    uint32_t version;
} Rate;

_Static_assert(sizeof(Rate) == 24, "rate timestamps and versions remain full width");
#else
#define COMPACT_RATES 0

typedef struct
{
    uint64_t publication;
    uint64_t time;
    uint32_t epoch;
    uint32_t version;
    uint8_t sent;
} Rate;
#endif
typedef struct
{
    Topic topic;
    uint64_t publication;
    uint32_t epoch;
    uint32_t version;
    uint8_t used;
    uint8_t priority;
} Pending;

typedef struct
{
    HalLock *lock;
    Rate rates[INTERNAL_BUS_TOPICS];
    Pending queue[SIGNAL_QUEUE];
#if COMPACT_RATES
    uint8_t sent[(INTERNAL_BUS_TOPICS + 7u) / 8u];
#endif
    uint32_t dropped;
    uint32_t seenEpoch;
    uint32_t seenMapping;
    uint64_t last_report;
    uint8_t reported;
} SignalState;

static SignalState *signals_state;
#define signals (*signals_state)

/* All bitmap/Rate accesses retain the same signals.lock ownership. */
static uint8_t rateSent(const Rate *rate, unsigned local)
{
#if COMPACT_RATES
    (void)rate;
    return (signals.sent[local / 8u] >> (local % 8u)) & 1u;
#else
    (void)local;
    return rate->sent;
#endif
}

static void rateSetSent(Rate *rate, unsigned local)
{
#if COMPACT_RATES
    (void)rate;
    signals.sent[local / 8u] |= (uint8_t)(1u << (local % 8u));
#else
    (void)local;
    rate->sent = 1;
#endif
}

static uint8_t priority(const Topic *topic)
{
    if (topic->kind == TOPIC_KIND_EVENT || topic->format == TOPIC_FORMAT_BYTES)
    {
        return 2;
    }
    else
    {
        if (topic->period_ms <= 100)
        {
            return 3;
        }
        else
        {
            return 4;
        }
    }
}

static void forward(uint8_t local, const Topic *topic, const PublishObservation *observation)
{
    if (!signals_state || !signals.lock || !observation->sharing_version)
    {
        return;
    }
    hal_lock(signals.lock);
    Rate *rate = &signals.rates[local];
    /* Publication serials survive mapping/program changes. Reject a delayed old
     * callback before it can reset a newer lifetime's rate limiter. */
    if (observation->publication <= rate->publication)
    {
        hal_unlock(signals.lock);
        return;
    }
    if (rate->epoch != observation->program_epoch || rate->version != observation->sharing_version)
    {
        *rate =
            (Rate){.epoch = observation->program_epoch, .version = observation->sharing_version};
#if COMPACT_RATES
        signals.sent[local / 8u] &= (uint8_t)~(1u << (local % 8u));
#endif
    }
    rate->publication = observation->publication;
    if (rateSent(rate, local) &&
        (topic->timestamp_us < rate->time || topic->timestamp_us - rate->time < 10000))
    {
        hal_unlock(signals.lock);
        return;
    }
    uint8_t level = priority(topic);
    unsigned slot = 0;

    while (slot < SIGNAL_QUEUE && signals.queue[slot].used)
    {
        slot++;
    }
    if (slot == SIGNAL_QUEUE)
    {
        unsigned victim = SIGNAL_QUEUE;
        uint8_t worst = level;

        for (unsigned i = 0; i < SIGNAL_QUEUE; i++)
        {
            if (signals.queue[i].priority > worst)
            {
                victim = i;
                worst = signals.queue[i].priority;
            }
        }
        if (signals.dropped < UINT32_MAX)
        {
            signals.dropped++;
        }
        if (victim == SIGNAL_QUEUE)
        {
            hal_unlock(signals.lock);
            return;
        }
        slot = victim;
    }
    signals.queue[slot] = (Pending){.topic = *topic,
                                    .publication = observation->publication,
                                    .epoch = observation->program_epoch,
                                    .version = observation->sharing_version,
                                    .used = 1,
                                    .priority = level};
    rate->time = topic->timestamp_us;
    rateSetSent(rate, local);
    hal_unlock(signals.lock);
}

ErrorCode can_signals_init(void)
{
    signals_state = NULL;
    ErrorCode err = hal_big_alloc(sizeof *signals_state, (void **)&signals_state);
    if (err != ERR_OK)
    {
        return err;
    }
    memset(signals_state, 0, sizeof *signals_state);
    err = hal_lock_create(&signals.lock);
    if (err == ERR_OK)
    {
        err = internal_bus_sharing_generation(&signals.seenEpoch, &signals.seenMapping);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_set_remote_observer(forward);
    }
    return err;
}

static uint8_t take(Pending *out)
{
    hal_lock(signals.lock);
    unsigned slot = SIGNAL_QUEUE;

    for (unsigned i = 0; i < SIGNAL_QUEUE; i++)
    {
        if (signals.queue[i].used &&
            (slot == SIGNAL_QUEUE || signals.queue[i].priority < signals.queue[slot].priority ||
             (signals.queue[i].priority == signals.queue[slot].priority &&
              signals.queue[i].publication < signals.queue[slot].publication)))
        {
            slot = i;
        }
    }
    if (slot < SIGNAL_QUEUE)
    {
        *out = signals.queue[slot];
        signals.queue[slot].used = 0;
    }
    hal_unlock(signals.lock);
    return slot < SIGNAL_QUEUE;
}

void can_signals_round(void)
{
    if (!signals_state || !signals.lock)
    {
        return;
    }
    uint32_t epoch;
    uint32_t mapping;
    if (internal_bus_sharing_generation(&epoch, &mapping) == ERR_OK &&
        (epoch != signals.seenEpoch || mapping != signals.seenMapping))
    {
        hal_lock(bridge.lock);
        can_purge_signals_locked();
        hal_unlock(bridge.lock);
        signals.seenEpoch = epoch;
        signals.seenMapping = mapping;
    }
    /* Preserve mapping revocation above and the full path for pending loss
     * reports. A later enqueue is picked up by the unchanged next CAN round. */
    hal_lock(signals.lock);
    uint8_t work = signals.dropped != 0;

    for (unsigned i = 0; i < SIGNAL_QUEUE && !work; i++)
    {
        work = signals.queue[i].used;
    }
    hal_unlock(signals.lock);
    if (!work)
    {
        return;
    }
    uint64_t commonNow;
    /* Retain bounded pending observations until a network epoch is available. */
    if (!can_clock_network_ready() || can_bridge_common_time(hal_time_us(), &commonNow) != ERR_OK)
    {
        return;
    }

    for (unsigned budget = 0; budget < 8; budget++)
    {
        Pending item;
        if (!take(&item))
        {
            break;
        }
        Topic current;
        uint32_t current_epoch;
        uint32_t version;
        if (internal_bus_sharing_state(item.topic.network, &current, &current_epoch, &version) !=
                ERR_OK ||
            current_epoch != item.epoch || version != item.version ||
            current.role != TOPIC_ROLE_PUBLISHED || current.can_channel != item.topic.can_channel)
        {
            continue;
        }
        uint16_t wireTime;
        uint64_t deadline;
        uint8_t clockFresh;
        if (can_clock_network_stamp(item.topic.timestamp_us, &wireTime, &deadline, &clockFresh) !=
            ERR_OK)
        {
            hal_lock(signals.lock);
            if (signals.dropped < UINT32_MAX)
            {
                signals.dropped++;
            }
            hal_unlock(signals.lock);
            continue;
        }
        uint8_t data[11];
        size_t size = sizeof data;
        int8_t serialized;
        if (item.topic.kind == TOPIC_KIND_EVENT || item.topic.format == TOPIC_FORMAT_BYTES)
        {
            spaghetti_Event_1_0 event = {.data = {.count = item.topic.value_len},
                                         .time_ms = wireTime};
            memcpy(event.data.elements, item.topic.value, item.topic.value_len);
            serialized = spaghetti_Event_1_0_serialize_(&event, data, &size);
        }
        else
        {
            uint32_t bits;
            memcpy(&bits, item.topic.value, 4);
            uint8_t selectedQuality;
            if (item.topic.quality == QUALITY_GOOD && !clockFresh)
            {
                selectedQuality = QUALITY_STALE;
            }
            else
            {
                selectedQuality = item.topic.quality;
            }
            spaghetti_Value_1_0 value = {
                .value = bits, .quality = selectedQuality, .time_ms = wireTime};
            serialized = spaghetti_Value_1_0_serialize_(&value, data, &size);
        }
        ErrorCode err;
        if (serialized < 0)
        {
            err = SYS_INVALID_VALUE;
        }
        else
        {
            err = can_publish_until((uint16_t)(1000 + item.topic.can_channel),
                                    item.priority,
                                    data,
                                    (uint16_t)size,
                                    deadline);
        }
        if (err != ERR_OK)
        {
            hal_lock(signals.lock);
            if (signals.dropped < UINT32_MAX)
            {
                signals.dropped++;
            }
            hal_unlock(signals.lock);
        }
    }
    uint64_t now = hal_time_us();
    uint32_t dropped = 0;
    hal_lock(signals.lock);
    if (signals.dropped && (!signals.reported || now - signals.last_report >= 1000000))
    {
        dropped = signals.dropped;
        signals.dropped = 0;
        signals.reported = 1;
        signals.last_report = now;
    }
    hal_unlock(signals.lock);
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
        diagnostics_log(LOG_WARNING, LOG_SOURCE_CAN_BRIDGE, CAN_QUEUE_FULL, selectedArg0, 0);
    }
}
