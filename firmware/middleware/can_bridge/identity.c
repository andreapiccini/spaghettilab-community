/** CAN-01: durable node identity, standard Heartbeat/GetInfo and collision probes. */
#include <string.h>
#include <stdio.h>
#ifndef FW_VERSION
#define FW_VERSION "0.0.0"
#endif
#include "can_private.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "settings.h"
#include "crc32.h"
#include "diagnostics.h"
#include "system_tables.h"
#include "error_codes.h"
#include "isa.h"
#include "uavcan/node/Heartbeat_1_0.h"
#include "uavcan/node/GetInfo_1_0.h"
static uint8_t health;
static uint8_t mode = 1;
static uint64_t persist_retry;
/* Desynchronize identical-address startup and probes without RF/crypto entropy.
 * Full64-bit UID seed: distinct UIDs with the same CRC32 must not share all
 * retry phases. Xorshift64* is contention backoff, not a security primitive.
 * Access is under BridgeLock, except during exclusive startup initialization. */
static uint64_t contention_state;

static uint32_t identityBackoff(uint8_t purpose)
{
    uint64_t state = contention_state;
    state ^= state >> 12;
    state ^= state << 25;
    state ^= state >> 27;
    contention_state = state;
    uint64_t mixed = state * UINT64_C(2685821657736338717) ^ ((uint64_t)purpose << 32);
    return 1000u + (uint32_t)(mixed % 99001u); /*1..100ms. */
}

void can_bridge_status(uint8_t newHealth, uint8_t new_mode, uint16_t topology)
{
    if (!bridge.lock)
    {
        return;
    }
    hal_lock(bridge.lock);
    health = newHealth & 3;
    mode = new_mode & 7;
    bridge.topology_version = topology;
    hal_unlock(bridge.lock);
}

ErrorCode can_identity_init(void)
{
    uint64_t uid;
    ErrorCode err = hal_unique_id(&uid);
    if (err != ERR_OK)
    {
        return err;
    }

    for (unsigned i = 0; i < 8; i++)
    {
        bridge.uid[i] = (uint8_t)(uid >> (8 * i));
    }
    if (uid)
    {
        contention_state = uid;
    }
    else
    {
        contention_state = UINT64_C(0x9e3779b97f4a7c15);
    }
    uint8_t saved;
    uint16_t size;
    err = settings_read(SETTING_CAN_NODE_ID, &saved, 1, &size);
    if (err != ERR_OK || size != 1)
    {
        if (err != ERR_OK)
        {
            return err;
        }
        else
        {
            return SYS_INVALID_VALUE;
        }
    }
    if (saved == 255)
    {
        saved = 1 + crc32_update(0, bridge.uid, 8) % 120;
        err = settings_write(SETTING_CAN_NODE_ID, &saved, 1, LOG_SOURCE_SYSTEM);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    bridge.node = bridge.instance.node_id = saved;
    health = 0;
    mode = 1;
    persist_retry = 0;
    bridge.heartbeatDue = bridge.boot + identityBackoff(0x48);
    err = can_subscribe_locked(
        CanardTransferKindMessage, 7509, uavcan_node_Heartbeat_1_0_EXTENT_BYTES_, NULL);
    if (err == ERR_OK)
    {
        err = can_subscribe_locked(CanardTransferKindRequest, 430, 0, NULL);
    }
    if (err == ERR_OK)
    {
        err = can_subscribe_locked(CanardTransferKindResponse, 430, CAN_PAYLOAD_MAX, NULL);
    }
    return err;
}

static void infoReply(uint8_t node, uint8_t tid)
{
    uavcan_node_GetInfo_Response_1_0 info = {0};
    info.protocol_version.major = 1;
    info.protocol_version.minor = 0;
    info.hardware_version.major = 1;
    unsigned major = 0;
    unsigned minor = 0;
    (void)sscanf(FW_VERSION, "%u.%u", &major, &minor);
    if (major > 255)
    {
        info.software_version.major = 255;
    }
    else
    {
        info.software_version.major = major;
    }
    if (minor > 255)
    {
        info.software_version.minor = 255;
    }
    else
    {
        info.software_version.minor = minor;
    }
    info.software_vcs_revision_id =
        ((uint64_t)ISA_MAJOR << 32) | ((uint64_t)ISA_MINOR << 16) | ISA_API_LEVEL;
    memcpy(info.unique_id, bridge.uid, 16);
    const char name[] = "it.spaghettilab.backbone";
    info.name.count = sizeof name - 1;
    memcpy(info.name.elements, name, sizeof name - 1);
    uint8_t buffer[uavcan_node_GetInfo_Response_1_0_SERIALIZATION_BUFFER_SIZE_BYTES_];
    size_t size = sizeof buffer;
    if (uavcan_node_GetInfo_Response_1_0_serialize_(&info, buffer, &size) >= 0)
    {
        (void)can_bridge_respond(node, 430, tid, buffer, (uint16_t)size);
    }
}

static uint8_t freeNode(void)
{
    uint64_t now = hal_time_us();
    uint8_t node = bridge.node;

    for (unsigned i = 0; i < 124; i++)
    {
        if (node == 125)
        {
            node = 1;
        }
        else
        {
            node = node + 1;
        }
        if (!bridge.peers[node] || now + 1 - bridge.peers[node] >= 3000000)
        {
            return node;
        }
    }
    return 0;
}

static void changeNodeLocked(uint8_t node)
{
    struct CanardTxQueueItem *item;

    while ((item = canardTxPeek(&bridge.tx)))
    {
        canardTxFree(&bridge.tx, &bridge.instance, canardTxPop(&bridge.tx, item));
    }
    bridge.node = bridge.instance.node_id = node;
    bridge.tunnelReadyAfter = hal_time_us() + can_tunnel_guard_us();
    bridge.commandReadyAfter = hal_time_us() + can_command_guard_us();
    bridge.heartbeatSent = 0;
    bridge.probeActive = 0;
    bridge.heartbeatDue = hal_time_us() + identityBackoff(0x48);
    memset(bridge.replies, 0, sizeof bridge.replies);

    for (unsigned i = 0; i < CAN_REQUESTS; i++)
    {
        if (bridge.pending[i].used)
        {
            bridge.pending[i].deadline = hal_time_us();
        }
    }
}

void can_identity_receive(const struct CanardRxTransfer *transfer)
{
    const struct CanardTransferMetadata *m = &transfer->metadata;
    size_t size = transfer->payload.size;
    if (m->transfer_kind == CanardTransferKindRequest && m->port_id == 430)
    {
        /* The standard GetInfo request has no fields. */
        if (!size)
        {
            infoReply(m->remote_node_id, m->transfer_id);
        }
        return;
    }
    if (m->transfer_kind == CanardTransferKindMessage && m->port_id == 7509)
    {
        uavcan_node_Heartbeat_1_0 heartbeat;
        if (size != uavcan_node_Heartbeat_1_0_SERIALIZATION_BUFFER_SIZE_BYTES_ ||
            uavcan_node_Heartbeat_1_0_deserialize_(&heartbeat, transfer->payload.data, &size) < 0 ||
            m->remote_node_id < 1 || m->remote_node_id > 125)
        {
            return;
        }
        hal_lock(bridge.lock);
        bridge.peers[m->remote_node_id] = hal_time_us() + 1;
        if (m->remote_node_id == bridge.node && !bridge.probeActive)
        {
            bridge.probeNode = freeNode();
            bridge.probeActive = bridge.probeNode != 0;
            bridge.probeAttempts = 0;
            bridge.probeDeadline = hal_time_us() + identityBackoff(0x50);
        }
        hal_unlock(bridge.lock);
        return;
    }
    if (m->transfer_kind == CanardTransferKindResponse && m->port_id == 430)
    {
        uavcan_node_GetInfo_Response_1_0 info;
        if (size < 30 ||
            uavcan_node_GetInfo_Response_1_0_deserialize_(&info, transfer->payload.data, &size) < 0)
        {
            return;
        }
        uint8_t nonzero = 0;

        for (unsigned i = 0; i < 16; i++)
        {
            nonzero |= info.unique_id[i];
        }
        if (!nonzero || !info.name.count)
        {
            return;
        }
        uint8_t old = 0;
        uint8_t newNode = 0;
        hal_lock(bridge.lock);
        if (bridge.probeActive && bridge.probeAttempts && hal_time_us() < bridge.probeDeadline &&
            m->remote_node_id == bridge.node && m->transfer_id == bridge.probeTid)
        {
            int order = memcmp(bridge.uid, info.unique_id, 16);
            bridge.probeActive = 0;
            if (order)
            {
                old = bridge.node;
                if (order > 0)
                {
                    newNode = bridge.probeNode;
                }
                else
                {
                    newNode = old;
                }
                if (newNode != old)
                {
                    /* No queued frame may retain the previous source id after commit. */
                    changeNodeLocked(newNode);
                    bridge.persistNode = newNode;
                    bridge.persistPending = 1;
                    bridge.persistVersion++;
                }
            }
        }
        hal_unlock(bridge.lock);
        if (old)
        {
            diagnostics_log(LOG_INFO, LOG_SOURCE_CAN_BRIDGE, CAN_NODE_CONFLICT, old, newNode);
        }
    }
}

void can_identity_round(void)
{
    uint64_t now = hal_time_us();
    hal_lock(bridge.lock);
    if (bridge.probeActive && now >= bridge.probeDeadline)
    {
        if (bridge.probeAttempts >= 3)
        {
            bridge.probeActive = 0;
        }
        else
        {
            /* A temporary response address must still be free when the wait ends. */
            bridge.probeNode = freeNode();
            if (!bridge.probeNode)
            {
                bridge.probeActive = 0;
                hal_unlock(bridge.lock);
                return;
            }
            uint8_t saved = bridge.instance.node_id;
            bridge.instance.node_id = bridge.probeNode;
            uint8_t tid = (bridge.probeTid + 1) & 31;
            ErrorCode err = can_push_locked(
                CanardTransferKindRequest, bridge.node, 430, 5, tid, NULL, 0, now + 500000);
            bridge.instance.node_id = saved;
            if (err == ERR_OK)
            {
                bridge.probeTid = tid;
                bridge.probeAttempts++;
                bridge.probeDeadline = now + 500000 + identityBackoff(0x50);
            }
            else
            {
                bridge.probeDeadline = now + identityBackoff(0x51);
            }
        }
    }
    uint8_t publish = !bridge.probeActive && now >= bridge.heartbeatDue;
    uavcan_node_Heartbeat_1_0 heartbeat = {.uptime = (uint32_t)((now - bridge.boot) / 1000000),
                                           .health = {.value = health},
                                           .mode = {.value = mode},
                                           .vendor_specific_status_code =
                                               (uint8_t)bridge.topology_version};
    hal_unlock(bridge.lock);
    if (publish)
    {
        uint8_t data[uavcan_node_Heartbeat_1_0_SERIALIZATION_BUFFER_SIZE_BYTES_];
        size_t size = sizeof data;
        if (uavcan_node_Heartbeat_1_0_serialize_(&heartbeat, data, &size) >= 0 &&
            can_bridge_publish(7509, 4, data, (uint16_t)size) == ERR_OK)
        {
            hal_lock(
                bridge.lock); /* Vary every publication: identical initial phases must not lock
                               * forever. Keep the scheduled interval at most1s (901..1000ms). */
            bridge.heartbeatDue = now + 900000 + identityBackoff(0x48);
            bridge.heartbeatSent = 1;
            hal_unlock(bridge.lock);
        }
    }
}

ErrorCode can_identity_comm_round(void)
{
    if (!bridge.lock)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t node;
    uint8_t pending;
    uint32_t version;
    hal_lock(bridge.lock);
    node = bridge.persistNode;
    pending = bridge.persistPending;
    version = bridge.persistVersion;
    hal_unlock(bridge.lock);
    if (!pending)
    {
        uint8_t configured;
        uint16_t size;
        ErrorCode read = settings_read(SETTING_CAN_NODE_ID, &configured, 1, &size);
        if (read != ERR_OK || size != 1)
        {
            if (read != ERR_OK)
            {
                return read;
            }
            else
            {
                return SYS_INVALID_VALUE;
            }
        }
        uint8_t automatic = configured == 255;
        if (automatic)
        {
            configured = 1 + crc32_update(0, bridge.uid, 8) % 120;
        }
        hal_lock(bridge.lock);
        if (!bridge.persistPending && configured != bridge.node)
        {
            changeNodeLocked(configured);
        }
        if (automatic && !bridge.persistPending)
        {
            bridge.persistNode = configured;
            bridge.persistPending = 1;
            bridge.persistVersion++;
        }
        hal_unlock(bridge.lock);
        return ERR_OK;
    }
    if (hal_time_us() < persist_retry)
    {
        return ERR_OK;
    }
    ErrorCode err = settings_write(SETTING_CAN_NODE_ID, &node, 1, LOG_SOURCE_SYSTEM);
    if (err == ERR_OK)
    {
        hal_lock(bridge.lock);
        if (version == bridge.persistVersion)
        {
            bridge.persistPending = 0;
        }
        hal_unlock(bridge.lock);
    }
    else
    {
        persist_retry = hal_time_us() + 1000000;
        diagnostics_log(LOG_WARNING, LOG_SOURCE_CAN_BRIDGE, err, SETTING_CAN_NODE_ID, node);
    }
    return err;
}
