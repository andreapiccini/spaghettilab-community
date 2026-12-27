/** FW-03 master: standard ExecuteCommand 435 / file.Read 408, low priority. */
#include <string.h>
#include "firmware_master.h"
#include "firmware_plan.h"
#include "firmware_update.h"
#include "can_bridge.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "decisions.h"
#include "error_codes.h"
#include "uavcan/node/ExecuteCommand_1_3.h"
#include "uavcan/file/Read_1_1.h"
#define EXECUTE_SERVICE 435u
#define FILE_SERVICE 408u
#define LOW_PRIORITY 7u
#define READ_INBOX 4u
#define TARGET_TIMEOUT_US UINT64_C(900000000)
#define CONTROL_TIMEOUT_US UINT64_C(500000)
#define POLL_US UINT64_C(500000)

enum
{
    MASTER_IDLE,
    MASTER_NEXT,
    MASTER_SEND,
    MASTER_START_WAIT,
    MASTER_SERVE,
    MASTER_QUERY_WAIT,
    MASTER_DONE,
    MASTER_FAILED
};

typedef struct
{
    uint64_t offset;
    uint64_t uid;
    uint32_t token;
    uint32_t generation;
    uint32_t lifetime;
    uint8_t node;
    uint8_t tid;
    uint8_t used;
} ReadJob;

static HalLock *lock;

typedef struct
{
    FirmwareManifest image;
    FirmwarePlan plan;
    PartitionId part;
    char path[FW_IMAGE_PATH_MAX + 1];
    uint16_t path_length;
    CanManagementPeer peer;
    uint64_t activeUid;
    uint64_t deadline;
    uint64_t nextPoll;
    uint64_t controlDeadline;
    uint32_t generation;
    uint8_t phase;
    uint8_t canReady;
    uint8_t localReady;
    uint8_t attempts;
    uint8_t pending;
    uint8_t received;
    uint8_t expectedTid;
    uint8_t readCursor;
    uint8_t controlReply[48];
    uint16_t controlLength;
    ErrorCode error;
    ReadJob inbox[READ_INBOX];

    struct
    {
        uint8_t wire[300];
        uint16_t size;
        uint8_t node;
        uint8_t tid;
        uint8_t valid;
        uint32_t generation;
        uint32_t lifetime;
    } cache;
} MasterState;

static MasterState *master_state;
#define master (*master_state)

static uint8_t serving(void)
{
    return master.activeUid && master.phase >= MASTER_SEND && master.phase <= MASTER_QUERY_WAIT;
}

static void fail(ErrorCode error)
{
    uint8_t cancel;
    uint8_t node;
    uint8_t tid;
    hal_lock(lock);
    cancel = master.pending;
    node = master.peer.node;
    tid = master.expectedTid;
    master.pending = 0;
    master.received = 0;
    master.error = error;
    master.phase = MASTER_FAILED;
    master.cache.valid = 0;
    memset(master.inbox, 0, sizeof master.inbox);
    hal_unlock(lock);
    if (cancel)
    {
        (void)can_bridge_cancel_request_tagged(node, EXECUTE_SERVICE, tid);
    }
}

void firmware_master_abort(ErrorCode error)
{
    if (lock)
    {
        ErrorCode selectedError;
        if (error == ERR_OK)
        {
            selectedError = FW_TRANSFER_INTERRUPTED;
        }
        else
        {
            selectedError = error;
        }
        fail(selectedError);
    }
}

static void readError(uint8_t node, uint8_t tid, uint32_t token, uint16_t error)
{
    uavcan_file_Read_Response_1_1 response = {0};
    response._error.value = error;
    uint8_t wire[uavcan_file_Read_Response_1_1_SERIALIZATION_BUFFER_SIZE_BYTES_];
    size_t size = sizeof wire;
    if (uavcan_file_Read_Response_1_1_serialize_(&response, wire, &size) >= 0)
    {
        (void)can_bridge_respond_tagged(node, FILE_SERVICE, tid, token, wire, (uint16_t)size);
    }
}

static void read_request(uint8_t node, const uint8_t *data, uint16_t length, uint8_t tid)
{
    uint32_t token = can_bridge_response_token(node, FILE_SERVICE, tid);
    if (!token)
    {
        return;
    }
    uavcan_file_Read_Request_1_1 request;
    size_t size = length;
    if (!data || length < 6 ||
        uavcan_file_Read_Request_1_1_deserialize_(&request, data, &size) < 0 ||
        length != 6 + request.path.path.count)
    {
        readError(node, tid, token, uavcan_file_Error_1_0_INVALID_VALUE);
        return;
    }
    CanManagementPeer peer;
    ErrorCode known = can_bridge_management_source(node, &peer);
    uint16_t error = uavcan_file_Error_1_0_ACCESS_DENIED;
    hal_lock(lock);
    if (known == ERR_OK && serving() && peer.unique_id == master.activeUid &&
        peer.lifetime == master.peer.lifetime && peer.node == master.peer.node &&
        request.path.path.count == master.path_length &&
        !memcmp(request.path.path.elements, master.path, master.path_length))
    {
        error = uavcan_file_Error_1_0_INVALID_VALUE;
        if (request.offset <= master.image.size)
        {
            error = uavcan_file_Error_1_0_OUT_OF_SPACE;
            unsigned freeSlot = READ_INBOX;

            for (unsigned i = 0; i < READ_INBOX; i++)
            {
                const ReadJob *job = &master.inbox[i];
                if (job->used && job->node == node && job->tid == tid && job->token == token)
                {
                    error = 0;
                    break;
                }
                if (!job->used && freeSlot == READ_INBOX)
                {
                    freeSlot = i;
                }
            }
            if (error && freeSlot < READ_INBOX)
            {
                master.inbox[freeSlot] = (ReadJob){.offset = request.offset,
                                                   .uid = peer.unique_id,
                                                   .token = token,
                                                   .generation = master.generation,
                                                   .lifetime = peer.lifetime,
                                                   .node = node,
                                                   .tid = tid,
                                                   .used = 1};
                error = 0;
            }
        }
    }
    hal_unlock(lock);
    if (error)
    {
        readError(node, tid, token, error);
    }
}

static void readRepeat(uint8_t node, uint8_t tid)
{
    uint32_t token = can_bridge_response_token(node, FILE_SERVICE, tid);
    if (!token)
    {
        return;
    }
    CanManagementPeer peer;
    if (can_bridge_management_source(node, &peer) != ERR_OK)
    {
        return;
    }
    uint8_t wire[300];
    uint16_t size = 0;
    hal_lock(lock);
    if (serving() && master.cache.valid && master.cache.node == node && master.cache.tid == tid &&
        master.cache.generation == master.generation && master.cache.lifetime == peer.lifetime &&
        peer.unique_id == master.activeUid)
    {
        size = master.cache.size;
        memcpy(wire, master.cache.wire, size);
    }
    hal_unlock(lock);
    /* Replay permits only live through this callback. No deferred flash read. */
    if (size)
    {
        (void)can_bridge_respond_tagged(node, FILE_SERVICE, tid, token, wire, size);
    }
}

static void serviceRead(void)
{
    ReadJob job = {0};
    FirmwareManifest image;
    PartitionId part;
    char path[FW_IMAGE_PATH_MAX + 1];
    uint16_t path_length = 0;
    hal_lock(lock);

    for (unsigned i = 0; i < READ_INBOX; i++)
    {
        unsigned at = (master.readCursor + i) % READ_INBOX;
        if (master.inbox[at].used)
        {
            job = master.inbox[at];
            master.inbox[at].used = 0;
            master.readCursor = (uint8_t)((at + 1) % READ_INBOX);
            break;
        }
    }
    uint8_t valid = job.used && serving() && job.generation == master.generation &&
                    job.uid == master.activeUid && job.lifetime == master.peer.lifetime;
    if (valid)
    {
        image = master.image;
        part = master.part;
        path_length = master.path_length;
        memcpy(path, master.path, path_length + 1);
    }
    hal_unlock(lock);
    if (!job.used)
    {
        return;
    }
    CanManagementPeer peer;
    if (!valid || can_bridge_management_peer(job.uid, &peer) != ERR_OK ||
        peer.lifetime != job.lifetime || peer.node != job.node)
    {
        can_bridge_abandon_response(job.node, FILE_SERVICE, job.tid, job.token);
        return;
    }
    uavcan_file_Read_Response_1_1 response = {0};
    uint16_t count = 0;
    ErrorCode err = firmware_manifest_read(&image,
                                           part,
                                           (const uint8_t *)path,
                                           path_length,
                                           job.offset,
                                           response.data.value.elements,
                                           &count);
    if (err == ERR_OK)
    {
        response._error.value = 0;
    }
    else
    {
        if (err == FW_INVALID_IMAGE)
        {
            response._error.value = uavcan_file_Error_1_0_INVALID_VALUE;
        }
        else
        {
            response._error.value = uavcan_file_Error_1_0_IO_ERROR;
        }
    }
    if (err == ERR_OK)
    {
        response.data.value.count = count;
    }
    else
    {
        response.data.value.count = 0;
    }
    uint8_t wire[uavcan_file_Read_Response_1_1_SERIALIZATION_BUFFER_SIZE_BYTES_];
    size_t size = sizeof wire;
    if (uavcan_file_Read_Response_1_1_serialize_(&response, wire, &size) < 0)
    {
        can_bridge_abandon_response(job.node, FILE_SERVICE, job.tid, job.token);
        return;
    }
    hal_lock(lock);
    master.cache.size = (uint16_t)size;
    memcpy(master.cache.wire, wire, size);
    master.cache.node = job.node;
    master.cache.tid = job.tid;
    master.cache.generation = job.generation;
    master.cache.lifetime = job.lifetime;
    master.cache.valid = 1;
    hal_unlock(lock);
    (void)can_bridge_respond_tagged(
        job.node, FILE_SERVICE, job.tid, job.token, wire, (uint16_t)size);
}

static void controlReply(uint8_t node, const uint8_t *data, uint16_t length, uint8_t tid)
{
    CanManagementPeer peer;
    ErrorCode known = can_bridge_management_source(node, &peer);
    hal_lock(lock);
    if (master.pending && node == master.peer.node && tid == master.expectedTid)
    {
        master.pending = 0;
        master.received = 1;
        master.controlLength = 0;
        if (known == ERR_OK && peer.unique_id == master.activeUid &&
            peer.lifetime == master.peer.lifetime && data && length <= sizeof master.controlReply)
        {
            master.controlLength = length;
            memcpy(master.controlReply, data, length);
        }
    }
    hal_unlock(lock);
}

static ErrorCode sendControl(uint8_t query)
{
    CanManagementPeer peer;
    ErrorCode err = can_bridge_management_peer(master.activeUid, &peer);
    if (err != ERR_OK)
    {
        return err;
    }
    uavcan_node_ExecuteCommand_Request_1_3 request = {0};
    if (query)
    {
        request.command = FW_CONFIRM_COMMAND;
    }
    else
    {
        request.command = uavcan_node_ExecuteCommand_Request_1_3_COMMAND_BEGIN_SOFTWARE_UPDATE;
    }
    request.parameter.count = master.path_length;
    memcpy(request.parameter.elements, master.path, master.path_length);
    uint8_t wire[uavcan_node_ExecuteCommand_Request_1_3_SERIALIZATION_BUFFER_SIZE_BYTES_];
    size_t size = sizeof wire;
    if (uavcan_node_ExecuteCommand_Request_1_3_serialize_(&request, wire, &size) < 0)
    {
        return FW_INVALID_IMAGE;
    }
    hal_lock(lock);
    master.peer = peer;
    master.pending = 1;
    master.received = 0;
    master.controlLength = 0;
    err = can_bridge_request_tagged(peer.node,
                                    EXECUTE_SERVICE,
                                    LOW_PRIORITY,
                                    wire,
                                    (uint16_t)size,
                                    500,
                                    controlReply,
                                    &master.expectedTid);
    if (err == ERR_OK)
    {
        master.controlDeadline = hal_time_us() + CONTROL_TIMEOUT_US;
        if (query)
        {
            master.phase = MASTER_QUERY_WAIT;
        }
        else
        {
            master.phase = MASTER_START_WAIT;
        }
        if (!query)
        {
            master.attempts++;
        }
    }
    else
    {
        master.pending = 0;
    }
    hal_unlock(lock);
    return err;
}

ErrorCode firmware_update_board(uint64_t board)
{
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
    uint64_t current;
    if (master.phase != MASTER_SEND || firmware_plan_current(&master.plan, &current) != ERR_OK ||
        current != board || board == master.plan.local_uid)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if ((master.plan.halted && !master.attempts) || hal_time_us() >= master.deadline)
    {
        return FW_TRANSFER_INTERRUPTED;
    }
    return sendControl(0);
}

ErrorCode firmware_master_init(void)
{
    lock = NULL;
    master_state = NULL;
    ErrorCode err = hal_big_alloc(sizeof *master_state, (void **)&master_state);
    if (err != ERR_OK)
    {
        return err;
    }
    memset(master_state, 0, sizeof *master_state);
    err = hal_lock_create(&lock);
    if (err != ERR_OK)
    {
        (void)hal_big_free(master_state);
        master_state = NULL;
    }
    return err;
}

ErrorCode firmware_master_can_init(void)
{
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = can_bridge_serve_replay(
        FILE_SERVICE, uavcan_file_Read_Request_1_1_EXTENT_BYTES_, read_request, readRepeat);
    if (err == ERR_OK)
    {
        master.canReady = 1;
    }
    return err;
}

ErrorCode firmware_master_start(const FirmwareManifest *image, const FirmwareWriter *verified,
                                const uint64_t *boards, uint8_t count)
{
    if (!lock || !image || !verified || !boards)
    {
        return HAL_INVALID_PARAM;
    }
    if (!master.canReady || !(master.phase == MASTER_IDLE || master.phase == MASTER_DONE ||
                              master.phase == MASTER_FAILED))
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (verified->state != FW_WRITER_VERIFIED || verified->size != image->size ||
        memcmp(verified->expected, image->sha256, 32))
    {
        return FW_INVALID_IMAGE;
    }
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    uint64_t local;
    ErrorCode err = hal_boot_info(&slot, &trial, &failed);
    if (err != ERR_OK)
    {
        return err;
    }
    int conditionMatches;
    conditionMatches = (slot > 1) != 0;
    if (!conditionMatches)
    {
        conditionMatches = (trial) != 0;
    }
    if (!conditionMatches)
    {
        if (slot)
        {
            conditionMatches = (verified->partition != (PARTITION_FW_0)) != 0;
        }
        else
        {
            conditionMatches = (verified->partition != (PARTITION_FW_1)) != 0;
        }
    }
    if (conditionMatches)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    err = hal_unique_id(&local);
    if (err != ERR_OK)
    {
        return err;
    }
    FirmwarePlan plan;
    err = firmware_plan_init(&plan, local, boards, count);
    if (err != ERR_OK)
    {
        return err;
    }
    char path[FW_IMAGE_PATH_MAX + 1];
    uint16_t length;
    err = firmware_manifest_path(image, path, sizeof path, &length);
    if (err != ERR_OK)
    {
        return err;
    }

    for (unsigned i = 0; i < plan.count; i++)
    {
        if (plan.boards[i] == local)
        {
            if (strcmp(image->hardware, FIRMWARE_HARDWARE))
            {
                return FW_HARDWARE_MISMATCH;
            }
        }
        else
        {
            CanManagementPeer peer;
            err = can_bridge_management_peer(plan.boards[i], &peer);
            if (err != ERR_OK)
            {
                return COM_UNKNOWN_BOARD;
            }
        }
    }
    hal_lock(lock);
    master.image = *image;
    master.plan = plan;
    master.part = verified->partition;
    memcpy(master.path, path, length + 1);
    master.path_length = length;
    if (++master.generation == 0)
    {
        ++master.generation;
    }
    master.activeUid = master.pending = master.received = master.cache.valid = master.localReady =
        master.attempts = master.readCursor = 0;
    master.error = ERR_OK;
    memset(master.inbox, 0, sizeof master.inbox);
    master.phase = MASTER_NEXT;
    hal_unlock(lock);
    return ERR_OK;
}

void firmware_master_disconnect(void)
{
    if (!lock)
    {
        return;
    }
    hal_lock(lock);
    firmware_plan_disconnect(&master.plan);
    if (master.phase == MASTER_DONE && master.localReady)
    {
        master.localReady = 0;
        master.error = FW_TRANSFER_INTERRUPTED;
        master.phase = MASTER_FAILED;
    }
    hal_unlock(lock);
}

ErrorCode firmware_master_result(uint8_t *localReady)
{
    if (!lock || !localReady)
    {
        return HAL_INVALID_PARAM;
    }
    if (master.phase == MASTER_FAILED)
    {
        return master.error;
    }
    if (master.phase != MASTER_DONE)
    {
        return HAL_BUSY;
    }
    *localReady = master.localReady;
    return ERR_OK;
}

static ErrorCode remoteError(const uavcan_node_ExecuteCommand_Response_1_3 *response,
                             ErrorCode fallback)
{
    if (response->output.count == 2)
    {
        ErrorCode error = (ErrorCode)(response->output.elements[0] |
                                      ((uint16_t)response->output.elements[1] << 8));
        if (error >= FW_INVALID_IMAGE && error <= FW_HARDWARE_MISMATCH)
        {
            return error;
        }
    }
    return fallback;
}

ErrorCode firmware_master_round(void)
{
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
    serviceRead();
    uint64_t now = hal_time_us();
    uint8_t phase = master.phase;
    if (phase == MASTER_IDLE || phase == MASTER_DONE || phase == MASTER_FAILED)
    {
        return ERR_OK;
    }
    if (phase == MASTER_NEXT)
    {
        uint64_t board;
        ErrorCode err = firmware_plan_next(&master.plan, &board);
        if (err == BUS_EMPTY)
        {
            hal_lock(lock);
            master.phase = MASTER_DONE;
            master.activeUid = 0;
            hal_unlock(lock);
            return ERR_OK;
        }
        if (err != ERR_OK)
        {
            ErrorCode selectedError2;
            if (err == HAL_BUSY)
            {
                selectedError2 = FW_TRANSFER_INTERRUPTED;
            }
            else
            {
                selectedError2 = err;
            }
            fail(selectedError2);
            return err;
        }
        hal_lock(lock);
        master.activeUid = board;
        master.attempts = 0;
        master.nextPoll = now;
        master.deadline = now + TARGET_TIMEOUT_US;
        master.cache.valid = 0;
        if (board == master.plan.local_uid)
        {
            master.localReady = 1;
            master.phase = MASTER_DONE;
            master.activeUid = 0;
        }
        else
        {
            master.phase = MASTER_SEND;
        }
        hal_unlock(lock);
        return ERR_OK;
    }
    if (now >= master.deadline)
    {
        fail(FW_TRANSFER_INTERRUPTED);
        return FW_TRANSFER_INTERRUPTED;
    }
    if (phase == MASTER_SEND)
    {
        if (master.plan.halted && !master.attempts)
        {
            fail(FW_TRANSFER_INTERRUPTED);
            return FW_TRANSFER_INTERRUPTED;
        }
        if (now < master.nextPoll)
        {
            return ERR_OK;
        }
        ErrorCode err = firmware_update_board(master.activeUid);
        if (err != ERR_OK && err != HAL_BUSY && err != CAN_QUEUE_FULL)
        {
            fail(err);
        }
        return err;
    }
    if (phase == MASTER_SERVE)
    {
        if (now < master.nextPoll)
        {
            return ERR_OK;
        }
        ErrorCode err = sendControl(1);
        if (err != ERR_OK)
        {
            master.nextPoll = now + POLL_US; /* reboot/loss may temporarily remove its route */
        }
        return ERR_OK;
    }
    uint8_t wire[48];
    uint8_t received;
    uint8_t pending;
    uint8_t node;
    uint8_t tid;
    uint16_t length;
    hal_lock(lock);
    received = master.received;
    pending = master.pending;
    length = master.controlLength;
    node = master.peer.node;
    tid = master.expectedTid;
    if (received)
    {
        memcpy(wire, master.controlReply, length);
        master.received = 0;
    }
    if (pending && now >= master.controlDeadline)
    {
        master.pending = 0;
        received = 1;
        length = 0;
    }
    hal_unlock(lock);
    if (pending && now >= master.controlDeadline)
    {
        (void)can_bridge_cancel_request_tagged(node, EXECUTE_SERVICE, tid);
    }
    if (!received)
    {
        return ERR_OK;
    }
    uavcan_node_ExecuteCommand_Response_1_3 response = {0};
    size_t size = length;
    uint8_t decoded =
        length && uavcan_node_ExecuteCommand_Response_1_3_deserialize_(&response, wire, &size) >= 0;
    if (phase == MASTER_START_WAIT)
    {
        if (decoded && response.status == uavcan_node_ExecuteCommand_Response_1_3_STATUS_SUCCESS)
        {
            hal_lock(lock);
            master.phase = MASTER_SERVE;
            master.nextPoll = now + POLL_US;
            hal_unlock(lock);
        }
        else if ((!decoded ||
                  response.status == uavcan_node_ExecuteCommand_Response_1_3_STATUS_BAD_STATE) &&
                 master.attempts < 3)
        {
            hal_lock(lock);
            master.phase = MASTER_SEND;
            master.nextPoll = now + POLL_US;
            hal_unlock(lock);
        }
        else
        {
            ErrorCode selectedError3;
            if (!decoded)
            {
                selectedError3 = FW_TRANSFER_INTERRUPTED;
            }
            else
            {
                selectedError3 = remoteError(&response, FW_INVALID_IMAGE);
            }
            fail(selectedError3);
        }
        return ERR_OK;
    }
    if (decoded && response.status == uavcan_node_ExecuteCommand_Response_1_3_STATUS_SUCCESS)
    {
        uint32_t image_size = 0;
        if (response.output.count == 36)
        {
            for (unsigned i = 0; i < 4; i++)
            {
                image_size |= (uint32_t)response.output.elements[i] << (8 * i);
            }
        }
        if (response.output.count != 36 || image_size != master.image.size ||
            memcmp(response.output.elements + 4, master.image.sha256, 32))
        {
            fail(FW_BOOT_FAILED);
            return FW_BOOT_FAILED;
        }
        (void)firmware_plan_complete(&master.plan, master.activeUid, ERR_OK);
        hal_lock(lock);
        master.activeUid = 0;
        master.cache.valid = 0;
        master.phase = MASTER_NEXT;
        hal_unlock(lock);
    }
    else if (!decoded ||
             response.status == uavcan_node_ExecuteCommand_Response_1_3_STATUS_BAD_STATE)
    {
        hal_lock(lock);
        master.phase = MASTER_SERVE;
        master.nextPoll = now + POLL_US;
        hal_unlock(lock);
    }
    else
    {
        fail(remoteError(&response, FW_BOOT_FAILED));
    }
    return ERR_OK;
}
