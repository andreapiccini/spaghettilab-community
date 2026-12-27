/** DEV-03/04: observers retain exact commit ordinals. The serialized maintenance owner reads
 * quality and advances state/retries under Registry.lock; no registry lock or upward call in a bus
 * callback. */
#include <stdatomic.h>
#include <string.h>
#include "registry_private.h"
#include "internal_bus.h"
#include "system_tables.h"
#include "decisions.h"
#include "error_codes.h"

/* Exact commit ordinals, not callback arrival counts: publishers can be
 * preempted after the Bus commits and before observers run. PSRAM keeps these
 * non-ISR bookkeeping arrays out of the constrained internal RAM region. */
typedef struct
{
    atomic_uint_fast64_t published[256];
    uint64_t seen[256];
} HealthPublications;

static HealthPublications *observations;

static struct
{
    uint8_t subscriber;
    uint8_t watching;
    uint8_t running;
    uint8_t paused;
    uint8_t retry[32];
    uint8_t active[32];
    uint16_t networks[256];
    uint16_t count;
    uint32_t commandConfirmed;
    uint64_t ttl[32];
    uint64_t due[32];
} health;

static void published(uint8_t local, const Event *event, const PublishObservation *observation)
{
    (void)event;
    uint_fast64_t previous =
        atomic_load_explicit(&observations->published[local], memory_order_acquire);

    while (previous < observation->publication &&
           !atomic_compare_exchange_weak_explicit(&observations->published[local],
                                                  &previous,
                                                  observation->publication,
                                                  memory_order_release,
                                                  memory_order_acquire))
    {
    }
}

ErrorCode registry_health_init(void)
{
    memset(&health, 0, sizeof health);
    health.subscriber = 0xff;
    observations = NULL;
    ErrorCode err;
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
    err = hal_big_static_alloc(sizeof *observations, (void **)&observations);
#else
    err = hal_big_alloc(sizeof *observations, (void **)&observations);
#endif
    if (err != ERR_OK)
    {
        return err;
    }
    memset(observations, 0, sizeof *observations);

    for (unsigned i = 0; i < 256; i++)
    {
        atomic_init(&observations->published[i], 0);
    }
    err = internal_bus_add_observer(LOG_SOURCE_DEVICE_REGISTRY, published, &health.subscriber);
    if (err != ERR_OK)
    {
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
        (void)hal_big_static_release((void **)&observations);
#else
        (void)hal_big_free(observations);
        observations = NULL;
#endif
    }
    return err;
}

typedef struct
{
    uint16_t id;
    uint16_t error;
    uint8_t state;
} StateNotice;

static StateNotice notice(const DeviceEntry *e)
{
    return (StateNotice){e->device_id, e->last_error, (uint8_t)e->state};
}

static void publishNotice(const StateNotice *e)
{
    const uint8_t event[6] = {
        (uint8_t)e->id,
        (uint8_t)(e->id >> 8),
        e->state,
        0,
        (uint8_t)e->error,
        (uint8_t)(e->error >> 8),
    };
    (void)internal_bus_publish(TOPIC_DEVICE_STATE, LOG_SOURCE_DEVICE_REGISTRY, event, 6);
}

void registry_state_event(const DeviceEntry *e)
{
    StateNotice n = notice(e);
    publishNotice(&n);
}

static void invalidate(DeviceEntry *e);

void registry_health_stop_locked(void)
{
    health.commandConfirmed = 0;
    registry.remoteAccepting = 0;
    health.running = 0;
    health.paused = 0;
    memset(health.retry, 0, sizeof health.retry);

    for (unsigned i = 0; i < registry.count; ++i)
    {
        if (health.active[i])
        {
            invalidate(&registry.entries[i]);
        }
    }
}

void registry_health_detach_locked(void)
{
    for (unsigned i = 0; i < health.count; ++i)
    {
        (void)internal_bus_unsubscribe(health.networks[i], health.subscriber);
        (void)internal_bus_mark_stale(health.networks[i]);
    }
    health.count = 0;
    health.watching = 0;
    memset(health.active, 0, sizeof health.active);
    registry_health_stop_locked();
}

static void invalidate(DeviceEntry *e)
{
    uint64_t cutoff = 0;
    uint32_t epoch;
    (void)internal_bus_observation_cursor(&cutoff, &epoch);

    for (unsigned n = 0; n < e->topic_count; ++n)
    {
        unsigned local = (unsigned)e->first_topic + n;
        if (local >= 256)
        {
            continue;
        }
        observations->seen[local] = cutoff;
        (void)internal_bus_mark_stale((uint16_t)(e->first_topic_network + n));
    }
}

ErrorCode device_registry_watch_topics(void)
{
    if (!registry.lock || health.subscriber == 0xff)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(registry.lock);
    if (health.watching)
    {
        hal_unlock(registry.lock);
        return ERR_OK;
    }
    uint64_t ttl[32] = {0};
    ErrorCode err = ERR_OK;

    for (unsigned i = 0; i < registry.count && err == ERR_OK; ++i)
    {
        DeviceEntry *e = &registry.entries[i];
        if (e->local && e->instance == 0xff)
        {
            err = DEV_UNKNOWN;
            break;
        }

        for (unsigned n = 0; n < e->topic_count; ++n)
        {
            TopicInfo info;
            err = internal_bus_info((uint16_t)(e->first_topic_network + n), &info);
            if (err != ERR_OK)
            {
                break;
            }
            int conditionMatches;
            if (e->local)
            {
                conditionMatches = (info.owner != (OWNER_PROTOTHREAD(e->instance))) != 0;
            }
            else
            {
                conditionMatches = (info.owner != (OWNER_CAN)) != 0;
            }
            if (!conditionMatches)
            {
                conditionMatches = ((unsigned)e->first_topic + n != info.local) != 0;
            }
            if (conditionMatches)
            {
                err = BUS_NOT_OWNER;
                break;
            }
            if (info.kind == TOPIC_KIND_VALUE && info.period_ms)
            {
                uint64_t ms = (uint64_t)D28_STALE_FACTOR * info.period_ms;
                if (ms < D28_STALE_MIN_MS)
                {
                    ms = D28_STALE_MIN_MS;
                }
                if (!ttl[i] || ms * 1000u < ttl[i])
                {
                    ttl[i] = ms * 1000u;
                }
            }
        }
    }

    for (unsigned i = 0; i < registry.count && err == ERR_OK; ++i)
    {
        DeviceEntry *e = &registry.entries[i];
        health.active[i] = 1;
        health.ttl[i] = ttl[i];
        if (ttl[i])
        {
            health.due[i] = hal_time_us() + ttl[i];
        }
        else
        {
            health.due[i] = UINT64_MAX;
        }

        for (unsigned n = 0; n < e->topic_count; ++n)
        {
            if (health.count >= 256)
            {
                err = BUS_TOO_MANY_SUBSCRIPTIONS;
                break;
            }
            uint16_t network = (uint16_t)(e->first_topic_network + n);
            err = internal_bus_subscribe(network, health.subscriber, NULL);
            if (err != ERR_OK)
            {
                break;
            }
            health.networks[health.count++] = network;
        }
        if (err == ERR_OK)
        {
            invalidate(e);
        }
    }
    if (err != ERR_OK)
    {
        registry_health_detach_locked();
    }
    else
    {
        health.watching = 1;
    }
    hal_unlock(registry.lock);
    return err;
}

ErrorCode device_registry_start(void)
{
    if (!registry.lock)
    {
        return ERR_OK;
    }
    StateNotice events[32];
    unsigned count = 0;
    hal_lock(registry.lock);
    health.commandConfirmed = 0;
    registry.remoteAcceptAfter = hal_time_us();
    registry.remoteAccepting = 1;
    health.running = 1;
    health.paused = 0;
    memset(health.retry, 0, sizeof health.retry);

    for (unsigned i = 0; i < registry.count; ++i)
    {
        DeviceEntry *e = &registry.entries[i];
        registry_remove_retries_locked(i);
        DeviceState next;
        if (!e->local && !registry.remoteReachable[i])
        {
            next = DEVICE_UNREACHABLE;
        }
        else
        {
            next = DEVICE_STARTING;
        }
        ErrorCode error;
        if (next == DEVICE_UNREACHABLE)
        {
            error = DEV_UNREACHABLE;
        }
        else
        {
            error = ERR_OK;
        }
        if (e->state != next || e->last_error != error)
        {
            e->state = next;
            e->last_error = error;
            e->retries = 0;
            events[count++] = notice(e);
        }
        else
        {
            e->retries = 0;
        }
        if (health.active[i])
        {
            invalidate(e);
            if (health.ttl[i])
            {
                health.due[i] = hal_time_us() + health.ttl[i];
            }
            else
            {
                health.due[i] = UINT64_MAX;
            }
        }
    }
    hal_unlock(registry.lock);

    for (unsigned i = 0; i < count; ++i)
    {
        publishNotice(&events[i]);
    }
    return ERR_OK;
}

void device_registry_pause(uint8_t paused)
{
    if (!registry.lock)
    {
        return;
    }
    hal_lock(registry.lock);
    if (!paused && health.paused)
    {
        registry.remoteAcceptAfter = hal_time_us();
    }
    health.paused = paused != 0;
    registry.remoteAccepting = health.running && !health.paused;
    if (!paused)
    {
        for (unsigned i = 0; i < registry.count; ++i)
        {
            if (health.active[i])
            {
                invalidate(&registry.entries[i]);
                if (health.ttl[i])
                {
                    health.due[i] = hal_time_us() + health.ttl[i];
                }
                else
                {
                    health.due[i] = UINT64_MAX;
                }
            }
        }
    }
    hal_unlock(registry.lock);
}

static uint8_t errorLocked(unsigned i, ErrorCode code)
{
    DeviceEntry *e = &registry.entries[i];
    DeviceState old = e->state;
    ErrorCode previous = e->last_error;
    invalidate(e);
    if (e->retries < D35_DEVICE_RETRIES)
    {
        ++e->retries;
    }
    e->last_error = code;
    if (e->retries >= D35_DEVICE_RETRIES)
    {
        e->state = DEVICE_ERROR;
        health.retry[i] = 0;
        registry_remove_retries_locked(i);
    }
    else
    {
        e->state = DEVICE_RETRYING;
        if (e->local && health.retry[i] < D35_DEVICE_RETRIES - 1)
        {
            ++health.retry[i];
        }
    }
    if (health.ttl[i])
    {
        health.due[i] = hal_time_us() + health.ttl[i];
    }
    else
    {
        health.due[i] = UINT64_MAX;
    }
    return old != e->state || previous != code;
}

static void retryLocked(unsigned i)
{
    if (!registry.entries[i].local)
    {
        health.retry[i] = 0;
        return;
    }

    while (health.retry[i] && registry_enqueue_retry_locked(i) == ERR_OK)
    {
        --health.retry[i];
    }
}

ErrorCode device_registry_report_error(uint8_t pt, ErrorCode code)
{
    if (!registry.lock || pt >= 32 || code < 0x8000)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = DEV_UNKNOWN;
    DeviceEntry event;
    uint8_t emit = 0;
    hal_lock(registry.lock);

    for (unsigned i = 0; i < registry.count; ++i)
    {
        DeviceEntry *e = &registry.entries[i];
        if (!e->local || e->instance != pt)
        {
            continue;
        }
        emit = errorLocked(i, code);
        retryLocked(i);
        if (emit)
        {
            event = *e;
        }
        err = ERR_OK;
        break;
    }
    hal_unlock(registry.lock);
    if (emit)
    {
        registry_state_event(&event);
    }
    return err;
}

void registry_health_round(void)
{
    StateNotice events[32];
    unsigned count = 0;
    hal_lock(registry.lock);
    if (!health.running || health.paused)
    {
        hal_unlock(registry.lock);
        return;
    }
    uint64_t now = hal_time_us();

    for (unsigned i = 0; i < registry.count; ++i)
    {
        DeviceEntry *e = &registry.entries[i];
        if (!e->local && (!registry.remoteReachable[i] || registry.remoteDirty[i]))
        {
            continue;
        }
        uint8_t fresh = !e->topic_count && ((health.commandConfirmed >> i) & 1u);
        uint8_t stale = 0;
        health.commandConfirmed &= ~(1u << i);
        if (health.active[i])
        {
            for (unsigned n = 0; n < e->topic_count; ++n)
            {
                unsigned local = (unsigned)e->first_topic + n;
                TopicInfo info;
                if (local >= 256 ||
                    internal_bus_info((uint16_t)(e->first_topic_network + n), &info) != ERR_OK)
                {
                    continue;
                }
                uint64_t serial =
                    atomic_load_explicit(&observations->published[local], memory_order_acquire);
                if (serial > observations->seen[local])
                {
                    observations->seen[local] = serial;
                    int conditionMatches2;
                    conditionMatches2 = (info.quality == QUALITY_GOOD) != 0;
                    if (conditionMatches2)
                    {
                        if (e->local)
                        {
                            conditionMatches2 =
                                (info.owner == (OWNER_PROTOTHREAD(e->instance))) != 0;
                        }
                        else
                        {
                            conditionMatches2 = (info.owner == (OWNER_CAN)) != 0;
                        }
                    }
                    if (conditionMatches2)
                    {
                        if (e->local)
                        {
                            fresh = 1;
                        }
                        else
                        {
                            Topic topic;
                            uint32_t epoch;
                            uint32_t version;
                            if (internal_bus_sharing_state(
                                    info.network, &topic, &epoch, &version) == ERR_OK &&
                                topic.role == TOPIC_ROLE_RECEIVED && topic.source_board < 32)
                            {
                                fresh = 1;
                            }
                        }
                    }
                }
                if (info.kind == TOPIC_KIND_VALUE && info.period_ms && info.quality != QUALITY_GOOD)
                {
                    stale = 1;
                }
            }
        }
        if (fresh)
        {
            uint8_t emit = e->state != DEVICE_READY || e->last_error;
            e->state = DEVICE_READY;
            e->retries = 0;
            e->last_error = ERR_OK;
            health.retry[i] = 0;
            registry_remove_retries_locked(i);
            if (health.ttl[i])
            {
                health.due[i] = now + health.ttl[i];
            }
            else
            {
                health.due[i] = UINT64_MAX;
            }
            if (emit)
            {
                events[count++] = notice(e);
            }
        }
        else if (health.active[i] && stale && e->state != DEVICE_ERROR && now >= health.due[i])
        {
            if (errorLocked(i, DEV_DRIVER_ERROR))
            {
                events[count++] = notice(e);
            }
        }
        retryLocked(i);
    }
    hal_unlock(registry.lock);

    for (unsigned i = 0; i < count; ++i)
    {
        publishNotice(&events[i]);
    }
}

void registry_health_reachability_capture_locked(unsigned index)
{
    if (index >= registry.count || registry.entries[index].local)
    {
        return;
    }
    uint64_t cutoff = 0;
    uint32_t epoch;
    (void)internal_bus_observation_cursor(&cutoff, &epoch);
    health.commandConfirmed &= ~(1u << index);
    DeviceEntry *e = &registry.entries[index];

    for (unsigned n = 0; n < e->topic_count; n++)
    {
        unsigned local = (unsigned)e->first_topic + n;
        TopicInfo info;
        if (local < 256 &&
            internal_bus_info((uint16_t)(e->first_topic_network + n), &info) == ERR_OK &&
            info.local == local)
        {
            observations->seen[local] = cutoff;
        }
    }
}

void registry_health_reachability_apply_locked(unsigned index)
{
    if (index >= registry.count || registry.entries[index].local)
    {
        return;
    }
    DeviceEntry *e = &registry.entries[index];
    health.retry[index] = 0;
    if (health.ttl[index])
    {
        health.due[index] = hal_time_us() + health.ttl[index];
    }
    else
    {
        health.due[index] = UINT64_MAX;
    }
    /* On recovery a new commit may already exist while its observer is still
     * pending. Never turn that valid sample stale merely because delivery lags.
     * The exact admission watermark decides freshness in health_round instead. */
    if (!health.active[index] || registry.remoteReachable[index])
    {
        return;
    }

    for (unsigned n = 0; n < e->topic_count; n++)
    {
        unsigned local = (unsigned)e->first_topic + n;
        if (local < 256 && atomic_load_explicit(&observations->published[local],
                                                memory_order_acquire) <= observations->seen[local])
        {
            (void)internal_bus_mark_stale((uint16_t)(e->first_topic_network + n));
        }
    }
}

void registry_health_command_success_locked(unsigned index)
{
    if (index < registry.count && !registry.entries[index].topic_count)
    {
        health.commandConfirmed |= 1u << index;
    }
}

void registry_health_driver_reply_locked(uint8_t driver, ErrorCode status, uint64_t deadline)
{
    if (status != ERR_OK || !deadline || (int64_t)(hal_time_us() - deadline) >= 0)
    {
        return;
    }

    for (unsigned i = 0; i < registry.count; i++)
    {
        if (registry.entries[i].local && registry.entries[i].instance == driver)
        {
            registry_health_command_success_locked(i);
        }
    }
}
