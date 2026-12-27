/** Bounded 4 KB priority queue and eight remembered replies. COM-03/04.
 * HAL is called without holding the queue lock. A partially sent packet
 * remains pinned so a new reply cannot split the byte stream mid-packet. */
#include <stddef.h>
#include <string.h>
#include <stdatomic.h>
#include "flow_private.h"
#include "radio_flow.h"
#include "hal_radio.h"
#include "message_codec.h"
#include "hal_platform_services.h"
#include "decisions.h"
#include "error_codes.h"
#define TX_ENTRIES 64u

typedef struct
{
    uint16_t start;
    uint16_t len;
    uint16_t sent;
    uint16_t logRecords;
    uint8_t priority;
    uint8_t retain;
    uint8_t isLog;
    uint8_t stopPt;
    uint8_t channel;
    uint8_t node;
    uint8_t receipt;
    uint64_t seq;
    uint32_t logLost;
    uint32_t stopSequence;
} Tx;

typedef struct
{
    uint64_t board;
    uint32_t id;
    uint16_t len;
    FlowChannel channel;
    ErrorCode status;
    uint8_t bytes[CODEC_MAX_PACKET];
} Remembered;

static uint8_t storage[D49_FLOW_TX_QUEUE_BYTES];
static Tx entries[TX_ENTRIES];
static uint16_t used;
static uint16_t count;
static uint64_t sequence;
static uint64_t pinned[CHANNEL_COUNT];
static uint64_t inflight;
static uint32_t dropped;
static uint32_t generation;
static uint32_t log_evicted;
static uint32_t log_loss_delivered;
/* Invalidation token only. Queue/cache access still requires lock. Publish the
 * new token at retirement start so stale work cannot outlive queue cleanup. */
static atomic_uint generation_snapshot;
_Static_assert(sizeof(atomic_uint) == 4 && _Alignof(atomic_uint) >= 4,
               "bounded Flow epoch snapshot");
static uint32_t diff_delivered;
static uint8_t diff_offset;
static uint64_t diff_ordinal;
static uint32_t stop_delivered[32];
static uint64_t stop_ordinal[32];

static uint32_t addLoss(uint32_t a, uint32_t b)
{
    if (UINT32_MAX - a < b)
    {
        return UINT32_MAX;
    }
    else
    {
        return a + b;
    }
}

static HalLock *lock;
#if defined(SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM) && SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM
/* Same cache and mutex, lifetime until reboot. No HAL/ISR borrows this data:
 * replay copies to the ordinary TX queue before its internal wire scratch. */
static void *replies_storage;
#define replies (*(Remembered(*)[D48_REMEMBERED_REPLIES])replies_storage)
_Static_assert(sizeof replies <= 5120, "Reply cache PSRAM budget");
#else
static Remembered replies[D48_REMEMBERED_REPLIES];
#endif
static uint8_t reply_next;
static FlowChannel retiring_channel;
static uint32_t retiring_id;

typedef struct
{
    uint64_t board;
    uint32_t id;
    FlowChannel channel;
} Pending;

static Pending pending[16];
/* One outcome per actual boot; deliberately survives logical Flow resets. */
static uint8_t boot_notice_delivered;

typedef struct
{
    uint64_t ticket;
    FlowDelivery state;
} Receipt;

static Receipt receipts[8];

static uint8_t replyCacheReady(void)
{
#if defined(SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM) && SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM
    return replies_storage != NULL && lock != NULL;
#else
    return 1;
#endif
}
#if defined(SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM) && SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM
/* Startup rollback only: contexts/handlers have not been published. */
void flow_tx_abort_init(void)
{
    lock = NULL;
    (void)hal_big_static_release(&replies_storage);
}
#endif
/* COM-03: caller holds lock; compact bytes and adjust offsets. */
static void removeAt(unsigned at)
{
    Tx *t = &entries[at];
    if (t->receipt)
    {
        Receipt *r = &receipts[t->receipt - 1];
        if (r->ticket == t->seq && r->state == FLOW_DELIVERY_PENDING)
        {
            r->state = FLOW_DELIVERY_EVICTED;
        }
    }
    uint16_t start = t->start;
    uint16_t len = t->len;
    memmove(storage + start, storage + start + len, used - start - len);
    used -= len;

    for (unsigned i = at + 1; i < count; i++)
    {
        entries[i - 1] = entries[i];
        entries[i - 1].start -= len;
    }
    count--;
}

/* COM-03: choose least important, oldest eligible victim. */
static int victim(FlowPriority priority)
{
    int best = -1;

    for (unsigned i = 0; i < count; i++)
    {
        Tx *t = &entries[i];
        if (t->seq == pinned[t->channel] || t->seq == inflight || t->retain ||
            t->priority <= priority)
        {
            continue;
        }
        if (best < 0 || t->priority > entries[best].priority)
        {
            best = (int)i;
        }
    }
    return best;
}

/* COM-03: preflight first; failure must not discard queued packets. */
static ErrorCode enqueue(const uint8_t *bytes, uint16_t len, FlowPriority priority, uint8_t retain,
                         uint8_t isLog, uint16_t logRecords, uint32_t logLost, FlowChannel channel)
{
    unsigned available = sizeof storage - used;
    unsigned slots = TX_ENTRIES - count;

    for (unsigned i = 0; i < count; i++)
    {
        if (entries[i].seq != pinned[entries[i].channel] && entries[i].seq != inflight &&
            !entries[i].retain && entries[i].priority > priority)
        {
            available += entries[i].len;
            slots++;
        }
    }
    if (len > available || !slots)
    {
        if (!retain)
        {
            dropped++;
        }
        return COM_QUEUE_FULL;
    }

    while (used + len > sizeof storage || count >= TX_ENTRIES)
    {
        int at = victim(priority);
        if (at < 0)
        {
            dropped++;
            return COM_QUEUE_FULL;
        }
        if (entries[at].isLog)
        {
            log_evicted = addLoss(log_evicted, entries[at].logRecords);
        }
        removeAt((unsigned)at);
        dropped++;
    }
    memcpy(storage + used, bytes, len);
    if (++sequence == 0)
    {
        sequence++;
    }
    uint8_t selectedNode;
    if (channel == CHANNEL_CAN_TUNNEL)
    {
        selectedNode = flow_channel_tunnel_node();
    }
    else
    {
        selectedNode = 0;
    }
    entries[count++] = (Tx){.start = used,
                            .len = len,
                            .priority = (uint8_t)priority,
                            .retain = retain,
                            .seq = sequence,
                            .isLog = isLog,
                            .logRecords = logRecords,
                            .logLost = logLost,
                            .channel = (uint8_t)channel,
                            .node = selectedNode};
    used += len;
    return ERR_OK;
}

/* COM-03/04. */
ErrorCode flow_tx_init(void)
{
    atomic_store_explicit(&generation_snapshot, 0, memory_order_release);
#if defined(SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM) && SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM
    ErrorCode storageError = hal_big_static_alloc(sizeof replies, &replies_storage);
    if (storageError != ERR_OK)
    {
        lock = NULL;
        return storageError;
    }
#endif
    boot_notice_delivered = 0;
    retiring_channel = CHANNEL_COUNT;
    retiring_id = 0;
    used = count = reply_next = 0;
    memset(pinned, 0, sizeof pinned);
    inflight = sequence = dropped = 0;
    generation = 1;
    log_evicted = log_loss_delivered = 0;
    memset(stop_delivered, 0, sizeof stop_delivered);
    memset(stop_ordinal, 0, sizeof stop_ordinal);
    diff_delivered = diff_offset = 0;
    diff_ordinal = 0;
    memset(replies, 0, sizeof replies);
    memset(pending, 0, sizeof pending);
    memset(receipts, 0, sizeof receipts);
    ErrorCode err = hal_lock_create(&lock);
    if (err == ERR_OK)
    {
        atomic_store_explicit(&generation_snapshot, generation, memory_order_release);
    }
    return err;
}

/* CAN-04: cache keys include transport and destination. Endpoint packets stay
 * raw; USB packets use COBS/CRC. Both must fit the USB return path. */
static ErrorCode sendEncoded(FlowChannel channel, const sbb_Frame *frame, const uint8_t *raw,
                             uint16_t len, FlowPriority priority, uint32_t epoch, uint8_t retain,
                             uint64_t board, uint8_t remember, uint8_t requirePending)
{
    uint8_t packet[CODEC_MAX_PACKET];
    uint16_t framed;
    if ((unsigned)channel >= CHANNEL_COUNT)
    {
        return COM_INVALID_MESSAGE;
    }
    if (!replyCacheReady())
    {
        return HAL_BUSY;
    }
    ErrorCode err;
    const uint8_t *bytes = raw;
    uint16_t size = len;
    if (flow_channel_is_radio(channel))
    {
        /* Tunnel bytes may append target_board after the body. Canonicalize
         * the already decoded Frame, without acquiring a Frame under TX. */
        err = message_codec_encode(frame, packet, FLOW_RADIO_RAW_MAX, &size);
        if (err != ERR_OK)
        {
            return err;
        }
        bytes = packet;
    }
    else
    {
        err = message_codec_frame(raw, len, packet, sizeof packet, &framed);
        if (err != ERR_OK)
        {
            return err;
        }
        if (channel == CHANNEL_USB)
        {
            bytes = packet;
            size = framed;
        }
    }
    hal_lock(lock);
    if (epoch && epoch != generation)
    {
        hal_unlock(lock);
        return COM_INVALID_MESSAGE;
    }
    if (channel == retiring_channel && frame->which_body != sbb_Frame_pong_tag &&
        !((frame->which_body == sbb_Frame_result_tag || frame->which_body == sbb_Frame_error_tag) &&
          frame->request_id == retiring_id))
    {
        hal_unlock(lock);
        return HAL_FORBIDDEN;
    }
    if (flow_channel_is_radio(channel))
    {
        uint8_t linked = 0;
        (void)flow_channel_linked(&linked);
        if (frame->security.size || flow_channel_active_channel() != channel ||
            (!linked && frame->which_body != sbb_Frame_info_tag &&
             frame->which_body != sbb_Frame_error_tag))
        {
            hal_unlock(lock);
            return COM_INVALID_MESSAGE;
        }
    }
    uint8_t reserved = 0;

    for (unsigned i = 0; i < 16; i++)
    {
        if (pending[i].id == frame->request_id && pending[i].channel == channel &&
            pending[i].board == board)
        {
            reserved = 1;
        }
    }
    if (requirePending && !reserved)
    {
        hal_unlock(lock);
        return COM_INVALID_MESSAGE;
    }
    if (retain)
    {
        for (unsigned i = 0; i < count; i++)
        {
            if (entries[i].retain)
            {
                hal_unlock(lock);
                return COM_QUEUE_FULL;
            }
        }
    }
    if (priority == PRIORITY_REPLY && frame->request_id)
    {
        if (remember || requirePending)
        {
            for (unsigned i = 0; i < 16; i++)
            {
                if (pending[i].id == frame->request_id && pending[i].channel == channel &&
                    pending[i].board == board)
                {
                    pending[i].id = 0;
                }
            }
        }
        if (remember)
        {
            Remembered *r = NULL;

            for (unsigned i = 0; i < D48_REMEMBERED_REPLIES; i++)
            {
                if (replies[i].id == frame->request_id && replies[i].channel == channel &&
                    replies[i].board == board)
                {
                    r = &replies[i];
                }
            }
            if (!r)
            {
                r = &replies[reply_next];
                reply_next = (reply_next + 1u) % D48_REMEMBERED_REPLIES;
            }
            r->id = frame->request_id;
            r->channel = channel;
            r->board = board;
            r->len = size;
            if (frame->which_body == sbb_Frame_error_tag)
            {
                r->status = (ErrorCode)frame->body.error.code;
            }
            else
            {
                if (frame->which_body == sbb_Frame_result_tag)
                {
                    r->status = (ErrorCode)frame->body.result.error;
                }
                else
                {
                    r->status = ERR_OK;
                }
            }
            memcpy(r->bytes, bytes, size);
        }
    }
    uint8_t isLog = frame->which_body == sbb_Frame_log_tag;
    uint16_t selectedLogRecords;
    if (isLog)
    {
        selectedLogRecords = (uint16_t)(frame->body.log.records.size / 16);
    }
    else
    {
        selectedLogRecords = 0;
    }
    uint32_t selectedLogLost;
    if (isLog)
    {
        selectedLogLost = frame->body.log.lost;
    }
    else
    {
        selectedLogLost = 0;
    }
    err =
        enqueue(bytes, size, priority, retain, isLog, selectedLogRecords, selectedLogLost, channel);
    if (err == ERR_OK && !frame->request_id && frame->which_body == sbb_Frame_stopped_at_tag &&
        frame->body.stopped_at.protothread < 32 && frame->body.stopped_at.sequence)
    {
        entries[count - 1].stopPt = (uint8_t)frame->body.stopped_at.protothread;
        entries[count - 1].stopSequence = frame->body.stopped_at.sequence;
    }
    if (err == ERR_OK && !frame->request_id && frame->which_body == sbb_Frame_topology_diff_tag &&
        frame->body.topology_diff.snapshot && frame->body.topology_diff.offset <= 64)
    {
        entries[count - 1].stopPt = (uint8_t)(32 + frame->body.topology_diff.offset);
        entries[count - 1].stopSequence = frame->body.topology_diff.snapshot;
    }
    hal_unlock(lock);
    return err;
}

static ErrorCode sendFrame(FlowChannel channel, const sbb_Frame *frame, FlowPriority priority,
                           uint32_t epoch, uint8_t retain)
{
    if (!frame || (unsigned)priority > PRIORITY_LOG || (unsigned)channel >= CHANNEL_COUNT)
    {
        return COM_INVALID_MESSAGE;
    }
    /* Existing producers emit session notifications to USB. Follow the active
     * controller; malformed USB-input errors must still go to physical USB. */
    if (!frame->request_id && frame->which_body != sbb_Frame_error_tag && channel == CHANNEL_USB)
    {
        channel = flow_channel_active_channel();
    }
    if (channel == CHANNEL_CAN_TUNNEL && !flow_channel_tunnel_node())
    {
        return COM_UNKNOWN_BOARD;
    }
    uint8_t raw[CODEC_MAX_PACKET];
    uint16_t len;
    ErrorCode err = message_codec_encode(frame, raw, sizeof raw, &len);
    if (err != ERR_OK)
    {
        return err;
    }
    if (channel == CHANNEL_CAN_TUNNEL &&
        (!frame->request_id || frame->which_body == sbb_Frame_samples_tag))
    {
        uint64_t board = flow_local_id();
        if (frame->target_board && frame->target_board != board)
        {
            return COM_INVALID_MESSAGE;
        }
        if (!frame->target_board)
        {
            /* Standard protobuf field 2. Appending avoids a multi-KB Frame
             * copy and preserves the producer's const storage. */
            uint8_t field[11];
            unsigned n = 0;
            field[n++] = 0x10;

            do
            {
                uint32_t selectedFlags = (board & 127);
                if (board > 127)
                {
                    selectedFlags |= 128;
                }
                field[n++] = (uint8_t)(selectedFlags);
                board >>= 7;
            } while (board);
            if (len + n > sizeof raw)
            {
                return COM_INVALID_MESSAGE;
            }
            memcpy(raw + len, field, n);
            len += (uint16_t)n;
        }
    }
    return sendEncoded(channel, frame, raw, len, priority, epoch, retain, 0, 1, 0);
}

ErrorCode flow_tx_external_reply(const sbb_Frame *frame, const uint8_t *raw, uint16_t len,
                                 uint64_t board, uint32_t epoch, uint8_t remember)
{
    if (!board || !epoch || !frame || !frame->request_id || !raw || !len ||
        len > CODEC_MAX_PACKET || remember > 1)
    {
        return COM_INVALID_MESSAGE;
    }
    FlowChannel channel = flow_channel_active_channel();
    if (!flow_channel_is_gateway(channel))
    {
        return COM_INVALID_MESSAGE;
    }
    return sendEncoded(channel, frame, raw, len, PRIORITY_REPLY, epoch, 0, board, remember, 1);
}

ErrorCode flow_tx_unremembered(FlowChannel channel, const sbb_Frame *frame)
{
    uint8_t raw[CODEC_MAX_PACKET];
    uint16_t len;
    ErrorCode err = message_codec_encode(frame, raw, sizeof raw, &len);
    if (err != ERR_OK)
    {
        return err;
    }
    return sendEncoded(channel, frame, raw, len, PRIORITY_REPLY, 0, 0, 0, 0, 0);
}

ErrorCode flow_channel_send(FlowChannel channel, const sbb_Frame *frame, FlowPriority priority)
{
    return sendFrame(channel, frame, priority, 0, 0);
}

ErrorCode flow_channel_send_session(FlowChannel channel, const sbb_Frame *frame,
                                    FlowPriority priority, uint32_t epoch, uint8_t retain)
{
    if (!epoch || retain > 1 ||
        (retain &&
         (!frame || frame->which_body != sbb_Frame_samples_tag || priority != PRIORITY_VALUES)))
    {
        return COM_INVALID_MESSAGE;
    }
    return sendFrame(channel, frame, priority, epoch, retain);
}

uint32_t flow_channel_epoch(void)
{
    return atomic_load_explicit(&generation_snapshot, memory_order_acquire);
}

uint8_t flow_channel_retained_pending(uint32_t epoch)
{
    if (!lock)
    {
        return 0;
    }
    uint8_t found = 0;
    hal_lock(lock);
    if (epoch == generation)
    {
        for (unsigned i = 0; i < count; ++i)
        {
            if (entries[i].retain)
            {
                found = 1;
                break;
            }
        }
    }
    hal_unlock(lock);
    return found;
}

/* COM-04: synchronous chunk handlers reply only on error; otherwise the
 * transport sends Ack. Used to keep failed flash writes from advancing. */
ErrorCode flow_tx_reply_status(FlowChannel channel, uint32_t id, ErrorCode *status)
{
    if (!replyCacheReady())
    {
        return HAL_BUSY;
    }
    ErrorCode err = BUS_EMPTY;
    (void)hal_lock(lock);

    for (unsigned i = 0; i < D48_REMEMBERED_REPLIES; i++)
    {
        if (id && replies[i].id == id && replies[i].channel == channel && !replies[i].board)
        {
            *status = replies[i].status;
            err = ERR_OK;
            break;
        }
    }
    (void)hal_unlock(lock);
    return err;
}

static void delivered(Tx *t)
{
    if (t->isLog && t->logLost > log_loss_delivered)
    {
        log_loss_delivered = t->logLost;
    }
    if (t->stopSequence)
    {
        if (t->stopPt < 32 && t->seq > stop_ordinal[t->stopPt])
        {
            stop_ordinal[t->stopPt] = t->seq;
            stop_delivered[t->stopPt] = t->stopSequence;
        }
        else if (t->stopPt == 97)
        {
            boot_notice_delivered = 1;
        }
        else if (t->stopPt >= 32 && t->stopPt <= 96 && t->seq > diff_ordinal)
        {
            diff_ordinal = t->seq;
            diff_delivered = t->stopSequence;
            diff_offset = (uint8_t)(t->stopPt - 32);
        }
    }
    if (t->receipt)
    {
        Receipt *r = &receipts[t->receipt - 1];
        if (r->ticket == t->seq)
        {
            r->state = FLOW_DELIVERY_DELIVERED;
        }
    }
}

/* COM-03: bounded flush, preserving partial writes and packet priority. */
ErrorCode flow_tx_flush(void)
{
    uint8_t blocked = 0;
    ErrorCode result = ERR_OK;

    for (unsigned round = 0; round < TX_ENTRIES; round++)
    {
        uint8_t bytes[CODEC_MAX_PACKET];
        uint8_t channel;
        uint8_t node;
        uint16_t len;
        uint64_t seq;
        uint32_t epoch;
        hal_lock(lock);
        int selected = -1;

        /* A blocked physical USB endpoint must not block virtual CAN output.
         * Preserve the USB packet pin while servicing the other transport. */
        for (unsigned i = 0; i < count; i++)
        {
            if (!(blocked & (1u << entries[i].channel)))
            {
                if (pinned[entries[i].channel] && entries[i].seq != pinned[entries[i].channel])
                {
                    continue;
                }
                if (selected < 0 || entries[i].priority < entries[selected].priority)
                {
                    selected = (int)i;
                }
            }
        }
        if (selected < 0)
        {
            hal_unlock(lock);
            return result;
        }
        Tx *t = &entries[selected];
        seq = inflight = t->seq;
        len = t->len - t->sent;
        channel = t->channel;
        node = t->node;
        epoch = generation;
        if (channel != CHANNEL_CAN_TUNNEL)
        {
            pinned[channel] = seq;
        }
        memcpy(bytes, storage + t->start + t->sent, len);
        hal_unlock(lock);
        uint16_t accepted = 0;
        uint8_t wirePin = 0;
        ErrorCode err;
        if (channel == CHANNEL_CAN_TUNNEL)
        {
            err = flow_tunnel_transmit(node, bytes, len, seq, epoch);
            if (err == ERR_OK)
            {
                accepted = len;
            }
        }
        else if (flow_channel_is_radio((FlowChannel)channel))
        {
            err =
                flow_radio_send((FlowChannel)channel, seq, epoch, bytes, len, &accepted, &wirePin);
        }
        else
        {
            err = hal_usb_send(bytes, len, &accepted);
        }
        hal_lock(lock);
        unsigned at = 0;

        while (at < count && entries[at].seq != seq)
        {
            at++;
        }
        if (at < count)
        {
            t = &entries[at];
            if (accepted > len)
            {
                accepted = len;
            }
            t->sent += accepted;
            if (t->sent == t->len)
            {
                delivered(t);
                if (pinned[channel] == seq)
                {
                    pinned[channel] = 0;
                }
                removeAt(at);
            }
            else if (!t->sent && !wirePin && pinned[channel] == seq)
            {
                pinned[channel] = 0;
            }
        }
        if (inflight == seq)
        {
            inflight = 0;
        }
        hal_unlock(lock);
        if (err != ERR_OK)
        {
            result = err;
            blocked |= (uint8_t)(1u << channel);
        }
        else if (accepted < len)
        {
            blocked |= (uint8_t)(1u << channel);
        }
    }
    return result;
}

/* Freeze all ordinary RF output as well as input during destructive reset.
 * Preserve the request cache/epoch for retrieval of its final signed Result. */
void flow_tx_retire(FlowChannel channel, uint32_t request_id)
{
    hal_lock(lock);
    retiring_channel = channel;
    retiring_id = request_id;

    for (unsigned i = 0; i < count;)
    {
        if (entries[i].channel == channel)
        {
            removeAt(i);
            dropped++;
        }
        else
        {
            i++;
        }
    }
    pinned[channel] = 0;
    flow_radio_clear_tx();
    hal_unlock(lock);
}

/* COM-05: comm-only, no HAL send in flight on this context. */
void flow_tx_clear(void)
{
    if (!replyCacheReady())
    {
        return;
    }
    (void)hal_lock(lock);
    if (++generation == 0)
    {
        ++generation;
    }
    atomic_store_explicit(&generation_snapshot, generation, memory_order_release);
    uint8_t partial = 0;

    for (unsigned i = 0; i < count; i++)
    {
        if (entries[i].channel == CHANNEL_USB &&
            (entries[i].sent || (entries[i].len == 1 && !storage[entries[i].start])))
        {
            partial = 1;
        }
    }
    used = count = reply_next = 0;
    memset(pinned, 0, sizeof pinned);
    inflight = 0;
    flow_radio_clear_tx();
    retiring_channel = CHANNEL_COUNT;
    retiring_id = 0;
    log_evicted = log_loss_delivered = 0;
    memset(pending, 0, sizeof pending);
    memset(receipts, 0, sizeof receipts);
    memset(stop_delivered, 0, sizeof stop_delivered);
    memset(stop_ordinal, 0, sizeof stop_ordinal);
    diff_delivered = diff_offset = 0;
    diff_ordinal = 0;
    memset(replies, 0, sizeof replies);
    /* A dropped prefix needs a delimiter before any next-session packet. */
    if (partial)
    {
        const uint8_t zero = 0;
        (void)enqueue(&zero, 1, PRIORITY_REPLY, 0, 0, 0, 0, CHANNEL_USB);
    }
    (void)hal_unlock(lock);
}

/* COM-03. */
ErrorCode flow_channel_dropped(uint32_t *value)
{
    if (!value)
    {
        return SYS_INVALID_VALUE;
    }
    (void)hal_lock(lock);
    *value = dropped;
    (void)hal_unlock(lock);
    return ERR_OK;
}

/* COM-04: suppress duplicate deferred commands while runtime still owns the
 * first request. Replies release the reservation even if TX is blocked. */
ErrorCode flow_tx_begin_target(FlowChannel channel, uint32_t id, uint64_t board)
{
    if ((unsigned)channel >= CHANNEL_COUNT || !id || (channel == CHANNEL_CAN_TUNNEL && board))
    {
        return COM_INVALID_MESSAGE;
    }
    if (!replyCacheReady())
    {
        return HAL_BUSY;
    }
    hal_lock(lock);

    for (unsigned i = 0; i < D48_REMEMBERED_REPLIES; i++)
    {
        if (replies[i].id == id && replies[i].channel == channel && replies[i].board == board)
        {
            enqueue(replies[i].bytes, replies[i].len, PRIORITY_REPLY, 0, 0, 0, 0, channel);
            hal_unlock(lock);
            return BUS_ALREADY_DECLARED;
        }
    }
    int freeSlot = -1;

    for (unsigned i = 0; i < 16; i++)
    {
        if (pending[i].id == id && pending[i].channel == channel && pending[i].board == board)
        {
            hal_unlock(lock);
            return BUS_ALREADY_DECLARED;
        }
        if (!pending[i].id)
        {
            freeSlot = (int)i;
        }
    }
    if (freeSlot >= 0)
    {
        pending[freeSlot] = (Pending){.id = id, .channel = channel, .board = board};
    }
    hal_unlock(lock);
    if (freeSlot >= 0)
    {
        return ERR_OK;
    }
    else
    {
        return COM_QUEUE_FULL;
    }
}

ErrorCode flow_tx_begin(FlowChannel channel, uint32_t id)
{
    return flow_tx_begin_target(channel, id, 0);
}

uint8_t flow_channel_tx_pending(uint32_t epoch)
{
    if (!lock)
    {
        return 0;
    }
    hal_lock(lock);
    uint8_t same = epoch == generation;
    uint8_t pendingBytes = same && count != 0;
    hal_unlock(lock);
    FlowChannel channel = flow_channel_active_channel();
    if (same && !pendingBytes && flow_channel_is_radio(channel))
    {
        RadioStatus status;
        uint16_t bytes = 0;
        RadioTransport kind = (RadioTransport)(channel - CHANNEL_WIFI);
        if (hal_radio_link_status(kind, &status) == ERR_OK && status.connected &&
            hal_radio_tx_pending(kind, status.generation, &bytes) == ERR_OK)
        {
            pendingBytes = bytes != 0;
        }
    }
    if (flow_channel_epoch() == epoch)
    {
        return pendingBytes;
    }
    else
    {
        return 0;
    }
}

ErrorCode flow_tx_log_state(FlowLogTxState *state)
{
    if (!state || !lock)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(lock);
    *state = (FlowLogTxState){.evicted = log_evicted, .deliveredLoss = log_loss_delivered};

    for (unsigned i = 0; i < count; ++i)
    {
        if (entries[i].isLog)
        {
            state->pending = 1;
            if (entries[i].logLost > state->pendingLoss)
            {
                state->pendingLoss = entries[i].logLost;
            }
        }
    }
    hal_unlock(lock);
    return ERR_OK;
}

/* DBG-03: priority eviction is allowed; producer retries a stop until its
 * complete framed bytes have been accepted by HAL, without occupying the
 * retained Samples lease or duplicating a queued/partial notification. */
ErrorCode flow_channel_stop_state(uint8_t pt, uint32_t epoch, uint32_t sequence,
                                  uint8_t *pending_stop, uint8_t *delivered)
{
    if (pt >= 32 || !sequence || !pending_stop || !delivered || !lock)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(lock);
    *pending_stop = *delivered = 0;
    ErrorCode err;
    if (epoch == generation)
    {
        err = ERR_OK;
    }
    else
    {
        err = COM_INVALID_MESSAGE;
    }
    if (err == ERR_OK)
    {
        *delivered = stop_delivered[pt] == sequence;

        for (unsigned i = 0; i < count; i++)
        {
            if (entries[i].stopSequence == sequence && entries[i].stopPt == pt)
            {
                *pending_stop = 1;
            }
        }
    }
    hal_unlock(lock);
    return err;
}

ErrorCode flow_channel_diff_state(uint32_t epoch, uint32_t snapshot, uint8_t offset,
                                  uint8_t *pendingPage, uint8_t *delivered)
{
    if (!snapshot || offset > 64 || !pendingPage || !delivered || !lock)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(lock);
    *pendingPage = *delivered = 0;
    ErrorCode err;
    if (epoch == generation)
    {
        err = ERR_OK;
    }
    else
    {
        err = COM_INVALID_MESSAGE;
    }
    if (err == ERR_OK)
    {
        *delivered = diff_delivered == snapshot && diff_offset == offset;

        for (unsigned i = 0; i < count; i++)
        {
            if (entries[i].stopPt == (unsigned)32 + offset && entries[i].stopSequence == snapshot)
            {
                *pendingPage = 1;
            }
        }
    }
    hal_unlock(lock);
    return err;
}

ErrorCode flow_tx_notification(const sbb_Frame *frame, const uint8_t *raw, uint16_t len,
                               uint32_t epoch, uint64_t *ticket)
{
    FlowChannel channel = flow_channel_active_channel();
    if (!flow_channel_is_gateway(channel))
    {
        return COM_INVALID_MESSAGE;
    }
    uint8_t packet[CODEC_MAX_PACKET];
    uint16_t size;
    ErrorCode err;
    if (flow_channel_is_radio(channel))
    {
        err = message_codec_encode(frame, packet, FLOW_RADIO_RAW_MAX, &size);
    }
    else
    {
        err = message_codec_frame(raw, len, packet, sizeof packet, &size);
    }
    if (err != ERR_OK)
    {
        return err;
    }
    FlowPriority priority;
    if (frame->which_body == sbb_Frame_result_tag)
    {
        priority = PRIORITY_REPLY;
    }
    else
    {
        if (frame->which_body == sbb_Frame_fault_tag)
        {
            priority = PRIORITY_FAULT;
        }
        else
        {
            if (frame->which_body == sbb_Frame_stopped_at_tag)
            {
                priority = PRIORITY_STOPPED;
            }
            else
            {
                if (frame->which_body == sbb_Frame_topology_diff_tag)
                {
                    priority = PRIORITY_STATUS;
                }
                else
                {
                    if (frame->which_body == sbb_Frame_event_tag)
                    {
                        priority = PRIORITY_EVENT;
                    }
                    else
                    {
                        if (frame->which_body == sbb_Frame_log_tag)
                        {
                            priority = PRIORITY_LOG;
                        }
                        else
                        {
                            priority = PRIORITY_VALUES;
                        }
                    }
                }
            }
        }
    }
    hal_lock(lock);
    unsigned slot = 0;

    while (slot < 8 && receipts[slot].ticket)
    {
        slot++;
    }
    if (epoch != generation)
    {
        err = COM_INVALID_MESSAGE;
    }
    else if (channel == retiring_channel)
    {
        err = HAL_FORBIDDEN;
    }
    else if (slot == 8)
    {
        err = COM_QUEUE_FULL;
    }
    else
    {
        err = enqueue(packet, size, priority, 0, 0, 0, 0, channel);
        if (err == ERR_OK)
        {
            Tx *t = &entries[count - 1];
            t->receipt = (uint8_t)(slot + 1);
            receipts[slot] = (Receipt){.ticket = t->seq, .state = FLOW_DELIVERY_PENDING};
            *ticket = t->seq;
        }
    }
    hal_unlock(lock);
    return err;
}

ErrorCode flow_channel_delivery_state(uint32_t epoch, uint64_t ticket, FlowDelivery *state)
{
    if (!lock || !ticket || !state)
    {
        return COM_INVALID_MESSAGE;
    }
    hal_lock(lock);
    ErrorCode err = COM_INVALID_MESSAGE;
    if (epoch == generation)
    {
        for (unsigned i = 0; i < 8; i++)
        {
            if (receipts[i].ticket == ticket)
            {
                *state = receipts[i].state;
                err = ERR_OK;
                break;
            }
        }
    }
    hal_unlock(lock);
    return err;
}

void flow_channel_release_delivery(uint32_t epoch, uint64_t ticket)
{
    if (!lock || !ticket)
    {
        return;
    }
    hal_lock(lock);
    if (epoch == generation)
    {
        for (unsigned i = 0; i < 8; i++)
        {
            if (receipts[i].ticket == ticket)
            {
                memset(&receipts[i], 0, sizeof receipts[i]);

                for (unsigned at = 0; at < count; at++)
                {
                    if (entries[at].seq == ticket)
                    {
                        entries[at].receipt = 0;
                        if (!entries[at].sent && pinned[entries[at].channel] != ticket &&
                            inflight != ticket)
                        {
                            removeAt(at);
                        }
                        break;
                    }
                }
                break;
            }
        }
    }
    hal_unlock(lock);
}

ErrorCode flow_channel_tunnel_delivered(uint32_t epoch, uint64_t ticket)
{
    if (!lock || !ticket)
    {
        return COM_INVALID_MESSAGE;
    }
    ErrorCode err = COM_INVALID_MESSAGE;
    hal_lock(lock);
    if (epoch == generation)
    {
        for (unsigned i = 0; i < count; i++)
        {
            if (entries[i].seq == ticket && entries[i].channel == CHANNEL_CAN_TUNNEL)
            {
                delivered(&entries[i]);
                removeAt(i);
                err = ERR_OK;
                break;
            }
        }
    }
    hal_unlock(lock);
    return err;
}

/* FW-02: the marker uses the free byte value after 32 PTs + 65 diff pages.
 * It uses neither the retained Samples lease nor proxy receipt slots. */
ErrorCode flow_tx_boot_notice(FlowChannel channel, const sbb_Frame *frame, uint32_t epoch)
{
    if (!frame || !epoch || !lock)
    {
        return COM_INVALID_MESSAGE;
    }
    uint8_t raw[CODEC_MAX_PACKET];
    uint8_t wire[CODEC_MAX_PACKET];
    uint16_t size;
    uint16_t framed;
    ErrorCode err = message_codec_encode(frame, raw, sizeof raw, &size);
    if (err != ERR_OK)
    {
        return err;
    }
    if (flow_channel_is_radio(channel) && size > FLOW_RADIO_RAW_MAX)
    {
        return COM_INVALID_MESSAGE;
    }
    err = message_codec_frame(raw, size, wire, sizeof wire, &framed);
    if (err != ERR_OK)
    {
        return err;
    }
    hal_lock(lock);
    if (epoch != generation)
    {
        err = COM_INVALID_MESSAGE;
    }
    else if (channel == retiring_channel)
    {
        err = HAL_FORBIDDEN;
    }
    else if (boot_notice_delivered)
    {
        err = ERR_OK;
    }
    else
    {
        uint8_t pendingNotice = 0;

        for (unsigned i = 0; i < count; i++)
        {
            if (entries[i].stopPt == 97 && entries[i].stopSequence)
            {
                pendingNotice = 1;
            }
        }
        if (!pendingNotice)
        {
            const uint8_t *selectedBytes;
            if (channel == CHANNEL_USB)
            {
                selectedBytes = wire;
            }
            else
            {
                selectedBytes = raw;
            }
            uint16_t selectedLen;
            if (channel == CHANNEL_USB)
            {
                selectedLen = framed;
            }
            else
            {
                selectedLen = size;
            }
            err = enqueue(selectedBytes, selectedLen, PRIORITY_FAULT, 0, 0, 0, 0, channel);
            if (err == ERR_OK)
            {
                entries[count - 1].stopPt = 97;
                entries[count - 1].stopSequence = 1;
            }
        }
    }
    hal_unlock(lock);
    return err;
}

ErrorCode flow_channel_boot_notice_state(uint32_t epoch, uint8_t *pendingNotice,
                                         uint8_t *deliveredNotice)
{
    if (!lock || !epoch || !pendingNotice || !deliveredNotice)
    {
        return COM_INVALID_MESSAGE;
    }
    hal_lock(lock);
    *pendingNotice = 0;
    *deliveredNotice = boot_notice_delivered;
    ErrorCode err;
    if (epoch == generation)
    {
        err = ERR_OK;
    }
    else
    {
        err = COM_INVALID_MESSAGE;
    }
    if (err == ERR_OK)
    {
        for (unsigned i = 0; i < count; i++)
        {
            if (entries[i].stopPt == 97 && entries[i].stopSequence)
            {
                *pendingNotice = 1;
            }
        }
    }
    hal_unlock(lock);
    return err;
}
