/** CAN-04: UID routing for management, below topology discovery. */
#include <string.h>
#include "can_private.h"
#include "error_codes.h"
#include "hal_platform_services.h"
#define MANAGEMENT_PEERS 31u
#define MANAGEMENT_LEASE_US 3000000u

typedef struct
{
    uint64_t uid;
    uint64_t last_seen;
    uint64_t confirmedAt;
    uint32_t lifetime;
    uint8_t node;
} ManagementRoute;

void can_management_init(void)
{
    bridge.managementRoutes = NULL;
    bridge.managementSerial = 0;
}

static uint8_t fresh(const ManagementRoute *route, uint64_t now)
{
    return route->uid && route->node != bridge.node && now >= route->last_seen &&
           now - route->last_seen < MANAGEMENT_LEASE_US;
}

ErrorCode can_bridge_confirm_management_peer(uint8_t index, uint64_t uid, uint8_t node,
                                             uint64_t seen)
{
    if (!bridge.lock || index < 1 || index > MANAGEMENT_PEERS || !uid || node < 1 || node > 125 ||
        seen > hal_time_us())
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(bridge.lock);
    if (node == bridge.node)
    {
        hal_unlock(bridge.lock);
        return HAL_INVALID_PARAM;
    }
    if (!bridge.managementRoutes)
    {
        void *memory = NULL;
        ErrorCode err = hal_big_alloc(sizeof(ManagementRoute) * MANAGEMENT_PEERS, &memory);
        if (err != ERR_OK)
        {
            hal_unlock(bridge.lock);
            return err;
        }
        memset(memory, 0, sizeof(ManagementRoute) * MANAGEMENT_PEERS);
        bridge.managementRoutes = memory;
    }
    ManagementRoute *routes = bridge.managementRoutes;
    ManagementRoute *route = &routes[index - 1];

    /* One UID and one node have exactly one authoritative inventory slot. */
    for (unsigned i = 0; i < MANAGEMENT_PEERS; i++)
    {
        if (i != index - 1 && (routes[i].uid == uid || routes[i].node == node))
        {
            memset(&routes[i], 0, sizeof routes[i]);
        }
    }
    if (route->uid != uid || route->node != node || !fresh(route, hal_time_us()))
    {
        if (++bridge.managementSerial == 0)
        {
            ++bridge.managementSerial;
        }
        route->lifetime = bridge.managementSerial;
        route->confirmedAt = hal_time_us();
    }
    route->uid = uid;
    route->node = node;
    route->last_seen = seen;
    hal_unlock(bridge.lock);
    return ERR_OK;
}

void can_bridge_forget_management_peer(uint8_t index)
{
    if (!bridge.lock || index < 1 || index > MANAGEMENT_PEERS)
    {
        return;
    }
    hal_lock(bridge.lock);
    ManagementRoute *routes = bridge.managementRoutes;
    if (routes)
    {
        memset(&routes[index - 1], 0, sizeof routes[index - 1]);
    }
    hal_unlock(bridge.lock);
}

static ErrorCode lookup(uint64_t uid, uint8_t node, CanManagementPeer *peer)
{
    if (!bridge.lock || !peer)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = COM_UNKNOWN_BOARD;
    hal_lock(bridge.lock);
    ManagementRoute *routes = bridge.managementRoutes;
    uint64_t now = hal_time_us();
    if (routes)
    {
        for (unsigned i = 0; i < MANAGEMENT_PEERS; i++)
        {
            int conditionMatches;
            if (uid)
            {
                conditionMatches = (routes[i].uid == uid) != 0;
            }
            else
            {
                conditionMatches = (routes[i].node == node) != 0;
            }
            if (conditionMatches)
            {
                conditionMatches = (fresh(&routes[i], now)) != 0;
            }
            if (conditionMatches)
            {
                *peer = (CanManagementPeer){.unique_id = routes[i].uid,
                                            .confirmed_at_us = routes[i].confirmedAt,
                                            .node = routes[i].node,
                                            .lifetime = routes[i].lifetime};
                err = ERR_OK;
                break;
            }
        }
    }
    hal_unlock(bridge.lock);
    return err;
}

ErrorCode can_bridge_management_peer(uint64_t uid, CanManagementPeer *peer)
{
    if (!uid)
    {
        return HAL_INVALID_PARAM;
    }
    return lookup(uid, 0, peer);
}

ErrorCode can_bridge_management_source(uint8_t node, CanManagementPeer *peer)
{
    if (node < 1 || node > 125)
    {
        return HAL_INVALID_PARAM;
    }
    return lookup(0, node, peer);
}
