/**
 * @file internal_bus.h
 * @brief Public interface of the internal_bus module: local publish /
 *        subscribe of values and events (topics).
 *
 * Backlog: FND-01 (empty module), BUS-01 (declare, publish, read, subscribe,
 * changed), BUS-02 (event queues, system actions, wake hook), BUS-03
 * (filters), BUS-04 (interrupt dispatcher), BUS-05 (quality). Manual 9 "segnali_1_modello",
 * "segnali_2_consegna", 8 "interno_3_bus_interno", 7.5 "Topic del bus interno".
 *
 * Network numbers 0x0000-0x00FF are system topics (D24), declared by
 * internal_bus_init; 0x0100-0xFFFF are user signals assigned by Flow.
 * Every public function takes the module lock: callable from any context.
 */
#pragma once

#include <stdint.h>

#include "error_code.h"
#include "sbb_types.h"

/** Topic flags (Topic.flags). Backlog: BUS-01. */
#define TOPIC_FLAG_SHARED 0x01   /**< shared on the network (CAN) */
#define TOPIC_FLAG_WRITABLE 0x02 /**< Flow may write it */

/** Maximum number of topics (system + user). */
#define INTERNAL_BUS_TOPICS 256u
/** Maximum number of (topic, subscriber) pairs. */
#define INTERNAL_BUS_SUBSCRIPTIONS 256u
/** Maximum number of subscribers: 32 protothreads + 16 system/Flow/CAN. */
#define INTERNAL_BUS_SUBSCRIBERS 48u

/** Topic table entry, 32 bytes (manual 7.5 "Topic del bus interno"). */
typedef struct
{
    uint16_t network;
    uint8_t kind;   /* TopicKind */
    uint8_t format; /* TopicFormat */
    uint16_t unit;
    OwnerId owner;
    uint8_t role;    /* TopicRole */
    uint8_t flags;   /* TOPIC_FLAG_* */
    uint8_t quality; /* Quality */
    uint16_t can_channel;
    uint16_t period_ms;
    uint8_t value_len;
    uint8_t value[8];
    uint8_t source_board; /* RECEIVED topics: index in RemoteBoard (BUS-05) */
    uint64_t timestamp_us;
} Topic;

/** Per-subscription filter (BUS-03), only for VALUE topics in INT / REAL:
 *  deadband against the last delivered value (0 = off), minimum interval
 *  between deliveries in µs (0 = off; extra values are dropped), threshold
 *  crossing in either direction (has_threshold = 1). */
typedef struct
{
    float deadband;
    uint32_t min_interval_us;
    float threshold;
    uint8_t has_threshold;
} SubscribeFilter;

/** One queued delivery, 24 bytes (manual 7.5 "Voce della coda").
 *  publication sits before timestamp_us so that the u64 is aligned without
 *  padding (in the manual's order the struct would be 32 bytes). */
typedef struct
{
    uint8_t topic; /**< local number */
    uint8_t len;
    uint16_t program_epoch; /**< low 16 bits; reject stale topology callbacks. */
    uint8_t data[8];
    uint32_t publication; /**< serial assigned before callbacks are dispatched. */
    uint64_t timestamp_us;
} Event;

/** Action of a SYSTEM_ACTION subscriber: runs in the publisher's context,
 *  at most 100 µs (D22). Called by BUS-02. */
typedef void (*SystemAction)(uint8_t topic, const Event *event);

/** Called after a publish for every subscriber that got something (event in
 *  its queue or value changed); set by the scheduler (SCH-02). Runs in the
 *  publisher's context, outside the bus lock. Backlog: BUS-02. */
typedef void (*WakeHook)(uint8_t subscriber);

/** Size of each subscriber queue (D26). */
#define INTERNAL_BUS_QUEUE_EVENTS 8u

/** Empty all tables and declare the system topics. Backlog: BUS-01. */
ErrorCode internal_bus_init(void);

/**
 * Declare a topic. *local = its local number (index in the topic table).
 * Errors: BUS_TABLE_FULL, BUS_ALREADY_DECLARED. Backlog: BUS-01.
 */
ErrorCode internal_bus_declare(uint16_t network, TopicKind kind, TopicFormat format, uint16_t unit,
                               OwnerId owner, uint16_t period_ms, uint8_t flags, uint8_t *local);

/**
 * Publish a new value (little-endian, 4 bytes for INT / REAL, 1-8 for BYTES).
 * Only the owner may publish (rule S1). Errors: BUS_UNKNOWN_TOPIC,
 * BUS_NOT_OWNER (also logged), SYS_INVALID_VALUE (bad length).
 * Backlog: BUS-01.
 */
ErrorCode internal_bus_publish(uint16_t network, OwnerId who, const uint8_t *value, uint8_t len);
/** Same publication; HAL_BUSY means no ownership and no bus effects. Task-only.
 *  Caller retains arguments and retries; all validations run again at commit. */
ErrorCode internal_bus_try_publish(uint16_t network, OwnerId who, const uint8_t *value,
                                   uint8_t len);
#if defined(SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN) && SBB_EXPERIMENT_PUBLISH_PREPARED_SCAN
#ifndef SBB_PUBLISH_PREPARED_SCAN_BLOCK_SLOTS
#define SBB_PUBLISH_PREPARED_SCAN_BLOCK_SLOTS 16u
#endif
#if SBB_PUBLISH_PREPARED_SCAN_BLOCK_SLOTS != 16 && SBB_PUBLISH_PREPARED_SCAN_BLOCK_SLOTS != 32
#error "Qualified preparation experiment blocks are16 or32 slots"
#endif
/** Synchronous, task-only admission query. Called with the bus mutex held:
 * must be bounded and nonblocking, must not call bus/locks/logging or mutate
 * bus/VM state. Never retained. Nonzero permits the next preparation/commit.
 * HAL_BUSY means no value, filter, queue, serial or callback effect occurred.
 * Successful return still includes all original delivery/forward/wake work. */
typedef uint8_t (*BusPublicationAdmission)(void);
ErrorCode internal_bus_try_publish_prepared(uint16_t network, OwnerId who, const uint8_t *value,
                                            uint8_t len, BusPublicationAdmission admission);
#endif

/** Last value, its time and quality. *len = 0 if never published.
 *  Errors: BUS_UNKNOWN_TOPIC. Backlog: BUS-01. */
ErrorCode internal_bus_read(uint16_t network, uint8_t value[8], uint8_t *len,
                            uint64_t *timestamp_us, Quality *quality);

/** Register a subscriber; *subscriber = its index. action only for
 *  SUBSCRIBER_SYSTEM_ACTION. Errors: BUS_TABLE_FULL. Backlog: BUS-01. */
ErrorCode internal_bus_add_subscriber(OwnerId owner, SubscriberKind kind, SystemAction action,
                                      uint8_t *subscriber);

/** Subscribe to a topic; filter NULL = no filter. Subscribing again only
 *  replaces the filter. Errors: BUS_UNKNOWN_TOPIC,
 *  BUS_TOO_MANY_SUBSCRIPTIONS, BUS_INVALID_FILTER (negative deadband).
 *  Backlog: BUS-01, BUS-03. */
ErrorCode internal_bus_subscribe(uint16_t network, uint8_t subscriber,
                                 const SubscribeFilter *filter);

/** *changed = 1 if the topic was published since the last call (then
 *  cleared). Not subscribed -> 0. Errors: BUS_UNKNOWN_TOPIC. Backlog: BUS-01. */
ErrorCode internal_bus_changed(uint8_t subscriber, uint16_t network, uint8_t *changed);

/** Oldest event in the subscriber's queue; empty -> BUS_EMPTY.
 *  Backlog: BUS-02. */
ErrorCode internal_bus_next_event(uint8_t subscriber, Event *event);

/** Remove the subscription (events already queued stay). Errors:
 *  BUS_UNKNOWN_TOPIC. Backlog: BUS-02. */
ErrorCode internal_bus_unsubscribe(uint16_t network, uint8_t subscriber);

/** Publish every event of the interrupt ring with its interrupt time, in
 *  order (D21: first thing of the runtime round). Owner: LOG_SOURCE_HAL.
 *  Backlog: BUS-04. */
ErrorCode internal_bus_dispatch_irq(void);

/** NULL = no hook. Backlog: BUS-02. */
ErrorCode internal_bus_set_wake_hook(WakeHook hook);

/** Events dropped from the subscriber's full queue. Backlog: BUS-02. */
ErrorCode internal_bus_dropped(uint8_t subscriber, uint16_t *dropped);

/** Values not published for max(3 x period, 1 s) become STALE (D28). Call
 *  every 100 ms (system round). Backlog: BUS-05. */
ErrorCode internal_bus_check_quality(void);

/** Mark a topic as received from another board; source_board = index in
 *  the RemoteBoard table (set by CAN-03); 0xff = unresolved, unreachable
 *  TOP-02 owner with no CAN authority. Backlog: BUS-05. */
ErrorCode internal_bus_set_received(uint16_t network, uint8_t source_board);

/** Every topic received from that board becomes UNREACHABLE (until it is
 *  published again). board = RemoteBoard index. Backlog: BUS-05. */
ErrorCode internal_bus_set_source_lost(uint8_t board);

/** Local number of a declared topic. Errors: BUS_UNKNOWN_TOPIC.
 *  Backlog: VM-05 (wait_topic). */
ErrorCode internal_bus_find(uint16_t network, uint8_t *local);

/** Subscribe without filter only if not subscribed yet (keeps a filter set
 *  before). Errors: as internal_bus_subscribe. Backlog: VM-05. */
ErrorCode internal_bus_ensure_subscribed(uint16_t network, uint8_t subscriber);

/** Consume one delivery for a specific local topic, preserving other queued
 * events. VALUE returns the filtered delivery, not a later rejected sample.
 * Empty -> BUS_EMPTY. Backlog: SCH-02. */
ErrorCode internal_bus_take_delivery(uint8_t subscriber, uint8_t local, Event *event);

/** COM-06: immutable metadata plus quality, copied under the bus lock. */
typedef struct
{
    uint16_t network;
    uint8_t local;
    uint8_t flags;
    TopicKind kind;
    TopicFormat format;
    Quality quality;
    OwnerId owner;
    uint16_t period_ms;
} TopicInfo;

ErrorCode internal_bus_info(uint16_t network, TopicInfo *info);

/** COM-06: values owned by a disconnected producer become unreachable. */
ErrorCode internal_bus_set_owner_lost(OwnerId owner);

/** PRG-03/04: remove user topics and protothread subscribers, retaining
 * system topics, system actions and Flow subscriber identity. */
ErrorCode internal_bus_remove_user_topics(void);
/** Non-blocking invalidation token, published after user-topic removal.
 * Does not grant table access or replace the locked value/epoch APIs. */
uint32_t internal_bus_program_epoch(void);

/** Runtime package-load boundary: bind an unstarted user topic to its driver.
 * Compare the expected owner so topology cannot steal another publisher. */
ErrorCode internal_bus_bind_owner(uint16_t network, OwnerId expected, OwnerId owner);

/** DEV-03: invalidate cached user data without inventing a publication. */
ErrorCode internal_bus_mark_stale(uint16_t network);

/** LOG-04: atomic publication boundary and full user-topic generation. */
ErrorCode internal_bus_publication_cursor(uint32_t *publication, uint32_t *epoch);

/** DBG-04: an optional SYSTEM_ACTION observer sees the exact previous value
 * captured under the publication lock. This remains correct when publishers'
 * callbacks arrive out of order. All pointers live only through the callback;
 * it has the same <=100 us / no blocking-work contract as SystemAction. */
typedef struct
{
    uint8_t previous[8];
    uint8_t previous_len;
    uint64_t publication;
    uint32_t program_epoch;
    uint32_t sharing_version; /**< CAN-02: mapping generation at publication. */
} PublishObservation;

typedef void (*SystemObserver)(uint8_t topic, const Event *event,
                               const PublishObservation *observation);
ErrorCode internal_bus_add_observer(OwnerId owner, SystemObserver observer, uint8_t *subscriber);
ErrorCode internal_bus_observation_cursor(uint64_t *publication, uint32_t *epoch);

/** CAN-02: copies live only through the callback, outside the Bus lock.
 * LOCAL/RECEIVED never invoke these hooks. No allocation/blocking I/O/logging
 * in publisher context; the bridge queues a bounded copy for CAN. */
typedef void (*RemoteHook)(uint8_t local, const Topic *topic);
typedef void (*RemoteObserver)(uint8_t local, const Topic *topic,
                               const PublishObservation *observation);
ErrorCode internal_bus_set_remote_hook(RemoteHook hook);
ErrorCode internal_bus_set_remote_observer(RemoteObserver observer);
/** Channel 0..999, except 990 reserved by PowerQuota subject 1990.
 * LOCAL accepts 0xffff (no channel). Shared channels must be unique locally. */
ErrorCode internal_bus_set_sharing(uint16_t network, TopicRole role, uint16_t can_channel);
ErrorCode internal_bus_sharing_state(uint16_t network, Topic *topic, uint32_t *epoch,
                                     uint32_t *version);
ErrorCode internal_bus_sharing_generation(uint32_t *epoch, uint32_t *generation);

/** CAN-03: received publication commits only against this exact binding.
 * It preserves origin time/quality and never invokes the remote output hook. */
typedef struct
{
    uint32_t program_epoch;
    uint32_t sharing_version;
    uint16_t can_channel;
    uint8_t source_board;
} ReceivedTopic;

ErrorCode internal_bus_publish_received(uint16_t network, const ReceivedTopic *binding,
                                        const uint8_t *value, uint8_t len, uint64_t origin_us,
                                        Quality quality);
/** Invalidate bindings when a board-table slot changes node/identity. Existing
 * samples become unreachable, queued old publications fail their generation. */
ErrorCode internal_bus_invalidate_source(uint8_t board);

/** CAN-03: stale loss work cannot affect a replacement binding. */
ErrorCode internal_bus_received_unreachable(uint16_t network, const ReceivedTopic *binding);

/** TOP-02: resolve only this exact previously-unresolved received binding.
 * A concurrent package/topology replacement cannot accept an old UID result. */
ErrorCode internal_bus_resolve_received(uint16_t network, const ReceivedTopic *expected,
                                        uint8_t source_board);
