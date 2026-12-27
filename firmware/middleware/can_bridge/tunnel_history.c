/** CAN-04: quarantine the 5-bit wire ID across timeout/cancellation/session reset.
 * uint16 millisecond stamps are sufficient for the 3001 ms guard. After long
 * silence, modular wrap may conservatively delay admission, never reuse early. */
#include <string.h>
#include "can_private.h"
#include "error_codes.h"
#include "hal_platform_services.h"
#define HISTORY_PEERS 32u
#define TUNNEL_GUARD_MS 3001u

typedef struct
{
    uint32_t used;
    uint16_t at[32];
    uint8_t node;
} History;

uint64_t can_tunnel_guard_us(void)
{
    return (uint64_t)TUNNEL_GUARD_MS * 1000u;
}

static History *history(uint8_t node)
{
    History *peers = bridge.tunnelHistory;
    History *free = NULL;
    uint16_t now = (uint16_t)(hal_time_us() / 1000u);

    for (unsigned i = 0; i < HISTORY_PEERS; i++)
    {
        if (peers[i].node == node)
        {
            return &peers[i];
        }
        uint8_t recent = 0;

        for (unsigned t = 0; t < 32; t++)
        {
            if ((peers[i].used & (1u << t)) && (uint16_t)(now - peers[i].at[t]) < TUNNEL_GUARD_MS)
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

ErrorCode can_tunnel_tid_ready_locked(uint8_t node, uint8_t tid)
{
    if (hal_time_us() < bridge.tunnelReadyAfter)
    {
        return HAL_BUSY;
    }
    if (!bridge.tunnelHistory)
    {
        ErrorCode err = hal_big_alloc(HISTORY_PEERS * sizeof(History), &bridge.tunnelHistory);
        if (err != ERR_OK)
        {
            return err;
        }
        memset(bridge.tunnelHistory, 0, HISTORY_PEERS * sizeof(History));
    }
    History *peer = history(node);
    if (!peer)
    {
        return CAN_QUEUE_FULL;
    }
    uint16_t now = (uint16_t)(hal_time_us() / 1000u);
    if ((peer->used & (1u << tid)) && (uint16_t)(now - peer->at[tid]) < TUNNEL_GUARD_MS)
    {
        return HAL_BUSY;
    }
    else
    {
        return ERR_OK;
    }
}

void can_tunnel_tid_used_locked(uint8_t node, uint8_t tid)
{
    History *peer = history(node);
    if (peer)
    {
        peer->used |= 1u << tid;
        peer->at[tid] = (uint16_t)(hal_time_us() / 1000u);
    }
}

uint8_t can_bridge_tunnels_ready(void)
{
    if (!bridge.lock)
    {
        return 0;
    }
    hal_lock(bridge.lock);
    uint8_t ready = hal_time_us() >= bridge.tunnelReadyAfter;
    hal_unlock(bridge.lock);
    return ready;
}
