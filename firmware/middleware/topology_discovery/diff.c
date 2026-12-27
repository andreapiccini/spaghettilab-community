/** TOP-03: committed topology vs confirmed inventory, frozen complete reports.
 * Classification and notification live in Comm. Registry state changes are
 * admitted through its mailbox and performed by Runtime. */
#include <string.h>
#include "topology_apply.h"
#include "topology_discovery.h"
#include "device_registry.h"
#include "flow_channel.h"
#include "hal_platform_services.h"
#include "error_codes.h"

static struct
{
    TopologyDifference live;
    TopologyDifference frozen;
    TopologyDifference requested;
    uint32_t serial;
    uint32_t snapshot;
    uint32_t epoch;
    uint32_t offset;
    uint32_t next;
    uint32_t reported;
    uint8_t active;
    uint8_t valid;
    uint8_t pageReady;
    uint8_t requestPending;
    FlowChannel requestChannel;
    uint32_t request_id;
    uint32_t requestSnapshot;
    uint32_t requestOffset;
    uint32_t requestEpoch;
} comparison;

static void sort(uint64_t *uids, unsigned count)
{
    for (unsigned i = 1; i < count; i++)
    {
        uint64_t id = uids[i];
        unsigned j = i;

        while (j && uids[j - 1] > id)
        {
            uids[j] = uids[j - 1];
            j--;
        }
        uids[j] = id;
    }
}

ErrorCode topology_discovery_compare(TopologyDifference *out)
{
    if (!out)
    {
        return SYS_INVALID_VALUE;
    }
    TopologyExpected expected;
    ErrorCode err = topology_discovery_expected(&expected);
    if (err != ERR_OK)
    {
        return err;
    }
    RemoteBoard boards[32];
    uint8_t count;
    uint32_t roster;
    err = topology_discovery_snapshot(boards, 32, &count, &roster);
    if (err != ERR_OK)
    {
        return err;
    }
    memset(out, 0, sizeof *out);
    out->valid = expected.valid;
    out->version = expected.version;
    out->expected_generation = expected.generation;
    out->roster_generation = roster;
    out->versions_verified = 1;
    if (!expected.valid)
    {
        return ERR_OK;
    }
    uint8_t localIsa = boards[0].isa_major;
    uint8_t localFirmware = boards[0].firmware_major;

    for (unsigned i = 0; i < expected.count; i++)
    {
        const RemoteBoard *found = NULL;

        for (unsigned b = 0; b < count; b++)
        {
            if (boards[b].unique_id == expected.boards[i] &&
                (boards[b].state == REMOTE_BOARD_PRESENT || boards[b].state == REMOTE_BOARD_SILENT))
            {
                found = &boards[b];
                break;
            }
        }
        if (!found)
        {
            out->missing[out->missing_count++] = expected.boards[i];
            out->versions_verified = 0;
        }
        else
        {
            uint32_t full = 0;
            uint8_t valid = 0;
            uint8_t proven =
                topology_discovery_version_proof(found->unique_id, &full, &valid) == ERR_OK;
            if (!proven)
            {
                out->versions_verified = 0;
            }
            if (found->isa_major != localIsa || found->firmware_major != localFirmware || !proven ||
                !valid || full != expected.version)
            {
                out->incompatible[out->incompatible_count++] = expected.boards[i];
            }
        }
    }

    for (unsigned b = 0; b < count; b++)
    {
        if (!boards[b].unique_id ||
            (boards[b].state != REMOTE_BOARD_PRESENT && boards[b].state != REMOTE_BOARD_SILENT))
        {
            continue;
        }
        uint8_t found = 0;

        for (unsigned i = 0; i < expected.count; i++)
        {
            if (expected.boards[i] == boards[b].unique_id)
            {
                found = 1;
                break;
            }
        }
        if (!found)
        {
            out->extra[out->extra_count++] = boards[b].unique_id;
        }
    }
    sort(out->missing, out->missing_count);
    sort(out->incompatible, out->incompatible_count);
    sort(out->extra, out->extra_count);
    return ERR_OK;
}

static uint8_t same(const TopologyDifference *a, const TopologyDifference *b)
{
    return a->valid == b->valid && a->version == b->version &&
           a->expected_generation == b->expected_generation &&
           a->missing_count == b->missing_count && a->incompatible_count == b->incompatible_count &&
           a->extra_count == b->extra_count && a->versions_verified == b->versions_verified &&
           !memcmp(a->missing, b->missing, a->missing_count * sizeof *a->missing) &&
           !memcmp(
               a->incompatible, b->incompatible, a->incompatible_count * sizeof *a->incompatible) &&
           !memcmp(a->extra, b->extra, a->extra_count * sizeof *a->extra);
}

static uint32_t total(const TopologyDifference *d)
{
    return (uint32_t)d->missing_count + d->incompatible_count + d->extra_count;
}

static void fillPage(sbb_Frame *frame, const TopologyDifference *d, uint32_t snapshot,
                     uint32_t offset, uint32_t *next)
{
    memset(frame, 0, sizeof *frame);
    frame->which_body = sbb_Frame_topology_diff_tag;
    sbb_TopologyDiff *out = &frame->body.topology_diff;
    out->snapshot = snapshot;
    out->version = d->version;
    out->generation = d->generation;
    out->offset = offset;
    out->total = total(d);
    out->next_offset = offset;
    out->missing_total = d->missing_count;
    out->incompatible_total = d->incompatible_count;
    out->extra_total = d->extra_count;
    out->versions_verified = d->versions_verified;

    for (unsigned i = offset; i < out->total; i++)
    {
        if (i < d->missing_count)
        {
            if (out->missing_count == 8)
            {
                break;
            }
            out->missing[out->missing_count++] = d->missing[i];
        }
        else if (i < (unsigned)d->missing_count + d->incompatible_count)
        {
            if (out->incompatible_count == 8)
            {
                break;
            }
            out->incompatible[out->incompatible_count++] = d->incompatible[i - d->missing_count];
        }
        else
        {
            if (out->extra_count == 8)
            {
                break;
            }
            out->extra[out->extra_count++] = d->extra[i - d->missing_count - d->incompatible_count];
        }
        out->next_offset = i + 1;
    }
    out->last = out->next_offset == out->total;
    *next = out->next_offset;
}

static void receive(FlowChannel channel, const sbb_Frame *frame)
{
    (void)topology_diff_comm_round();
    const sbb_TopologyDiff *r = &frame->body.topology_diff;
    ErrorCode err = ERR_OK;
    if (comparison.requestPending)
    {
        err = HAL_BUSY;
    }
    else if (r->missing_count || r->incompatible_count || r->extra_count || r->version ||
             r->generation || r->total || r->next_offset || r->last || r->missing_total ||
             r->incompatible_total || r->extra_total || r->versions_verified ||
             (!r->snapshot && r->offset))
    {
        err = SYS_INVALID_VALUE;
    }
    else if (!r->snapshot)
    {
        err = topology_discovery_compare(&comparison.requested);
        if (err == ERR_OK)
        {
            comparison.requested.generation = comparison.live.generation;
            comparison.requestSnapshot = ++comparison.serial;
            if (!comparison.requestSnapshot)
            {
                comparison.requestSnapshot = ++comparison.serial;
            }
        }
    }
    else if (r->snapshot != comparison.requestSnapshot ||
             comparison.requestEpoch != flow_channel_epoch())
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    if (err == ERR_OK && r->offset > total(&comparison.requested))
    {
        err = SYS_INVALID_VALUE;
    }
    if (err != ERR_OK)
    {
        (void)flow_channel_reply_result(channel, frame->request_id, err, 0);
        return;
    }
    comparison.requestOffset = r->offset;
    comparison.request_id = frame->request_id;
    comparison.requestChannel = channel;
    comparison.requestEpoch = flow_channel_epoch();
    comparison.requestPending = 1;
}

ErrorCode topology_diff_init(void)
{
    memset(&comparison, 0, sizeof comparison);
    comparison.epoch = flow_channel_epoch();
    return flow_channel_register(sbb_Frame_topology_diff_tag, receive);
}

ErrorCode topology_diff_comm_round(void)
{
    TopologyDifference current;
    ErrorCode err = topology_discovery_compare(&current);
    if (err == HAL_BUSY)
    {
        return ERR_OK;
    }
    if (err != ERR_OK)
    {
        return err;
    }
    if (!comparison.valid || !same(&current, &comparison.live))
    {
        current.generation = comparison.live.generation + 1;
        if (!current.generation)
        {
            current.generation = 1;
        }
        comparison.live = current;
        comparison.valid = 1;
        TopologyExpected expected;
        if (current.valid && topology_discovery_expected(&expected) == ERR_OK)
        {
            for (unsigned i = 0; i < expected.count; i++)
            {
                uint8_t reachable = 1;

                for (unsigned m = 0; m < current.missing_count; m++)
                {
                    if (current.missing[m] == expected.boards[i])
                    {
                        reachable = 0;
                    }
                }

                for (unsigned m = 0; m < current.incompatible_count; m++)
                {
                    if (current.incompatible[m] == expected.boards[i])
                    {
                        reachable = 0;
                    }
                }
                (void)device_registry_set_board_reachable(expected.boards[i], reachable);
            }
        }
    }
    uint32_t epoch = flow_channel_epoch();
    if (epoch != comparison.epoch)
    {
        comparison.epoch = epoch;
        comparison.active = comparison.pageReady = 0;
        comparison.reported = 0;
        comparison.requestSnapshot = comparison.requestPending = 0;
    }
    if (comparison.requestPending)
    {
        sbb_Frame *reply;
        ErrorCode borrowed = discovery_flow_scratch(&reply);
        if (borrowed == ERR_OK)
        {
            uint32_t next;
            fillPage(reply,
                     &comparison.requested,
                     comparison.requestSnapshot,
                     comparison.requestOffset,
                     &next);
            reply->request_id = comparison.request_id;
            if (flow_channel_send_acquired(
                    comparison.requestChannel, PRIORITY_REPLY, comparison.requestEpoch, 0) ==
                ERR_OK)
            {
                comparison.requestPending = 0;
            }
        }
    }
    uint8_t linked = 0;
    flow_channel_linked(&linked);
    if (!linked || !comparison.live.valid)
    {
        return ERR_OK;
    }
    if (!comparison.active)
    {
        if (comparison.reported == comparison.live.generation)
        {
            return ERR_OK;
        }
        comparison.frozen = comparison.live;
        comparison.snapshot = ++comparison.serial;
        if (!comparison.snapshot)
        {
            comparison.snapshot = ++comparison.serial;
        }
        comparison.offset = comparison.next = 0;
        comparison.active = 1;
        comparison.pageReady = 0;
    }
    if (comparison.pageReady)
    {
        uint8_t pending;
        uint8_t delivered;
        err = flow_channel_diff_state(
            epoch, comparison.snapshot, (uint8_t)comparison.offset, &pending, &delivered);
        if (err != ERR_OK)
        {
            return err;
        }
        if (delivered)
        {
            if (comparison.next == total(&comparison.frozen))
            {
                comparison.reported = comparison.frozen.generation;
                comparison.active = comparison.pageReady = 0;
                return ERR_OK;
            }
            comparison.offset = comparison.next;
            comparison.pageReady = 0;
        }
        else if (pending)
        {
            return ERR_OK;
        }
    }
    sbb_Frame *frame;
    err = discovery_flow_scratch(&frame);
    if (err != ERR_OK)
    {
        return err;
    }
    fillPage(frame, &comparison.frozen, comparison.snapshot, comparison.offset, &comparison.next);
    comparison.pageReady = 1;
    return flow_channel_send_acquired(CHANNEL_USB, PRIORITY_STATUS, epoch, 0);
}
