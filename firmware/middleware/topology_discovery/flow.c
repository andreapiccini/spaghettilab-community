/** TOP-01: frozen paged roster, owned by Comm, each complete packet <=600 B. */
#include <string.h>
#include "discovery_private.h"
#include "topology_apply.h"
#include "message_codec.h"
#include "hal_platform_services.h"
#include "error_codes.h"

static struct
{
    RemoteBoard *boards;
    uint32_t request_id;
    uint32_t offset;
    uint32_t count;
    ErrorCode error;
    uint32_t epoch;
    uint32_t snapshot;
    uint32_t serial;
    uint32_t generation;
    uint8_t total;
    uint8_t pending;
    FlowChannel channel;
} listing;

static void session(void)
{
    uint32_t epoch = flow_channel_epoch();
    if (epoch != listing.epoch)
    {
        listing.epoch = epoch;
        listing.snapshot = 0;
        listing.pending = 0;
    }
}

static uint8_t fits(const sbb_Frame *frame)
{
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t size;
    uint16_t framed;
    int resultMatches;
    if (listing.channel == CHANNEL_USB)
    {
        resultMatches = (message_codec_encode(frame, raw, sizeof raw, &size) == ERR_OK) != 0;
    }
    else
    {
        resultMatches =
            (message_codec_encode(frame, raw, FLOW_RADIO_RAW_MAX, &size) == ERR_OK) != 0;
    }
    if (resultMatches)
    {
        resultMatches = (message_codec_frame(raw, size, wire, sizeof wire, &framed) == ERR_OK) != 0;
    }
    return resultMatches;
}

static ErrorCode freeze(const sbb_Boards *request)
{
    if (request->count > 8 || (!request->snapshot && request->offset))
    {
        return SYS_INVALID_VALUE;
    }
    if (!request->snapshot)
    {
        ErrorCode err = topology_discovery_snapshot(
            listing.boards, TOPOLOGY_MAX_BOARDS, &listing.total, &listing.generation);
        if (err != ERR_OK)
        {
            return err;
        }
        if (++listing.serial == 0)
        {
            ++listing.serial;
        }
        listing.snapshot = listing.serial;
    }
    else if (request->snapshot != listing.snapshot)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (request->offset > listing.total)
    {
        return SYS_INVALID_VALUE;
    }
    else
    {
        return ERR_OK;
    }
}

/* Retry reconstruction uses only the frozen roster and compact request. The
 * full Frame belongs to the shared encoder, not to this long-lived listing. */
static ErrorCode page(sbb_Frame *frame)
{
    frame->which_body = sbb_Frame_board_list_tag;
    sbb_BoardList *out = &frame->body.board_list;
    out->snapshot = listing.snapshot;
    out->offset = listing.offset;
    out->total = listing.total;
    out->next_offset = listing.offset;
    out->last = listing.offset == listing.total;
    out->generation = listing.generation;
    unsigned count;
    if (listing.count)
    {
        count = listing.count;
    }
    else
    {
        count = 4;
    }

    for (unsigned index = listing.offset; index < listing.total && out->boards_count < count;
         index++)
    {
        const RemoteBoard *board = &listing.boards[index];
        sbb_BoardInfo *info = &out->boards[out->boards_count];
        memset(info, 0, sizeof *info);
        info->unique_id = board->unique_id;
        info->node = board->node;
        info->state = board->state;
        info->isa_major = board->isa_major;
        info->isa_minor = board->isa_minor;
        info->api_level = board->api_level;
        info->quota_ma = board->quota_ma;
        info->topology_version = board->topology_version;
        info->last_seen_us = board->last_seen_us;
        info->source_index = board->source_index;
        memcpy(info->name, board->name, sizeof info->name);
        memcpy(info->firmware, board->firmware, sizeof info->firmware);
        out->boards_count++;
        out->next_offset = index + 1;
        out->last = out->next_offset == listing.total;
        if (!fits(frame))
        {
            out->boards_count--;
            out->next_offset = index;
            out->last = 0;
            if (!out->boards_count)
            {
                return COM_INVALID_MESSAGE;
            }
            break;
        }
    }
    return ERR_OK;
}

static void receive(FlowChannel channel, const sbb_Frame *request)
{
    session();
    if (listing.pending)
    {
        (void)flow_channel_reply_result(channel, request->request_id, HAL_BUSY, 0);
        return;
    }
    listing.request_id = request->request_id;
    listing.channel = channel;
    listing.pending = 1;
    listing.offset = request->body.boards.offset;
    listing.count = request->body.boards.count;
    listing.error = freeze(&request->body.boards);
    (void)topology_discovery_comm_round();
}

ErrorCode discovery_flow_init(void)
{
    memset(&listing, 0, sizeof listing);
    listing.epoch = flow_channel_epoch();
    ErrorCode err =
        hal_big_alloc(sizeof *listing.boards * TOPOLOGY_MAX_BOARDS, (void **)&listing.boards);
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_boards_tag, receive);
    }
    return err;
}

ErrorCode topology_discovery_comm_round(void)
{
    ErrorCode apply = topology_apply_comm_round();
    (void)topology_diff_comm_round();
    if (!listing.boards)
    {
        return apply;
    }
    session();
    if (listing.pending)
    {
        sbb_Frame *frame = flow_channel_frame_acquire();
        frame->request_id = listing.request_id;
        ErrorCode error = listing.error;
        if (error == ERR_OK)
        {
            error = page(frame);
        }
        if (error != ERR_OK)
        {
            frame->which_body = sbb_Frame_result_tag;
            frame->body.result = (sbb_Result){.ok = 0, .error = error};
        }
        ErrorCode err =
            flow_channel_send_acquired(listing.channel, PRIORITY_REPLY, listing.epoch, 0);
        if (err == ERR_OK)
        {
            listing.pending = 0;
        }
        else
        {
            return err;
        }
    }
    return ERR_OK;
}

ErrorCode discovery_flow_scratch(sbb_Frame **frame)
{
    if (!frame || !listing.boards)
    {
        return SYS_INVALID_VALUE;
    }
    if (listing.pending)
    {
        return HAL_BUSY;
    }
    *frame = flow_channel_frame_acquire();
    if (*frame)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_INVALID_PARAM;
    }
}
