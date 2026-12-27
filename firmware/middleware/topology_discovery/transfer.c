/** TOP-02: explicit bounded transfer into the existing inactive topology plan.
 * Comm owns the transaction; only COMMIT enters the Runtime/flash lifecycle. */
#include <string.h>
#include "topology_apply.h"
#include "topology_discovery.h"
#include "flow_channel.h"
#include "hal_platform_services.h"
#include "crc32.h"
#include "error_codes.h"
#include "pb_encode.h"
#define RX sbb_TopologyTransfer_State_RECEIVING
#define APPLYING sbb_TopologyTransfer_State_APPLYING
#define COMMITTED sbb_TopologyTransfer_State_COMMITTED
#define FAILED sbb_TopologyTransfer_State_FAILED
#define ABORTED sbb_TopologyTransfer_State_ABORTED
#define OPEN sbb_TopologyTransfer_Action_OPEN
#define DATA sbb_TopologyTransfer_Action_DATA
#define COMMIT sbb_TopologyTransfer_Action_COMMIT
#define ABORT sbb_TopologyTransfer_Action_ABORT
#define STATUS sbb_TopologyTransfer_Action_STATUS
#define MAX_ITEMS 1024u
_Static_assert(sizeof(sbb_Frame) <= 4752, "do not grow the repeated Frame allocation");

static struct
{
    TopologyPlan *plan;
    uint32_t id;
    uint32_t epoch;
    uint32_t version;
    uint32_t boards;
    uint32_t devices;
    uint32_t shared;
    uint32_t items;
    uint32_t next;
    uint32_t checksum;
    uint64_t deadline;
    sbb_TopologyTransfer_State state;
    ErrorCode error;
    uint8_t last[256];
    uint16_t lastSize;
    uint8_t pending;
    uint8_t commitWaiting;
    FlowChannel channel;
    FlowChannel commitChannel;
    uint32_t request;
    uint32_t replyEpoch;
    uint32_t commitRequest;
    uint32_t commitEpoch;
    sbb_TopologyTransfer reply;
} transfer;

/* Retry state retains the compact reply; borrow the shared Frame to encode. */
static void expire(void)
{
    if (transfer.state == RX &&
        (transfer.epoch != flow_channel_epoch() || hal_time_us() >= transfer.deadline))
    {
        topology_apply_discard();
        transfer.state = ABORTED;
        transfer.error = PRG_STATE_NOT_ALLOWED;
    }
    if (transfer.pending && transfer.replyEpoch != flow_channel_epoch())
    {
        transfer.pending = 0;
    }
    if (transfer.commitWaiting && transfer.commitEpoch != flow_channel_epoch())
    {
        transfer.commitWaiting = 0;
    }
}

static sbb_TopologyTransfer snapshot(uint32_t transaction, ErrorCode error)
{
    sbb_TopologyTransfer reply = {0};
    reply.action = STATUS;
    reply.transaction = transaction;
    reply.state = transfer.state;
    reply.next_index = transfer.next;
    reply.checksum = transfer.checksum;
    reply.version = transfer.version;
    reply.error = error;
    if (transaction != transfer.id)
    {
        reply.state = FAILED;
    }
    return reply;
}

static ErrorCode sendReply(FlowChannel channel, uint32_t request, uint32_t epoch,
                           const sbb_TopologyTransfer *reply)
{
    sbb_Frame *response = flow_channel_frame_acquire();
    response->request_id = request;
    response->which_body = sbb_Frame_topology_transfer_tag;
    response->body.topology_transfer = *reply;
    return flow_channel_send_acquired(channel, PRIORITY_REPLY, epoch, 0);
}

void topology_transfer_round(void)
{
    expire();
    if (transfer.state == APPLYING)
    {
        ErrorCode err = topology_discovery_apply_result();
        if (err != HAL_BUSY)
        {
            transfer.error = err;
            if (err == ERR_OK)
            {
                transfer.state = COMMITTED;
            }
            else
            {
                transfer.state = FAILED;
            }
        }
    }
    if (transfer.pending &&
        sendReply(transfer.channel, transfer.request, transfer.replyEpoch, &transfer.reply) ==
            ERR_OK)
    {
        transfer.pending = 0;
    }
    if (!transfer.pending && transfer.commitWaiting && transfer.state != APPLYING)
    {
        sbb_TopologyTransfer reply = snapshot(transfer.id, transfer.error);
        if (sendReply(
                transfer.commitChannel, transfer.commitRequest, transfer.commitEpoch, &reply) ==
            ERR_OK)
        {
            transfer.commitWaiting = 0;
        }
    }
}

static uint8_t sameOpen(const sbb_TopologyTransfer *r)
{
    return r->version == transfer.version && r->board_count == transfer.boards &&
           r->device_count == transfer.devices && r->shared_count == transfer.shared &&
           r->item_count == transfer.items;
}

static ErrorCode open(const sbb_TopologyTransfer *r)
{
    if (r->index || r->checksum || r->which_item || r->board_count > 32 || r->device_count > 32 ||
        r->shared_count > 192 || r->item_count > MAX_ITEMS ||
        r->item_count < r->board_count + r->device_count + r->shared_count)
    {
        return SYS_INVALID_VALUE;
    }
    if (transfer.id == r->transaction && transfer.epoch == flow_channel_epoch())
    {
        if (!sameOpen(r))
        {
            return SYS_INVALID_VALUE;
        }
        if (transfer.state == ABORTED || transfer.state == FAILED)
        {
            return PRG_STATE_NOT_ALLOWED;
        }
        else
        {
            return ERR_OK;
        }
    }
    if (transfer.state == RX || transfer.state == APPLYING || transfer.commitWaiting)
    {
        return HAL_BUSY;
    }
    TopologyPlan *plan;
    ErrorCode err = topology_apply_stage(&plan);
    if (err != ERR_OK)
    {
        return err;
    }
    transfer.plan = plan;
    transfer.id = r->transaction;
    transfer.epoch = flow_channel_epoch();
    transfer.version = r->version;
    transfer.boards = r->board_count;
    transfer.devices = r->device_count;
    transfer.shared = r->shared_count;
    transfer.items = r->item_count;
    transfer.next = transfer.checksum = transfer.lastSize = 0;
    transfer.error = ERR_OK;
    transfer.state = RX;
    transfer.deadline = hal_time_us() + 10000000;
    topology_plan_begin(plan, r->version);
    return ERR_OK;
}

static ErrorCode append(const sbb_TopologyTransfer *r)
{
    TopologyPlan *p = transfer.plan;
    uint8_t boardsDone = p->board_count == transfer.boards;
    uint8_t devicesDone = p->device_count == transfer.devices;
    switch (r->which_item)
    {
        case sbb_TopologyTransfer_board_tag:
            if (boardsDone || p->device_count || p->shared_count)
            {
                return SYS_INVALID_VALUE;
            }
            return topology_plan_board(p, &r->item.board);
        case sbb_TopologyTransfer_device_tag:
            if (!boardsDone || devicesDone || p->shared_count || !r->item.device.has_device)
            {
                return SYS_INVALID_VALUE;
            }
            return topology_plan_device_range(
                p, &r->item.device.device, r->item.device.first_topic, r->item.device.topic_count);
        case sbb_TopologyTransfer_shared_tag:
            if (!boardsDone || !devicesDone || p->shared_count >= transfer.shared)
            {
                return SYS_INVALID_VALUE;
            }
            return topology_plan_shared(p, &r->item.shared);
        case sbb_TopologyTransfer_subscribers_tag:
            if (!boardsDone || !devicesDone || !r->item.subscribers.boards_count ||
                r->item.subscribers.boards_count > 8)
            {
                return SYS_INVALID_VALUE;
            }
            return topology_plan_subscribers(p,
                                             r->item.subscribers.network,
                                             r->item.subscribers.boards,
                                             (uint8_t)r->item.subscribers.boards_count);
        default:
            return SYS_INVALID_VALUE;
    }
}

static ErrorCode data(const sbb_TopologyTransfer *r)
{
    if (r->version || r->board_count || r->device_count || r->shared_count || r->item_count ||
        r->checksum)
    {
        return SYS_INVALID_VALUE;
    }
    if (transfer.state != RX)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    uint8_t bytes[256];
    pb_ostream_t stream = pb_ostream_from_buffer(bytes, sizeof bytes);
    if (!pb_encode(&stream, sbb_TopologyTransfer_fields, r))
    {
        return COM_INVALID_MESSAGE;
    }
    if (transfer.next && r->index == transfer.next - 1)
    {
        if (stream.bytes_written != transfer.lastSize ||
            memcmp(bytes, transfer.last, transfer.lastSize))
        {
            return PRG_STATE_NOT_ALLOWED;
        }
        transfer.deadline = hal_time_us() + 10000000;
        return ERR_OK;
    }
    if (r->index != transfer.next)
    {
        return COM_MISSING_CHUNK;
    }
    if (transfer.next >= transfer.items)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = append(r);
    if (err != ERR_OK)
    {
        return err;
    }
    uint8_t length[2] = {
        (uint8_t)stream.bytes_written,
        (uint8_t)(stream.bytes_written >> 8),
    };
    transfer.checksum = crc32_update(transfer.checksum, length, 2);
    transfer.checksum = crc32_update(transfer.checksum, bytes, (uint32_t)stream.bytes_written);
    memcpy(transfer.last, bytes, stream.bytes_written);
    transfer.lastSize = (uint16_t)stream.bytes_written;
    transfer.next++;
    transfer.deadline = hal_time_us() + 10000000;
    return ERR_OK;
}

static ErrorCode control(const sbb_TopologyTransfer *r, uint8_t *deferred)
{
    if (r->action == OPEN)
    {
        return open(r);
    }
    if (r->transaction != transfer.id || transfer.epoch != flow_channel_epoch())
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (r->action == DATA)
    {
        return data(r);
    }
    if (r->index || r->version || r->board_count || r->device_count || r->shared_count ||
        r->item_count || r->which_item)
    {
        return SYS_INVALID_VALUE;
    }
    if (r->action == STATUS)
    {
        if (r->checksum)
        {
            return SYS_INVALID_VALUE;
        }
        else
        {
            return transfer.error;
        }
    }
    if (r->action == ABORT)
    {
        if (r->checksum)
        {
            return SYS_INVALID_VALUE;
        }
        if (transfer.state == APPLYING)
        {
            return PRG_STATE_NOT_ALLOWED;
        }
        if (transfer.state == RX)
        {
            topology_apply_discard();
            transfer.state = ABORTED;
            transfer.error = ERR_OK;
        }
        return ERR_OK;
    }
    if (r->action != COMMIT)
    {
        return SYS_INVALID_VALUE;
    }
    if (transfer.state != RX)
    {
        if (r->checksum != transfer.checksum)
        {
            return PRG_INTEGRITY;
        }
        if (transfer.state == COMMITTED)
        {
            return ERR_OK;
        }
        else
        {
            if (transfer.state == APPLYING)
            {
                return HAL_BUSY;
            }
            else
            {
                return PRG_STATE_NOT_ALLOWED;
            }
        }
    }
    if (transfer.next != transfer.items || transfer.plan->board_count != transfer.boards ||
        transfer.plan->device_count != transfer.devices ||
        transfer.plan->shared_count != transfer.shared)
    {
        return COM_MISSING_CHUNK;
    }
    if (r->checksum != transfer.checksum)
    {
        return PRG_INTEGRITY;
    }
    ErrorCode err = topology_apply_submit();
    if (err != ERR_OK)
    {
        transfer.error = err;
        transfer.state = FAILED;
        topology_apply_discard();
        return err;
    }
    transfer.state = APPLYING;
    *deferred = 1;
    return ERR_OK;
}

static void receive(FlowChannel channel, const sbb_Frame *frame)
{
    topology_transfer_round();
    if (transfer.pending)
    {
        (void)flow_channel_reply_result(channel, frame->request_id, HAL_BUSY, transfer.next);
        return;
    }
    const sbb_TopologyTransfer *r = &frame->body.topology_transfer;
    uint8_t deferred = 0;
    ErrorCode err;
    if (!r->transaction || r->action < OPEN || r->action > STATUS || r->state || r->next_index ||
        r->error)
    {
        err = SYS_INVALID_VALUE;
    }
    else
    {
        err = control(r, &deferred);
    }
    if (deferred)
    {
        transfer.commitWaiting = 1;
        transfer.commitChannel = channel;
        transfer.commitRequest = frame->request_id;
        transfer.commitEpoch = flow_channel_epoch();
    }
    else
    {
        transfer.reply = snapshot(r->transaction, err);
        transfer.pending = 1;
        transfer.channel = channel;
        transfer.request = frame->request_id;
        transfer.replyEpoch = flow_channel_epoch();
    }
    topology_transfer_round();
}

ErrorCode topology_transfer_init(void)
{
    memset(&transfer, 0, sizeof transfer);
    return flow_channel_register(sbb_Frame_topology_transfer_tag, receive);
}
