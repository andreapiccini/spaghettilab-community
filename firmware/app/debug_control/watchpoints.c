/** Signal observers defer every VM/measurement action to Runtime. DBG-04.
 * Watch ids 16..23 share RemoveBreakpoint with breakpoint ids 0..15. */
#include <math.h>
#include <stdatomic.h>
#include <string.h>
#include "debug_private.h"
#include "interpreter.h"
#include "scheduler.h"
#include "internal_bus.h"
#include "flow_channel.h"
#include "meter.h"
#include "diagnostics.h"
#include "system_tables.h"
#include "hal_platform_services.h"
#include "error_codes.h"
#define WATCHES 8u
#define FIRST_ID 16u
#define EVENT_SLOTS 32u
#define DEBUG_ALL_PT 0xffu

typedef struct
{
    sbb_Capture capture;
    uint64_t cut;
    uint64_t last_report;
    uint64_t lastDropReport;
    uint32_t token;
    uint32_t epoch;
    uint32_t program;
    uint32_t vm;
    uint32_t dropped;
    uint16_t network;
    float value;
    ErrorCode last_error;
    uint8_t enabled;
    uint8_t local;
    uint8_t format;
    uint8_t compare;
    uint8_t action;
    uint8_t pausePending;
    uint8_t pauseQueued;
    uint8_t dropReported;
} Watch;

typedef struct
{
    uint32_t token;
    uint8_t slot;
} Hit;

static struct
{
    HalLock *lock;
    HalQueue *events;
    uint8_t subscriber;
    uint32_t serial;
    Watch points[WATCHES];
} watches;
#if (defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A) ||         \
    (defined(SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) && SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) ||             \
    (defined(SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK) && SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK)
static atomic_uint activeWatches;
_Static_assert(sizeof(atomic_uint) == 4 && _Alignof(atomic_uint) >= 4, "Aligned active watch hint");
#endif
static int validScope(const Watch *w)
{
    return w->epoch == flow_channel_epoch() && w->program == internal_bus_program_epoch() &&
           w->vm == interpreter_program_epoch();
}

static int match(const Watch *w, const Event *event, const PublishObservation *previous)
{
    if (!w->compare)
    {
        return event->len != previous->previous_len ||
               memcmp(event->data, previous->previous, event->len) != 0;
    }
    if (event->len != 4)
    {
        return 0;
    }
    double value;
    if (w->format == TOPIC_FORMAT_INT)
    {
        int32_t n;
        memcpy(&n, event->data, 4);
        value = n;
    }
    else
    {
        float n;
        memcpy(&n, event->data, 4);
        value = n;
    }
    if (w->compare == 1)
    {
        return value > (double)w->value;
    }
    else
    {
        if (w->compare == 2)
        {
            return value < (double)w->value;
        }
        else
        {
            return value == (double)w->value;
        }
    }
}

static void published(uint8_t local, const Event *event, const PublishObservation *observation)
{
    uint8_t wake = 0;
    if (!event || event->len > 8)
    {
        return;
    }
#if (defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A) ||         \
    (defined(SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) && SBB_EXPERIMENT_DEBUG_EMPTY_GUARD)
    if (!atomic_load_explicit(&activeWatches, memory_order_acquire))
    {
        return;
    }
#endif
    hal_lock(watches.lock);

    for (unsigned i = 0; i < WATCHES; i++)
    {
        Watch *w = &watches.points[i];
        if (!w->enabled || w->local != local || w->program != observation->program_epoch ||
            observation->publication <= w->cut || !match(w, event, observation))
        {
            continue;
        }
        wake = 1;
        if (w->action == 0)
        {
            if (!w->pauseQueued)
            {
                const RuntimeCommand command = {.kind = CMD_PAUSE_ALL,
                                                .pt = DEBUG_ALL_PT,
                                                .arg = (uint16_t)(FIRST_ID + i),
                                                .value = w->token};
                ErrorCode err = scheduler_post_command(&command);
                w->pauseQueued = err == ERR_OK;
                w->pausePending = err != ERR_OK;
                if (err != ERR_OK && w->dropped < UINT32_MAX)
                {
                    w->dropped++;
                }
            }
        }
        else
        {
            const Hit hit = {w->token, (uint8_t)i};
            if (hal_queue_send(watches.events, &hit) != ERR_OK && w->dropped < UINT32_MAX)
            {
                w->dropped++;
            }
        }
    }
    hal_unlock(watches.lock);
    if (wake)
    {
        (void)debug_schedule_boundary();
    }
}

static uint8_t copy(unsigned slot, uint32_t token, Watch *copy)
{
    hal_lock(watches.lock);
    *copy = watches.points[slot];
    hal_unlock(watches.lock);
    return copy->enabled && copy->token == token && validScope(copy);
}

static void report_error(unsigned slot, uint32_t token, ErrorCode error)
{
    if (error == ERR_OK)
    {
        return;
    }
    uint64_t now = hal_time_us();
    uint8_t report = 0;
    hal_lock(watches.lock);
    Watch *w = &watches.points[slot];
    if (w->enabled && w->token == token &&
        (w->last_error != error || now - w->last_report >= 1000000))
    {
        w->last_error = error;
        w->last_report = now;
        report = 1;
    }
    hal_unlock(watches.lock);
    if (report)
    {
        diagnostics_log(LOG_WARNING,
                        LOG_SOURCE_DEBUG_CONTROL,
                        LOG_MSG_WATCHPOINT_ACTION_ERROR,
                        FIRST_ID + slot,
                        error);
    }
}

static void pauseAll(uint16_t id, uint32_t token)
{
    if (id < FIRST_ID || id >= FIRST_ID + WATCHES)
    {
        return;
    }
    unsigned slot = id - FIRST_ID;
    Watch w;
    if (!copy(slot, token, &w) || w.action != 0)
    {
        return;
    }
    hal_lock(watches.lock);
    watches.points[slot].pausePending = watches.points[slot].pauseQueued = 0;
    hal_unlock(watches.lock);
    diagnostics_log(LOG_INFO, LOG_SOURCE_DEBUG_CONTROL, LOG_MSG_WATCHPOINT_HIT, id, w.network);
    uint8_t count;
    interpreter_count(&count);

    for (uint8_t pt = 0; pt < count; pt++)
    {
        (void)interpreter_debug_watch_pause(pt);
    }
}

ErrorCode debug_watch_init(void)
{
#if (defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A) ||         \
    (defined(SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) && SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) ||             \
    (defined(SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK) && SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK)
    atomic_store_explicit(&activeWatches, 0, memory_order_relaxed);
#endif
    memset(&watches, 0, sizeof watches);
    ErrorCode err = hal_lock_create(&watches.lock);
    if (err == ERR_OK)
    {
        err = hal_queue_create(EVENT_SLOTS, sizeof(Hit), &watches.events);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_add_observer(LOG_SOURCE_DEBUG_CONTROL, published, &watches.subscriber);
    }
    if (err == ERR_OK)
    {
        scheduler_set_debug_pause_handler(pauseAll);
    }
    return err;
}

ErrorCode debug_watch_add(const sbb_Watchpoint *request, uint32_t epoch, uint32_t program,
                          uint32_t vm, uint32_t *id, uint32_t *generation)
{
    if (request->network > UINT16_MAX)
    {
        return BUS_UNKNOWN_TOPIC;
    }
    TopicInfo info;
    ErrorCode err = internal_bus_info((uint16_t)request->network, &info);
    if (err != ERR_OK)
    {
        return err;
    }
    if (request->compare > 3 || request->action > 2)
    {
        return SYS_INVALID_VALUE;
    }
    if (request->compare && (info.format == TOPIC_FORMAT_BYTES || isnan(request->value)))
    {
        return BUS_INVALID_FILTER;
    }
    if (request->action == 2)
    {
        if (!request->has_capture)
        {
            return SYS_INVALID_VALUE;
        }
        err = meter_capture_validate(&request->capture);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    unsigned slot = 0;
    uint8_t already = 0;
    hal_lock(watches.lock);

    for (unsigned i = 0; i < WATCHES; i++)
    {
        if (watches.points[i].enabled && watches.points[i].network == request->network)
        {
            already = 1;
        }
    }

    while (slot < WATCHES && watches.points[slot].enabled)
    {
        slot++;
    }
    hal_unlock(watches.lock);
    if (slot == WATCHES)
    {
        return DBG_TOO_MANY;
    }
    err = internal_bus_subscribe((uint16_t)request->network, watches.subscriber, NULL);
    if (err != ERR_OK)
    {
        return err;
    }
    /* Bus never calls observers under its lock: Watch -> cursor lock is
     * acyclic and makes activation atomic with the publication boundary. */
    uint64_t cut;
    uint32_t current;
    hal_lock(watches.lock);
#if (defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A) ||         \
    (defined(SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) && SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) ||             \
    (defined(SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK) && SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK)
    /* Publish BEFORE the Bus cut. A post-cut publication synchronizes through
     * the Bus lock and cannot bypass this watch via an old empty hint. */
    uint32_t before = atomic_load_explicit(&activeWatches, memory_order_relaxed);
    atomic_store_explicit(&activeWatches, before | (1u << slot), memory_order_release);
#endif
    err = internal_bus_observation_cursor(&cut, &current);
    if (err == ERR_OK && current != program)
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    if (err == ERR_OK)
    {
        if (++watches.serial == 0)
        {
            ++watches.serial;
        }
        watches.points[slot] = (Watch){.capture = request->capture,
                                       .cut = cut,
                                       .token = watches.serial,
                                       .epoch = epoch,
                                       .program = program,
                                       .vm = vm,
                                       .network = (uint16_t)request->network,
                                       .value = request->value,
                                       .enabled = 1,
                                       .local = info.local,
                                       .format = info.format,
                                       .compare = (uint8_t)request->compare,
                                       .action = (uint8_t)request->action};
        *id = FIRST_ID + slot;
        *generation = watches.serial;
    }
#if (defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A) ||         \
    (defined(SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) && SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) ||             \
    (defined(SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK) && SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK)
    if (err != ERR_OK)
    {
        atomic_store_explicit(&activeWatches, before, memory_order_release);
    }
#endif
    hal_unlock(watches.lock);
    if (err != ERR_OK && !already)
    {
        (void)internal_bus_unsubscribe((uint16_t)request->network, watches.subscriber);
    }
    return err;
}

ErrorCode debug_watch_remove(uint32_t id)
{
    if (id < FIRST_ID || id >= FIRST_ID + WATCHES)
    {
        return DBG_INVALID_POSITION;
    }
    unsigned slot = id - FIRST_ID;
    Watch removed;
    uint8_t keep = 0;
    hal_lock(watches.lock);
    removed = watches.points[slot];
    watches.points[slot].enabled = 0;
#if (defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A) ||         \
    (defined(SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) && SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) ||             \
    (defined(SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK) && SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK)
    uint32_t remaining = atomic_load_explicit(&activeWatches, memory_order_relaxed) & ~(1u << slot);
    atomic_store_explicit(&activeWatches, remaining, memory_order_release);
#endif
    for (unsigned i = 0; i < WATCHES; i++)
    {
        if (watches.points[i].enabled && watches.points[i].network == removed.network)
        {
            keep = 1;
        }
    }
    hal_unlock(watches.lock);
    if (!removed.enabled)
    {
        return DBG_INVALID_POSITION;
    }
    if (!keep)
    {
        (void)internal_bus_unsubscribe(removed.network, watches.subscriber);
    }
    meter_capture_cancel_watch((uint8_t)id, removed.token);
#if (defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A) ||         \
    (defined(SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) && SBB_EXPERIMENT_DEBUG_EMPTY_GUARD)
    /* Runtime alone adds/removes watches. Disabled producers cannot enqueue
     * fresh hits; discard only invalid old generations before reusing capacity. */
    if (!remaining)
    {
        Hit old;

        while (hal_queue_receive(watches.events, &old, 0) == ERR_OK)
        {
        }
    }
#endif
    return ERR_OK;
}

void debug_watch_clear(void)
{
    if (!watches.lock)
    {
        return;
    }

    for (unsigned i = 0; i < WATCHES; i++)
    {
        (void)debug_watch_remove(FIRST_ID + i);
    }
    Hit hit;

    while (hal_queue_receive(watches.events, &hit, 0) == ERR_OK)
    {
    }
}

static void requestPause(unsigned slot, uint32_t token)
{
    Watch w;
    if (!copy(slot, token, &w) || w.pauseQueued)
    {
        return;
    }
    const RuntimeCommand command = {.kind = CMD_PAUSE_ALL,
                                    .pt = DEBUG_ALL_PT,
                                    .arg = (uint16_t)(FIRST_ID + slot),
                                    .value = token};
    ErrorCode err = scheduler_post_command(&command);
    hal_lock(watches.lock);
    Watch *live = &watches.points[slot];
    if (live->enabled && live->token == token)
    {
        live->pauseQueued = err == ERR_OK;
        live->pausePending = err != ERR_OK;
    }
    hal_unlock(watches.lock);
    report_error(slot, token, err);
}

void debug_watch_round(void)
{
    if (!watches.events)
    {
        return;
    }
#if (defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A) ||         \
    (defined(SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) && SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) ||             \
    (defined(SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK) && SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK)
    /* Runtime owns lifecycle; disabled slots need no locked copy. */
    uint32_t active = atomic_load_explicit(&activeWatches, memory_order_acquire);
#if (defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A) ||         \
    (defined(SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) && SBB_EXPERIMENT_DEBUG_EMPTY_GUARD)
    if (!active)
    {
        return;
    }
#endif
#endif

    for (unsigned i = 0; i < WATCHES; i++)
    {
#if (defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A) ||         \
    (defined(SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) && SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) ||             \
    (defined(SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK) && SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK)
        if (!(active & (1u << i)))
        {
            continue;
        }
#endif
        Watch w;
        hal_lock(watches.lock);
        w = watches.points[i];
        hal_unlock(watches.lock);
        if (!w.enabled)
        {
            continue;
        }
        if (w.pausePending)
        {
            requestPause(i, w.token);
        }
        uint64_t now = hal_time_us();
        uint32_t dropped = 0;
        hal_lock(watches.lock);
        Watch *live = &watches.points[i];
        if (live->dropped && (!live->dropReported || now - live->lastDropReport >= 1000000))
        {
            dropped = live->dropped;
            live->dropped = 0;
            live->lastDropReport = now;
            live->dropReported = 1;
        }
        hal_unlock(watches.lock);
        if (dropped)
        {
            int32_t selectedArg1;
            if (dropped > INT32_MAX)
            {
                selectedArg1 = (int32_t)(INT32_MAX);
            }
            else
            {
                selectedArg1 = (int32_t)(dropped);
            }
            diagnostics_log(LOG_WARNING,
                            LOG_SOURCE_DEBUG_CONTROL,
                            LOG_MSG_WATCHPOINT_LOST,
                            FIRST_ID + i,
                            selectedArg1);
        }
    }

    for (unsigned budget = 0; budget < 8; budget++)
    {
        Hit hit;
        if (hal_queue_receive(watches.events, &hit, 0) != ERR_OK)
        {
            break;
        }
        Watch w;
        if (!copy(hit.slot, hit.token, &w))
        {
            continue;
        }
        diagnostics_log(LOG_INFO,
                        LOG_SOURCE_DEBUG_CONTROL,
                        LOG_MSG_WATCHPOINT_HIT,
                        FIRST_ID + hit.slot,
                        w.network);
        if (w.action == 2)
        {
            report_error(hit.slot,
                         hit.token,
                         meter_capture_watch(
                             &w.capture, (uint8_t)(FIRST_ID + hit.slot), hit.token, w.epoch));
        }
    }
}

uint8_t debug_watch_runtime_idle(void)
{
    if (!watches.lock)
    {
        return 0;
    }
#if (defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A) ||         \
    (defined(SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) && SBB_EXPERIMENT_DEBUG_EMPTY_GUARD)
    return atomic_load_explicit(&activeWatches, memory_order_acquire) == 0;
#else
    hal_lock(watches.lock);
    uint8_t idle = 1;

    for (unsigned i = 0; i < WATCHES; ++i)
    {
        if (watches.points[i].enabled)
        {
            idle = 0;
        }
    }
    hal_unlock(watches.lock);
    return idle;
#endif
}
