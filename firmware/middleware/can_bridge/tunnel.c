/** CAN-04: bounded shared wire slots; CAN callbacks copy, Comm dispatches.
 * No Frame objects are allocated here. Flow owns the protobuf dispatcher. */
#include <string.h>
#include "can_private.h"
#include "flow_channel.h"
#include "message_codec.h"
#include "pb_decode.h"
#include "error_codes.h"
#include "hal_platform_services.h"
#define TUNNEL_SERVICE 200u
#define SLOTS 8u
#define PEERS 31u
#define RPC_US 1000000u
#define ADMISSION_US 4000000u

/* One outstanding RPC per node/service is enforced by can_bridge. */
enum
{
    FREE,
    OUT_QUEUED,
    OUT_WAIT,
    OUT_ASYNC,
    OUT_DONE,
    IN_READY,
    IN_WAIT,
    IN_NOTIFY,
    IN_ACK,
    IN_PROCESS
};

enum
{
    CONTROL_NONE,
    RESET_WAIT,
    RESET_OK,
    RESET_FAILED,
    RESET_TIMEOUT,
    PING_WAIT,
    PING_OK,
    PING_FAILED,
    CLOSE_WAIT,
    CLOSE_DONE
};

typedef struct
{
    uint64_t board;
    uint32_t id;
    uint16_t body;
} Envelope;

typedef struct
{
    uint64_t uid;
    uint64_t deadline;
    uint64_t received;
    uint64_t ticket;
    uint64_t order;
    uint32_t epoch;
    uint32_t lifetime;
    uint32_t id;
    uint32_t token;
    uint16_t len;
    uint8_t node;
    uint8_t tid;
    uint8_t state;
    uint8_t failed;
    ErrorCode error;
    uint8_t bytes[600];
} Slot;

typedef struct
{
    uint64_t uid;
    uint64_t nextPing;
    uint64_t openedAt;
    uint32_t epoch;
    uint32_t lifetime;
    uint8_t node;
    uint8_t control;
    uint8_t tid;
    uint8_t opened;
    ErrorCode error;
} Peer;

typedef struct
{
    uint64_t uid;
    uint32_t epoch;
    uint32_t lifetime;
    uint32_t id;
    uint8_t node;
} Async;

typedef struct
{
    uint64_t uid;
    uint64_t ticket;
    uint32_t epoch;
    uint32_t lifetime;
    uint8_t node;
    uint8_t tid;
    uint8_t waiting;
    uint8_t done;
} Notification;

static struct Tunnel
{
    HalLock *lock;
    Slot slots[SLOTS];
    Async async[SLOTS];
    Peer peers[PEERS];
    Notification notification;
    CanManagementPeer owner;
    uint64_t cutoff;
    uint64_t order;
    uint32_t ownerEpoch;
    uint8_t localNode;
    uint8_t pingCursor;
} *tunnel;

static uint8_t unpack(const uint8_t *wire, uint16_t size, const uint8_t **raw, uint16_t *len)
{
    if (!wire || size < 2)
    {
        return 0;
    }
    unsigned n = (unsigned)wire[0] | ((unsigned)wire[1] << 8);
    if (n > 600 || size != n + 2)
    {
        return 0;
    }
    *raw = wire + 2;
    *len = (uint16_t)n;
    return 1;
}

static uint8_t envelope(const uint8_t *raw, uint16_t len, Envelope *out)
{
    memset(out, 0, sizeof *out);
    if (!raw || !len || len > 600)
    {
        return 0;
    }
    pb_istream_t in = pb_istream_from_buffer(raw, len);

    while (in.bytes_left)
    {
        pb_wire_type_t wire;
        uint32_t tag;
        bool eof;
        if (!pb_decode_tag(&in, &wire, &tag, &eof) || !tag)
        {
            return 0;
        }
        if (tag == 1 || tag == 2)
        {
            uint64_t value;
            if (wire != PB_WT_VARINT || !pb_decode_varint(&in, &value) ||
                (tag == 1 && value > UINT32_MAX))
            {
                return 0;
            }
            if (tag == 1)
            {
                out->id = (uint32_t)value;
            }
            else
            {
                out->board = value;
            }
        }
        else if (tag == 3)
        {
            uint64_t size;
            if (wire != PB_WT_STRING || !pb_decode_varint(&in, &size) || size)
            {
                return 0;
            }
        }
        else
        {
            if (tag >= CODEC_FIRST_BODY_TAG && tag <= CODEC_LAST_BODY_TAG)
            {
                if (wire != PB_WT_STRING)
                {
                    return 0;
                }
                out->body = (uint16_t)tag;
            }
            if (!pb_skip_field(&in, wire))
            {
                return 0;
            }
        }
    }
    return out->body != 0;
}

static uint8_t samePeer(uint64_t uid, uint8_t node, uint32_t lifetime)
{
    CanManagementPeer current;
    return can_bridge_management_peer(uid, &current) == ERR_OK && current.node == node &&
           current.lifetime == lifetime;
}

static Peer *peerLocked(const CanManagementPeer *identity)
{
    Peer *free = NULL;

    for (unsigned i = 0; i < PEERS; i++)
    {
        Peer *p = &tunnel->peers[i];
        if (p->uid == identity->unique_id)
        {
            if (p->node != identity->node || p->lifetime != identity->lifetime)
            {
                (void)can_bridge_cancel_request_tagged(p->node, TUNNEL_SERVICE, p->tid);
                *p = (Peer){.uid = identity->unique_id,
                            .node = identity->node,
                            .lifetime = identity->lifetime};
            }
            return p;
        }
        if (!p->uid && !free)
        {
            free = p;
        }
    }
    if (free)
    {
        *free = (Peer){
            .uid = identity->unique_id, .node = identity->node, .lifetime = identity->lifetime};
    }
    return free;
}

static ErrorCode respond(const Slot *slot, const uint8_t *raw, uint16_t len)
{
    uint8_t wire[602];
    wire[0] = (uint8_t)len;
    wire[1] = (uint8_t)(len >> 8);
    if (len)
    {
        memcpy(wire + 2, raw, len);
    }
    return can_bridge_respond_tagged(
        slot->node, TUNNEL_SERVICE, slot->tid, slot->token, wire, (uint16_t)(len + 2));
}

static unsigned varint(uint8_t *out, uint64_t value)
{
    unsigned n = 0;

    do
    {
        uint32_t selectedFlags = (value & 127);
        if (value > 127)
        {
            selectedFlags |= 128;
        }
        out[n++] = (uint8_t)(selectedFlags);
        value >>= 7;
    } while (value);
    return n;
}

static void reject(Slot *slot, ErrorCode error)
{
    uint8_t body[8];
    unsigned n = 1;
    body[0] = 8;
    n += varint(body + n, error);
    unsigned at = 0;
    if (slot->id)
    {
        slot->bytes[at++] = 8;
        at += varint(slot->bytes + at, slot->id);
    }
    at += varint(slot->bytes + at, ((uint32_t)sbb_Frame_error_tag << 3) | 2);
    at += varint(slot->bytes + at, n);
    memcpy(slot->bytes + at, body, n);
    slot->len = (uint16_t)(at + n);
    slot->state = IN_ACK;
}

static ErrorCode resetError(const uint8_t *raw, uint16_t len)
{
    Envelope header;
    if (!envelope(raw, len, &header) || header.id || header.body != sbb_Frame_error_tag)
    {
        return COM_INVALID_MESSAGE;
    }
    pb_istream_t in = pb_istream_from_buffer(raw, len);

    while (in.bytes_left)
    {
        pb_wire_type_t wire;
        uint32_t tag;
        bool eof;
        if (!pb_decode_tag(&in, &wire, &tag, &eof))
        {
            return COM_INVALID_MESSAGE;
        }
        if (tag == sbb_Frame_error_tag && wire == PB_WT_STRING)
        {
            pb_istream_t body;
            sbb_Error error = {0};
            if (!pb_make_string_substream(&in, &body))
            {
                return COM_INVALID_MESSAGE;
            }
            if (!pb_decode(&body, sbb_Error_fields, &error) || !error.code ||
                error.code > UINT16_MAX)
            {
                return COM_INVALID_MESSAGE;
            }
            return (ErrorCode)error.code;
        }
        if (!pb_skip_field(&in, wire))
        {
            return COM_INVALID_MESSAGE;
        }
    }
    return COM_INVALID_MESSAGE;
}

/* CAN only. Completion cannot run before admission metadata is published:
 * Comm holds this lock across the bridge request and assigned-TID write. */
static void reply(uint8_t node, const uint8_t *wire, uint16_t size, uint8_t tid)
{
    if (!tunnel)
    {
        return;
    }
    const uint8_t *raw = NULL;
    uint16_t len = 0;
    uint8_t valid = unpack(wire, size, &raw, &len);
    hal_lock(tunnel->lock);
    Notification *notice = &tunnel->notification;
    if (notice->waiting && notice->node == node && notice->tid == tid)
    {
        notice->waiting = 0;
        if (valid && !len)
        {
            notice->done = 1;
        }
        else
        {
            notice->done = 2;
        }
        hal_unlock(tunnel->lock);
        return;
    }

    for (unsigned i = 0; i < SLOTS; i++)
    {
        Slot *s = &tunnel->slots[i];
        if (s->state == OUT_WAIT && s->node == node && s->tid == tid)
        {
            if (valid && !len)
            {
                s->state = OUT_ASYNC; /* Receipt, not operation success. */
            }
            else
            {
                s->failed = !valid;
                if (valid)
                {
                    s->len = len;
                    memcpy(s->bytes, raw, len);
                }
                s->state = OUT_DONE;
            }
            hal_unlock(tunnel->lock);
            return;
        }
    }

    for (unsigned i = 0; i < PEERS; i++)
    {
        Peer *p = &tunnel->peers[i];
        if (p->node != node || p->tid != tid)
        {
            continue;
        }
        if (p->control == RESET_WAIT)
        {
            if (!wire)
            {
                p->control = RESET_TIMEOUT;
            }
            else
            {
                if (valid && !len)
                {
                    p->control = RESET_OK;
                }
                else
                {
                    p->control = RESET_FAILED;
                }
            }
            if (valid && len)
            {
                p->error = resetError(raw, len);
            }
            else
            {
                p->error = COM_INVALID_MESSAGE;
            }
        }
        else if (p->control == PING_WAIT)
        {
            if (valid && !len)
            {
                p->control = PING_OK;
            }
            else
            {
                p->control = PING_FAILED;
            }
        }
        else if (p->control == CLOSE_WAIT)
        {
            p->control = CLOSE_DONE;
        }
    }
    hal_unlock(tunnel->lock);
}

static ErrorCode requestUntil(uint8_t node, const uint8_t *raw, uint16_t len, uint64_t deadline,
                              uint8_t *tid)
{
    uint8_t wire[602];
    wire[0] = (uint8_t)len;
    wire[1] = (uint8_t)(len >> 8);
    if (len)
    {
        memcpy(wire + 2, raw, len);
    }
    return can_bridge_request_until(
        node, TUNNEL_SERVICE, 5, wire, (uint16_t)(len + 2), deadline, reply, tid);
}

static ErrorCode request(uint8_t node, const uint8_t *raw, uint16_t len, uint32_t timeout,
                         uint8_t *tid)
{
    return requestUntil(node, raw, len, hal_time_us() + (uint64_t)timeout * 1000u, tid);
}

static void incoming(uint8_t node, const uint8_t *wire, uint16_t size, uint8_t tid)
{
    if (!tunnel)
    {
        return;
    }
    uint32_t token = can_bridge_response_token(node, TUNNEL_SERVICE, tid);
    uint64_t received = can_bridge_response_received_at(node, TUNNEL_SERVICE, tid, token);
    const uint8_t *raw;
    uint16_t len;
    CanManagementPeer identity;
    if (!token || !unpack(wire, size, &raw, &len) ||
        can_bridge_management_source(node, &identity) != ERR_OK ||
        received < identity.confirmed_at_us)
    {
        can_bridge_abandon_response(node, TUNNEL_SERVICE, tid, token);
        return;
    }
    hal_lock(tunnel->lock);
    unsigned i = 0;

    while (i < SLOTS && tunnel->slots[i].state != FREE)
    {
        i++;
    }
    if (i < SLOTS)
    {
        Slot *s = &tunnel->slots[i];
        *s = (Slot){.uid = identity.unique_id,
                    .node = node,
                    .lifetime = identity.lifetime,
                    .tid = tid,
                    .token = token,
                    .received = received,
                    .deadline = received + RPC_US,
                    .len = len,
                    .state = IN_READY,
                    .order = ++tunnel->order};
        if (len)
        {
            memcpy(s->bytes, raw, len);
        }
    }
    hal_unlock(tunnel->lock);
    if (i == SLOTS)
    {
        can_bridge_abandon_response(node, TUNNEL_SERVICE, tid, token);
    }
}

/* Comm: reserve bytes, but do not invoke a remote/local handler here. */
static ErrorCode forward(uint64_t board, const uint8_t *raw, uint16_t len)
{
    Envelope header;
    CanManagementPeer identity;
    if (!tunnel || !envelope(raw, len, &header) || !header.id || header.board != board)
    {
        return COM_INVALID_MESSAGE;
    }
    ErrorCode err = can_bridge_management_peer(board, &identity);
    if (err != ERR_OK)
    {
        return COM_UNKNOWN_BOARD;
    }
    uint32_t epoch = flow_channel_epoch();
    uint8_t linked;
    flow_channel_linked(&linked);
    if (!linked || !flow_channel_is_gateway(flow_channel_active_channel()))
    {
        return COM_INVALID_MESSAGE;
    }
    hal_lock(tunnel->lock);
    Peer *p = peerLocked(&identity);
    unsigned i = 0;
    unsigned waiting = 0;

    while (i < SLOTS && tunnel->slots[i].state != FREE)
    {
        i++;
    }

    for (unsigned n = 0; n < SLOTS; n++)
    {
        if (tunnel->async[n].id)
        {
            waiting++;
        }
        if (tunnel->slots[n].state >= OUT_QUEUED && tunnel->slots[n].state <= OUT_DONE)
        {
            waiting++;
        }
    }
    if (!p || i == SLOTS || waiting >= SLOTS)
    {
        err = COM_QUEUE_FULL;
    }
    else
    {
        Slot *s = &tunnel->slots[i];
        *s = (Slot){.uid = board,
                    .node = identity.node,
                    .lifetime = identity.lifetime,
                    .id = header.id,
                    .epoch = epoch,
                    .deadline = hal_time_us() + ADMISSION_US,
                    .len = len,
                    .state = OUT_QUEUED,
                    .order = ++tunnel->order};
        memcpy(s->bytes, raw, len);
        err = ERR_OK;
    }
    hal_unlock(tunnel->lock);
    return err;
}

static ErrorCode transmit(uint8_t node, const uint8_t *raw, uint16_t len, uint64_t ticket,
                          uint32_t epoch)
{
    Envelope header;
    if (!tunnel || !envelope(raw, len, &header))
    {
        return COM_INVALID_MESSAGE;
    }
    hal_lock(tunnel->lock);
    CanManagementPeer owner = tunnel->owner;
    if (owner.node != node || tunnel->ownerEpoch != epoch ||
        !samePeer(owner.unique_id, node, owner.lifetime))
    {
        hal_unlock(tunnel->lock);
        return COM_INVALID_MESSAGE;
    }
    if (header.id && header.body != sbb_Frame_samples_tag)
    {
        for (unsigned i = 0; i < SLOTS; i++)
        {
            Slot *s = &tunnel->slots[i];
            if (s->state == IN_WAIT && s->id == header.id && s->node == node && s->epoch == epoch &&
                s->lifetime == owner.lifetime)
            {
                ErrorCode err = respond(s, raw, len);
                if (err == ERR_OK)
                {
                    memset(s, 0, sizeof *s);
                    hal_unlock(tunnel->lock);
                    return ERR_OK;
                }
                if (err != HAL_UNKNOWN_ID)
                {
                    hal_unlock(tunnel->lock);
                    return err;
                }
                memset(s, 0, sizeof *s);
                break;
            }
        }
        /* Deferred operations have already acknowledged receipt. Their final
         * Flow reply travels as a reverse request and stays queued until ACK. */
    }
    Notification *notice = &tunnel->notification;
    ErrorCode err = HAL_BUSY;
    if (!notice->ticket)
    {
        uint8_t tid;
        err = request(node, raw, len, 1000, &tid);
        if (err == ERR_OK)
        {
            *notice = (Notification){.uid = owner.unique_id,
                                     .node = node,
                                     .lifetime = owner.lifetime,
                                     .epoch = epoch,
                                     .ticket = ticket,
                                     .tid = tid,
                                     .waiting = 1};
            err = HAL_BUSY;
        }
    }
    hal_unlock(tunnel->lock);
    return err;
}

void can_tunnel_startup_reset(void)
{
    tunnel = NULL;
}

ErrorCode can_tunnel_init(void)
{
    tunnel = NULL;
    ErrorCode err = hal_big_alloc(sizeof *tunnel, (void **)&tunnel);
    if (err != ERR_OK)
    {
        return err;
    }
    memset(tunnel, 0, sizeof *tunnel);
    err = hal_lock_create(&tunnel->lock);
    if (err != ERR_OK)
    {
        return err;
    }
    err = can_bridge_serve(TUNNEL_SERVICE, 602, incoming);
    if (err == ERR_OK)
    {
        can_bridge_node_id(&tunnel->localNode);
        err = flow_channel_set_tunnel(forward);
        if (err == ERR_OK)
        {
            flow_channel_set_tunnel_transmit(transmit);
        }
    }
    return err;
}

static void releaseSlot(unsigned at)
{
    Slot old;
    hal_lock(tunnel->lock);
    old = tunnel->slots[at];
    memset(&tunnel->slots[at], 0, sizeof old);
    hal_unlock(tunnel->lock);
    if (old.state >= IN_READY)
    {
        can_bridge_abandon_response(old.node, TUNNEL_SERVICE, old.tid, old.token);
        if (old.ticket)
        {
            flow_channel_release_delivery(old.epoch, old.ticket);
        }
    }
}

static uint8_t boundedReply(uint16_t body)
{
    switch (body)
    {
        case sbb_Frame_hello_tag:
        case sbb_Frame_ping_tag:
        case sbb_Frame_read_rows_tag:
        case sbb_Frame_read_setting_tag:
        case sbb_Frame_read_black_box_tag:
        case sbb_Frame_boards_tag:
        case sbb_Frame_topology_diff_tag:
            return 1;
        default:
            return 0;
    }
}

static uint8_t openedPeer(const Slot *work, uint32_t epoch)
{
    uint8_t opened = 0;
    hal_lock(tunnel->lock);

    for (unsigned p = 0; p < PEERS; p++)
    {
        if (tunnel->peers[p].uid == work->uid && tunnel->peers[p].epoch == epoch &&
            tunnel->peers[p].opened && tunnel->peers[p].lifetime == work->lifetime &&
            work->received >= tunnel->peers[p].openedAt)
        {
            opened = 1;
        }
    }
    hal_unlock(tunnel->lock);
    return opened;
}

static uint8_t knownEndpoint(uint64_t uid)
{
    uint8_t known = 0;
    hal_lock(tunnel->lock);

    for (unsigned i = 0; i < PEERS; i++)
    {
        if (tunnel->peers[i].uid == uid)
        {
            known = 1;
        }
    }
    hal_unlock(tunnel->lock);
    return known;
}

/* A peer's real asynchronous reply completes only this UID/id/session. A
 * late duplicate is ACKed/dropped, never dispatched or injected into a cache. */
static void reverseReply(Slot *work, const Envelope *header, uint32_t epoch)
{
    int asyncAt = -1;
    int outAt = -1;
    uint8_t tid = 0;
    uint8_t waiting = 0;
    hal_lock(tunnel->lock);

    for (unsigned i = 0; i < SLOTS; i++)
    {
        Async *a = &tunnel->async[i];
        Slot *s = &tunnel->slots[i];
        if (a->id == header->id && a->uid == work->uid && a->node == work->node &&
            a->lifetime == work->lifetime && a->epoch == epoch)
        {
            asyncAt = (int)i;
        }
        if ((s->state == OUT_WAIT || s->state == OUT_ASYNC || s->state == OUT_DONE) &&
            s->id == header->id && s->uid == work->uid && s->node == work->node &&
            s->lifetime == work->lifetime && s->epoch == epoch)
        {
            outAt = (int)i;
            tid = s->tid;
            waiting = s->state == OUT_WAIT;
        }
    }
    hal_unlock(tunnel->lock);
    if (asyncAt >= 0 || outAt >= 0)
    {
        ErrorCode err = flow_channel_on_tunnel_reply(work->uid, work->bytes, work->len, epoch);
        /* Queue-full still committed the COM-04 reply cache. The PC may
         * retrieve it after the remote device restarts or the queue drains. */
        if (err != ERR_OK && err != COM_QUEUE_FULL)
        {
            (void)flow_channel_tunnel_failed(work->uid, header->id, epoch, COM_INVALID_MESSAGE);
        }
        if (waiting)
        {
            (void)can_bridge_cancel_request_tagged(work->node, TUNNEL_SERVICE, tid);
        }
        hal_lock(tunnel->lock);
        if (asyncAt >= 0)
        {
            memset(&tunnel->async[asyncAt], 0, sizeof(Async));
        }
        if (outAt >= 0)
        {
            memset(&tunnel->slots[outAt], 0, sizeof(Slot));
        }
        hal_unlock(tunnel->lock);
    }
    work->len = 0;
    work->state = IN_ACK;
}

/* Comm, never called while Flow dispatch/TX locks are held. */
void can_tunnel_comm_round(void)
{
    if (!tunnel)
    {
        return;
    }
    uint32_t epoch = flow_channel_epoch();
    if (!epoch)
    {
        return;
    }
    uint8_t linked;
    flow_channel_linked(&linked);
    uint8_t master = linked && flow_channel_is_gateway(flow_channel_active_channel());
    uint64_t now = hal_time_us();
    uint8_t local;
    can_bridge_node_id(&local);
    uint8_t nodeChanged = local != tunnel->localNode;
    /* Fence the virtual controller on identity loss/reboot/move or local-ID change. */
    CanManagementPeer owner;
    uint32_t ownerEpoch;
    hal_lock(tunnel->lock);
    owner = tunnel->owner;
    ownerEpoch = tunnel->ownerEpoch;
    hal_unlock(tunnel->lock);
    if (owner.unique_id &&
        (!samePeer(owner.unique_id, owner.node, owner.lifetime) || local != tunnel->localNode ||
         epoch != ownerEpoch || flow_channel_tunnel_node() != owner.node))
    {
        if (epoch == ownerEpoch)
        {
            (void)flow_channel_on_tunnel(owner.node, NULL, 0);
        }
        hal_lock(tunnel->lock);
        memset(&tunnel->owner, 0, sizeof tunnel->owner);
        tunnel->ownerEpoch = 0;
        hal_unlock(tunnel->lock);
        epoch = flow_channel_epoch();
    }
    if (local != tunnel->localNode)
    {
        hal_lock(tunnel->lock);

        for (unsigned i = 0; i < PEERS; i++)
        {
            Peer *p = &tunnel->peers[i];
            if (p->control == RESET_WAIT || p->control == PING_WAIT || p->control == CLOSE_WAIT)
            {
                (void)can_bridge_cancel_request_tagged(p->node, TUNNEL_SERVICE, p->tid);
            }
            p->control = CONTROL_NONE;
            p->opened = 0;
            p->epoch = 0;
        }

        for (unsigned i = 0; i < SLOTS; i++)
        {
            if (tunnel->slots[i].state == OUT_WAIT || tunnel->slots[i].state == OUT_ASYNC ||
                tunnel->slots[i].state == OUT_DONE)
            {
                Slot *s = &tunnel->slots[i];
                if (s->state == OUT_WAIT)
                {
                    (void)can_bridge_cancel_request_tagged(s->node, TUNNEL_SERVICE, s->tid);
                }
                s->state = OUT_DONE;
                s->failed = 1;
            }
        }
        hal_unlock(tunnel->lock);
    }
    tunnel->localNode = local;
    /* Process notification ACK outside the Flow TX callback, so a newer
     * higher-priority packet cannot prevent retiring an acknowledged ticket. */
    Notification notice;
    hal_lock(tunnel->lock);
    notice = tunnel->notification;
    hal_unlock(tunnel->lock);
    if (notice.ticket)
    {
        uint8_t valid = notice.epoch == epoch &&
                        samePeer(notice.uid, notice.node, notice.lifetime) &&
                        flow_channel_tunnel_node() == notice.node;
        if (notice.done || !valid)
        {
            if (notice.waiting)
            {
                (void)can_bridge_cancel_request_tagged(notice.node, TUNNEL_SERVICE, notice.tid);
            }
            if (valid && notice.done == 1)
            {
                (void)flow_channel_tunnel_delivered(notice.epoch, notice.ticket);
            }
            hal_lock(tunnel->lock);
            memset(&tunnel->notification, 0, sizeof tunnel->notification);
            hal_unlock(tunnel->lock);
        }
    }

    for (unsigned i = 0; i < SLOTS; i++)
    {
        Async work;
        hal_lock(tunnel->lock);
        work = tunnel->async[i];
        hal_unlock(tunnel->lock);
        if (!work.id)
        {
            continue;
        }
        if (!master || work.epoch != epoch || !samePeer(work.uid, work.node, work.lifetime) ||
            nodeChanged)
        {
            if (master && work.epoch == epoch)
            {
                (void)flow_channel_tunnel_failed(work.uid, work.id, epoch, COM_UNKNOWN_BOARD);
            }
            hal_lock(tunnel->lock);
            memset(&tunnel->async[i], 0, sizeof(Async));
            hal_unlock(tunnel->lock);
        }
    }

    for (unsigned i = 0; i < SLOTS; i++)
    {
        Slot work;
        hal_lock(tunnel->lock);
        /* A FREE snapshot is ignored; avoid copying its664 unused bytes. */
        if (tunnel->slots[i].state == FREE)
        {
            hal_unlock(tunnel->lock);
            continue;
        }
        work = tunnel->slots[i];
        hal_unlock(tunnel->lock);
        uint8_t valid = samePeer(work.uid, work.node, work.lifetime);
        if (work.state <= OUT_DONE)
        {
            if (work.state == OUT_ASYNC && master && work.epoch == epoch && valid)
            {
                hal_lock(tunnel->lock);
                unsigned a = 0;

                while (a < SLOTS && tunnel->async[a].id)
                {
                    a++;
                }
                if (a < SLOTS)
                {
                    tunnel->async[a] = (Async){.uid = work.uid,
                                               .node = work.node,
                                               .lifetime = work.lifetime,
                                               .id = work.id,
                                               .epoch = work.epoch};
                    memset(&tunnel->slots[i], 0, sizeof(Slot));
                }
                hal_unlock(tunnel->lock);
                continue;
            }
            if (!master || work.epoch != epoch || !valid || now >= work.deadline ||
                work.state == OUT_DONE)
            {
                if (work.state == OUT_WAIT)
                {
                    (void)can_bridge_cancel_request_tagged(work.node, TUNNEL_SERVICE, work.tid);
                }
                if (master && work.epoch == epoch)
                {
                    ErrorCode err = COM_INVALID_MESSAGE;
                    Envelope response;
                    if (valid && work.state == OUT_DONE && !work.failed &&
                        envelope(work.bytes, work.len, &response) && response.id == work.id)
                    {
                        err = flow_channel_on_tunnel_reply(work.uid, work.bytes, work.len, epoch);
                    }
                    if (err != ERR_OK)
                    {
                        ErrorCode selectedError;
                        if (valid)
                        {
                            if (work.error)
                            {
                                selectedError = work.error;
                            }
                            else
                            {
                                selectedError = IO_TIMEOUT;
                            }
                        }
                        else
                        {
                            selectedError = COM_UNKNOWN_BOARD;
                        }
                        (void)flow_channel_tunnel_failed(work.uid, work.id, epoch, selectedError);
                    }
                }
                releaseSlot(i);
            }
            continue;
        }
        if (!valid || now >= work.deadline || (work.epoch && work.epoch != epoch))
        {
            releaseSlot(i);
            continue;
        }
        if (work.state == IN_READY)
        {
            hal_lock(tunnel->lock);
            tunnel->slots[i].state = IN_PROCESS;
            hal_unlock(tunnel->lock);
            Envelope header = {0};
            ErrorCode err = ERR_OK;
            if (!work.len)
            {
                err = flow_channel_on_tunnel(work.node, NULL, 0);
                if (err == ERR_OK)
                {
                    hal_lock(tunnel->lock);
                    tunnel->cutoff = work.received;
                    memset(&tunnel->owner, 0, sizeof tunnel->owner);
                    tunnel->ownerEpoch = 0;

                    /* A new explicit reset may reverse the former controller /
                     * endpoint roles. Late replies cannot claim a controller. */
                    for (unsigned p = 0; p < PEERS; p++)
                    {
                        if (tunnel->peers[p].uid == work.uid)
                        {
                            Peer *old = &tunnel->peers[p];
                            if (old->control == RESET_WAIT || old->control == PING_WAIT ||
                                old->control == CLOSE_WAIT)
                            {
                                (void)can_bridge_cancel_request_tagged(
                                    old->node, TUNNEL_SERVICE, old->tid);
                            }
                            memset(old, 0, sizeof *old);
                        }
                    }
                    hal_unlock(tunnel->lock);
                    work.len = 0;
                    work.state = IN_ACK;
                }
            }
            else if (!envelope(work.bytes, work.len, &header))
            {
                err = COM_INVALID_MESSAGE;
            }
            else if (!header.id && header.body == sbb_Frame_ping_tag && !header.board)
            {
                err = flow_channel_tunnel_touch(work.node);
                if (err == ERR_OK)
                {
                    work.len = 0;
                    work.state = IN_ACK;
                }
            }
            else if (!header.id || header.body == sbb_Frame_samples_tag || master ||
                     knownEndpoint(work.uid))
            {
                if ((!master || !openedPeer(&work, epoch)) && knownEndpoint(work.uid))
                {
                    work.len = 0;
                    work.state = IN_ACK;
                }
                else if (!master || !openedPeer(&work, epoch))
                {
                    err = HAL_BUSY;
                }
                else if (header.id && header.body != sbb_Frame_samples_tag)
                {
                    reverseReply(&work, &header, epoch);
                }
                else
                {
                    work.epoch = epoch;
                    err = flow_channel_on_tunnel_notification(
                        work.uid, work.bytes, work.len, epoch, &work.ticket);
                    if (err == ERR_OK)
                    {
                        work.epoch = epoch;
                        work.state = IN_NOTIFY;
                    }
                }
            }
            else
            {
                work.id = header.id;
                hal_lock(tunnel->lock);
                uint64_t cutoff = tunnel->cutoff;
                hal_unlock(tunnel->lock);
                if (work.received < cutoff)
                {
                    err = COM_INVALID_MESSAGE;
                }
                else
                {
                    /* Replace an older same-ID permit. Flow still owns the
                     * operation/dedup cache, including asynchronous handlers. */
                    for (unsigned j = 0; j < SLOTS; j++)
                    {
                        if (j != i)
                        {
                            Slot old;
                            hal_lock(tunnel->lock);
                            old = tunnel->slots[j];
                            hal_unlock(tunnel->lock);
                            if (old.state == IN_WAIT && old.uid == work.uid && old.id == work.id)
                            {
                                releaseSlot(j);
                            }
                        }
                    }
                    uint8_t deferred = !boundedReply(header.body);
                    err = flow_channel_validate_tunnel(work.node, work.bytes, work.len);
                    if (err == ERR_OK && deferred)
                    {
                        err = respond(&work, NULL, 0);
                    }
                    if (err == ERR_OK)
                    {
                        err = flow_channel_on_tunnel(work.node, work.bytes, work.len);
                        if (err == ERR_OK)
                        {
                            work.epoch = flow_channel_epoch();
                            if (deferred)
                            {
                                work.state = FREE;
                            }
                            else
                            {
                                work.state = IN_WAIT;
                            }
                            CanManagementPeer identity = {.unique_id = work.uid,
                                                          .node = work.node,
                                                          .lifetime = work.lifetime};
                            hal_lock(tunnel->lock);
                            tunnel->owner = identity;
                            tunnel->ownerEpoch = work.epoch;
                            hal_unlock(tunnel->lock);
                            epoch = work.epoch;
                        }
                    }
                }
            }
            if (err == COM_QUEUE_FULL)
            {
                work.state = IN_READY;
                work.ticket = 0;
            }
            else if (err != ERR_OK)
            {
                work.id = header.id;
                reject(&work, err);
            }
            hal_lock(tunnel->lock);
            tunnel->slots[i] = work;
            hal_unlock(tunnel->lock);
        }
        else if (work.state == IN_NOTIFY)
        {
            FlowDelivery delivery;
            ErrorCode err = flow_channel_delivery_state(work.epoch, work.ticket, &delivery);
            if (err != ERR_OK)
            {
                releaseSlot(i);
                continue;
            }
            if (delivery == FLOW_DELIVERY_DELIVERED)
            {
                work.len = 0;
                work.state = IN_ACK;
            }
            else if (delivery == FLOW_DELIVERY_EVICTED)
            {
                flow_channel_release_delivery(work.epoch, work.ticket);
                work.ticket = 0;
                work.state = IN_READY;
            }
            hal_lock(tunnel->lock);
            tunnel->slots[i] = work;
            hal_unlock(tunnel->lock);
        }
        hal_lock(tunnel->lock);
        work = tunnel->slots[i];
        hal_unlock(tunnel->lock);
        if (work.state == IN_ACK && respond(&work, work.bytes, work.len) == ERR_OK)
        {
            releaseSlot(i);
        }
    }
    /* Control/session handshakes and queued requests. The same service/node
     * RPC slot serializes close, reset, user calls and keepalive. */
    static const uint8_t ping[] = {
        0xaa,
        0x03,
        0,
    }; /* Frame.Ping, request_id zero. */
    unsigned keepalives = 0;
    unsigned ordinary = 0;
    hal_lock(tunnel->lock);

    for (unsigned i = 0; i < PEERS; i++)
    {
        if (tunnel->peers[i].control == PING_WAIT)
        {
            keepalives++;
        }
    }

    for (unsigned s = 0; s < SLOTS; s++)
    {
        if (tunnel->slots[s].state == OUT_WAIT)
        {
            ordinary++;
        }
    }

    for (unsigned p = 0; p < PEERS; p++)
    {
        if (tunnel->peers[p].control == RESET_WAIT || tunnel->peers[p].control == CLOSE_WAIT)
        {
            ordinary++;
        }
    }
    unsigned firstPeer = tunnel->pingCursor;

    for (unsigned visit = 0; visit < PEERS; visit++)
    {
        unsigned i = (firstPeer + visit) % PEERS;
        Peer *p = &tunnel->peers[i];
        if (!p->uid)
        {
            continue;
        }
        uint8_t identityValid = samePeer(p->uid, p->node, p->lifetime);
        if (!identityValid)
        {
            (void)can_bridge_cancel_request_tagged(p->node, TUNNEL_SERVICE, p->tid);
            memset(p, 0, sizeof *p);
            continue;
        }
        if (p->control == PING_OK || p->control == PING_FAILED)
        {
            p->control = CONTROL_NONE;
            p->nextPing = now + 1000000;
        }
        if (p->control == CLOSE_DONE)
        {
            p->control = CONTROL_NONE;
            p->opened = 0;
            p->epoch = 0;
        }
        if (p->epoch && (!master || p->epoch != epoch))
        {
            if (p->control != CLOSE_WAIT)
            {
                (void)can_bridge_cancel_request_tagged(p->node, TUNNEL_SERVICE, p->tid);
                uint8_t tid;
                if (ordinary < 6 && request(p->node, NULL, 0, 100, &tid) == ERR_OK)
                {
                    p->tid = tid;
                    p->control = CLOSE_WAIT;
                    ordinary++;
                }
            }
            continue;
        }
        if (p->control == RESET_OK)
        {
            p->control = CONTROL_NONE;
            p->opened = 1;
            p->openedAt = now;
            p->nextPing = now + 1000000;
        }
        if (p->control == RESET_TIMEOUT)
        {
            p->control = CONTROL_NONE;
            p->opened = 0;
        }
        if (p->control == RESET_FAILED)
        {
            p->control = CONTROL_NONE;
            p->opened = 0;

            for (unsigned s = 0; s < SLOTS; s++)
            {
                if (tunnel->slots[s].state == OUT_QUEUED && tunnel->slots[s].uid == p->uid)
                {
                    tunnel->slots[s].state = OUT_DONE;
                    tunnel->slots[s].failed = 1;
                    tunnel->slots[s].error = p->error;
                }
            }
        }
        int first = -1;

        for (unsigned s = 0; s < SLOTS; s++)
        {
            if (tunnel->slots[s].state == OUT_QUEUED && tunnel->slots[s].uid == p->uid)
            {
                if (first < 0 || tunnel->slots[s].order < tunnel->slots[first].order)
                {
                    first = (int)s;
                }
            }
        }
        if (first >= 0)
        {
            Slot *s = &tunnel->slots[first];
            if (!p->opened)
            {
                if (p->control == CONTROL_NONE)
                {
                    uint8_t tid;
                    if (ordinary < 6 && request(p->node, NULL, 0, 100, &tid) == ERR_OK)
                    {
                        p->tid = tid;
                        p->epoch = epoch;
                        p->control = RESET_WAIT;
                        ordinary++;
                    }
                }
            }
            else
            {
                uint8_t tid;
                uint64_t deadline = hal_time_us() + RPC_US;
                if (ordinary < 6 &&
                    requestUntil(p->node, s->bytes, s->len, deadline, &tid) == ERR_OK)
                {
                    s->tid = tid;
                    s->state = OUT_WAIT;
                    s->deadline = deadline;
                    ordinary++;
                }
            }
        }
        else if (master && p->opened && p->control == CONTROL_NONE && now >= p->nextPing &&
                 keepalives < 2)
        {
            uint8_t tid;
            if (request(p->node, ping, sizeof ping, 50, &tid) == ERR_OK)
            {
                p->tid = tid;
                p->control = PING_WAIT;
                keepalives++;
                tunnel->pingCursor = (uint8_t)((i + 1) % PEERS);
            }
        }
    }
    hal_unlock(tunnel->lock);
}
