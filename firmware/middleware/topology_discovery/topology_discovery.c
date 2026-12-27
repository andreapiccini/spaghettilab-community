/** TOP-01: CAN-owned discovery with stable UID indexes and safe read snapshots. */
#include <stdio.h>
#include <string.h>
#include "discovery_private.h"
#include "topology_apply.h"
#include "can_bridge.h"
#include "can_ids.h"
/* TOP-03 bounded proof policy; D91 names the vendor Cyphal service contract. */
#define SUMMARY_PENDING_MAX 2u
#define SUMMARY_TIMEOUT_MS 500u
#define SUMMARY_REFRESH_US 1000000u
#define SUMMARY_ADMISSION_RETRY_US 100000u
#include "internal_bus.h"
#include "settings.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "diagnostics.h"
#include "system_tables.h"
#include "error_codes.h"
#include "isa.h"
#include "uavcan/node/Heartbeat_1_0.h"
#include "uavcan/node/GetInfo_1_0.h"
#include "spaghetti/TopologySummary_1_0.h"
#ifndef FW_VERSION
#define FW_VERSION "0.0.0"
#endif
struct Discovery discovery;
#if defined(SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM) && SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM
static void *discovery_tables_storage;
#endif
/* DEC-CORE0-DISCOVERY-SCAN: CAN owns remote-slot allocation. Capture only
 * membership under the existing lock; each visited slot is still rechecked
 * under its original lock. Keep LOST/detached members for maintenance. */
static uint32_t remoteSlotsLocked(void)
{
    uint32_t used = 0;

    for (unsigned i = 1; i < TOPOLOGY_MAX_BOARDS; i++)
    {
        if (discovery.slots[i].used)
        {
            used |= UINT32_C(1) << i;
        }
    }
    return used;
}

_Static_assert(TOPOLOGY_MAX_BOARDS <= 32, "Remote-slot snapshot must fit uint32_t");

void discoveryChangedLocked(void)
{
    if (++discovery.generation == 0)
    {
        ++discovery.generation;
    }
}

void discovery_presence_event(const RemoteBoard *board)
{
    uint8_t data[8] = {
        board->node,
        (uint8_t)board->state,
    };

    for (unsigned i = 0; i < 6; i++)
    {
        data[2 + i] = (uint8_t)(board->unique_id >> (8 * i));
    }
    (void)internal_bus_publish(TOPIC_BOARD_PRESENCE, LOG_SOURCE_TOPOLOGY_DISCOVERY, data, 8);
}

static int nodeSlot(uint8_t node)
{
    for (unsigned i = 1; i < TOPOLOGY_MAX_BOARDS; i++)
    {
        if (discovery.slots[i].used && !discovery.slots[i].detached &&
            discovery.slots[i].board.node == node)
        {
            return (int)i;
        }
    }
    return -1;
}

static int uidSlot(uint64_t uid)
{
    for (unsigned i = 0; i < TOPOLOGY_MAX_BOARDS; i++)
    {
        if (discovery.slots[i].used && discovery.slots[i].board.unique_id == uid)
        {
            return (int)i;
        }
    }
    return -1;
}

static int freeSlot(void)
{
    for (unsigned i = 1; i < TOPOLOGY_MAX_BOARDS; i++)
    {
        if (!discovery.slots[i].used)
        {
            return (int)i;
        }
    }

    /* Unidentified dead probes have no UID or source bindings to preserve. */
    for (unsigned i = 1; i < TOPOLOGY_MAX_BOARDS; i++)
    {
        if (!discovery.slots[i].board.unique_id &&
            discovery.slots[i].board.state == REMOTE_BOARD_LOST && !discovery.slots[i].pending)
        {
            return (int)i;
        }
    }
    /* A committed replacement may retire only an unreferenced LOST identity.
     * CAN already unbound that source on loss. Runtime cleared old routes/Bus
     * epochs before publishing the replacement expected-UID list. */
    if (discovery.hasTopology)
    {
        for (unsigned i = 1; i < TOPOLOGY_MAX_BOARDS; i++)
        {
            const BoardSlot *slot = &discovery.slots[i];
            if (slot->board.state != REMOTE_BOARD_LOST || slot->pending)
            {
                continue;
            }
            uint8_t expected = 0;

            for (unsigned b = 0; b < discovery.expected_count; b++)
            {
                if (discovery.expected[b].uid == slot->board.unique_id)
                {
                    expected = 1;
                    break;
                }
            }
            if (!expected)
            {
                return (int)i;
            }
        }
    }
    return -1;
}

static void queryFailed(uint8_t node, ErrorCode error)
{
    uint8_t report = 0;
    hal_lock(discovery.lock);
    int index = nodeSlot(node);
    if (index >= 0)
    {
        BoardSlot *slot = &discovery.slots[index];
        slot->pending = 0;
        uint32_t retryDelayUs = 100000;
        if (slot->attempts >= 3)
        {
            retryDelayUs = 3000000;
        }
        slot->nextTry = hal_time_us() + retryDelayUs;
        report = slot->attempts >= 3;
    }
    hal_unlock(discovery.lock);
    if (report)
    {
        diagnostics_log(LOG_WARNING, LOG_SOURCE_TOPOLOGY_DISCOVERY, error, node, 3);
    }
}

static uint8_t validName(const uavcan_node_GetInfo_Response_1_0 *info)
{
    if (!info->name.count || info->protocol_version.major != 1)
    {
        return 0;
    }

    for (unsigned i = 0; i < info->name.count; i++)
    {
        uint8_t c = info->name.elements[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_'))
        {
            return 0;
        }
    }
    return 1;
}

/* Identity confirms the node; a committed topology additionally requires an
 * explicit full-version proof before that node may supply signal values. */
static void reconcileSource(unsigned index)
{
    uint8_t node = 0;
    hal_lock(discovery.lock);
    const BoardSlot *slot = &discovery.slots[index];
    if (!slot->used || !slot->board.unique_id)
    {
        hal_unlock(discovery.lock);
        return;
    }
    uint8_t compatible = !discovery.hasTopology;
    if (discovery.hasTopology && slot->proofValid && slot->proofHasTopology &&
        slot->fullVersion == discovery.fullVersion &&
        slot->board.isa_major == discovery.slots[0].board.isa_major &&
        slot->board.firmware_major == discovery.slots[0].board.firmware_major)
    {
        for (unsigned i = 0; i < discovery.expected_count; i++)
        {
            if (discovery.expected[i].uid == slot->board.unique_id)
            {
                compatible = 1;
            }
        }
    }
    if (slot->ready && !slot->detached && compatible)
    {
        node = slot->board.node;
    }
    hal_unlock(discovery.lock);
    if (node)
    {
        (void)can_bridge_bind_source((uint8_t)index, node);
    }
    else
    {
        (void)can_bridge_unbind_source((uint8_t)index);
    }
}

uint8_t discovery_source_compatible(uint64_t uid, uint32_t version)
{
    hal_lock(discovery.lock);
    int index = uidSlot(uid);
    uint8_t compatible = 0;
    if (index > 0)
    {
        const BoardSlot *slot = &discovery.slots[index];
        compatible = slot->ready && slot->proofValid && slot->proofHasTopology &&
                     slot->fullVersion == version &&
                     slot->board.isa_major == discovery.slots[0].board.isa_major &&
                     slot->board.firmware_major == discovery.slots[0].board.firmware_major;
    }
    hal_unlock(discovery.lock);
    return compatible;
}

/* DEV-04: a lifetime belongs to a confirmed incarnation, not to heartbeat
 * timestamps. Invalidating and restoring a proof never resurrects old RPCs. */
static uint32_t peerLifetimeLocked(void)
{
    if (++discovery.peerSerial == 0)
    {
        ++discovery.peerSerial;
    }
    return discovery.peerSerial;
}

ErrorCode topology_discovery_peer(uint64_t requested_uid, uint8_t requested_node, uint64_t *uid,
                                  uint8_t *node, uint32_t *lifetime)
{
    if (!discovery.lock || !uid || !node || !lifetime ||
        (!requested_uid && (requested_node < 1 || requested_node > 125)))
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(discovery.lock);
    int index;
    if (requested_uid)
    {
        index = uidSlot(requested_uid);
    }
    else
    {
        index = nodeSlot(requested_node);
    }
    ErrorCode err = DEV_UNREACHABLE;
    if (discovery.hasTopology && index > 0)
    {
        const BoardSlot *slot = &discovery.slots[index];
        uint8_t expected = 0;

        for (unsigned i = 0; i < discovery.expected_count; i++)
        {
            if (discovery.expected[i].uid == slot->board.unique_id)
            {
                expected = 1;
            }
        }
        if (expected && slot->ready && !slot->detached && slot->proofValid &&
            slot->proofHasTopology && slot->fullVersion == discovery.fullVersion &&
            (requested_node == 255 || requested_node == slot->board.node) &&
            (slot->board.state == REMOTE_BOARD_PRESENT ||
             slot->board.state == REMOTE_BOARD_SILENT) &&
            slot->board.isa_major == discovery.slots[0].board.isa_major &&
            slot->board.firmware_major == discovery.slots[0].board.firmware_major)
        {
            *uid = slot->board.unique_id;
            *node = slot->board.node;
            *lifetime = slot->peerLifetime;
            err = ERR_OK;
        }
    }
    hal_unlock(discovery.lock);
    return err;
}

static void information(uint8_t node, const uint8_t *data, uint16_t size, uint8_t tid)
{
    (void)tid;
    if (!data)
    {
        queryFailed(node, CAN_BOARD_LOST);
        return;
    }
    uavcan_node_GetInfo_Response_1_0 info;
    size_t bytes = size;
    if (size < 30 || uavcan_node_GetInfo_Response_1_0_deserialize_(&info, data, &bytes) < 0 ||
        !validName(&info))
    {
        queryFailed(node, COM_INVALID_MESSAGE);
        return;
    }
    uint64_t uid = 0;

    for (unsigned i = 0; i < 8; i++)
    {
        uid |= (uint64_t)info.unique_id[i] << (8 * i);
    }
    if (!uid)
    {
        queryFailed(node, CAN_TOPOLOGY_MISMATCH);
        return;
    }
    RemoteBoard event = {0};
    uint8_t emit = 0;
    uint8_t binding = 0;
    uint8_t oldNode = 0;
    ErrorCode error = ERR_OK;
    hal_lock(discovery.lock);
    int candidate = nodeSlot(node);
    int existing = uidSlot(uid);
    if (candidate < 0 || !discovery.slots[candidate].pending)
    {
        hal_unlock(discovery.lock);
        return;
    }
    BoardSlot *incoming = &discovery.slots[candidate];
    incoming->pending = 0;
    if (existing == 0 ||
        (existing > 0 && memcmp(discovery.slots[existing].uidTail, info.unique_id + 8, 8)))
    {
        error = CAN_NODE_CONFLICT;
    }
    int destination = candidate;
    if (error == ERR_OK && existing > 0)
    {
        destination = existing;
    }
    else if (error == ERR_OK && incoming->board.unique_id && incoming->board.unique_id != uid)
    {
        destination = freeSlot();
        if (destination < 0)
        {
            error = CAN_QUEUE_FULL;
        }
    }
    if (error == ERR_OK)
    {
        BoardSlot replacement = *incoming;
        replacement.board.unique_id = uid;
        replacement.board.source_index = (uint8_t)destination;
        replacement.peerLifetime = peerLifetimeLocked();
        replacement.proofPending = replacement.proofValid = 0;
        replacement.proofNext = 0;
        replacement.board.state = REMOTE_BOARD_PRESENT;
        replacement.ready = 1;
        replacement.checking = replacement.detached = replacement.pending = 0;
        replacement.attempts = 0;
        replacement.board.isa_major = (uint8_t)(info.software_vcs_revision_id >> 32);
        replacement.board.isa_minor = (uint8_t)(info.software_vcs_revision_id >> 16);
        replacement.board.api_level = (uint16_t)info.software_vcs_revision_id;
        replacement.board.firmware_major = info.software_version.major;
        (void)snprintf(replacement.board.firmware,
                       sizeof replacement.board.firmware,
                       "%u.%u",
                       info.software_version.major,
                       info.software_version.minor);
        unsigned n = info.name.count;
        if (n >= sizeof replacement.board.name)
        {
            n = sizeof replacement.board.name - 1;
        }
        memcpy(replacement.board.name, info.name.elements, n);
        replacement.board.name[n] = 0;
        memcpy(replacement.uidTail, info.unique_id + 8, 8);
        if (destination != candidate)
        {
            BoardSlot *previous = &discovery.slots[destination];
            if (previous->used)
            {
                oldNode = previous->board.node;
            }
            if (incoming->board.unique_id)
            {
                incoming->board.state = REMOTE_BOARD_LOST;
                incoming->ready = 0;
                incoming->detached = 1;
                incoming->board.node = 255;
            }
            else
            {
                memset(incoming, 0, sizeof *incoming);
            }
        }
        discovery.slots[destination] = replacement;
        discoveryChangedLocked();
        event = replacement.board;
        emit = 1;
        binding = (uint8_t)destination;
    }
    else
    {
        incoming->nextTry = hal_time_us() + 3000000;
        incoming->attempts = 3;
    }
    hal_unlock(discovery.lock);
    if (oldNode && oldNode != node)
    {
        (void)can_bridge_cancel_request(oldNode, 430);
    }
    if (emit)
    {
        ErrorCode route = can_bridge_confirm_management_peer(
            binding, event.unique_id, event.node, event.last_seen_us);
        if (route != ERR_OK)
        {
            diagnostics_log(LOG_WARNING, LOG_SOURCE_TOPOLOGY_DISCOVERY, route, event.node, 0);
        }
        reconcileSource(binding);
        discovery_presence_event(&event);
    }
    else if (error != ERR_OK)
    {
        diagnostics_log(LOG_WARNING, LOG_SOURCE_TOPOLOGY_DISCOVERY, error, node, 0);
    }
}

static void presence(uint8_t node, const uint8_t *data, uint16_t size, uint8_t tid)
{
    (void)tid;
    uint8_t local;
    if (node < 1 || node > 125 || can_bridge_node_id(&local) != ERR_OK || local == node)
    {
        return;
    }
    uavcan_node_Heartbeat_1_0 heartbeat;
    size_t bytes = size;
    if (size != 7 || uavcan_node_Heartbeat_1_0_deserialize_(&heartbeat, data, &bytes) < 0)
    {
        return;
    }
    uint8_t emit = 0;
    uint8_t suspend = 0;
    uint8_t cancel = 0;
    uint8_t identityLost = 0;
    uint8_t confirmed = 0;
    RemoteBoard event = {0};
    hal_lock(discovery.lock);
    int index = nodeSlot(node);
    if (index < 0)
    {
        index = freeSlot();
        if (index >= 0)
        {
            memset(&discovery.slots[index], 0, sizeof discovery.slots[index]);
            BoardSlot *slot = &discovery.slots[index];
            slot->used = 1;
            slot->board.node = node;
            slot->board.source_index = (uint8_t)index;
            slot->board.state = REMOTE_BOARD_PRESENT;
            emit = 1;
        }
    }
    if (index >= 0)
    {
        BoardSlot *slot = &discovery.slots[index];
        RemoteBoardState before = slot->board.state;
        if (slot->ready &&
            (before == REMOTE_BOARD_LOST || hal_time_us() - slot->board.last_seen_us >= 3000000 ||
             heartbeat.uptime < slot->uptime))
        {
            slot->ready = 0;
            slot->checking = 1;
            slot->attempts = 0;
            slot->nextTry = 0;
            suspend = identityLost = 1;
            cancel = slot->pending;
            slot->pending = 0;
        }
        if (slot->board.topology_version != heartbeat.vendor_specific_status_code || suspend)
        {
            if (slot->proofValid)
            {
                slot->peerLifetime = peerLifetimeLocked();
            }
            slot->proofValid = 0;
            slot->proofNext = 0;
            if (discovery.hasTopology)
            {
                suspend = 1;
            }
        }
        slot->board.last_seen_us = hal_time_us();
        slot->board.topology_version = heartbeat.vendor_specific_status_code;
        slot->uptime = heartbeat.uptime;
        if (slot->checking)
        {
            slot->board.state = REMOTE_BOARD_UNKNOWN;
        }
        else
        {
            slot->board.state = REMOTE_BOARD_PRESENT;
        }
        confirmed = slot->ready;
        emit |= before != slot->board.state;
        event = slot->board;
        discoveryChangedLocked();
    }
    hal_unlock(discovery.lock);
    if (index < 0)
    {
        diagnostics_log(LOG_WARNING, LOG_SOURCE_TOPOLOGY_DISCOVERY, CAN_QUEUE_FULL, node, 32);
        return;
    }
    if (identityLost)
    {
        can_bridge_forget_management_peer((uint8_t)index);
    }
    else if (confirmed)
    {
        /* Retry a transient allocation failure on the next confirmed heartbeat. */
        ErrorCode route = can_bridge_confirm_management_peer(
            (uint8_t)index, event.unique_id, node, event.last_seen_us);
        if (route != ERR_OK)
        {
            diagnostics_log(LOG_WARNING, LOG_SOURCE_TOPOLOGY_DISCOVERY, route, node, 0);
        }
    }
    if (cancel)
    {
        (void)can_bridge_cancel_request(node, 430);
    }
    if (suspend)
    {
        (void)can_bridge_unbind_source((uint8_t)index);
    }
    if (emit)
    {
        discovery_presence_event(&event);
    }
}

ErrorCode topology_discovery_init(void)
{
    memset(&discovery, 0, sizeof discovery);
    ErrorCode err = ERR_OK;
#if defined(SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM) && SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM
    err = hal_big_static_alloc(sizeof(DiscoveryTables), &discovery_tables_storage);
    if (err != ERR_OK)
    {
        return err; /* No lock/callback/reader is published on failure. */
    }
    DiscoveryTables *tables = discovery_tables_storage;
    memset(tables, 0, sizeof *tables);
    discovery.slots = tables->slots;
    discovery.view = tables->view;
    discovery.expected = tables->expected;
#endif
    err = hal_lock_create(&discovery.lock);
    if (err != ERR_OK)
    {
        goto failed;
    }
    err = hal_unique_id(&discovery.local_uid);
    if (err != ERR_OK)
    {
        goto failed;
    }
    BoardSlot *local = &discovery.slots[0];
    local->used = local->ready = 1;
    local->board.unique_id = discovery.local_uid;
    local->board.state = REMOTE_BOARD_PRESENT;
    local->board.node = 255;
    local->board.isa_major = ISA_MAJOR;
    local->board.isa_minor = ISA_MINOR;
    local->board.api_level = ISA_API_LEVEL;
    local->board.last_seen_us = hal_time_us();
    unsigned major = 0;
    (void)sscanf(FW_VERSION, "%u", &major);
    if (major > 255)
    {
        local->board.firmware_major = 255;
    }
    else
    {
        local->board.firmware_major = (uint8_t)major;
    }
    unsigned fw = 0;

    while (fw < sizeof local->board.firmware - 1 && FW_VERSION[fw])
    {
        fw++;
    }
    memcpy(local->board.firmware, FW_VERSION, fw);
    local->board.firmware[fw] = 0;
    uint16_t n = 0;
    if (settings_read(
            SETTING_BOARD_NAME, (uint8_t *)local->board.name, sizeof local->board.name - 1, &n) ==
        ERR_OK)
    {
        local->board.name[n] = 0;
    }
    discovery.generation = 1;
    err = discovery_flow_init();
    if (err == ERR_OK)
    {
        err = topology_apply_init();
    }
    if (err == ERR_OK)
    {
        err = topology_diff_init();
    }
failed:
#if defined(SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM) && SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM
    if (err != ERR_OK)
    {
        discovery.lock = NULL; /* No reader can use partially initialized arrays. */
        (void)hal_big_static_release(&discovery_tables_storage);
        discovery.slots = NULL;
        discovery.view = NULL;
        discovery.expected = NULL;
    }
#endif
    return err;
}

static void presencePort(uint8_t node, uint16_t port, uint32_t lifetime, const uint8_t *data,
                         uint16_t size, uint8_t tid)
{
    (void)port;
    (void)lifetime;
    presence(node, data, size, tid);
}

static void summaryRequest(uint8_t node, const uint8_t *data, uint16_t size, uint8_t tid)
{
    spaghetti_TopologySummary_Request_1_0 request;
    size_t n = size;
    if (size != 8 || spaghetti_TopologySummary_Request_1_0_deserialize_(&request, data, &n) < 0)
    {
        return;
    }
    spaghetti_TopologySummary_Response_1_0 reply = {.challenge = request.challenge};
    hal_lock(discovery.lock);
    reply.unique_id = discovery.local_uid;
    reply.version = discovery.fullVersion;
    reply.valid = discovery.hasTopology;
    hal_unlock(discovery.lock);
    uint8_t bytes[21];
    n = sizeof bytes;
    if (spaghetti_TopologySummary_Response_1_0_serialize_(&reply, bytes, &n) >= 0)
    {
        (void)can_bridge_respond(node, CAN_TOPOLOGY_SUMMARY_SERVICE, tid, bytes, (uint16_t)n);
    }
}

static void summaryReply(uint8_t node, const uint8_t *data, uint16_t size, uint8_t tid)
{
    (void)tid;
    spaghetti_TopologySummary_Response_1_0 reply = {0};
    size_t n = size;
    uint8_t decoded = data && size == 21 &&
                      spaghetti_TopologySummary_Response_1_0_deserialize_(&reply, data, &n) >= 0;
    hal_lock(discovery.lock);
    int index = nodeSlot(node);
    if (index >= 0)
    {
        BoardSlot *slot = &discovery.slots[index];
        if (slot->proofPending)
        {
            slot->proofPending = 0;
            slot->proofNext = hal_time_us() + SUMMARY_REFRESH_US;
            if (decoded && slot->ready && slot->proofChallenge == reply.challenge &&
                slot->board.unique_id == reply.unique_id &&
                (!reply.valid || (uint8_t)reply.version == slot->board.topology_version))
            {
                if (!slot->proofValid || slot->fullVersion != reply.version ||
                    slot->proofHasTopology != reply.valid)
                {
                    slot->peerLifetime = peerLifetimeLocked();
                }
                slot->fullVersion = reply.version;
                slot->proofHasTopology = reply.valid;
                slot->proofValid = 1;
                discoveryChangedLocked();
            }
            else
            {
                if (slot->proofValid)
                {
                    slot->peerLifetime = peerLifetimeLocked();
                }
                slot->proofValid = 0;
                discoveryChangedLocked();
            }
        }
    }
    hal_unlock(discovery.lock);
    if (index > 0)
    {
        reconcileSource((unsigned)index);
    }
}

static void summaryRound(uint64_t now)
{
    /* One admission per CAN round, sharing the transport's bounded RPC budget.
     * Poll even an unchanged Heartbeat byte: versions separated by 256 alias. */
    hal_lock(discovery.lock);
    unsigned pending = 0;

    for (unsigned i = 1; i < TOPOLOGY_MAX_BOARDS; i++)
    {
        pending += discovery.slots[i].proofPending != 0;
    }
    uint32_t used = remoteSlotsLocked();
    hal_unlock(discovery.lock);
    if (pending >= SUMMARY_PENDING_MAX)
    {
        return; /* Reserve RPC slots for discovery and commands. */
    }

    for (unsigned i = 1; i < TOPOLOGY_MAX_BOARDS; i++)
    {
        if (used & (UINT32_C(1) << i))
        {
            uint8_t node = 0;
            uint64_t challenge = 0;
            hal_lock(discovery.lock);
            BoardSlot *slot = &discovery.slots[i];
            uint8_t expected = 0;

            for (unsigned b = 0; b < discovery.expected_count; b++)
            {
                if (discovery.expected[b].uid == slot->board.unique_id)
                {
                    expected = 1;
                }
            }
            if (expected && slot->used && slot->ready && !slot->detached && !slot->proofPending &&
                now >= slot->proofNext)
            {
                node = slot->board.node;
                challenge = ++discovery.challenge;
                if (!challenge)
                {
                    challenge = ++discovery.challenge;
                }
                slot->proofPending = 1;
                slot->proofChallenge = challenge;
            }
            hal_unlock(discovery.lock);
            if (!node)
            {
                continue;
            }
            /* Cancels a retired identity's still outstanding query at this node. */
            (void)can_bridge_cancel_request(node, CAN_TOPOLOGY_SUMMARY_SERVICE);
            spaghetti_TopologySummary_Request_1_0 request = {.challenge = challenge};
            uint8_t bytes[8];
            size_t n = sizeof bytes;
            (void)spaghetti_TopologySummary_Request_1_0_serialize_(&request, bytes, &n);
            ErrorCode err = can_bridge_request(node,
                                               CAN_TOPOLOGY_SUMMARY_SERVICE,
                                               CAN_TOPOLOGY_SUMMARY_PRIORITY,
                                               bytes,
                                               (uint16_t)n,
                                               SUMMARY_TIMEOUT_MS,
                                               summaryReply);
            if (err != ERR_OK)
            {
                hal_lock(discovery.lock);
                slot->proofPending = 0;
                slot->proofNext = now + SUMMARY_ADMISSION_RETRY_US;
                hal_unlock(discovery.lock);
            }
            break;
        }
    }
}

ErrorCode topology_discovery_version_proof(uint64_t uid, uint32_t *version, uint8_t *valid)
{
    if (!uid || !version || !valid || !discovery.lock)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(discovery.lock);
    int index = uidSlot(uid);
    ErrorCode err = CAN_TOPOLOGY_MISMATCH;
    if (index == 0)
    {
        *version = discovery.fullVersion;
        *valid = discovery.hasTopology;
        err = ERR_OK;
    }
    else if (index > 0)
    {
        const BoardSlot *slot = &discovery.slots[index];
        if (slot->ready && slot->proofValid && slot->board.state != REMOTE_BOARD_LOST)
        {
            *version = slot->fullVersion;
            *valid = slot->proofHasTopology;
            err = ERR_OK;
        }
    }
    hal_unlock(discovery.lock);
    return err;
}

ErrorCode topology_discovery_can_init(void)
{
    if (!discovery.lock)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t node;
    ErrorCode err = can_bridge_node_id(&node);
    if (err != ERR_OK)
    {
        return err;
    }
    hal_lock(discovery.lock);
    discovery.slots[0].board.node = node;
    discovery.canReady = 1;
    discoveryChangedLocked();
    hal_unlock(discovery.lock);
    err = can_bridge_subscribe_port(7509, 12, presencePort, 1);
    if (err == ERR_OK)
    {
        err = can_bridge_serve(CAN_TOPOLOGY_SUMMARY_SERVICE, 9, summaryRequest);
    }
    if (err == ERR_OK)
    {
        topology_apply_can_round();
    }
    return err;
}

ErrorCode topology_discovery_round(void)
{
    if (!discovery.lock || !discovery.canReady)
    {
        return ERR_OK;
    }
    uint64_t now = hal_time_us();
    uint8_t local;
    can_bridge_node_id(&local);
    hal_lock(discovery.lock);
    discovery.slots[0].board.node = local;
    discovery.slots[0].board.last_seen_us = now;
    uint32_t used = remoteSlotsLocked();
    hal_unlock(discovery.lock);

    for (unsigned i = 1; i < TOPOLOGY_MAX_BOARDS; i++)
    {
        if (used & (UINT32_C(1) << i))
        {
            uint8_t emit = 0;
            uint8_t suspend = 0;
            uint8_t cancel = 0;
            RemoteBoard event = {0};
            hal_lock(discovery.lock);
            BoardSlot *slot = &discovery.slots[i];
            if (slot->used && !slot->detached)
            {
                uint64_t age = now - slot->board.last_seen_us;
                RemoteBoardState state;
                if (age >= 3000000)
                {
                    state = REMOTE_BOARD_LOST;
                }
                else
                {
                    if (age > 1000000)
                    {
                        state = REMOTE_BOARD_SILENT;
                    }
                    else
                    {
                        if (slot->checking)
                        {
                            state = REMOTE_BOARD_UNKNOWN;
                        }
                        else
                        {
                            state = REMOTE_BOARD_PRESENT;
                        }
                    }
                }
                if (slot->board.state != state)
                {
                    slot->board.state = state;
                    emit = 1;
                    event = slot->board;
                    discoveryChangedLocked();
                    if (state == REMOTE_BOARD_LOST)
                    {
                        suspend = slot->ready;
                        slot->ready = 0;
                        if (slot->proofValid)
                        {
                            slot->peerLifetime = peerLifetimeLocked();
                        }
                        slot->proofValid = 0;
                        slot->checking = slot->board.unique_id != 0;
                        cancel = slot->pending;
                        slot->pending = 0;
                    }
                }
            }
            hal_unlock(discovery.lock);
            if (emit && event.state == REMOTE_BOARD_LOST)
            {
                can_bridge_forget_management_peer((uint8_t)i);
            }
            if (cancel)
            {
                (void)can_bridge_cancel_request(event.node, 430);
            }
            if (suspend)
            {
                (void)can_bridge_unbind_source((uint8_t)i);
            }
            if (emit)
            {
                discovery_presence_event(&event);
            }
        }
    }
    hal_lock(discovery.lock);
    uint8_t committed = discovery.hasTopology;
    used = remoteSlotsLocked();
    hal_unlock(discovery.lock);
    if (committed)
    {
        for (unsigned i = 1; i < TOPOLOGY_MAX_BOARDS; i++)
        {
            if (used & (UINT32_C(1) << i))
            {
                reconcileSource(i);
            }
        }
    }
    topology_apply_can_round();
    summaryRound(now);
    /* One query admission per round; the transport caps all outstanding RPCs. */
    hal_lock(discovery.lock);
    used = remoteSlotsLocked();
    hal_unlock(discovery.lock);

    for (unsigned i = 1; i < TOPOLOGY_MAX_BOARDS; i++)
    {
        if (used & (UINT32_C(1) << i))
        {
            uint8_t node = 0;
            hal_lock(discovery.lock);
            BoardSlot *slot = &discovery.slots[i];
            if (slot->used && !slot->detached && !slot->ready && !slot->pending &&
                slot->board.state != REMOTE_BOARD_LOST && now >= slot->nextTry)
            {
                if (slot->attempts >= 3)
                {
                    slot->attempts = 0;
                }
                slot->pending = 1;
                node = slot->board.node;
            }
            hal_unlock(discovery.lock);
            if (!node)
            {
                continue;
            }
            ErrorCode err = can_bridge_request(node, 430, 5, NULL, 0, 500, information);
            hal_lock(discovery.lock);
            slot = &discovery.slots[i];
            if (err == ERR_OK)
            {
                slot->attempts++;
            }
            else
            {
                slot->pending = 0;
                slot->nextTry = now + 100000;
            }
            hal_unlock(discovery.lock);
            break;
        }
    }
    return ERR_OK;
}

static void refreshLocal(void)
{
    char name[25] = {0};
    uint16_t size;
    uint8_t node = 255;
    (void)can_bridge_node_id(&node);
    if (settings_read(SETTING_BOARD_NAME, (uint8_t *)name, 24, &size) != ERR_OK)
    {
        return;
    }
    uint8_t version = (uint8_t)topology_discovery_version();
    hal_lock(discovery.lock);
    RemoteBoard *local = &discovery.slots[0].board;
    if (local->node != node || memcmp(local->name, name, sizeof name))
    {
        local->node = node;
        memcpy(local->name, name, sizeof name);
        discoveryChangedLocked();
    }
    local->topology_version = version;
    local->last_seen_us = hal_time_us();
    hal_unlock(discovery.lock);
}

ErrorCode topology_discovery_snapshot(RemoteBoard *boards, uint8_t capacity, uint8_t *count,
                                      uint32_t *generation)
{
    if (!discovery.lock || !boards || !count || !generation)
    {
        return SYS_INVALID_VALUE;
    }
    refreshLocal();
    hal_lock(discovery.lock);
    uint8_t total = 0;

    for (unsigned i = 0; i < TOPOLOGY_MAX_BOARDS; i++)
    {
        if (discovery.slots[i].used)
        {
            total++;
        }
    }
    if (total > capacity)
    {
        hal_unlock(discovery.lock);
        return SYS_OUT_OF_MEMORY;
    }
    total = 0;

    for (unsigned i = 0; i < TOPOLOGY_MAX_BOARDS; i++)
    {
        if (discovery.slots[i].used)
        {
            boards[total] = discovery.slots[i].board;

            for (unsigned b = 0; b < discovery.expected_count; b++)
            {
                if (discovery.expected[b].uid == boards[total].unique_id &&
                    discovery.expected[b].name[0])
                {
                    memcpy(
                        boards[total].name, discovery.expected[b].name, sizeof boards[total].name);
                }
            }
            total++;
        }
    }
    *count = total;
    *generation = discovery.generation;
    hal_unlock(discovery.lock);
    return ERR_OK;
}

ErrorCode topology_discovery_list(const RemoteBoard **boards, uint8_t *count)
{
    if (!boards)
    {
        return SYS_INVALID_VALUE;
    }
    uint32_t generation;
    ErrorCode err =
        topology_discovery_snapshot(discovery.view, TOPOLOGY_MAX_BOARDS, count, &generation);
    if (err == ERR_OK)
    {
        *boards = discovery.view;
    }
    return err;
}

ErrorCode topology_discovery_find(uint64_t uid, RemoteBoard *board)
{
    if (!discovery.lock || !board || !uid)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(discovery.lock);
    int index = uidSlot(uid);
    ErrorCode err = DEV_UNKNOWN;
    if (index >= 0 && discovery.slots[index].ready &&
        discovery.slots[index].board.state != REMOTE_BOARD_LOST)
    {
        *board = discovery.slots[index].board;
        err = ERR_OK;
    }
    hal_unlock(discovery.lock);
    return err;
}

void discovery_publish_topology(const TopologyPlan *plan)
{
    hal_lock(discovery.lock);
    discovery.hasTopology = plan != NULL;
    if (plan)
    {
        discovery.expected_count = plan->board_count;
    }
    else
    {
        discovery.expected_count = 0;
    }
    if (plan)
    {
        memcpy(discovery.expected, plan->boards, plan->board_count * sizeof *plan->boards);
    }
    if (plan)
    {
        discovery.fullVersion = plan->version;
    }
    else
    {
        discovery.fullVersion = 0;
    }
    if (plan)
    {
        discovery.slots[0].board.topology_version = (uint8_t)plan->version;
    }
    else
    {
        discovery.slots[0].board.topology_version = 0;
    }
    discoveryChangedLocked();
    hal_unlock(discovery.lock);
}

void topology_discovery_note_quota(uint64_t uid, uint16_t reserved)
{
    if (!discovery.lock || !uid)
    {
        return;
    }
    hal_lock(discovery.lock);
    int index = uidSlot(uid);
    if (index >= 0 && discovery.slots[index].ready &&
        discovery.slots[index].board.state != REMOTE_BOARD_LOST &&
        discovery.slots[index].board.quota_ma != reserved)
    {
        discovery.slots[index].board.quota_ma = reserved;
        discoveryChangedLocked();
    }
    hal_unlock(discovery.lock);
}
