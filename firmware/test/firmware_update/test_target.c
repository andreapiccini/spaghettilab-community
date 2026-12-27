/** FW-04 RPC boundary: real DSDL, writer, NVS and reboot; transport delivery explicit. */
#include <string.h>
#include "unity.h"
#include "firmware_target.h"
#include "can_bridge.h"
#include "sim_control.h"
#include "hal_platform_services.h"
#include "error_codes.h"
#include "uavcan/node/ExecuteCommand_1_3.h"
#include "uavcan/file/Read_1_1.h"
static FirmwareWriter writer;
static FirmwareManifest image;
static CanManagementPeer peer;
static CanHandler command_handler;
static CanHandler fileHandler;
static CanReplayHandler repeatHandler;
static unsigned begins;
static unsigned requests;
static unsigned responses;
static uint8_t active;
static uint8_t pending;
static uint8_t tid;
static uint8_t nextTid;
static uint8_t permitNode;
static uint8_t permitTid;
static uint32_t permit;
static uint32_t serial;
static uint16_t responseSize;
static uint16_t request_size;
static uint8_t responseWire[48];
static uint8_t requestWire[261];
static uint8_t bytes[512];

ErrorCode firmware_update_begin_from_can(const FirmwareManifest *m)
{
    if (active)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    ErrorCode err = firmware_writer_prepare(&writer, m->size, m->sha256);
    if (err == ERR_OK)
    {
        active = 1;
        begins++;
    }
    return err;
}

ErrorCode can_bridge_management_peer(uint64_t uid, CanManagementPeer *out)
{
    if (uid != peer.unique_id)
    {
        return COM_UNKNOWN_BOARD;
    }
    *out = peer;
    return ERR_OK;
}

ErrorCode can_bridge_management_source(uint8_t node, CanManagementPeer *out)
{
    if (node != peer.node)
    {
        return COM_UNKNOWN_BOARD;
    }
    *out = peer;
    return ERR_OK;
}

ErrorCode can_bridge_serve_replay(uint16_t service, uint16_t extent, CanHandler handler,
                                  CanReplayHandler repeat)
{
    TEST_ASSERT_EQUAL(435, service);
    TEST_ASSERT_EQUAL(300, extent);
    command_handler = handler;
    repeatHandler = repeat;
    return ERR_OK;
}

uint32_t can_bridge_response_token(uint8_t node, uint16_t service, uint8_t id)
{
    if (node == permitNode && id == permitTid && service == 435)
    {
        return permit;
    }
    else
    {
        return 0;
    }
}

ErrorCode can_bridge_respond_tagged(uint8_t node, uint16_t service, uint8_t id, uint32_t token,
                                    const uint8_t *wire, uint16_t size)
{
    TEST_ASSERT_EQUAL(435, service);
    if (node != permitNode || id != permitTid || !token || token != permit)
    {
        return HAL_UNKNOWN_ID;
    }
    TEST_ASSERT_LESS_OR_EQUAL(sizeof responseWire, size);
    memcpy(responseWire, wire, size);
    responseSize = size;
    responses++;
    permit = 0;
    return ERR_OK;
}

void can_bridge_abandon_response(uint8_t node, uint16_t service, uint8_t id, uint32_t token)
{
    if (node == permitNode && id == permitTid && service == 435 && token == permit)
    {
        permit = 0;
    }
}

ErrorCode can_bridge_request_tagged(uint8_t node, uint16_t service, uint8_t priority,
                                    const uint8_t *wire, uint16_t size, uint32_t timeout,
                                    CanHandler handler, uint8_t *id)
{
    TEST_ASSERT_EQUAL(peer.node, node);
    TEST_ASSERT_EQUAL(408, service);
    TEST_ASSERT_EQUAL(7, priority);
    TEST_ASSERT_EQUAL(500, timeout);
    if (pending)
    {
        return HAL_BUSY;
    }
    memcpy(requestWire, wire, size);
    request_size = size;
    tid = nextTid++ & 31;
    *id = tid;
    fileHandler = handler;
    pending = 1;
    requests++;
    return ERR_OK;
}

ErrorCode can_bridge_cancel_request_tagged(uint8_t node, uint16_t service, uint8_t id)
{
    if (pending && node == peer.node && service == 408 && id == tid)
    {
        pending = 0;
        return ERR_OK;
    }
    return HAL_UNKNOWN_ID;
}

static void roundOnce(void)
{
    firmware_target_round(1);
}

static void sendCommand(uint16_t code, const FirmwareManifest *m, uint8_t id)
{
    char path[139];
    uint16_t length;
    TEST_ASSERT_EQUAL(ERR_OK, firmware_manifest_path(m, path, sizeof path, &length));
    uavcan_node_ExecuteCommand_Request_1_3 request = {0};
    request.command = code;
    request.parameter.count = length;
    memcpy(request.parameter.elements, path, length);
    uint8_t wire[258];
    size_t size = sizeof wire;
    TEST_ASSERT_EQUAL(0, uavcan_node_ExecuteCommand_Request_1_3_serialize_(&request, wire, &size));
    permitNode = peer.node;
    permitTid = id;
    permit = ++serial;
    command_handler(peer.node, wire, (uint16_t)size, id);
}

static uavcan_node_ExecuteCommand_Response_1_3 response(void)
{
    uavcan_node_ExecuteCommand_Response_1_3 r;
    size_t size = responseSize;
    TEST_ASSERT_EQUAL(
        0, uavcan_node_ExecuteCommand_Response_1_3_deserialize_(&r, responseWire, &size));
    return r;
}

static void accept(void)
{
    sendCommand(65533, &image, 1);
    TEST_ASSERT_EQUAL(0, begins);
    roundOnce();
    TEST_ASSERT_EQUAL(0, response().status);
    TEST_ASSERT_EQUAL(1, begins);
    ErrorCode err;

    do
    {
        err = firmware_writer_erase(&writer);
    } while (err == HAL_BUSY);
    TEST_ASSERT_EQUAL(ERR_OK, err);
}

static uint64_t requestedOffset(void)
{
    uavcan_file_Read_Request_1_1 r;
    size_t size = request_size;
    TEST_ASSERT_EQUAL(0, uavcan_file_Read_Request_1_1_deserialize_(&r, requestWire, &size));
    char path[139];
    uint16_t length;
    TEST_ASSERT_EQUAL(ERR_OK, firmware_manifest_path(&image, path, sizeof path, &length));
    TEST_ASSERT_EQUAL(length, r.path.path.count);
    TEST_ASSERT_EQUAL_MEMORY(path, r.path.path.elements, length);
    return r.offset;
}

static void supply(const uint8_t *data, unsigned length)
{
    TEST_ASSERT_TRUE(pending);
    uavcan_file_Read_Response_1_1 r = {0};
    r.data.value.count = length;
    if (length)
    {
        memcpy(r.data.value.elements, data, length);
    }
    uint8_t wire[260];
    size_t size = sizeof wire;
    TEST_ASSERT_EQUAL(0, uavcan_file_Read_Response_1_1_serialize_(&r, wire, &size));
    pending = 0;
    fileHandler(peer.node, wire, (uint16_t)size, tid);
}

void setUp(void)
{
    simReset();
    memset(&writer, 0, sizeof writer);
    memset(&image, 0, sizeof image);
    image.size = sizeof bytes;
    strcpy(image.hardware, "backbone");

    for (unsigned i = 0; i < sizeof bytes; i++)
    {
        bytes[i] = (uint8_t)(i * 11 + 23);
    }
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, bytes, sizeof bytes);
    sha256_final(&sha, image.sha256);
    peer = (CanManagementPeer){.unique_id = 200, .node = 2, .lifetime = 1};
    active = pending = tid = nextTid = 0;
    begins = requests = responses = permit = serial = 0;
    responseSize = 0;
    TEST_ASSERT_EQUAL(ERR_OK, firmware_target_init());
    TEST_ASSERT_EQUAL(ERR_OK, firmware_target_can_init());
}

void tearDown(void)
{
}

static void test_command_defers_stop_and_retries_never_erase_twice(void)
{
    accept();
    sendCommand(65533, &image, 2);
    roundOnce();
    TEST_ASSERT_EQUAL(0, response().status);
    TEST_ASSERT_EQUAL(1, begins);
    permitNode = peer.node;
    permitTid = 2;
    permit = ++serial;
    repeatHandler(peer.node, 2);
    TEST_ASSERT_EQUAL(0, response().status);
    TEST_ASSERT_EQUAL(1, begins);
    peer.unique_id++;
    peer.lifetime++;
    sendCommand(65533, &image, 3);
    roundOnce();
    TEST_ASSERT_EQUAL(5, response().status);
    TEST_ASSERT_EQUAL(1, begins);
}

static void test_exact_multiple_requires_empty_eof_then_sha_and_trial_proof(void)
{
    accept();
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_target_file_round(&writer));
    TEST_ASSERT_EQUAL(0, requestedOffset());
    supply(bytes, 256);
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_target_file_round(&writer));
    TEST_ASSERT_EQUAL(256, writer.received);
    TEST_ASSERT_EQUAL(256, requestedOffset());
    supply(bytes + 256, 256);
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_target_file_round(&writer));
    TEST_ASSERT_EQUAL(512, requestedOffset());
    supply(NULL, 0);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_target_file_round(&writer));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_end(&writer));
    TEST_ASSERT_EQUAL(ERR_OK, firmwareProofSave(&writer));
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_slot(1, 1));
    simRestart();
    TEST_ASSERT_EQUAL(ERR_OK, firmware_target_init());
    TEST_ASSERT_EQUAL(ERR_OK, firmware_target_can_init());
    sendCommand(FW_CONFIRM_COMMAND, &image, 4);
    roundOnce();
    TEST_ASSERT_EQUAL(5, response().status);
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_confirm());
    sendCommand(FW_CONFIRM_COMMAND, &image, 5);
    roundOnce();
    TEST_ASSERT_EQUAL(0, response().status);
    TEST_ASSERT_EQUAL(36, response().output.count);
    TEST_ASSERT_EQUAL_MEMORY(image.sha256, response().output.elements + 4, 32);
}

static void test_three_timeouts_stop_at_same_offset_without_boot_selection(void)
{
    accept();
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_target_file_round(&writer));

    for (unsigned i = 0; i < 2; i++)
    {
        simAdvanceUs(500000);
        TEST_ASSERT_EQUAL(HAL_BUSY, firmware_target_file_round(&writer));
        TEST_ASSERT_EQUAL(0, requestedOffset());
    }
    simAdvanceUs(500000);
    TEST_ASSERT_EQUAL(FW_TRANSFER_INTERRUPTED, firmware_target_file_round(&writer));
    TEST_ASSERT_EQUAL(3, requests);
    firmware_target_failed(FW_TRANSFER_INTERRUPTED);
    sendCommand(FW_CONFIRM_COMMAND, &image, 4);
    roundOnce();
    TEST_ASSERT_EQUAL(1, response().status);
    TEST_ASSERT_EQUAL(2, response().output.count);
    TEST_ASSERT_EQUAL_HEX8(3, response().output.elements[0]);
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_info(&slot, &trial, &failed));
    TEST_ASSERT_EQUAL(0, slot);
    TEST_ASSERT_EQUAL(0, trial);
}

static void test_short_file_and_oversized_last_block_fail_closed(void)
{
    accept();
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_target_file_round(&writer));
    supply(bytes, 255);
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, firmware_target_file_round(&writer));
    TEST_ASSERT_EQUAL(0, writer.received);
}

static void test_changed_peer_lifetime_does_not_consume_file_response(void)
{
    accept();
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_target_file_round(&writer));
    peer.lifetime++;
    supply(bytes, 256);
    TEST_ASSERT_EQUAL(FW_TRANSFER_INTERRUPTED, firmware_target_file_round(&writer));
    TEST_ASSERT_EQUAL(0, writer.received);
}

static void test_wrong_hardware_and_expired_permit_never_start(void)
{
    strcpy(image.hardware, "other");
    sendCommand(65533, &image, 1);
    TEST_ASSERT_EQUAL(4, response().status);
    roundOnce();
    TEST_ASSERT_EQUAL(0, begins);
    strcpy(image.hardware, "backbone");
    sendCommand(65533, &image, 2);
    permit = 0;
    roundOnce();
    TEST_ASSERT_EQUAL(0, begins);
}

static void test_corrupt_content_never_verifies(void)
{
    accept();
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_target_file_round(&writer));
    bytes[0] ^= 1;
    supply(bytes, 256);
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_target_file_round(&writer));
    supply(bytes + 256, 256);
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_target_file_round(&writer));
    supply(NULL, 0);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_target_file_round(&writer));
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, firmware_writer_end(&writer));
}

static void shortImage(void)
{
    image.size = 257;
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, bytes, image.size);
    sha256_final(&sha, image.sha256);
}

static void test_partial_last_block_is_eof_without_an_extra_read(void)
{
    shortImage();
    accept();
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_target_file_round(&writer));
    supply(bytes, 256);
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_target_file_round(&writer));
    TEST_ASSERT_EQUAL(256, requestedOffset());
    supply(bytes + 256, 1);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_target_file_round(&writer));
    TEST_ASSERT_EQUAL(2, requests);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_writer_end(&writer));
}

static void test_oversized_last_block_never_writes_past_declared_image(void)
{
    shortImage();
    accept();
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_target_file_round(&writer));
    supply(bytes, 256);
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_target_file_round(&writer));
    supply(bytes + 256, 2);
    TEST_ASSERT_EQUAL(FW_INVALID_IMAGE, firmware_target_file_round(&writer));
    TEST_ASSERT_EQUAL(256, writer.received);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_command_defers_stop_and_retries_never_erase_twice);
    RUN_TEST(test_exact_multiple_requires_empty_eof_then_sha_and_trial_proof);
    RUN_TEST(test_three_timeouts_stop_at_same_offset_without_boot_selection);
    RUN_TEST(test_short_file_and_oversized_last_block_fail_closed);
    RUN_TEST(test_changed_peer_lifetime_does_not_consume_file_response);
    RUN_TEST(test_wrong_hardware_and_expired_permit_never_start);
    RUN_TEST(test_corrupt_content_never_verifies);
    RUN_TEST(test_partial_last_block_is_eof_without_an_extra_read);
    RUN_TEST(test_oversized_last_block_never_writes_past_declared_image);
    return UNITY_END();
}
