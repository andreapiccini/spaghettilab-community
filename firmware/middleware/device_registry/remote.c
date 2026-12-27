/** DEV-04: CAN callbacks retain bounded results; only Runtime dispatches or
 * completes device operations. No upward interpreter dependency. */
#include <string.h>
#include "registry_private.h"
#include "can_bridge.h"
#include "can_ids.h"
#include "decisions.h"
#include "error_codes.h"
#include "spaghetti/DeviceCommand_1_0.h"
#define REMOTE_RESULT_CACHE 64u /* Reserve before execution; never evict a live result. */
#define REMOTE_REPLAY_US                                                                           \
    CAN_TRANSFER_ID_TIMEOUT_US /* Cyphal/CAN receive-session duplicate horizon. */
#define REMOTE_RETRY_US ((uint64_t)D36_REMOTE_COMMAND_TIMEOUT_MS * 1000u / D35_CAN_RETRIES)
#define REMOTE_NODE_REFRESH_US 100000u /* DEV-04 display cache; never routing authority. */
#define REMOTE_TRANSFERS 8u            /* CAN-01 shared transport request bound. */

typedef struct
{
    DeviceRemotePeer peer;
    uint64_t deadline;
    uint64_t nextRetry;
    uint32_t epoch;
    uint32_t generation;
    uint16_t token;
    uint16_t device;
    uint8_t used;
    uint8_t tid;
    uint8_t ready;
    uint8_t attempts;
    int32_t result;
    ErrorCode status;
} RemoteTransfer;

static RemoteTransfer outgoing[REMOTE_TRANSFERS];
static uint64_t node_refresh_at;

typedef struct
{
    DeviceRemotePeer peer;
    uint64_t deadline;
    uint64_t receivedAt;
    uint32_t epoch;
    uint32_t generation;
    uint32_t cacheSerial;
    uint32_t responseToken;
    uint16_t device;
    uint16_t command;
    uint16_t token;
    int32_t argument;
    int32_t result;
    ErrorCode status;
    uint8_t state;
    uint8_t tid;
    uint8_t cache;
} RemoteIncoming;

enum
{
    INCOMING_FREE,
    INCOMING_QUEUED,
    INCOMING_DRIVER,
    INCOMING_REPLY
};

static RemoteIncoming incoming[REMOTE_TRANSFERS];
static uint32_t incoming_serial;

typedef struct
{
    DeviceRemotePeer peer;
    uint64_t expires;
    uint32_t epoch;
    uint32_t serial;
    uint8_t request[8];
    int32_t result;
    ErrorCode status;
    uint8_t tid;
    uint8_t used;
    uint8_t ready;
} RemoteResult;

/* Allocate only when the first server request arrives; keep internal RAM for
 * tasks/interrupt paths. Live replay tombstones survive package Stop/Start. */
static RemoteResult *results;
static uint32_t result_serial;
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A
static void incomingRound(uint8_t active);
#else
static void incomingRound(void);
#endif
static void wakeLocked(void)
{
    registry_mark_work_locked();
    if (registry.runtime)
    {
        HalCompletion c = {HAL_OPERATION_WAKE, ERR_OK, 0};
        (void)hal_queue_send(registry.runtime, &c);
    }
}

void registry_remote_init(void)
{
    node_refresh_at = 0;
    memset(outgoing, 0, sizeof outgoing);
    memset(incoming, 0, sizeof incoming);
    results = NULL;
    incoming_serial = result_serial = 0;
}

void device_registry_bind_remote(DevicePeerResolver resolver)
{
    if (!registry.lock)
    {
        return;
    }
    hal_lock(registry.lock);
    registry.peer = resolver;
    registry_remote_init();
    hal_unlock(registry.lock);
}

static void reply(uint8_t node, const uint8_t *bytes, uint16_t size, uint8_t tid)
{
    spaghetti_DeviceCommand_Response_1_0 response = {0};
    size_t n = size;
    uint8_t valid = bytes && size == 6 &&
                    spaghetti_DeviceCommand_Response_1_0_deserialize_(&response, bytes, &n) >= 0;
    hal_lock(registry.lock);

    for (unsigned i = 0; i < REMOTE_TRANSFERS; i++)
    {
        RemoteTransfer *t = &outgoing[i];
        if (!t->used || t->peer.node != node || t->tid != tid)
        {
            continue;
        }
        if (valid)
        {
            t->result = response.result;
        }
        else
        {
            t->result = 0;
        }
        if (valid)
        {
            t->status = response.status;
        }
        else
        {
            t->status = DEV_UNREACHABLE;
        }
        t->ready = 1;
        wakeLocked();
        break;
    }
    hal_unlock(registry.lock);
}

void registry_remote_reset_locked(void)
{
    node_refresh_at = 0;

    for (unsigned i = 0; i < REMOTE_TRANSFERS; i++)
    {
        if (incoming[i].state)
        {
            can_bridge_abandon_response(incoming[i].peer.node,
                                        CAN_DEVICE_COMMAND_SERVICE,
                                        incoming[i].tid,
                                        incoming[i].responseToken);
        }
    }
    memset(incoming, 0, sizeof incoming);

    for (unsigned i = 0; i < REMOTE_TRANSFERS; i++)
    {
        if (outgoing[i].used)
        {
            (void)can_bridge_cancel_request(outgoing[i].peer.node, CAN_DEVICE_COMMAND_SERVICE);
            memset(&outgoing[i], 0, sizeof outgoing[i]);
        }
    }
}

/* Caller owns registry lock. Identity resolver is intentionally called outside
 * this lock so topology snapshots never invert their own lock ordering. */
static uint8_t samePeer(const DeviceRemotePeer *a, const DeviceRemotePeer *b)
{
    return a->board == b->board && a->node == b->node && a->lifetime == b->lifetime;
}

/* DeviceEntry.node is only a readable cache. Every command independently
 * resolves its UID/lifetime again before using the transport. */
static void refreshNodes(void)
{
    hal_lock(registry.lock);
    uint64_t now = hal_time_us();
    uint8_t refresh = now >= node_refresh_at;
    if (!refresh)
    {
        uint8_t needed = 0;

        for (unsigned i = 0; i < registry.count; i++)
        {
            if (!registry.entries[i].local &&
                ((registry.remoteReachable[i] && registry.entries[i].node == 255) ||
                 (!registry.remoteReachable[i] && registry.entries[i].node != 255)))
            {
                needed = 1;
                break;
            }
        }
        if (!needed)
        {
            hal_unlock(registry.lock);
            return;
        }
    }
    if (refresh)
    {
        node_refresh_at = now + REMOTE_NODE_REFRESH_US;
    }
    hal_unlock(registry.lock);

    for (unsigned i = 0; i < DEVICE_REGISTRY_MAX; i++)
    {
        hal_lock(registry.lock);
        if (i >= registry.count)
        {
            hal_unlock(registry.lock);
            break;
        }
        DeviceEntry entry = registry.entries[i];
        uint32_t epoch = registry.epoch;
        uint8_t reachable = registry.remoteReachable[i];
        DevicePeerResolver resolver = registry.peer;
        hal_unlock(registry.lock);
        if (entry.local || (!refresh && entry.node != 255 && reachable) ||
            (!reachable && entry.node == 255))
        {
            continue;
        }
        DeviceRemotePeer peer = {0};
        ErrorCode err;
        if (reachable && resolver)
        {
            err = resolver(entry.board, 255, &peer);
        }
        else
        {
            err = DEV_UNREACHABLE;
        }
        hal_lock(registry.lock);
        if (epoch == registry.epoch && i < registry.count &&
            registry.entries[i].device_id == entry.device_id &&
            registry.entries[i].board == entry.board)
        {
            if (registry.remoteReachable[i] && err == ERR_OK && peer.board == entry.board &&
                peer.node >= 1 && peer.node <= 125)
            {
                registry.entries[i].node = peer.node;
            }
            else
            {
                registry.entries[i].node = 255;
            }
        }
        hal_unlock(registry.lock);
    }
}

void registry_remote_round(void)
{
    refreshNodes();
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A
    /* Snapshot work, not authorization. New admissions retain their wake and
     * every visited entry still revalidates the authoritative state below. */
    uint8_t inMask = 0;
    uint8_t outMask = 0;
    hal_lock(registry.lock);

    for (unsigned i = 0; i < REMOTE_TRANSFERS; i++)
    {
        if (incoming[i].state)
        {
            inMask |= (uint8_t)(1u << i);
        }
        if (outgoing[i].used)
        {
            outMask |= (uint8_t)(1u << i);
        }
    }
    hal_unlock(registry.lock);
    incomingRound(inMask);
#else
    incomingRound();
#endif
    for (unsigned i = 0; i < REMOTE_TRANSFERS; i++)
    {
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A
        if (!(outMask & (1u << i)))
        {
            continue;
        }
#endif
        hal_lock(registry.lock);
        if (!outgoing[i].used)
        {
            hal_unlock(registry.lock);
            continue;
        }
        RemoteTransfer saved = outgoing[i];
        DevicePeerResolver resolver = registry.peer;
        hal_unlock(registry.lock);
        DeviceRemotePeer peer = {0};
        ErrorCode identity;
        if (resolver)
        {
            identity = resolver(saved.peer.board, saved.peer.node, &peer);
        }
        else
        {
            identity = DEV_UNREACHABLE;
        }
        hal_lock(registry.lock);
        RemoteTransfer *t = &outgoing[i];
        if (!t->used || t->generation != saved.generation || t->epoch != saved.epoch)
        {
            hal_unlock(registry.lock);
            continue;
        }
        uint8_t current = t->epoch == registry.epoch &&
                          registry_remote_generation_locked(t->token) == t->generation;
        uint8_t expired = (int64_t)(hal_time_us() - t->deadline) >= 0;
        DeviceEntry *entry = registry_find(t->device);
        uint8_t reachable = entry && !entry->local && entry->board == t->peer.board &&
                            registry.remoteReachable[entry - registry.entries];
        uint8_t valid = current && reachable && identity == ERR_OK && samePeer(&peer, &t->peer);
        if (!valid || expired || t->ready)
        {
            if (!t->ready)
            {
                (void)can_bridge_cancel_request(t->peer.node, CAN_DEVICE_COMMAND_SERVICE);
            }
            if (valid && !expired && t->ready && t->status == ERR_OK)
            {
                registry_health_command_success_locked((unsigned)(entry - registry.entries));
            }
            ErrorCode selectedStatus;
            if (valid && !expired)
            {
                selectedStatus = t->status;
            }
            else
            {
                selectedStatus = DEV_UNREACHABLE;
            }
            int32_t selectedValue;
            if (valid && !expired)
            {
                selectedValue = t->result;
            }
            else
            {
                selectedValue = 0;
            }
            registry_remote_complete_locked(t->token, t->generation, selectedValue, selectedStatus);
            memset(t, 0, sizeof *t);
        }
        else if (t->attempts < D35_CAN_RETRIES && hal_time_us() >= t->nextRetry)
        {
            (void)can_bridge_retry_command(t->peer.node, t->tid);
            t->attempts++;
            t->nextRetry += REMOTE_RETRY_US;
        }
        hal_unlock(registry.lock);
    }

    for (unsigned d = 0; d < DEVICE_REGISTRY_MAX; d++)
    {
        hal_lock(registry.lock);
        if (d >= registry.count)
        {
            hal_unlock(registry.lock);
            break;
        }
        DeviceEntry entry = registry.entries[d];
        DevicePeerResolver resolver = registry.peer;
        uint32_t epoch = registry.epoch;
        uint8_t queued = !entry.local && registry.queued[d];
        Command command;
        if (queued)
        {
            command = entry.commands[0];
        }
        else
        {
            command = (Command){0};
        }
        uint32_t generation;
        if (queued)
        {
            generation = registry_remote_generation_locked(command.token);
        }
        else
        {
            generation = 0;
        }
        uint64_t deadline;
        if (queued)
        {
            deadline = registry_remote_deadline_locked(command.token);
        }
        else
        {
            deadline = 0;
        }
        hal_unlock(registry.lock);
        if (!queued)
        {
            continue;
        }
        DeviceRemotePeer peer = {0};
        ErrorCode identity;
        if (resolver)
        {
            identity = resolver(entry.board, 255, &peer);
        }
        else
        {
            identity = DEV_UNREACHABLE;
        }
        hal_lock(registry.lock);
        if (epoch != registry.epoch || d >= registry.count || !registry.queued[d] ||
            registry.entries[d].commands[0].token != command.token)
        {
            hal_unlock(registry.lock);
            continue;
        }
        uint8_t expired = !deadline || (int64_t)(hal_time_us() - deadline) >= 0;
        ErrorCode err = ERR_OK;
        unsigned slot = REMOTE_TRANSFERS;
        if (!generation || identity != ERR_OK || !registry.remoteReachable[d] || expired)
        {
            err = DEV_UNREACHABLE;
        }
        else
        {
            uint8_t busy = 0;

            for (unsigned i = 0; i < REMOTE_TRANSFERS; i++)
            {
                if (outgoing[i].used && outgoing[i].peer.node == peer.node)
                {
                    busy = 1;
                }
            }
            if (!busy)
            {
                for (unsigned i = 0; i < REMOTE_TRANSFERS; i++)
                {
                    if (!outgoing[i].used)
                    {
                        slot = i;
                        break;
                    }
                }
            }
            if (slot == REMOTE_TRANSFERS)
            {
                hal_unlock(registry.lock);
                continue;
            }
            spaghetti_DeviceCommand_Request_1_0 request = {.device_id = entry.device_id,
                                                           .command = command.command,
                                                           .argument = command.argument};
            uint8_t bytes[8];
            size_t n = sizeof bytes;
            (void)spaghetti_DeviceCommand_Request_1_0_serialize_(&request, bytes, &n);
            RemoteTransfer *t = &outgoing[slot];
            *t = (RemoteTransfer){.peer = peer,
                                  .deadline = deadline,
                                  .epoch = epoch,
                                  .generation = generation,
                                  .token = command.token,
                                  .device = entry.device_id,
                                  .used = 1,
                                  .attempts = 1,
                                  .nextRetry = hal_time_us() + REMOTE_RETRY_US};
            err = can_bridge_request_until(peer.node,
                                           CAN_DEVICE_COMMAND_SERVICE,
                                           CAN_DEVICE_COMMAND_PRIORITY,
                                           bytes,
                                           (uint16_t)n,
                                           deadline,
                                           reply,
                                           &t->tid);
            if (err != ERR_OK)
            {
                memset(t, 0, sizeof *t);
            }
            if (err == HAL_BUSY || err == CAN_QUEUE_FULL || err == SYS_OUT_OF_MEMORY)
            {
                hal_unlock(registry.lock);
                continue;
            }
        }
        if (err != ERR_OK)
        {
            registry_remote_complete_locked(command.token, generation, 0, DEV_UNREACHABLE);
        }
        --registry.queued[d];
        memmove(registry.entries[d].commands,
                registry.entries[d].commands + 1,
                registry.queued[d] * sizeof(Command));
        memset(registry.entries[d].commands + registry.queued[d], 0, sizeof(Command));
        hal_unlock(registry.lock);
    }
}

static ErrorCode sendResponseContext(uint8_t node, uint8_t tid, uint32_t token, int32_t result,
                                     ErrorCode status)
{
    spaghetti_DeviceCommand_Response_1_0 response = {.result = result, .status = status};
    uint8_t bytes[6];
    size_t n = sizeof bytes;
    if (spaghetti_DeviceCommand_Response_1_0_serialize_(&response, bytes, &n) < 0)
    {
        return COM_INVALID_MESSAGE;
    }
    return can_bridge_respond_tagged(
        node, CAN_DEVICE_COMMAND_SERVICE, tid, token, bytes, (uint16_t)n);
}

static ErrorCode sendResponse(uint8_t node, uint8_t tid, int32_t result, ErrorCode status)
{
    return sendResponseContext(node, tid, 0, result, status);
}

static int cached(uint8_t node, uint8_t tid)
{
    if (!results)
    {
        return -1;
    }

    for (unsigned i = 0; i < REMOTE_RESULT_CACHE; i++)
    {
        if (results[i].used && results[i].peer.node == node && results[i].tid == tid &&
            hal_time_us() < results[i].expires)
        {
            return (int)i;
        }
    }
    return -1;
}

/* Caller holds registry lock; an incarnation change invalidates authorization,
 * never turns a remembered transfer into a new driver execution. */
static void replayLocked(unsigned index, const DeviceRemotePeer *peer)
{
    const RemoteResult *r = &results[index];
    if (r->epoch != registry.epoch || !samePeer(peer, &r->peer))
    {
        (void)sendResponse(peer->node, r->tid, 0, DEV_UNREACHABLE);
        return;
    }
    if (r->ready)
    {
        (void)sendResponse(peer->node, r->tid, r->result, r->status);
    }
}

static void repeat(uint8_t node, uint8_t tid)
{
    hal_lock(registry.lock);
    DevicePeerResolver resolver = registry.peer;
    hal_unlock(registry.lock);
    DeviceRemotePeer peer = {0};
    if (!resolver || resolver(0, node, &peer) != ERR_OK || !can_bridge_commands_ready())
    {
        return;
    }
    hal_lock(registry.lock);
    int old = cached(node, tid);
    if (old >= 0)
    {
        replayLocked((unsigned)old, &peer);
    }
    /* No cached admission: a first transfer may have lost its start frame.
     * Stay silent so the original client can retry rather than fail early. */
    hal_unlock(registry.lock);
}

static void request(uint8_t node, const uint8_t *bytes, uint16_t size, uint8_t tid)
{
    uint32_t responseToken = can_bridge_response_token(node, CAN_DEVICE_COMMAND_SERVICE, tid);
    if (!responseToken)
    {
        return;
    }
    uint64_t receivedAt =
        can_bridge_response_received_at(node, CAN_DEVICE_COMMAND_SERVICE, tid, responseToken);
    spaghetti_DeviceCommand_Request_1_0 command;
    size_t n = size;
    if (!bytes || size != 8 ||
        spaghetti_DeviceCommand_Request_1_0_deserialize_(&command, bytes, &n) < 0)
    {
        (void)sendResponse(node, tid, 0, COM_INVALID_MESSAGE);
        return;
    }
    hal_lock(registry.lock);
    DevicePeerResolver resolver = registry.peer;
    hal_unlock(registry.lock);
    DeviceRemotePeer peer = {0};
    ErrorCode err;
    if (resolver)
    {
        err = resolver(0, node, &peer);
    }
    else
    {
        err = DEV_UNREACHABLE;
    }
    if (err != ERR_OK || !can_bridge_commands_ready())
    {
        (void)sendResponse(node, tid, 0, DEV_UNREACHABLE);
        return;
    }
    hal_lock(registry.lock);
    if (!results)
    {
        ErrorCode memory = hal_big_alloc(REMOTE_RESULT_CACHE * sizeof *results, (void **)&results);
        if (memory != ERR_OK)
        {
            hal_unlock(registry.lock);
            (void)sendResponse(node, tid, 0, memory);
            return;
        }
        memset(results, 0, REMOTE_RESULT_CACHE * sizeof *results);
    }
    int old = cached(node, tid);
    if (old >= 0)
    {
        if (memcmp(results[old].request, bytes, 8))
        {
            (void)sendResponse(node, tid, 0, DEV_COMMAND_REJECTED);
        }
        else
        {
            replayLocked((unsigned)old, &peer);
        }
        hal_unlock(registry.lock);
        return;
    }
    unsigned cache = REMOTE_RESULT_CACHE;

    for (unsigned i = 0; i < REMOTE_RESULT_CACHE; i++)
    {
        if (!results[i].used || hal_time_us() >= results[i].expires)
        {
            cache = i;
            break;
        }
    }
    if (cache == REMOTE_RESULT_CACHE)
    {
        hal_unlock(registry.lock);
        (void)sendResponse(node, tid, 0, DEV_COMMAND_REJECTED);
        return;
    }
    uint32_t cacheSerial = ++result_serial;
    if (!cacheSerial)
    {
        cacheSerial = ++result_serial;
    }
    results[cache] = (RemoteResult){.peer = peer,
                                    .epoch = registry.epoch,
                                    .serial = cacheSerial,
                                    .expires = hal_time_us() + REMOTE_REPLAY_US,
                                    .tid = tid,
                                    .used = 1};
    memcpy(results[cache].request, bytes, 8);
    unsigned slot = REMOTE_TRANSFERS;
    uint8_t accepting = registry.remoteAccepting && receivedAt >= registry.remoteAcceptAfter;
    if (accepting)
    {
        for (unsigned i = 0; i < REMOTE_TRANSFERS; i++)
        {
            if (!incoming[i].state)
            {
                slot = i;
                break;
            }
        }
    }
    if (slot < REMOTE_TRANSFERS)
    {
        uint32_t generation = ++incoming_serial;
        if (!generation)
        {
            generation = ++incoming_serial;
        }
        incoming[slot] = (RemoteIncoming){
            .peer = peer,
            .epoch = registry.epoch,
            .generation = generation,
            .receivedAt = receivedAt,
            .device = command.device_id,
            .command = command.command,
            .argument = command.argument,
            .tid = tid,
            .state = INCOMING_QUEUED,
            .cache = (uint8_t)cache,
            .cacheSerial = cacheSerial,
            .responseToken = responseToken,
            .deadline = hal_time_us() + (uint64_t)D36_REMOTE_COMMAND_TIMEOUT_MS * 1000u};
        wakeLocked();
    }
    else
    {
        results[cache].ready = 1;
        if (accepting)
        {
            results[cache].status = DEV_COMMAND_REJECTED;
        }
        else
        {
            results[cache].status = DEV_UNREACHABLE;
        }
        (void)sendResponse(node, tid, 0, results[cache].status);
    }
    hal_unlock(registry.lock);
}

ErrorCode device_registry_remote_can_init(void)
{
    if (!registry.lock)
    {
        return SYS_INVALID_VALUE;
    }
    /* One extra extent byte distinguishes an oversized transfer from the exact
     * eight-byte request: libcanard truncates payloads to the subscription extent. */
    return can_bridge_serve_replay(CAN_DEVICE_COMMAND_SERVICE, 9, request, repeat);
}

uint8_t registry_remote_driver_reply_locked(uint16_t token, int32_t value, ErrorCode status)
{
    for (unsigned i = 0; i < REMOTE_TRANSFERS; i++)
    {
        if (incoming[i].state == INCOMING_DRIVER && incoming[i].token == token)
        {
            RemoteIncoming *r = &incoming[i];
            uint8_t late = (int64_t)(hal_time_us() - r->deadline) >= 0;
            if (late)
            {
                r->result = 0;
            }
            else
            {
                r->result = value;
            }
            if (late)
            {
                r->status = DEV_UNREACHABLE;
            }
            else
            {
                r->status = status;
            }
            r->state = INCOMING_REPLY;
            r->token = 0;
            wakeLocked();
            return 1;
        }
    }
    return 0;
}
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A
static void incomingRound(uint8_t active)
#else
static void incomingRound(void)
#endif
{
    for (unsigned i = 0; i < REMOTE_TRANSFERS; i++)
    {
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A
        if (!(active & (1u << i)))
        {
            continue;
        }
#endif
        hal_lock(registry.lock);
        if (!incoming[i].state)
        {
            hal_unlock(registry.lock);
            continue;
        }
        RemoteIncoming saved = incoming[i];
        DevicePeerResolver resolver = registry.peer;
        hal_unlock(registry.lock);
        DeviceRemotePeer peer = {0};
        ErrorCode identity;
        if (resolver)
        {
            identity = resolver(saved.peer.board, saved.peer.node, &peer);
        }
        else
        {
            identity = DEV_UNREACHABLE;
        }
        hal_lock(registry.lock);
        RemoteIncoming *r = &incoming[i];
        if (!r->state || r->generation != saved.generation)
        {
            hal_unlock(registry.lock);
            continue;
        }
        if (r->epoch != registry.epoch || identity != ERR_OK || !samePeer(&r->peer, &peer) ||
            results[r->cache].serial != r->cacheSerial)
        {
            if (r->token)
            {
                registry_remote_retire_locked(r->token);
            }
            can_bridge_abandon_response(
                r->peer.node, CAN_DEVICE_COMMAND_SERVICE, r->tid, r->responseToken);
            memset(r, 0, sizeof *r);
            hal_unlock(registry.lock);
            continue;
        }
        if (!registry.remoteAccepting || r->receivedAt < registry.remoteAcceptAfter ||
            (int64_t)(hal_time_us() - r->deadline) >= 0)
        {
            if (r->token)
            {
                registry_remote_retire_locked(r->token);
            }
            r->token = 0;
            r->result = 0;
            r->status = DEV_UNREACHABLE;
            r->state = INCOMING_REPLY;
        }
        if (r->state == INCOMING_QUEUED)
        {
            ErrorCode err = registry_remote_admit_locked(
                r->device, r->command, r->argument, r->deadline, &r->token);
            if (err == ERR_OK)
            {
                r->state = INCOMING_DRIVER;
            }
            else
            {
                r->result = 0;
                r->status = err;
                r->state = INCOMING_REPLY;
            }
        }
        if (r->state == INCOMING_REPLY)
        {
            ErrorCode err =
                sendResponseContext(r->peer.node, r->tid, r->responseToken, r->result, r->status);
            if (err == ERR_OK || hal_time_us() >= r->deadline)
            {
                RemoteResult *saved = &results[r->cache];
                saved->result = r->result;
                saved->status = r->status;
                saved->ready = 1;
                if (err != ERR_OK)
                {
                    can_bridge_abandon_response(
                        r->peer.node, CAN_DEVICE_COMMAND_SERVICE, r->tid, r->responseToken);
                }
                memset(r, 0, sizeof *r);
            }
        }
        hal_unlock(registry.lock);
    }
}

uint8_t registry_remote_idle_locked(void)
{
    for (unsigned i = 0; i < REMOTE_TRANSFERS; ++i)
    {
        if (incoming[i].state || outgoing[i].used)
        {
            return 0;
        }
    }
    return 1;
}
