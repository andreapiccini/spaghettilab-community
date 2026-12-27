#include <string.h>
#include "firmware_target.h"
#include "can_bridge.h"
#include "hal_platform_services.h"
#include "decisions.h"
#include "error_codes.h"
#include "uavcan/node/ExecuteCommand_1_3.h"
#include "uavcan/file/Read_1_1.h"
#define EXECUTE_SERVICE 435u
#define FILE_SERVICE 408u
#define READ_TIMEOUT_US UINT64_C(500000)
#define UPDATE_TIMEOUT_US UINT64_C(900000000)

typedef struct
{
    FirmwareProof proof;
    FirmwareManifest image;
    CanManagementPeer controller;
    uint64_t deadline;
    uint64_t readDeadline;
    ErrorCode error;
    uint8_t active;
    uint8_t pending;
    uint8_t received;
    uint8_t expectedTid;
    uint8_t attempts;
    uint8_t eof;
    uint16_t file_size;
    uint8_t fileWire[260];

    struct
    {
        FirmwareManifest image;
        CanManagementPeer peer;
        uint32_t token;
        uint16_t command;
        uint8_t used;
        uint8_t node;
        uint8_t tid;
    } command;

    struct
    {
        CanManagementPeer peer;
        uint8_t wire[48];
        uint16_t size;
        uint8_t node;
        uint8_t tid;
        uint8_t valid;
    } reply;
} TargetState;

static TargetState *target;
static HalLock *lock;

static uint8_t samePeer(const CanManagementPeer *a, const CanManagementPeer *b)
{
    return a->unique_id == b->unique_id && a->lifetime == b->lifetime && a->node == b->node;
}

static uint8_t sameImage(const FirmwareManifest *a, const FirmwareManifest *b)
{
    return a->size == b->size && !memcmp(a->sha256, b->sha256, 32) &&
           !strcmp(a->hardware, b->hardware) && !strcmp(a->version, b->version);
}

static void respond(uint8_t node, uint8_t tid, uint32_t token, const CanManagementPeer *peer,
                    uint8_t status, ErrorCode error, const uint8_t *proof)
{
    uavcan_node_ExecuteCommand_Response_1_3 response = {0};
    response.status = status;
    if (proof)
    {
        response.output.count = 36;
        memcpy(response.output.elements, proof, 36);
    }
    else if (error != ERR_OK)
    {
        response.output.count = 2;
        response.output.elements[0] = (uint8_t)error;
        response.output.elements[1] = (uint8_t)(error >> 8);
    }
    uint8_t wire[48];
    size_t size = sizeof wire;
    if (uavcan_node_ExecuteCommand_Response_1_3_serialize_(&response, wire, &size) < 0)
    {
        return;
    }
    hal_lock(lock);
    target->reply.valid = peer != NULL;
    if (peer)
    {
        target->reply.peer = *peer;
        target->reply.node = node;
        target->reply.tid = tid;
        target->reply.size = (uint16_t)size;
        memcpy(target->reply.wire, wire, size);
    }
    hal_unlock(lock);
    (void)can_bridge_respond_tagged(node, EXECUTE_SERVICE, tid, token, wire, (uint16_t)size);
}

static void repeat(uint8_t node, uint8_t tid)
{
    uint32_t token = can_bridge_response_token(node, EXECUTE_SERVICE, tid);
    if (!token)
    {
        return;
    }
    CanManagementPeer peer;
    uint8_t wire[48];
    uint16_t size = 0;
    ErrorCode known = can_bridge_management_source(node, &peer);
    hal_lock(lock);
    if (known == ERR_OK && target->reply.valid && target->reply.node == node &&
        target->reply.tid == tid && samePeer(&peer, &target->reply.peer))
    {
        size = target->reply.size;
        memcpy(wire, target->reply.wire, size);
    }
    hal_unlock(lock);
    if (size)
    {
        (void)can_bridge_respond_tagged(node, EXECUTE_SERVICE, tid, token, wire, size);
    }
}

static void command(uint8_t node, const uint8_t *wire, uint16_t length, uint8_t tid)
{
    uint32_t token = can_bridge_response_token(node, EXECUTE_SERVICE, tid);
    if (!token)
    {
        return;
    }
    uavcan_node_ExecuteCommand_Request_1_3 request;
    size_t size = length;
    FirmwareManifest image;
    CanManagementPeer peer;
    uint8_t status = uavcan_node_ExecuteCommand_Response_1_3_STATUS_BAD_PARAMETER;
    ErrorCode error = ERR_OK;
    if (!wire || length < 3 ||
        uavcan_node_ExecuteCommand_Request_1_3_deserialize_(&request, wire, &size) < 0 ||
        length != 3 + request.parameter.count)
    {
        goto rejected;
    }
    if (request.command != 65533 && request.command != FW_CONFIRM_COMMAND)
    {
        status = uavcan_node_ExecuteCommand_Response_1_3_STATUS_BAD_COMMAND;
        goto rejected;
    }
    if (can_bridge_management_source(node, &peer) != ERR_OK)
    {
        /* After reboot discovery must re-establish the controller identity.
         * Never expose proof or admit an update until it does; queries may retry. */
        if (request.command == FW_CONFIRM_COMMAND)
        {
            status = uavcan_node_ExecuteCommand_Response_1_3_STATUS_BAD_STATE;
        }
        else
        {
            status = uavcan_node_ExecuteCommand_Response_1_3_STATUS_NOT_AUTHORIZED;
        }
        goto rejected;
    }
    error = firmware_manifest_parse(
        request.parameter.elements, (uint16_t)request.parameter.count, &image);
    if (error != ERR_OK)
    {
        goto rejected;
    }
    if (strcmp(image.hardware, FIRMWARE_HARDWARE))
    {
        error = FW_HARDWARE_MISMATCH;
        goto rejected;
    }
    hal_lock(lock);
    if (!target->command.used)
    {
        target->command.image = image;
        target->command.peer = peer;
        target->command.token = token;
        target->command.command = request.command;
        target->command.node = node;
        target->command.tid = tid;
        target->command.used = 1;
        hal_unlock(lock);
        return;
    }
    hal_unlock(lock);
    status = uavcan_node_ExecuteCommand_Response_1_3_STATUS_BAD_STATE;
rejected:
    respond(node, tid, token, NULL, status, error, NULL);
}

static void fileReply(uint8_t node, const uint8_t *wire, uint16_t length, uint8_t tid)
{
    CanManagementPeer peer;
    ErrorCode known = can_bridge_management_source(node, &peer);
    hal_lock(lock);
    if (target->active && target->pending && node == target->controller.node &&
        tid == target->expectedTid && known == ERR_OK && samePeer(&peer, &target->controller))
    {
        target->pending = 0;
        target->received = 1;
        target->file_size = 0;
        if (wire && length <= sizeof target->fileWire)
        {
            target->file_size = length;
            memcpy(target->fileWire, wire, length);
        }
    }
    hal_unlock(lock);
}

ErrorCode firmware_target_init(void)
{
    target = NULL;
    lock = NULL;
    ErrorCode err = hal_big_alloc(sizeof *target, (void **)&target);
    if (err != ERR_OK)
    {
        return err;
    }
    memset(target, 0, sizeof *target);
    err = hal_lock_create(&lock);
    if (err == ERR_OK)
    {
        err = firmware_proof_init(&target->proof);
    }
    return err;
}

ErrorCode firmware_target_can_init(void)
{
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
    return can_bridge_serve_replay(
        EXECUTE_SERVICE, uavcan_node_ExecuteCommand_Request_1_3_EXTENT_BYTES_, command, repeat);
}

void firmware_target_failed(ErrorCode error)
{
    if (!lock)
    {
        return;
    }
    hal_lock(lock);
    uint8_t pending = target->pending;
    uint8_t node = target->controller.node;
    uint8_t tid = target->expectedTid;
    target->active = target->pending = target->received = 0;
    target->error = error;
    hal_unlock(lock);
    if (pending)
    {
        (void)can_bridge_cancel_request_tagged(node, FILE_SERVICE, tid);
    }
}

void firmware_target_round(uint8_t healthy)
{
    if (!lock)
    {
        return;
    }
    if (firmware_proof_needs_round(&target->proof))
    {
        (void)firmware_proof_round(&target->proof, healthy);
    }
    FirmwareManifest image;
    CanManagementPeer peer;
    uint32_t token = 0;
    uint16_t code = 0;
    uint8_t node = 0;
    uint8_t tid = 0;
    hal_lock(lock);
    if (target->command.used)
    {
        image = target->command.image;
        peer = target->command.peer;
        token = target->command.token;
        code = target->command.command;
        node = target->command.node;
        tid = target->command.tid;
        target->command.used = 0;
    }
    hal_unlock(lock);
    if (!token)
    {
        return;
    }
    CanManagementPeer current;
    if (can_bridge_management_source(node, &current) != ERR_OK || !samePeer(&peer, &current))
    {
        can_bridge_abandon_response(node, EXECUTE_SERVICE, tid, token);
        return;
    }
    /* Expired permits must never admit a fresh stop/erase operation. */
    if (can_bridge_response_token(node, EXECUTE_SERVICE, tid) != token)
    {
        return;
    }
    uint8_t status = uavcan_node_ExecuteCommand_Response_1_3_STATUS_BAD_STATE;
    uint8_t proof[36];
    ErrorCode err = ERR_OK;
    if (code == 65533)
    {
        if (target->active)
        {
            if (samePeer(&peer, &target->controller) && sameImage(&image, &target->image))
            {
                status = 0;
            }
        }
        else
        {
            err = firmware_update_begin_from_can(&image);
            if (err == ERR_OK)
            {
                hal_lock(lock);
                target->image = image;
                target->controller = peer;
                target->active = 1;
                target->pending = target->received = target->attempts = target->eof = 0;
                target->error = ERR_OK;
                target->deadline = hal_time_us() + UPDATE_TIMEOUT_US;
                hal_unlock(lock);
                status = 0;
            }
            else if (err != PRG_STATE_NOT_ALLOWED && err != HAL_BUSY)
            {
                status = uavcan_node_ExecuteCommand_Response_1_3_STATUS_FAILURE;
            }
        }
        respond(node, tid, token, &peer, status, err, NULL);
    }
    else
    {
        if (!target->active)
        {
            if (target->error != ERR_OK && sameImage(&image, &target->image))
            {
                err = target->error;
            }
            else
            {
                err = firmware_proof_query(&target->proof, &image, proof);
                uint8_t slot;
                uint8_t trial;
                uint8_t failed;
                if (err == HAL_BUSY && hal_boot_info(&slot, &trial, &failed) == ERR_OK && failed &&
                    target->proof.size == image.size &&
                    !memcmp(target->proof.expected, image.sha256, 32))
                {
                    err = FW_BOOT_FAILED;
                }
            }
            if (err == ERR_OK)
            {
                status = 0;
            }
            else if (err != HAL_BUSY)
            {
                status = uavcan_node_ExecuteCommand_Response_1_3_STATUS_FAILURE;
            }
        }
        ErrorCode selectedError;
        if (err == HAL_BUSY)
        {
            selectedError = ERR_OK;
        }
        else
        {
            selectedError = err;
        }
        const uint8_t *selectedProof;
        if (status == 0)
        {
            selectedProof = proof;
        }
        else
        {
            selectedProof = NULL;
        }
        respond(node, tid, token, &peer, status, selectedError, selectedProof);
    }
}

ErrorCode firmware_target_file_round(FirmwareWriter *writer)
{
    if (!lock || !writer)
    {
        return HAL_INVALID_PARAM;
    }
    if (!target->active)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    uint64_t now = hal_time_us();
    if (now >= target->deadline)
    {
        return FW_TRANSFER_INTERRUPTED;
    }
    CanManagementPeer peer;
    if (can_bridge_management_peer(target->controller.unique_id, &peer) != ERR_OK ||
        !samePeer(&peer, &target->controller))
    {
        return FW_TRANSFER_INTERRUPTED;
    }
    uint8_t wire[260];
    uint8_t received;
    uint8_t pending;
    uint16_t length;
    hal_lock(lock);
    received = target->received;
    pending = target->pending;
    length = target->file_size;
    if (received)
    {
        memcpy(wire, target->fileWire, length);
        target->received = 0;
    }
    uint8_t expired = pending && now >= target->readDeadline;
    if (expired)
    {
        target->pending = 0;
        received = 1;
        length = 0;
    }
    uint8_t tid = target->expectedTid;
    hal_unlock(lock);
    if (expired)
    {
        (void)can_bridge_cancel_request_tagged(peer.node, FILE_SERVICE, tid);
    }
    if (received)
    {
        if (!length)
        {
            if (target->attempts >= 3)
            {
                return FW_TRANSFER_INTERRUPTED;
            }
        }
        else
        {
            uavcan_file_Read_Response_1_1 response;
            size_t size = length;
            if (length < 4 ||
                uavcan_file_Read_Response_1_1_deserialize_(&response, wire, &size) < 0 ||
                length != 4 + response.data.value.count)
            {
                return FW_INVALID_IMAGE;
            }
            if (response._error.value)
            {
                return FW_TRANSFER_INTERRUPTED;
            }
            uint32_t n = (uint32_t)response.data.value.count;
            if (writer->received > writer->size || n > writer->size - writer->received ||
                (n < 256 && writer->received + n != writer->size))
            {
                return FW_INVALID_IMAGE;
            }
            if (n)
            {
                ErrorCode err = firmware_writer_chunk(
                    writer, writer->next_index, response.data.value.elements, n);
                if (err != ERR_OK)
                {
                    return err;
                }
            }
            target->attempts = 0;
            if (n < 256)
            {
                target->eof = 1;
                return ERR_OK;
            }
        }
    }
    else if (pending)
    {
        return HAL_BUSY;
    }
    if (target->eof)
    {
        return ERR_OK;
    }
    uavcan_file_Read_Request_1_1 request = {0};
    request.offset = writer->received;
    char path[FW_IMAGE_PATH_MAX + 1];
    uint16_t path_length;
    ErrorCode err = firmware_manifest_path(&target->image, path, sizeof path, &path_length);
    if (err != ERR_OK)
    {
        return err;
    }
    request.path.path.count = path_length;
    memcpy(request.path.path.elements, path, path_length);
    uint8_t requestWire[261];
    size_t size = sizeof requestWire;
    if (uavcan_file_Read_Request_1_1_serialize_(&request, requestWire, &size) < 0)
    {
        return FW_INVALID_IMAGE;
    }
    hal_lock(lock);
    err = can_bridge_request_tagged(peer.node,
                                    FILE_SERVICE,
                                    7,
                                    requestWire,
                                    (uint16_t)size,
                                    500,
                                    fileReply,
                                    &target->expectedTid);
    if (err == ERR_OK)
    {
        target->pending = 1;
        target->attempts++;
        target->readDeadline = now + READ_TIMEOUT_US;
    }
    hal_unlock(lock);
    if (err == ERR_OK || err == HAL_BUSY || err == CAN_QUEUE_FULL)
    {
        return HAL_BUSY;
    }
    else
    {
        return err;
    }
}
