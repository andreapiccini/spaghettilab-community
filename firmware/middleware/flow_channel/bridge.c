/** Flow as a filtered subscriber and topic owner. Backlog: COM-06. */
#include <math.h>
#include <stddef.h>
#include <string.h>
#include "flow_private.h"
#include "decisions.h"
#include "system_tables.h"
#include "error_codes.h"
#include "hal_platform_services.h"
/* Eight worst-case Values always fit in a 600-byte transport packet.
 * Multiple packets may be emitted at each 50 ms flush for larger sets. */
#define BATCH_VALUES 8u

typedef struct
{
    uint16_t network;
    uint8_t used;
    uint8_t local;
    TopicKind kind;
} Observed;

static Observed observed[D32_FLOW_SUBSCRIPTIONS];
static uint8_t subscriber;
static uint8_t event_pending;
static uint8_t fault_subscriber;
static uint8_t fault_pending;
static Event fault_event;
static Event pending_event;

/* Only BATCH_VALUES are admitted before flushing. Retain that batch, rather
 * than the larger protobuf maximum; the wire schema keeps its full capacity. */
static struct
{
    pb_size_t items_count;
    sbb_Value items[BATCH_VALUES];
} batch;

static uint64_t last_batch;
static uint32_t program_epoch;

/* COM-06: no stale queued events after unsubscribe/disconnect. */
void flow_bridge_clear(void)
{
    for (unsigned i = 0; i < D32_FLOW_SUBSCRIPTIONS; i++)
    {
        if (observed[i].used)
        {
            (void)internal_bus_unsubscribe(observed[i].network, subscriber);
            observed[i].used = 0;
        }
    }
    Event e;

    while (internal_bus_next_event(subscriber, &e) == ERR_OK)
    {
    }

    while (internal_bus_next_event(fault_subscriber, &e) == ERR_OK)
    {
    }
    fault_pending = 0;
    batch.items_count = event_pending = 0;
    (void)internal_bus_set_owner_lost(OWNER_FLOW);
    last_batch = hal_time_us();
}

/* COM-06. */
ErrorCode flow_bridge_init(void)
{
    memset(observed, 0, sizeof observed);
    batch.items_count = event_pending = 0;
    last_batch = hal_time_us();
    fault_pending = 0;
    program_epoch = internal_bus_program_epoch();
    ErrorCode err = internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_FLOW, NULL, &subscriber);
    if (err == ERR_OK)
    {
        err = internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_FLOW, NULL, &fault_subscriber);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_subscribe(TOPIC_SAFETY_FAULT, fault_subscriber, NULL);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_subscribe_tag, flow_handle_subscribe);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_write_tag, flow_handle_write);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_emit_tag, flow_handle_write);
    }
    return err;
}

/* COM-06: preserve the old subscription if a filter replacement fails. */
void flow_handle_subscribe(FlowChannel channel, const sbb_Frame *request)
{
    const sbb_Subscribe *s = &request->body.subscribe;
    ErrorCode err = ERR_OK;
    if (s->network > UINT16_MAX)
    {
        err = BUS_UNKNOWN_TOPIC;
    }
    int found = -1;
    int freeSlot = -1;

    for (unsigned i = 0; i < D32_FLOW_SUBSCRIPTIONS; i++)
    {
        if (observed[i].used && observed[i].network == s->network)
        {
            found = (int)i;
        }
        if (!observed[i].used && freeSlot < 0)
        {
            freeSlot = (int)i;
        }
    }
    if (s->unsubscribe)
    {
        if (err == ERR_OK && found >= 0)
        {
            err = internal_bus_unsubscribe((uint16_t)s->network, subscriber);
            if (err == ERR_OK)
            {
                Event discarded;
                uint8_t local = observed[found].local;
                if (observed[found].kind == TOPIC_KIND_EVENT)
                {
                    while (internal_bus_take_delivery(subscriber, local, &discarded) == ERR_OK)
                    {
                    }
                }
                if (event_pending && pending_event.topic == local)
                {
                    event_pending = 0;
                }
                observed[found].used = 0;
            }

            /* Remove already batched values for the unsubscribed network. */
            for (unsigned i = 0; i < batch.items_count;)
            {
                if (batch.items[i].network == s->network)
                {
                    memmove(&batch.items[i],
                            &batch.items[i + 1],
                            (batch.items_count - i - 1u) * sizeof batch.items[0]);
                    batch.items_count--;
                }
                else
                {
                    i++;
                }
            }
        }
    }
    else
    {
        TopicInfo info;
        if (err == ERR_OK)
        {
            err = internal_bus_info((uint16_t)s->network, &info);
        }
        if (err == ERR_OK && found < 0 && freeSlot < 0)
        {
            err = BUS_TOO_MANY_SUBSCRIPTIONS;
        }
        uint32_t selectedMinIntervalUs;
        if (s->max_rate_hz)
        {
            selectedMinIntervalUs = 1000000u / s->max_rate_hz;
        }
        else
        {
            selectedMinIntervalUs = 0;
        }
        float selectedThreshold;
        if (isnan(s->threshold))
        {
            selectedThreshold = 0;
        }
        else
        {
            selectedThreshold = s->threshold;
        }
        SubscribeFilter filter = {.deadband = s->deadband,
                                  .min_interval_us = selectedMinIntervalUs,
                                  .threshold = selectedThreshold,
                                  .has_threshold = !isnan(s->threshold)};
        if (!isfinite(s->deadband) || s->deadband < 0 ||
            (!isnan(s->threshold) && !isfinite(s->threshold)))
        {
            err = BUS_INVALID_FILTER;
        }
        if (err == ERR_OK)
        {
            err = internal_bus_subscribe((uint16_t)s->network, subscriber, &filter);
        }
        if (err == ERR_OK)
        {
            int observedSlot;
            if (found >= 0)
            {
                observedSlot = found;
            }
            else
            {
                observedSlot = freeSlot;
            }
            observed[observedSlot] = (Observed){(uint16_t)s->network, 1, info.local, info.kind};
        }
    }
    (void)flow_channel_reply_result(channel, request->request_id, err, 0);
}

/* COM-06: Flow must both own a topic and have permission to write it. */
void flow_handle_write(FlowChannel channel, const sbb_Frame *request)
{
    const sbb_Write *selectedW;
    if (request->which_body == sbb_Frame_write_tag)
    {
        selectedW = &request->body.write;
    }
    else
    {
        selectedW = &request->body.emit;
    }
    const sbb_Write *w = selectedW;
    TopicInfo info;
    ErrorCode err;
    if (w->network > UINT16_MAX)
    {
        err = BUS_UNKNOWN_TOPIC;
    }
    else
    {
        err = internal_bus_info((uint16_t)w->network, &info);
    }
    uint8_t bytes[8];
    uint8_t len = 0;
    if (err == ERR_OK && (info.owner != OWNER_FLOW || !(info.flags & TOPIC_FLAG_WRITABLE)))
    {
        err = BUS_NOT_OWNER;
    }
    if (err == ERR_OK &&
        ((request->which_body == sbb_Frame_emit_tag) != (info.kind == TOPIC_KIND_EVENT)))
    {
        err = SYS_INVALID_VALUE;
    }
    if (err == ERR_OK)
    {
        if (w->which_data == sbb_Write_int_value_tag && info.format == TOPIC_FORMAT_INT)
        {
            memcpy(bytes, &w->data.int_value, 4);
            len = 4;
        }
        else if (w->which_data == sbb_Write_real_value_tag && info.format == TOPIC_FORMAT_REAL)
        {
            memcpy(bytes, &w->data.real_value, 4);
            len = 4;
        }
        else if (w->which_data == sbb_Write_bytes_value_tag && info.format == TOPIC_FORMAT_BYTES)
        {
            len = w->data.bytes_value.size;
            if (len)
            {
                memcpy(bytes, w->data.bytes_value.bytes, len);
            }
        }
        if (!len)
        {
            err = SYS_INVALID_VALUE;
        }
        else
        {
            err = internal_bus_publish((uint16_t)w->network, OWNER_FLOW, bytes, len);
        }
    }
    (void)flow_channel_reply_result(channel, request->request_id, err, 0);
}

/* COM-06: event bytes and value snapshots use the same tagged Value format. */
static void valueOf(sbb_Value *v, const TopicInfo *info, const Event *event)
{
    memset(v, 0, sizeof *v);
    v->network = info->network;
    v->time_us = event->timestamp_us;
    v->quality = info->quality;
    if (info->format == TOPIC_FORMAT_INT)
    {
        v->which_data = sbb_Value_int_value_tag;
        memcpy(&v->data.int_value, event->data, 4);
    }
    else if (info->format == TOPIC_FORMAT_REAL)
    {
        v->which_data = sbb_Value_real_value_tag;
        memcpy(&v->data.real_value, event->data, 4);
    }
    else
    {
        v->which_data = sbb_Value_bytes_value_tag;
        v->data.bytes_value.size = event->len;
        memcpy(v->data.bytes_value.bytes, event->data, event->len);
    }
}

/* COM-06: retain the batch if the bounded TX queue is full. */
static ErrorCode flushBatch(void)
{
    if (!batch.items_count)
    {
        return ERR_OK;
    }
    sbb_Frame *outgoing = flow_reply_acquire();
    outgoing->which_body = sbb_Frame_values_tag;
    outgoing->body.values.items_count = batch.items_count;
    memcpy(outgoing->body.values.items, batch.items, batch.items_count * sizeof batch.items[0]);
    ErrorCode err = flow_reply_send(CHANNEL_USB, PRIORITY_VALUES, 0);
    if (err == ERR_OK)
    {
        batch.items_count = 0;
    }
    return err;
}

/* COM-06: bounded by 64 subscriptions and eight queued events per round. */
void flow_bridge_round(uint8_t linked)
{
    uint32_t epoch = internal_bus_program_epoch();
    if (program_epoch != epoch)
    {
        program_epoch = epoch;

        for (unsigned i = 0; i < D32_FLOW_SUBSCRIPTIONS; i++)
        {
            if (observed[i].used && observed[i].network >= 256)
            {
                observed[i].used = 0;
            }
        }
        batch.items_count = event_pending = 0;
    }
    if (!linked)
    {
        Event discarded;

        while (internal_bus_next_event(fault_subscriber, &discarded) == ERR_OK)
        {
        }
        fault_pending = 0;
        return;
    }

    /* SAF-02: dedicated automatic Fault delivery, independent of user topic
     * subscriptions; build the large frame only in comm, never in safety. */
    for (unsigned n = 0; n < INTERNAL_BUS_QUEUE_EVENTS; ++n)
    {
        if (!fault_pending)
        {
            if (internal_bus_next_event(fault_subscriber, &fault_event) != ERR_OK)
            {
                break;
            }
            fault_pending = 1;
        }
        if (fault_event.len != 8)
        {
            fault_pending = 0;
            continue;
        }
        const uint8_t *d = fault_event.data;
        uint32_t raw = (uint32_t)d[4] | ((uint32_t)d[5] << 8) | ((uint32_t)d[6] << 16) |
                       ((uint32_t)d[7] << 24);
        sbb_Frame *outgoing = flow_reply_acquire();
        outgoing->which_body = sbb_Frame_fault_tag;
        outgoing->body.fault.code = (uint16_t)(d[0] | (d[1] << 8));
        outgoing->body.fault.rows = (uint16_t)(d[2] | (d[3] << 8));
        if (raw <= INT32_MAX)
        {
            outgoing->body.fault.current_ma = (int32_t)raw;
        }
        else
        {
            outgoing->body.fault.current_ma = (int32_t)((int64_t)raw - 4294967296LL);
        }
        if (flow_reply_send(CHANNEL_USB, PRIORITY_FAULT, 0) != ERR_OK)
        {
            break;
        }
        fault_pending = 0;
    }

    for (unsigned n = 0; n < INTERNAL_BUS_QUEUE_EVENTS; n++)
    {
        if (!event_pending)
        {
            if (internal_bus_next_event(subscriber, &pending_event) != ERR_OK)
            {
                break;
            }
            event_pending = 1;
        }
        const Observed *o = NULL;

        for (unsigned i = 0; i < D32_FLOW_SUBSCRIPTIONS; i++)
        {
            if (observed[i].used && observed[i].local == pending_event.topic)
            {
                o = &observed[i];
                break;
            }
        }
        TopicInfo info;
        if (!o || internal_bus_info(o->network, &info) != ERR_OK)
        {
            event_pending = 0;
            continue;
        }
        sbb_Frame *outgoing = flow_reply_acquire();
        outgoing->which_body = sbb_Frame_event_tag;
        valueOf(&outgoing->body.event, &info, &pending_event);
        if (flow_reply_send(CHANNEL_USB, PRIORITY_EVENT, 0) != ERR_OK)
        {
            break;
        }
        event_pending = 0;
    }
    if (hal_time_us() - last_batch < (uint64_t)D31_FLOW_BATCH_MS * 1000u)
    {
        return;
    }
    if (batch.items_count && flushBatch() != ERR_OK)
    {
        return;
    }

    for (unsigned i = 0; i < D32_FLOW_SUBSCRIPTIONS; i++)
    {
        Observed *o = &observed[i];
        if (!o->used || o->kind != TOPIC_KIND_VALUE)
        {
            continue;
        }
        if (batch.items_count >= BATCH_VALUES && flushBatch() != ERR_OK)
        {
            return;
        }
        TopicInfo info;
        Event event;
        if (internal_bus_info(o->network, &info) == ERR_OK &&
            internal_bus_take_delivery(subscriber, o->local, &event) == ERR_OK)
        {
            valueOf(&batch.items[batch.items_count++], &info, &event);
        }
    }
    if (flushBatch() == ERR_OK)
    {
        last_batch = hal_time_us();
    }
}
