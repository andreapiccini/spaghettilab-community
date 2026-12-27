/** DEV-04: bounded duplicate-safe command transport policy (D35/D36).
 * All helpers marked locked require bridge.lock; no callback runs under it. */
#include <string.h>
#include "can_private.h"
#include "can_ids.h"
#include "decisions.h"
#include "hal_platform_services.h"
#include "error_codes.h"
#define COMMAND_PEERS 32u /* Topology permits at most 32 boards including local. */
#define COMMAND_TIDS 32u  /* Cyphal/CAN wire transfer-id width. */

typedef struct
{
    uint32_t sentMs[COMMAND_TIDS];
    uint32_t used;
    uint8_t node;
} CommandHistory;

uint64_t can_command_guard_us(void)
{
    /* A delayed first request may outlive its sender's timestamp by D36. Keep a
     * further millisecond past the strict Cyphal receive-session timeout. */
    return CAN_TRANSFER_ID_TIMEOUT_US + (uint64_t)(D36_REMOTE_COMMAND_TIMEOUT_MS + 1u) * 1000u;
}

static CommandHistory *history(uint8_t node)
{
    CommandHistory *peers = bridge.commandHistory;
    CommandHistory *free = NULL;
    uint32_t now = (uint32_t)(hal_time_us() / 1000u);
    uint32_t guard = (uint32_t)(can_command_guard_us() / 1000u);

    for (unsigned i = 0; i < COMMAND_PEERS; i++)
    {
        if (peers[i].node == node)
        {
            return &peers[i];
        }
        uint8_t recent = 0;

        for (unsigned tid = 0; tid < COMMAND_TIDS; tid++)
        {
            if ((peers[i].used & (1u << tid)) && (uint32_t)(now - peers[i].sentMs[tid]) < guard)
            {
                recent = 1;
                break;
            }
        }
        if (!recent && !free)
        {
            free = &peers[i];
        }
    }
    if (free)
    {
        memset(free, 0, sizeof *free);
        free->node = node;
    }
    return free;
}

ErrorCode can_command_tid_ready_locked(uint8_t node, uint8_t tid)
{
    if (hal_time_us() < bridge.commandReadyAfter)
    {
        return HAL_BUSY;
    }
    if (!bridge.commandHistory)
    {
        ErrorCode err =
            hal_big_alloc(COMMAND_PEERS * sizeof(CommandHistory), &bridge.commandHistory);
        if (err != ERR_OK)
        {
            return err;
        }
        memset(bridge.commandHistory, 0, COMMAND_PEERS * sizeof(CommandHistory));
    }
    CommandHistory *peer = history(node);
    if (!peer)
    {
        return CAN_QUEUE_FULL;
    }
    uint32_t now = (uint32_t)(hal_time_us() / 1000u);
    uint32_t guard = (uint32_t)(can_command_guard_us() / 1000u);
    if ((peer->used & (1u << tid)) && (uint32_t)(now - peer->sentMs[tid]) < guard)
    {
        return HAL_BUSY;
    }
    else
    {
        return ERR_OK;
    }
}

void can_command_tid_used_locked(uint8_t node, uint8_t tid)
{
    CommandHistory *peer = history(node);
    if (!peer)
    {
        return;
    }
    peer->used |= 1u << tid;
    peer->sentMs[tid] = (uint32_t)(hal_time_us() / 1000u);
}

ErrorCode can_bridge_retry_command(uint8_t node, uint8_t tid)
{
    if (!bridge.lock || node < 1 || node > 125 || tid > 31)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(bridge.lock);
    ErrorCode err = HAL_UNKNOWN_ID;

    for (unsigned i = 0; i < CAN_REQUESTS; i++)
    {
        CanPending *p = &bridge.pending[i];
        if (!p->used || p->node != node || p->service != CAN_DEVICE_COMMAND_SERVICE ||
            p->tid != tid)
        {
            continue;
        }
        if (!p->attempts || p->attempts >= D35_CAN_RETRIES || hal_time_us() >= p->deadline)
        {
            err = PRG_STATE_NOT_ALLOWED;
            break;
        }
        can_purge_request_locked(node, CAN_DEVICE_COMMAND_SERVICE);
        err = can_push_locked(CanardTransferKindRequest,
                              node,
                              p->service,
                              p->priority,
                              p->tid,
                              p->command,
                              8,
                              p->deadline);
        if (err == ERR_OK)
        {
            p->attempts++;
        }
        break;
    }
    hal_unlock(bridge.lock);
    return err;
}

unsigned can_response_permit_locked(uint8_t node, uint16_t service, uint8_t tid, uint8_t priority,
                                    uint8_t *created)
{
    *created = 0;
    unsigned free = CAN_REQUESTS;
    uint64_t now = hal_time_us();

    for (unsigned i = 0; i < CAN_REQUESTS; i++)
    {
        const CanResponse *r = &bridge.replies[i];
        if (r->used && now < r->deadline)
        {
            if (r->node == node && r->service == service && r->tid == tid)
            {
                return i;
            }
        }
        else if (free == CAN_REQUESTS)
        {
            free = i;
        }
    }
    if (free < CAN_REQUESTS)
    {
        uint32_t serial = ++bridge.replySerial;
        if (!serial)
        {
            serial = ++bridge.replySerial;
        }
        bridge.replies[free] = (CanResponse){.deadline = now + 1000000,
                                             .receivedAt = now,
                                             .serial = serial,
                                             .service = service,
                                             .node = node,
                                             .tid = tid,
                                             .priority = priority,
                                             .used = 1};
        *created = 1;
    }
    return free;
}

uint8_t can_bridge_commands_ready(void)
{
    if (!bridge.lock)
    {
        return 0;
    }
    hal_lock(bridge.lock);
    uint8_t ready = hal_time_us() >= bridge.commandReadyAfter;
    hal_unlock(bridge.lock);
    return ready;
}

uint64_t can_bridge_response_received_at(uint8_t node, uint16_t service, uint8_t tid,
                                         uint32_t token)
{
    if (!bridge.lock || !token)
    {
        return 0;
    }
    uint64_t received = 0;
    hal_lock(bridge.lock);

    for (unsigned i = 0; i < CAN_REQUESTS; i++)
    {
        const CanResponse *r = &bridge.replies[i];
        if (r->used && r->node == node && r->service == service && r->tid == tid &&
            r->serial == token)
        {
            received = r->receivedAt;
            break;
        }
    }
    hal_unlock(bridge.lock);
    return received;
}
