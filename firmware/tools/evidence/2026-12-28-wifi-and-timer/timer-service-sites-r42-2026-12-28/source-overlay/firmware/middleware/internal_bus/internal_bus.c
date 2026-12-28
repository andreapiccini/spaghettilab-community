/**
 * @file internal_bus.c
 * @brief Topic table, sorted network index, subscriptions and subscribers.
 *
 * Backlog: BUS-01 ... BUS-05. Structures of manual 7.5 (private to this file).
 *
 * Delivery (BUS-02, manual 9.1.2): an EVENT topic goes into the queue of
 * every subscriber (8 events, the oldest is dropped when full, D26/D27); a
 * VALUE topic only sets the "changed" flag. SYSTEM_ACTION subscribers get
 * the Event at once, for values and events. Actions and the wake hook are
 * called after the lock is released, so they may publish themselves.
 *
 * Filters (BUS-03): only for VALUE topics in INT / REAL. Deadband against
 * the last DELIVERED value, maximum rate (extra values are dropped, not
 * delayed), threshold crossing in either direction. The first value after
 * subscribing always passes (nothing to compare with).
 *
 * Interrupts (BUS-04): internal_bus_dispatch_irq publishes the ring events
 * with the interrupt time.
 *
 * Quality (BUS-05): GOOD after publish, STALE when a periodic value is older
 * than max(3 x period, 1 s) (D28), UNREACHABLE when its source board is gone.
 *
 * CAN-02 uses the forwarding observers; COM-06 uses normal subscriptions.
 */
#include <math.h>
#include <stdbool.h>
#include <string.h>
#include <stdatomic.h>

#include "decisions.h"
#include "diagnostics.h"
#include "error_codes.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "internal_bus.h"
#include "system_tables.h"

#define TOPIC_FLAG_IN_USE 0x04
#define NO_CAN_CHANNEL 0xFFFFu

/** One (topic, subscriber) pair (manual 7.5 "Iscrizione"). */
typedef struct
{
#if defined(SBB_EXPERIMENT_COMPACT_BOOKKEEPING) && SBB_EXPERIMENT_COMPACT_BOOKKEEPING
    uint8_t used : 1;
    uint8_t changed : 1;
    uint8_t has_threshold : 1;
    uint8_t hasLast : 1;
    uint8_t lastLen : 4;
    uint8_t topic;
    uint8_t subscriber;
#else
    uint8_t used;
    uint8_t topic;
    uint8_t subscriber;
    uint8_t changed;
#endif
    float deadband;
    uint32_t min_interval_us;
    float threshold;
#if !defined(SBB_EXPERIMENT_COMPACT_BOOKKEEPING) || !SBB_EXPERIMENT_COMPACT_BOOKKEEPING
    uint8_t has_threshold;
    uint8_t lastLen;
    uint8_t hasLast; /* a value was delivered already */
#endif
    uint8_t lastValue[8];
    uint64_t last_us;
} Subscription;
#if defined(SBB_EXPERIMENT_COMPACT_BOOKKEEPING) && SBB_EXPERIMENT_COMPACT_BOOKKEEPING
_Static_assert(sizeof(Subscription) == 32, "full subscription capacity with compact private flags");
#endif

/** A subscriber with its event queue (manual 7.5 "Iscritto e coda"). */
typedef struct
{
    uint8_t used;
    OwnerId owner;
    uint8_t kind; /* SubscriberKind */
    uint8_t head; /* oldest event */
    uint8_t count;
    uint16_t dropped;
    SystemAction action;
    SystemObserver observer;
    Event queue[INTERNAL_BUS_QUEUE_EVENTS];
} Subscriber;

_Static_assert(sizeof(Topic) == 32, "Topic must be 32 bytes (manual 7.5)");
_Static_assert(sizeof(Event) == 24, "Event must be 24 bytes (manual 7.5)");

static Topic topics[INTERNAL_BUS_TOPICS];
static uint16_t index_network[INTERNAL_BUS_TOPICS]; /* sorted */
static uint8_t index_local[INTERNAL_BUS_TOPICS];
static uint16_t topic_count;

/* Task-only tables; IRQ ingress is dispatched by its owning context. Keep
 * topic values/internal IRQ storage in DRAM, account these tables in PSRAM. */
typedef struct
{
    Subscription subscriptions[INTERNAL_BUS_SUBSCRIPTIONS];
    Subscriber subscribers[INTERNAL_BUS_SUBSCRIBERS];
} BusCold;

static _Atomic(BusCold *) cold;
#define subscriptions (cold->subscriptions)
#define subscribers (cold->subscribers)
static HalLock *lock;
static WakeHook wake_hook;
static RemoteHook remote_hook;
static RemoteObserver remote_observer;
static uint32_t sharing_versions[INTERNAL_BUS_TOPICS];
static uint32_t sharing_serial;
static uint32_t program_epoch;
static uint64_t publication_serial;
/* Invalidation token only: readers must still use the locked APIs for tables
 * and coherent value/epoch pairs. Publish after the complete mutation. */
static atomic_uint program_epoch_snapshot;
_Static_assert(sizeof(atomic_uint) == 4 && _Alignof(atomic_uint) >= 4,
               "aligned 32-bit epoch snapshot");

#if defined(SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM) && SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM
/* Lock-owned exact prefilter; the canonical PSRAM record is still validated. */
static uint16_t subscriptionTopicKey[INTERNAL_BUS_SUBSCRIPTIONS];
_Static_assert(sizeof subscriptionTopicKey == 512, "bounded hot topic keys");
#endif

#if defined(SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS) && SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS
/* Same mutex and ascending physical order as the canonical subscription table. */
static uint32_t activeSubscriptions[8];
_Static_assert(INTERNAL_BUS_SUBSCRIPTIONS == 256, "bitmap covers the full table");

static inline unsigned activeSubscriptionNext(unsigned from)
{
    if (from >= INTERNAL_BUS_SUBSCRIPTIONS)
    {
        return INTERNAL_BUS_SUBSCRIPTIONS;
    }
    unsigned word = from >> 5;
    uint32_t bits = activeSubscriptions[word] & (UINT32_MAX << (from & 31u));

    while (!bits && ++word < 8)
    {
        bits = activeSubscriptions[word];
    }
    if (bits)
    {
        return word * 32u + (unsigned)__builtin_ctz(bits);
    }
    else
    {
        return INTERNAL_BUS_SUBSCRIPTIONS;
    }
}
#endif

#if defined(SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX) && SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX
/* Lock-owned derived index. Ascending physical slot order preserves callback
 * order even when registration reuses a hole. The large tables stay in PSRAM. */
#define SUBSCRIPTION_NONE UINT16_MAX
static uint16_t subscriptionHead[INTERNAL_BUS_TOPICS];
static uint16_t subscriptionNext[INTERNAL_BUS_SUBSCRIPTIONS];
_Static_assert(INTERNAL_BUS_SUBSCRIPTIONS < UINT16_MAX, "subscription sentinel");
_Static_assert(sizeof subscriptionHead + sizeof subscriptionNext == 1024,
               "subscription index budget");

static void subscriptionIndexRebuild(void)
{
    memset(subscriptionHead, 0xff, sizeof subscriptionHead);
    memset(subscriptionNext, 0xff, sizeof subscriptionNext);

    for (unsigned n = INTERNAL_BUS_SUBSCRIPTIONS; n > 0; --n)
    {
        unsigned i = n - 1;
        const Subscription *s = &subscriptions[i];
        if (!s->used)
        {
            continue;
        }
        subscriptionNext[i] = subscriptionHead[s->topic];
        subscriptionHead[s->topic] = (uint16_t)i;
    }
}

static void subscriptionIndexInsert(uint16_t index, uint8_t topic)
{
    uint16_t *link = &subscriptionHead[topic];

    while (*link != SUBSCRIPTION_NONE && *link < index)
    {
        link = &subscriptionNext[*link];
    }
    subscriptionNext[index] = *link;
    *link = index;
}
#endif

/* Backlog: BUS-01. Binary search; returns the position in the index where
 * network is or would be inserted, *found tells which. */
static uint16_t indexPosition(uint16_t network, bool *found)
{
    uint16_t low = 0;
    uint16_t high = topic_count;

    while (low < high)
    {
        const uint16_t mid = (uint16_t)((low + high) / 2u);
        if (index_network[mid] < network)
        {
            low = (uint16_t)(mid + 1u);
        }
        else
        {
            high = mid;
        }
    }
    *found = low < topic_count && index_network[low] == network;
    return low;
}

static Topic *find_topic(uint16_t network, uint8_t *local)
{
    bool found;
    const uint16_t pos = indexPosition(network, &found);
    if (!found)
    {
        return NULL;
    }
    if (local != NULL)
    {
        *local = index_local[pos];
    }
    return &topics[index_local[pos]];
}

/* Backlog: BUS-01. Must be called with the lock held. */
static ErrorCode declareLocked(uint16_t network, TopicKind kind, TopicFormat format, uint16_t unit,
                               OwnerId owner, uint16_t period_ms, uint8_t flags, uint8_t *local)
{
    if ((unsigned)kind > TOPIC_KIND_EVENT || (unsigned)format > TOPIC_FORMAT_BYTES)
    {
        return SYS_INVALID_VALUE;
    }
    bool found;
    const uint16_t pos = indexPosition(network, &found);
    if (found)
    {
        return BUS_ALREADY_DECLARED;
    }
    if (topic_count >= INTERNAL_BUS_TOPICS)
    {
        return BUS_TABLE_FULL;
    }
    unsigned slot = 0;

    while (topics[slot].flags & TOPIC_FLAG_IN_USE)
    {
        slot++;
    }
    topics[slot] = (Topic){
        .network = network,
        .kind = (uint8_t)kind,
        .format = (uint8_t)format,
        .unit = unit,
        .owner = owner,
        .role = TOPIC_ROLE_LOCAL,
        .flags = (uint8_t)((flags & (TOPIC_FLAG_SHARED | TOPIC_FLAG_WRITABLE)) | TOPIC_FLAG_IN_USE),
        .quality = QUALITY_STALE, /* no value yet */
        .can_channel = NO_CAN_CHANNEL,
        .period_ms = period_ms,
    };
    memmove(&index_network[pos + 1u],
            &index_network[pos],
            (topic_count - pos) * sizeof index_network[0]);
    memmove(&index_local[pos + 1u], &index_local[pos], (topic_count - pos) * sizeof index_local[0]);
    index_network[pos] = network;
    index_local[pos] = (uint8_t)slot;
    topic_count++;
    if (local != NULL)
    {
        *local = (uint8_t)slot;
    }
    return ERR_OK;
}

/* Backlog: BUS-01. */
ErrorCode internal_bus_init(void)
{
    cold = NULL;
    lock = NULL;
    topic_count = 0;
    BusCold *created = NULL;
    ErrorCode allocated = hal_big_alloc(sizeof *created, (void **)&created);
    if (allocated != ERR_OK)
    {
        return allocated;
    }
    memset(created, 0, sizeof *created);
    if (hal_lock_create(&lock) != ERR_OK)
    {
        (void)hal_big_free(created);
        return SYS_OUT_OF_MEMORY;
    }
    (void)hal_lock(lock);
    atomic_store_explicit(&cold, created, memory_order_release);
    memset(topics, 0, sizeof topics);
    memset(subscriptions, 0, sizeof subscriptions);
#if defined(SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM) && SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM
    memset(subscriptionTopicKey, 0, sizeof subscriptionTopicKey);
#endif
#if defined(SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS) && SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS
    memset(activeSubscriptions, 0, sizeof activeSubscriptions);
#endif
#if defined(SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX) && SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX
    subscriptionIndexRebuild();
#endif
    memset(subscribers, 0, sizeof subscribers);
    topic_count = 0;
    program_epoch = 0;
    publication_serial = 0;
    atomic_store_explicit(&program_epoch_snapshot, 0, memory_order_release);
    wake_hook = NULL;
    remote_hook = NULL;
    remote_observer = NULL;
    sharing_serial = 0;
    memset(sharing_versions, 0, sizeof sharing_versions);
    ErrorCode err = ERR_OK;

    for (unsigned i = 0; i < system_topic_count && err == ERR_OK; i++)
    {
        const SystemTopicInfo *t = &system_topic_table[i];
        err = declareLocked(t->network,
                            (TopicKind)t->kind,
                            (TopicFormat)t->format,
                            t->unit,
                            t->owner,
                            t->period_ms,
                            0,
                            NULL);
    }
    (void)hal_unlock(lock);
    return err;
}

/* Backlog: BUS-01. */
ErrorCode internal_bus_declare(uint16_t network, TopicKind kind, TopicFormat format, uint16_t unit,
                               OwnerId owner, uint16_t period_ms, uint8_t flags, uint8_t *local)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    (void)hal_lock(lock);
    const ErrorCode err =
        declareLocked(network, kind, format, unit, owner, period_ms, flags, local);
    (void)hal_unlock(lock);
    return err;
}

/* Backlog: BUS-02. Put an event in a subscriber queue; full -> drop the
 * oldest. Returns 1 if something was dropped. Lock held. */
static int enqueue(Subscriber *sub, const Event *event)
{
    int dropped = 0;
    if (sub->count == INTERNAL_BUS_QUEUE_EVENTS)
    {
        sub->head = (uint8_t)((sub->head + 1u) % INTERNAL_BUS_QUEUE_EVENTS);
        sub->count--;
        sub->dropped++;
        dropped = 1;
    }
    sub->queue[(sub->head + sub->count) % INTERNAL_BUS_QUEUE_EVENTS] = *event;
    sub->count++;
    return dropped;
}

/* Backlog: BUS-03. Topic value as a number (INT little-endian i32 or REAL). */
static double asNumber(const Topic *t, const uint8_t *bytes)
{
    if (t->format == TOPIC_FORMAT_REAL)
    {
        float f;
        memcpy(&f, bytes, sizeof f);
        return (double)f;
    }
    int32_t i;
    memcpy(&i, bytes, sizeof i);
    return (double)i;
}

/* Backlog: BUS-03. 1 = deliver to this subscription. Lock held; t already
 * holds the new value and its time. */
static int filterPass(Subscription *s, const Topic *t)
{
    if (t->kind != TOPIC_KIND_VALUE || t->format == TOPIC_FORMAT_BYTES)
    {
        memcpy(s->lastValue, t->value, sizeof s->lastValue);
        s->lastLen = t->value_len;
        s->hasLast = 1;
        s->last_us = t->timestamp_us;
        return 1;
    }
    if (s->hasLast)
    {
        const double nowValue = asNumber(t, t->value);
        const double lastValue = asNumber(t, s->lastValue);
        if (fabs(nowValue - lastValue) < (double)s->deadband)
        {
            return 0;
        }
        if (t->timestamp_us - s->last_us < s->min_interval_us)
        {
            return 0;
        }
        if (s->has_threshold &&
            ((lastValue < (double)s->threshold) == (nowValue < (double)s->threshold)))
        {
            return 0; /* same side: not crossed */
        }
    }
    s->lastLen = t->value_len;
    s->hasLast = 1;
    memcpy(s->lastValue, t->value, sizeof s->lastValue);
    s->last_us = t->timestamp_us;
    return 1;
}

static uint8_t receivedMatches(const Topic *topic, uint8_t local, const ReceivedTopic *binding)
{
    return program_epoch == binding->program_epoch &&
           sharing_versions[local] == binding->sharing_version &&
           topic->role == TOPIC_ROLE_RECEIVED && topic->can_channel == binding->can_channel &&
           topic->source_board == binding->source_board;
}

static uint64_t qualityChangedLocked(const uint8_t changed[INTERNAL_BUS_TOPICS]);

#if defined(SBB_EXPERIMENT_BUS_SUBSCRIBER_SLICE_IRAM) && SBB_EXPERIMENT_BUS_SUBSCRIBER_SLICE_IRAM
typedef struct
{
    SystemAction *pending_actions;
    SystemObserver *pending_observers;
    unsigned actions_count;
    unsigned observers_count;
    uint64_t wake_mask;
    uint64_t overflow_mask;
} BusPublicationDelivery;

/* Ordinary task only, same bus mutex; no retained VM or topic pointer. */
#if defined(__clang__)
#define BUS_SLICE_ATTR __attribute__((noinline))
#else
#define BUS_SLICE_ATTR __attribute__((noinline, noclone))
#endif
static BUS_SLICE_ATTR void bus_publish_subscribers(Topic *topic, uint8_t local,
                                                   const Event *published_event,
                                                   BusPublicationDelivery *work)
{
    Subscription *const scan_subscriptions = subscriptions;
    Subscriber *const scan_subscribers = subscribers;
#define BUS_SCAN_HELPER_LOCAL 1
#define BUS_SCAN_SUBSCRIPTIONS scan_subscriptions
#define BUS_SCAN_SUBSCRIBERS scan_subscribers
#define actions (work->pending_actions)
#define observers (work->pending_observers)
#define action_count (work->actions_count)
#define observer_count (work->observers_count)
#define to_wake (work->wake_mask)
#define overflow (work->overflow_mask)
#define event (*published_event)
#include "publish_subscriptions.inc"
#undef event
#undef overflow
#undef to_wake
#undef observer_count
#undef action_count
#undef observers
#undef actions
#undef BUS_SCAN_SUBSCRIBERS
#undef BUS_SCAN_SUBSCRIPTIONS
#undef BUS_SCAN_HELPER_LOCAL
}

#undef BUS_SLICE_ATTR
#endif

/* Backlog: BUS-01 (check, store, changed), BUS-02 (queues, actions, wake),
 * BUS-04 (time given by the caller: the interrupt time for the ring). */
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
#define LIGHT_PUBLISH_SPAN(n)                                                                      \
    do                                                                                             \
    {                                                                                              \
        if (immediate)                                                                             \
        {                                                                                          \
            hal_latency_light_span(n);                                                             \
        }                                                                                          \
    } while (0)
#else
#define LIGHT_PUBLISH_SPAN(n) ((void)0)
#endif
#if defined(SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN) && SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN
#define PREPARED_PARAMETERS , const uint32_t *prepared, BusPublicationAdmission admission
#define NO_PREPARED_PUBLICATION , NULL, NULL

static unsigned publicationSelectionNext(const uint32_t selected[8], unsigned from)
{
    if (from >= INTERNAL_BUS_SUBSCRIPTIONS)
    {
        return INTERNAL_BUS_SUBSCRIPTIONS;
    }
    unsigned word = from >> 5;
    uint32_t bits = selected[word] & (UINT32_MAX << (from & 31u));

    while (!bits && ++word < 8)
    {
        bits = selected[word];
    }
    if (bits)
    {
        return word * 32u + (unsigned)__builtin_ctz(bits);
    }
    else
    {
        return INTERNAL_BUS_SUBSCRIPTIONS;
    }
}
#else
#define PREPARED_PARAMETERS
#define NO_PREPARED_PUBLICATION
#endif
static ErrorCode publishAt(uint16_t network, OwnerId who, const uint8_t *value, uint8_t len,
                           uint64_t timestamp_us, const ReceivedTopic *received, Quality quality,
                           uint8_t immediate PREPARED_PARAMETERS)
{
    SystemAction actions[INTERNAL_BUS_SUBSCRIBERS];
    SystemObserver observers[INTERNAL_BUS_SUBSCRIBERS];
    unsigned action_count = 0;
    unsigned observer_count = 0;
    PublishObservation observation = {0};
    uint64_t to_wake = 0;  /* bit per subscriber */
    uint64_t overflow = 0; /* bit per subscriber whose queue was full */
    Event event = {0};
    Topic remoteTopic = {0};
    RemoteHook forward = NULL;
    RemoteObserver observeRemote = NULL;
    ErrorCode err = ERR_OK;

#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    hal_publish_trace_bus_begin();
#endif
    /* The try wrapper already owns the mutex; blocking callers acquire here. */
    ErrorCode acquired;
    if (immediate)
    {
        acquired = ERR_OK;
    }
    else
    {
        acquired = hal_lock(lock);
    }
    if (acquired != ERR_OK)
    {
        return acquired; /* No bus state changed before ownership. */
    }
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    hal_publish_trace_phase(2);
#endif

#if defined(SBB_EXPERIMENT_BUS_TABLE_SNAPSHOT) && SBB_EXPERIMENT_BUS_TABLE_SNAPSHOT
    /* The arena lives from pre-task init onward. Record mutations still use
     * this same mutex; do not repeat the initialization-token atomic in loops. */
    Subscription *const publication_subscriptions = subscriptions;
    Subscriber *const publication_subscribers = subscribers;
#endif
    LIGHT_PUBLISH_SPAN(601);
    uint8_t local = 0;
    Topic *topic = find_topic(network, &local);
    if (topic == NULL)
    {
        err = BUS_UNKNOWN_TOPIC;
    }
    else if (topic->owner != who)
    {
        err = BUS_NOT_OWNER;
    }
    else if (received && !receivedMatches(topic, local, received))
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    else if (quality > QUALITY_UNREACHABLE || quality < QUALITY_GOOD)
    {
        err = SYS_INVALID_VALUE;
    }
    else if (value == NULL || len == 0 || len > 8 ||
             (topic->format != TOPIC_FORMAT_BYTES && len != 4))
    {
        err = SYS_INVALID_VALUE;
    }
    else
    {
#if defined(SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN) && SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN
        /* Last effect-free boundary. No partially updated topic/filter/queue. */
        if (admission && !admission())
        {
            (void)hal_unlock(lock);
            return HAL_BUSY;
        }
#endif
        LIGHT_PUBLISH_SPAN(602);
        const uint64_t now = timestamp_us;
        uint8_t oldQuality = topic->quality;
        observation.previous_len = topic->value_len;
        memcpy(observation.previous, topic->value, sizeof topic->value);
        memcpy(topic->value, value, len);
        topic->value_len = len;
        topic->timestamp_us = now;
        topic->quality = quality;
        event.topic = local;
        event.len = len;
        memcpy(event.data, value, len);
        event.timestamp_us = now;
        observation.publication = ++publication_serial;
        observation.program_epoch = program_epoch;
        event.publication = (uint32_t)observation.publication;
        event.program_epoch = (uint16_t)program_epoch;
        observation.sharing_version = sharing_versions[local];
        if (topic->role == TOPIC_ROLE_PUBLISHED)
        {
            remoteTopic = *topic;
            forward = remote_hook;
            observeRemote = remote_observer;
        }
        LIGHT_PUBLISH_SPAN(603);
#if defined(SBB_EXPERIMENT_BUS_SUBSCRIBER_SLICE_IRAM) && SBB_EXPERIMENT_BUS_SUBSCRIBER_SLICE_IRAM
        BusPublicationDelivery delivery = {actions, observers, 0, 0, 0, 0};
        bus_publish_subscribers(topic, local, &event, &delivery);
        action_count = delivery.actions_count;
        observer_count = delivery.observers_count;
        to_wake = delivery.wake_mask;
        overflow = delivery.overflow_mask;
#else
#define BUS_SCAN_SUBSCRIPTIONS publication_subscriptions
#define BUS_SCAN_SUBSCRIBERS publication_subscribers
#if defined(SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN) && SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN
        if (prepared)
        {
            for (unsigned i = publicationSelectionNext(prepared, 0); i < INTERNAL_BUS_SUBSCRIPTIONS;
                 i = publicationSelectionNext(prepared, i + 1u))
            {
#include "publish_subscription_body.inc"
            }
        }
        else
#endif
        {
#include "publish_subscriptions.inc"
        }
#undef BUS_SCAN_SUBSCRIPTIONS
#undef BUS_SCAN_SUBSCRIBERS
#endif
        LIGHT_PUBLISH_SPAN(604);
        if (oldQuality != quality)
        {
            uint8_t changed[INTERNAL_BUS_TOPICS] = {0};
            changed[local] = 1;
            to_wake |= qualityChangedLocked(changed);
        }
    }
    const WakeHook hook = wake_hook;
    LIGHT_PUBLISH_SPAN(605);
    (void)hal_unlock(lock);
    LIGHT_PUBLISH_SPAN(606);
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    hal_publish_trace_phase(3);
#endif

    if (err == BUS_NOT_OWNER)
    {
        diagnostics_log(LOG_WARNING, LOG_SOURCE_INTERNAL_BUS, BUS_NOT_OWNER, network, who);
    }
    LIGHT_PUBLISH_SPAN(607);

    for (unsigned i = 0; i < action_count; i++)
    {
        actions[i](local, &event);
    }

    for (unsigned i = 0; i < observer_count; i++)
    {
        observers[i](local, &event, &observation);
    }

#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    hal_publish_trace_phase(4);
#endif
    LIGHT_PUBLISH_SPAN(608);
    if (forward)
    {
        forward(local, &remoteTopic);
    }
    if (observeRemote)
    {
        observeRemote(local, &remoteTopic, &observation);
    }

#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    hal_publish_trace_phase(5);
#endif
    LIGHT_PUBLISH_SPAN(609);
#if defined(SBB_EXPERIMENT_BUS_EMPTY_WAKE_GUARD) && SBB_EXPERIMENT_BUS_EMPTY_WAKE_GUARD
    if (to_wake || overflow)
    {
#endif
#if defined(SBB_EXPERIMENT_BUS_WAKE_BITS) && SBB_EXPERIMENT_BUS_WAKE_BITS
        uint64_t recipients = to_wake | overflow;

        while (recipients)
        {
            uint32_t low = (uint32_t)recipients;
            unsigned i;
            if (low)
            {
                i = (unsigned)__builtin_ctz(low);
            }
            else
            {
                i = 32u + (unsigned)__builtin_ctz((uint32_t)(recipients >> 32));
            }
            recipients &= recipients - 1u;
#else
    for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIBERS; i++)
    {
#endif
            if (overflow & (1ull << i))
            {
                diagnostics_log(
                    LOG_WARNING, LOG_SOURCE_INTERNAL_BUS, BUS_QUEUE_FULL, (int32_t)i, network);
            }
            if ((to_wake & (1ull << i)) && hook != NULL)
            {
                hook((uint8_t)i);
            }
        }
#if defined(SBB_EXPERIMENT_BUS_EMPTY_WAKE_GUARD) && SBB_EXPERIMENT_BUS_EMPTY_WAKE_GUARD
    }
#endif

#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    hal_publish_trace_bus_end();
#endif
    return err;
}

/* Backlog: BUS-01. */
ErrorCode internal_bus_publish(uint16_t network, OwnerId who, const uint8_t *value, uint8_t len)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    return publishAt(
        network, who, value, len, hal_time_us(), NULL, QUALITY_GOOD, 0 NO_PREPARED_PUBLICATION);
}

/* DEC-VM-BUS-RETRY: the same commit, callbacks and validation; no effect on BUSY. */
ErrorCode internal_bus_try_publish(uint16_t network, OwnerId who, const uint8_t *value, uint8_t len)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    uint64_t timestamp_us = hal_time_us();
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    hal_latency_light_span(600);
#endif
    ErrorCode acquired = hal_try_lock(lock);
    if (acquired != ERR_OK)
    {
        return acquired;
    }
    return publishAt(
        network, who, value, len, timestamp_us, NULL, QUALITY_GOOD, 1 NO_PREPARED_PUBLICATION);
}

#if defined(SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN) && SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN
ErrorCode internal_bus_try_publish_prepared(uint16_t network, OwnerId who, const uint8_t *value,
                                            uint8_t len, BusPublicationAdmission admission)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (!admission)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    hal_latency_light_span(610);
#endif
    if (!admission())
    {
        return HAL_BUSY;
    }
    uint64_t timestamp_us = hal_time_us();
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    hal_native_timer_mark(6300u);
#endif
    ErrorCode acquired = hal_try_lock(lock);
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    hal_native_timer_mark(6301u);
#endif

    if (acquired != ERR_OK)
    {
        return acquired;
    }
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    hal_latency_light_span(611);
#endif
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    hal_native_timer_mark(6310u);
#endif
    uint32_t selected[8] = {0};
    uint8_t local = 0;
    Topic *topic = find_topic(network, &local);
    if (topic)
    {
        const Subscription *const table = subscriptions;
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
        hal_latency_light_span(612);
#endif
        for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIPTIONS; ++i)
        {
            if ((i % SBB_PUBLISH_PREPARED_SCAN_BLOCK_SLOTS) == 0 && !admission())
            {
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
                hal_latency_light_span(614);
#endif
                (void)hal_unlock(lock);
                return HAL_BUSY;
            }
            if (table[i].used && table[i].topic == local)
            {
                selected[i >> 5] |= UINT32_C(1) << (i & 31u);
            }
        }
    }
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    hal_latency_light_span(613);
    hal_latency_light_span(615);
#endif
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    hal_native_timer_mark(6311u);
#endif
    /* Still the same mutex: selection cannot go stale before full commit. */
    return publishAt(
        network, who, value, len, timestamp_us, NULL, QUALITY_GOOD, 1, selected, admission);
}
#endif

/* Backlog: BUS-04. Empty the interrupt ring (HAL-12), oldest first, and
 * publish each event with the time of the interrupt. Interrupt topics are
 * owned by the HAL (LOG_SOURCE_HAL, see system topics row_edge_*). */
ErrorCode internal_bus_dispatch_irq(void)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    IrqEvent e;

    while (hal_irq_take(&e) == ERR_OK)
    {
        uint8_t value[4];
        memcpy(value, &e.value, sizeof value);
        (void)publishAt(e.network,
                        LOG_SOURCE_HAL,
                        value,
                        sizeof value,
                        e.timestamp_us,
                        NULL,
                        QUALITY_GOOD,
                        0 NO_PREPARED_PUBLICATION);
    }
    return ERR_OK;
}

/* Backlog: BUS-01. */
ErrorCode internal_bus_read(uint16_t network, uint8_t value[8], uint8_t *len,
                            uint64_t *timestamp_us, Quality *quality)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (value == NULL || len == NULL || timestamp_us == NULL || quality == NULL)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = ERR_OK;
    (void)hal_lock(lock);
    const Topic *topic = find_topic(network, NULL);
    if (topic == NULL)
    {
        err = BUS_UNKNOWN_TOPIC;
    }
    else
    {
        memcpy(value, topic->value, sizeof topic->value);
        *len = topic->value_len;
        *timestamp_us = topic->timestamp_us;
        *quality = (Quality)topic->quality;
    }
    (void)hal_unlock(lock);
    return err;
}

/* Backlog: BUS-01. */
static ErrorCode addSubscriber(OwnerId owner, SubscriberKind kind, SystemAction action,
                               SystemObserver observer, uint8_t *subscriber)
{
    if (subscriber == NULL || (unsigned)kind > SUBSCRIBER_CAN ||
        (kind == SUBSCRIBER_SYSTEM_ACTION) != (action != NULL || observer != NULL) ||
        (action && observer))
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = BUS_TABLE_FULL;
    (void)hal_lock(lock);

    for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIBERS; i++)
    {
        if (!subscribers[i].used)
        {
            subscribers[i] = (Subscriber){.used = 1,
                                          .owner = owner,
                                          .kind = (uint8_t)kind,
                                          .action = action,
                                          .observer = observer};
            *subscriber = (uint8_t)i;
            err = ERR_OK;
            break;
        }
    }
    (void)hal_unlock(lock);
    return err;
}

ErrorCode internal_bus_add_subscriber(OwnerId owner, SubscriberKind kind, SystemAction action,
                                      uint8_t *subscriber)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    return addSubscriber(owner, kind, action, NULL, subscriber);
}

ErrorCode internal_bus_add_observer(OwnerId owner, SystemObserver observer, uint8_t *subscriber)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    return addSubscriber(owner, SUBSCRIBER_SYSTEM_ACTION, NULL, observer, subscriber);
}

/* Backlog: BUS-01. */
ErrorCode internal_bus_subscribe(uint16_t network, uint8_t subscriber,
                                 const SubscribeFilter *filter)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (subscriber >= INTERNAL_BUS_SUBSCRIBERS)
    {
        return SYS_INVALID_VALUE;
    }
    const SubscribeFilter none = {0};
    if (filter == NULL)
    {
        filter = &none;
    }
    /* Backlog: BUS-03. Negative or not-a-number filter values are refused. */
    if (!(filter->deadband >= 0.0f) || (filter->has_threshold && isnan(filter->threshold)))
    {
        return BUS_INVALID_FILTER;
    }
    ErrorCode err = ERR_OK;
    (void)hal_lock(lock);
    uint8_t local;
    if (!subscribers[subscriber].used)
    {
        err = SYS_INVALID_VALUE;
    }
    else if (find_topic(network, &local) == NULL)
    {
        err = BUS_UNKNOWN_TOPIC;
    }
    else
    {
        Subscription *target = NULL;
        Subscription *freeSlot = NULL;

        for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIPTIONS; i++)
        {
            Subscription *s = &subscriptions[i];
            if (s->used && s->topic == local && s->subscriber == subscriber)
            {
                target = s;
                break;
            }
            if (!s->used && freeSlot == NULL)
            {
                freeSlot = s;
            }
        }
        if (target == NULL)
        {
            target = freeSlot;
            if (target != NULL)
            {
                *target = (Subscription){.used = 1, .topic = local, .subscriber = subscriber};
#if defined(SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM) && SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM
                subscriptionTopicKey[target - subscriptions] = (uint16_t)(local + 1u);
#endif
#if defined(SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS) && SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS
                unsigned slot = (unsigned)(target - subscriptions);
                activeSubscriptions[slot >> 5] |= UINT32_C(1) << (slot & 31u);
#endif
#if defined(SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX) && SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX
                subscriptionIndexInsert((uint16_t)(target - subscriptions), local);
#endif
            }
        }
        if (target == NULL)
        {
            err = BUS_TOO_MANY_SUBSCRIPTIONS;
        }
        else
        {
            target->deadband = filter->deadband;
            target->min_interval_us = filter->min_interval_us;
            target->threshold = filter->threshold;
            target->has_threshold = filter->has_threshold != 0;
            target->hasLast = 0; /* new filter: next value always passes */
        }
    }
    (void)hal_unlock(lock);
    return err;
}

/* Backlog: BUS-01. */
ErrorCode internal_bus_changed(uint8_t subscriber, uint16_t network, uint8_t *changed)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (changed == NULL)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = ERR_OK;
    *changed = 0;
    (void)hal_lock(lock);
    uint8_t local;
    if (find_topic(network, &local) == NULL)
    {
        err = BUS_UNKNOWN_TOPIC;
    }
    else
    {
        for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIPTIONS; i++)
        {
            Subscription *s = &subscriptions[i];
            if (s->used && s->topic == local && s->subscriber == subscriber)
            {
                *changed = s->changed;
                s->changed = 0;
                break;
            }
        }
    }
    (void)hal_unlock(lock);
    return err;
}

/* Backlog: BUS-02. */
ErrorCode internal_bus_next_event(uint8_t subscriber, Event *event)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (event == NULL || subscriber >= INTERNAL_BUS_SUBSCRIBERS)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = BUS_EMPTY;
    (void)hal_lock(lock);
    Subscriber *sub = &subscribers[subscriber];
    if (sub->used && sub->count > 0)
    {
        *event = sub->queue[sub->head];
        sub->head = (uint8_t)((sub->head + 1u) % INTERNAL_BUS_QUEUE_EVENTS);
        sub->count--;
        err = ERR_OK;
    }
    (void)hal_unlock(lock);
    return err;
}

/* Backlog: BUS-02. */
ErrorCode internal_bus_unsubscribe(uint16_t network, uint8_t subscriber)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    ErrorCode err = ERR_OK;
    (void)hal_lock(lock);
    uint8_t local;
    if (find_topic(network, &local) == NULL)
    {
        err = BUS_UNKNOWN_TOPIC;
    }
    else
    {
        for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIPTIONS; i++)
        {
            Subscription *s = &subscriptions[i];
            if (s->used && s->topic == local && s->subscriber == subscriber)
            {
                s->used = 0;
#if defined(SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM) && SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM
                subscriptionTopicKey[i] = 0;
#endif
#if defined(SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS) && SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS
                activeSubscriptions[i >> 5] &= ~(UINT32_C(1) << (i & 31u));
#endif
#if defined(SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX) && SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX
                subscriptionIndexRebuild();
#endif
                break;
            }
        }
    }
    (void)hal_unlock(lock);
    return err;
}

/* Backlog: BUS-02. */
ErrorCode internal_bus_set_wake_hook(WakeHook hook)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    (void)hal_lock(lock);
    wake_hook = hook;
    (void)hal_unlock(lock);
    return ERR_OK;
}

/* Backlog: BUS-02. */
ErrorCode internal_bus_dropped(uint8_t subscriber, uint16_t *dropped)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (dropped == NULL || subscriber >= INTERNAL_BUS_SUBSCRIBERS)
    {
        return SYS_INVALID_VALUE;
    }
    (void)hal_lock(lock);
    *dropped = subscribers[subscriber].dropped;
    (void)hal_unlock(lock);
    return ERR_OK;
}

/* CAN-03: quality changes wake readers without a fabricated publication,
 * watch/capture trigger, fresh timestamp or empty initial sample. Lock held. */
static uint64_t qualityChangedLocked(const uint8_t changed[INTERNAL_BUS_TOPICS])
{
#if defined(SBB_EXPERIMENT_BUS_QUALITY_SCAN_INDEX) && SBB_EXPERIMENT_BUS_QUALITY_SCAN_INDEX
    /* Existing topic index, not a new subscription index. With no transition
     * the original loop cannot change a flag or wake anyone. */
    uint8_t any = 0;

    for (unsigned n = 0; n < topic_count; ++n)
    {
        if (changed[index_local[n]])
        {
            any = 1;
            break;
        }
    }
    if (!any)
    {
        return 0;
    }
#endif
    uint64_t wake = 0;

    for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIPTIONS; i++)
    {
        Subscription *s = &subscriptions[i];
        if (!s->used || !changed[s->topic] || !s->hasLast ||
            topics[s->topic].kind != TOPIC_KIND_VALUE)
        {
            continue;
        }
        if (subscribers[s->subscriber].kind == SUBSCRIBER_SYSTEM_ACTION)
        {
            continue;
        }
        s->changed = 1;
        wake |= 1ull << s->subscriber;
    }
    return wake;
}

static void qualityWake(WakeHook hook, uint64_t wake)
{
    if (hook)
    {
        for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIBERS; i++)
        {
            if (wake & (1ull << i))
            {
                hook((uint8_t)i);
            }
        }
    }
}

/* Backlog: BUS-05. Periodic check (every 100 ms, system round): values not
 * published for max(3 x period_ms, 1 s) become STALE (D28). UNREACHABLE
 * stays until the next publish. */
ErrorCode internal_bus_check_quality(void)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    uint8_t changed[INTERNAL_BUS_TOPICS] = {0};
    (void)hal_lock(lock);
    const uint64_t now = hal_time_us();
#if defined(SBB_EXPERIMENT_BUS_QUALITY_SCAN_INDEX) && SBB_EXPERIMENT_BUS_QUALITY_SCAN_INDEX
    for (unsigned n = 0; n < topic_count; ++n)
    {
        unsigned i = index_local[n];
#else
    for (unsigned i = 0; i < INTERNAL_BUS_TOPICS; i++)
    {
#endif
        Topic *t = &topics[i];
        if (!(t->flags & TOPIC_FLAG_IN_USE) || t->kind != TOPIC_KIND_VALUE || t->period_ms == 0 ||
            t->quality != QUALITY_GOOD)
        {
            continue;
        }
        uint64_t limitMs = (uint64_t)D28_STALE_FACTOR * t->period_ms;
        if (limitMs < D28_STALE_MIN_MS)
        {
            limitMs = D28_STALE_MIN_MS;
        }
        if (now >= t->timestamp_us && now - t->timestamp_us > limitMs * 1000u)
        {
            t->quality = QUALITY_STALE;
            changed[i] = 1;
        }
    }
    uint64_t wake = qualityChangedLocked(changed);
    WakeHook hook = wake_hook;
    (void)hal_unlock(lock);
    qualityWake(hook, wake);
    return ERR_OK;
}

/* Backlog: BUS-05. Mark a topic as received from another board (CAN-03). */
ErrorCode internal_bus_set_received(uint16_t network, uint8_t source_board)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (source_board >= 32 && source_board != 0xff)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = ERR_OK;
    uint8_t changed[INTERNAL_BUS_TOPICS] = {0};
    (void)hal_lock(lock);
    uint8_t local;
    Topic *t = find_topic(network, &local);
    if (t == NULL)
    {
        err = BUS_UNKNOWN_TOPIC;
    }
    else
    {
        if (t->role != TOPIC_ROLE_RECEIVED || t->source_board != source_board)
        {
            if (++sharing_serial == 0)
            {
                ++sharing_serial;
            }
            sharing_versions[local] = sharing_serial;
        }
        t->role = TOPIC_ROLE_RECEIVED;
        t->source_board = source_board;
        if (source_board == 0xff && t->quality != QUALITY_UNREACHABLE)
        {
            t->quality = QUALITY_UNREACHABLE;
            changed[local] = 1;
        }
    }
    uint64_t wake = qualityChangedLocked(changed);
    WakeHook hook = wake_hook;
    (void)hal_unlock(lock);
    qualityWake(hook, wake);
    return err;
}

/* Backlog: BUS-05. Every RECEIVED topic of that board -> UNREACHABLE. */
static ErrorCode sourceLost(uint8_t board, uint8_t invalidate)
{
    if (board >= 32)
    {
        return SYS_INVALID_VALUE;
    }
    uint8_t changed[INTERNAL_BUS_TOPICS] = {0};
    hal_lock(lock);

    for (unsigned i = 0; i < INTERNAL_BUS_TOPICS; i++)
    {
        Topic *topic = &topics[i];
        if (!(topic->flags & TOPIC_FLAG_IN_USE) || topic->role != TOPIC_ROLE_RECEIVED ||
            topic->source_board != board)
        {
            continue;
        }
        if (topic->quality != QUALITY_UNREACHABLE)
        {
            topic->quality = QUALITY_UNREACHABLE;
            changed[i] = 1;
        }
        if (invalidate)
        {
            if (++sharing_serial == 0)
            {
                ++sharing_serial;
            }
            sharing_versions[i] = sharing_serial;
        }
    }
    uint64_t wake = qualityChangedLocked(changed);
    WakeHook hook = wake_hook;
    hal_unlock(lock);
    qualityWake(hook, wake);
    return ERR_OK;
}

ErrorCode internal_bus_set_source_lost(uint8_t board)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    return sourceLost(board, 0);
}

ErrorCode internal_bus_invalidate_source(uint8_t board)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    return sourceLost(board, 1);
}

/* Backlog: VM-05. */
ErrorCode internal_bus_find(uint16_t network, uint8_t *local)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (local == NULL)
    {
        return SYS_INVALID_VALUE;
    }
    (void)hal_lock(lock);
    ErrorCode selectedErr;
    if (find_topic(network, local) != NULL)
    {
        selectedErr = ERR_OK;
    }
    else
    {
        selectedErr = BUS_UNKNOWN_TOPIC;
    }
    const ErrorCode err = selectedErr;
    (void)hal_unlock(lock);
    return err;
}

/* Backlog: VM-05. */
ErrorCode internal_bus_ensure_subscribed(uint16_t network, uint8_t subscriber)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    uint8_t local;
    bool found = false;
    (void)hal_lock(lock);
    if (find_topic(network, &local) != NULL)
    {
        for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIPTIONS && !found; i++)
        {
            found = subscriptions[i].used && subscriptions[i].topic == local &&
                    subscriptions[i].subscriber == subscriber;
        }
    }
    (void)hal_unlock(lock);
    if (found)
    {
        return ERR_OK;
    }
    else
    {
        return internal_bus_subscribe(network, subscriber, NULL);
    }
}

/* Backlog: SCH-02. All lookup/consume operations share one bus lock. */
ErrorCode internal_bus_take_delivery(uint8_t subscriber, uint8_t local, Event *event)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (event == NULL || subscriber >= INTERNAL_BUS_SUBSCRIBERS)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = BUS_EMPTY;
    (void)hal_lock(lock);
    Subscriber *s = &subscribers[subscriber];
    Topic *t = &topics[local];
    if (s->used && (t->flags & TOPIC_FLAG_IN_USE))
    {
        if (t->kind == TOPIC_KIND_EVENT)
        {
            for (unsigned i = 0; i < s->count; i++)
            {
                unsigned at = (s->head + i) % INTERNAL_BUS_QUEUE_EVENTS;
                if (s->queue[at].topic != local)
                {
                    continue;
                }
                *event = s->queue[at];

                for (unsigned j = i; j + 1 < s->count; j++)
                {
                    s->queue[(s->head + j) % INTERNAL_BUS_QUEUE_EVENTS] =
                        s->queue[(s->head + j + 1) % INTERNAL_BUS_QUEUE_EVENTS];
                }
                s->count--;
                err = ERR_OK;
                break;
            }
        }
        else
        {
            for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIPTIONS; i++)
            {
                Subscription *sub = &subscriptions[i];
                if (sub->used && sub->subscriber == subscriber && sub->topic == local &&
                    sub->changed)
                {
                    *event =
                        (Event){.topic = local, .len = sub->lastLen, .timestamp_us = sub->last_us};
                    memcpy(event->data, sub->lastValue, sizeof event->data);
                    sub->changed = 0;
                    err = ERR_OK;
                    break;
                }
            }
        }
    }
    (void)hal_unlock(lock);
    return err;
}

/* COM-06: expose metadata without exposing mutable table pointers. */
ErrorCode internal_bus_info(uint16_t network, TopicInfo *info)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (!info)
    {
        return SYS_INVALID_VALUE;
    }
    (void)hal_lock(lock);
    uint8_t local;
    const Topic *t = find_topic(network, &local);
    if (t)
    {
        *info = (TopicInfo){network,
                            local,
                            t->flags,
                            (TopicKind)t->kind,
                            (TopicFormat)t->format,
                            (Quality)t->quality,
                            t->owner,
                            t->period_ms};
    }
    (void)hal_unlock(lock);
    if (t)
    {
        return ERR_OK;
    }
    else
    {
        return BUS_UNKNOWN_TOPIC;
    }
}

/* COM-06: same quality transition as BUS-05 remote-source loss. */
ErrorCode internal_bus_set_owner_lost(OwnerId owner)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    uint8_t changed[INTERNAL_BUS_TOPICS] = {0};
    hal_lock(lock);

    for (unsigned i = 0; i < INTERNAL_BUS_TOPICS; i++)
    {
        if ((topics[i].flags & TOPIC_FLAG_IN_USE) && topics[i].owner == owner &&
            topics[i].quality != QUALITY_UNREACHABLE)
        {
            topics[i].quality = QUALITY_UNREACHABLE;
            changed[i] = 1;
        }
    }
    uint64_t wake = qualityChangedLocked(changed);
    WakeHook hook = wake_hook;
    hal_unlock(lock);
    qualityWake(hook, wake);
    return ERR_OK;
}

/* PRG-03/04: discard queued user events before local indexes can be reused. */
ErrorCode internal_bus_remove_user_topics(void)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    (void)hal_lock(lock);

    for (unsigned s = 0; s < INTERNAL_BUS_SUBSCRIBERS; s++)
    {
        Subscriber *sub = &subscribers[s];
        if (sub->used && sub->owner >= OWNER_PROTOTHREAD(0))
        {
            memset(sub, 0, sizeof *sub);
        }
        else
        {
            unsigned kept = 0;

            for (unsigned n = 0; n < sub->count; n++)
            {
                Event e = sub->queue[(sub->head + n) % INTERNAL_BUS_QUEUE_EVENTS];
                if (topics[e.topic].network < 256)
                {
                    sub->queue[(sub->head + kept++) % INTERNAL_BUS_QUEUE_EVENTS] = e;
                }
            }
            sub->count = (uint8_t)kept;
        }
    }

    for (unsigned i = 0; i < INTERNAL_BUS_SUBSCRIPTIONS; i++)
    {
        Subscription *s = &subscriptions[i];
        if (s->used && (topics[s->topic].network >= 256 || !subscribers[s->subscriber].used))
        {
            s->used = 0;
#if defined(SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM) && SBB_EXPERIMENT_BUS_TOPIC_KEYS_DRAM
            subscriptionTopicKey[i] = 0;
#endif
#if defined(SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS) && SBB_EXPERIMENT_BUS_ACTIVE_SUBSCRIPTIONS
            activeSubscriptions[i >> 5] &= ~(UINT32_C(1) << (i & 31u));
#endif
        }
    }

    for (unsigned i = 0; i < INTERNAL_BUS_TOPICS; i++)
    {
        if (topics[i].network >= 256)
        {
            memset(&topics[i], 0, sizeof topics[i]);
        }
    }
    unsigned kept = 0;

    for (unsigned i = 0; i < topic_count; i++)
    {
        if (index_network[i] < 256)
        {
            index_network[kept] = index_network[i];
            index_local[kept++] = index_local[i];
        }
    }
    topic_count = (uint16_t)kept;
    program_epoch++;
#if defined(SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX) && SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX
    subscriptionIndexRebuild();
#endif
    atomic_store_explicit(&program_epoch_snapshot, program_epoch, memory_order_release);
    (void)hal_unlock(lock);
    return ERR_OK;
}

uint32_t internal_bus_program_epoch(void)
{
    return atomic_load_explicit(&program_epoch_snapshot, memory_order_acquire);
}

ErrorCode internal_bus_bind_owner(uint16_t network, OwnerId expected, OwnerId owner)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (network < 256)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(lock);
    Topic *t = find_topic(network, NULL);
    ErrorCode err;
    if (!t)
    {
        err = BUS_UNKNOWN_TOPIC;
    }
    else
    {
        if (t->owner != expected)
        {
            err = BUS_NOT_OWNER;
        }
        else
        {
            err = ERR_OK;
        }
    }
    if (err == ERR_OK)
    {
        t->owner = owner;
    }
    hal_unlock(lock);
    return err;
}

ErrorCode internal_bus_mark_stale(uint16_t network)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (network < 256)
    {
        return SYS_INVALID_VALUE;
    }
    uint8_t changed[INTERNAL_BUS_TOPICS] = {0};
    hal_lock(lock);
    uint8_t local;
    Topic *topic = find_topic(network, &local);
    if (topic && topic->quality == QUALITY_GOOD)
    {
        topic->quality = QUALITY_STALE;
        changed[local] = 1;
    }
    uint64_t wake = qualityChangedLocked(changed);
    WakeHook hook = wake_hook;
    hal_unlock(lock);
    qualityWake(hook, wake);
    if (topic)
    {
        return ERR_OK;
    }
    else
    {
        return BUS_UNKNOWN_TOPIC;
    }
}

ErrorCode internal_bus_publication_cursor(uint32_t *publication, uint32_t *epoch)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (!lock || !publication || !epoch)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(lock);
    *publication = (uint32_t)publication_serial;
    *epoch = program_epoch;
    hal_unlock(lock);
    return ERR_OK;
}

ErrorCode internal_bus_observation_cursor(uint64_t *publication, uint32_t *epoch)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (!lock || !publication || !epoch)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(lock);
    *publication = publication_serial;
    *epoch = program_epoch;
    hal_unlock(lock);
    return ERR_OK;
}

/* CAN-02: snapshots and mapping changes share the publication lock. */
ErrorCode internal_bus_set_remote_hook(RemoteHook hook)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    remote_hook = hook;
    hal_unlock(lock);
    return ERR_OK;
}

ErrorCode internal_bus_set_remote_observer(RemoteObserver observer)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    remote_observer = observer;
    hal_unlock(lock);
    return ERR_OK;
}

ErrorCode internal_bus_set_sharing(uint16_t network, TopicRole role, uint16_t channel)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (role < TOPIC_ROLE_LOCAL || role > TOPIC_ROLE_RECEIVED ||
        (role != TOPIC_ROLE_LOCAL && (channel > 999 || channel == 990)))
    {
        return SYS_INVALID_VALUE;
    }
    if (role == TOPIC_ROLE_LOCAL)
    {
        channel = NO_CAN_CHANNEL;
    }
    hal_lock(lock);
    uint8_t local;
    Topic *topic = find_topic(network, &local);
    ErrorCode err = ERR_OK;
    if (!topic)
    {
        err = BUS_UNKNOWN_TOPIC;
    }
    else
    {
        for (unsigned i = 0; i < topic_count; i++)
        {
            Topic *other = &topics[index_local[i]];
            if (other != topic && role != TOPIC_ROLE_LOCAL && other->role != TOPIC_ROLE_LOCAL &&
                other->can_channel == channel)
            {
                err = BUS_ALREADY_DECLARED;
                break;
            }
        }
        if (err == ERR_OK && (topic->role != role || topic->can_channel != channel))
        {
            topic->role = role;
            topic->can_channel = channel;
            if (role == TOPIC_ROLE_LOCAL)
            {
                topic->flags &= (uint8_t)~TOPIC_FLAG_SHARED;
            }
            else
            {
                topic->flags |= TOPIC_FLAG_SHARED;
            }
            if (++sharing_serial == 0)
            {
                ++sharing_serial;
            }
            sharing_versions[local] = sharing_serial;
        }
    }
    hal_unlock(lock);
    return err;
}

ErrorCode internal_bus_sharing_state(uint16_t network, Topic *out, uint32_t *epoch,
                                     uint32_t *version)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (!out || !epoch || !version)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(lock);
    uint8_t local;
    Topic *topic = find_topic(network, &local);
    ErrorCode err;
    if (topic)
    {
        err = ERR_OK;
    }
    else
    {
        err = BUS_UNKNOWN_TOPIC;
    }
    if (topic)
    {
        *out = *topic;
        *epoch = program_epoch;
        *version = sharing_versions[local];
    }
    hal_unlock(lock);
    return err;
}

ErrorCode internal_bus_sharing_generation(uint32_t *epoch, uint32_t *generation)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (!epoch || !generation)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(lock);
    *epoch = program_epoch;
    *generation = sharing_serial;
    hal_unlock(lock);
    return ERR_OK;
}

ErrorCode internal_bus_publish_received(uint16_t network, const ReceivedTopic *binding,
                                        const uint8_t *value, uint8_t len, uint64_t origin_us,
                                        Quality quality)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (!binding || binding->source_board >= 32 || binding->can_channel > 999 ||
        binding->can_channel == 990)
    {
        return SYS_INVALID_VALUE;
    }
    return publishAt(
        network, OWNER_CAN, value, len, origin_us, binding, quality, 0 NO_PREPARED_PUBLICATION);
}

ErrorCode internal_bus_received_unreachable(uint16_t network, const ReceivedTopic *binding)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (!binding || binding->source_board >= 32 || binding->can_channel > 999 ||
        binding->can_channel == 990)
    {
        return SYS_INVALID_VALUE;
    }
    uint8_t changed[INTERNAL_BUS_TOPICS] = {0};
    hal_lock(lock);
    uint8_t local;
    Topic *topic = find_topic(network, &local);
    ErrorCode err;
    if (!topic)
    {
        err = BUS_UNKNOWN_TOPIC;
    }
    else
    {
        if (topic->owner != OWNER_CAN)
        {
            err = BUS_NOT_OWNER;
        }
        else
        {
            if (!receivedMatches(topic, local, binding))
            {
                err = PRG_STATE_NOT_ALLOWED;
            }
            else
            {
                err = ERR_OK;
            }
        }
    }
    if (err == ERR_OK && topic->quality != QUALITY_UNREACHABLE)
    {
        topic->quality = QUALITY_UNREACHABLE;
        changed[local] = 1;
    }
    uint64_t wake = qualityChangedLocked(changed);
    WakeHook hook = wake_hook;
    hal_unlock(lock);
    qualityWake(hook, wake);
    return err;
}

ErrorCode internal_bus_resolve_received(uint16_t network, const ReceivedTopic *expected,
                                        uint8_t board)
{
    if (!cold)
    {
        return HAL_BUSY;
    }
    if (!expected || expected->source_board != 0xff || board >= 32)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(lock);
    uint8_t local;
    Topic *topic = find_topic(network, &local);
    ErrorCode err;
    if (!topic)
    {
        err = BUS_UNKNOWN_TOPIC;
    }
    else
    {
        if (topic->owner != OWNER_CAN)
        {
            err = BUS_NOT_OWNER;
        }
        else
        {
            if (!receivedMatches(topic, local, expected))
            {
                err = PRG_STATE_NOT_ALLOWED;
            }
            else
            {
                err = ERR_OK;
            }
        }
    }
    if (err == ERR_OK)
    {
        topic->source_board = board;
        if (++sharing_serial == 0)
        {
            ++sharing_serial;
        }
        sharing_versions[local] = sharing_serial;
    }
    hal_unlock(lock);
    return err;
}
