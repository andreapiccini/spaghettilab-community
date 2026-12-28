/** FW-01: actual Flow framing/dispatch, Runtime barrier, flash and boot HAL. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "firmware_update.h"
#include "entry.h"
#include "program_manager.h"
#include "mode_manager.h"
#include "scheduler.h"
#include "internal_bus.h"
#include "sim_control.h"
#include "message_codec.h"
#include "hal_storage.h"
#include "sha256.h"
#include "crc32.h"
#include "decisions.h"
#include "error_codes.h"
#include "settings.h"
#include "system_tables.h"
#include "counter_sbp.h"
#include "can_bridge.h"
static sbb_Frame tx;
static sbb_Frame rx;
static uint64_t selectedDestination;
static uint8_t powerRegs[16];
static uint8_t input[8192];
static uint8_t image[10240];
static unsigned input_len;
static unsigned request_id;
static uint16_t replies[2048];
static uint16_t errors[2048];
static uint32_t ackNext[2048];

static void pump(void)
{
    for (unsigned n = 0; n < 12; n++)
    {
        simStep(CONTEXT_COMM);
    }
    input_len += simUsbTake(input + input_len, sizeof input - input_len);
    unsigned at = 0;

    while (at < input_len)
    {
        unsigned end = at;

        while (end < input_len && input[end])
        {
            end++;
        }
        if (end == input_len)
        {
            break;
        }
        if (end > at)
        {
            uint8_t raw[600];
            uint16_t size;
            TEST_ASSERT_EQUAL(ERR_OK,
                              message_codec_unframe(input + at, end - at, raw, sizeof raw, &size));
            TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, size, &rx));
            if (rx.request_id)
            {
                TEST_ASSERT_LESS_THAN(2048, rx.request_id);
                replies[rx.request_id] = rx.which_body;
                if (rx.which_body == sbb_Frame_result_tag)
                {
                    errors[rx.request_id] = (uint16_t)rx.body.result.error;
                }
                if (rx.which_body == sbb_Frame_ack_tag)
                {
                    ackNext[rx.request_id] = rx.body.ack.next_index;
                }
            }
        }
        at = end + 1;
    }
    memmove(input, input + at, input_len - at);
    input_len -= at;
}

static void transmit(void)
{
    uint8_t raw[600];
    uint8_t wire[620];
    uint16_t size;
    uint16_t framed;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &size));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, size, wire, sizeof wire, &framed));
    simUsbInject(wire, framed);
    pump();
}

static uint32_t send(void)
{
    tx.request_id = ++request_id;
    tx.target_board = selectedDestination;
    transmit();
    return request_id;
}

static void hello(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    uint64_t saved = selectedDestination;
    selectedDestination = 0;
    uint32_t id = send();
    selectedDestination = saved;
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, replies[id]);
}

static void drive(unsigned us)
{
    for (unsigned elapsed = 0; elapsed < us; elapsed += 1000)
    {
        simAdvanceUs(1000);

        for (unsigned n = 0; n < 8; n++)
        {
            simStep(CONTEXT_SAFETY);
            simStep(CONTEXT_RUNTIME);
        }
        simStep(CONTEXT_CAN);
        simStep(CONTEXT_SYSTEM);
        pump();
    }
}

static BoardMode mode(void)
{
    BoardMode mode;
    TEST_ASSERT_EQUAL(ERR_OK, mode_manager_current(&mode));
    return mode;
}

static void bootUnchanged(void)
{
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_info(&slot, &trial, &failed));
    TEST_ASSERT_EQUAL(0, slot);
    TEST_ASSERT_EQUAL(0, trial);
    TEST_ASSERT_FALSE(simRestartRequested());
}

static void result(uint32_t id, ErrorCode code)
{
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, replies[id]);
    TEST_ASSERT_EQUAL(code, errors[id]);
}

static void startFirmware(void)
{
    memset(powerRegs, 0, sizeof powerRegs);
    powerRegs[4] = 0x0a;
    powerRegs[5] = 0x50;
    powerRegs[8] = 6;
    powerRegs[9] = 0x40;
    TEST_ASSERT_EQUAL(ERR_OK,
                      simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, powerRegs, sizeof powerRegs));
    simAddBackboneExpanders();
    firmware_start();
    /* Real acquisition must precede deployment; UNKNOWN never grants flash IO. */
    drive(20000);
}

void setUp(void)
{
    test_reset_all();
    input_len = request_id = 0;
    selectedDestination = 0;
    memset(replies, 0, sizeof replies);
    memset(errors, 0xff, sizeof errors);
    memset(ackNext, 0, sizeof ackNext);
    startFirmware();
    hello();

    for (unsigned i = 0; i < sizeof image; i++)
    {
        image[i] = (uint8_t)(i * 19 + 37);
    }
}

void tearDown(void)
{
}

static uint32_t beginImage(uint32_t size, const char *hardware, uint8_t badSha)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_firmware_begin_tag;
    tx.body.firmware_begin.total_size = size;
    strcpy(tx.body.firmware_begin.hardware, hardware);
    strcpy(tx.body.firmware_begin.version, "1.2.3");
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, image, sizeof image);
    sha256_final(&sha, tx.body.firmware_begin.sha256);
    if (badSha)
    {
        tx.body.firmware_begin.sha256[0] ^= 1;
    }
    return send();
}

static void receiving(uint8_t badSha)
{
    uint32_t id = beginImage(sizeof image, FIRMWARE_HARDWARE, badSha);
    TEST_ASSERT_EQUAL(0, replies[id]); /* Runtime has not confirmed isolation. */
    drive(100000);
    result(id, ERR_OK);
    TEST_ASSERT_EQUAL(BOARD_MODE_UPDATING, mode());
    TEST_ASSERT_TRUE(firmware_update_active());

    for (unsigned row = 0; row < 16; row++)
    {
        TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(row));
    }
}

static void chunks(void)
{
    for (uint32_t offset = 0; offset < sizeof image; offset += 512)
    {
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_firmware_chunk_tag;
        tx.body.firmware_chunk.index = offset / 512;
        tx.body.firmware_chunk.data.size = 512;
        memcpy(tx.body.firmware_chunk.data.bytes, image + offset, 512);
        tx.body.firmware_chunk.crc32 = crc32_update(0, image + offset, 512);
        uint32_t id = send();
        TEST_ASSERT_EQUAL(sbb_Frame_ack_tag, replies[id]);
        TEST_ASSERT_EQUAL(offset / 512 + 1, ackNext[id]);
        if (!offset)
        {
            transmit();
            TEST_ASSERT_EQUAL(sbb_Frame_ack_tag, replies[id]);
            TEST_ASSERT_EQUAL(1, ackNext[id]);
        }
    }
}

static uint32_t endImage(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_firmware_end_tag;
    return send();
}

static void test_valid_image_commits_trial_and_restarts_after_reply_delay(void)
{
    receiving(0);
    chunks();
    uint32_t id = endImage();
    drive(10000);
    result(id, ERR_OK);
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_info(&slot, &trial, &failed));
    TEST_ASSERT_EQUAL(0, slot);
    TEST_ASSERT_EQUAL(0, trial);
    TEST_ASSERT_FALSE(simRestartRequested());
    uint8_t stored[sizeof image];
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_FW_1, 0, stored, sizeof stored));
    TEST_ASSERT_EQUAL_MEMORY(image, stored, sizeof image);
    drive(80000);
    TEST_ASSERT_FALSE(simRestartRequested());
    drive(20000);
    TEST_ASSERT_TRUE(simRestartRequested());
    simRestart();
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_info(&slot, &trial, &failed));
    TEST_ASSERT_EQUAL(1, slot);
    TEST_ASSERT_EQUAL(1, trial);
}

static void test_rejects_wrong_hardware_and_oversize_without_erasing(void)
{
    uint8_t marker[8] = {0};
    hal_storage_write(PARTITION_FW_1, 0, marker, sizeof marker);
    result(beginImage(sizeof image, "different", 0), FW_HARDWARE_MISMATCH);
    result(beginImage(1536u * 1024u + 1, FIRMWARE_HARDWARE, 0), FW_INVALID_IMAGE);
    TEST_ASSERT_FALSE(firmware_update_active());
    TEST_ASSERT_EQUAL(BOARD_MODE_IDLE, mode());
    uint8_t stored[8];
    hal_storage_read(PARTITION_FW_1, 0, stored, sizeof stored);
    TEST_ASSERT_EQUAL_MEMORY(marker, stored, sizeof marker);
    bootUnchanged();
}

static void test_bad_sha_releases_barrier_and_keeps_old_boot(void)
{
    receiving(1);
    chunks();
    uint32_t id = endImage();
    drive(100000);
    result(id, FW_INVALID_IMAGE);
    TEST_ASSERT_FALSE(firmware_update_active());
    TEST_ASSERT_FALSE(program_manager_reconfiguring());
    TEST_ASSERT_EQUAL(BOARD_MODE_IDLE, mode());
    bootUnchanged();
}

static void test_disconnect_aborts_and_new_session_can_restart_transfer(void)
{
    receiving(0);
    simUsbConnect(0);
    pump();
    drive(100000);
    TEST_ASSERT_FALSE(firmware_update_active());
    TEST_ASSERT_FALSE(program_manager_reconfiguring());
    bootUnchanged();
    simUsbConnect(1);
    pump();
    hello();
    receiving(0);
    chunks();
    uint32_t id = endImage();
    drive(10000);
    result(id, ERR_OK);
}

static void test_new_hello_aborts_old_session_without_old_reply(void)
{
    uint32_t id = beginImage(sizeof image, FIRMWARE_HARDWARE, 0);
    TEST_ASSERT_EQUAL(0, replies[id]);
    hello();
    drive(100000);
    TEST_ASSERT_EQUAL(0, replies[id]);
    TEST_ASSERT_FALSE(firmware_update_active());
    TEST_ASSERT_FALSE(program_manager_reconfiguring());
    bootUnchanged();
}

static void test_bad_isolation_never_erases_candidate(void)
{
    uint8_t marker[8] = {0};
    hal_storage_write(PARTITION_FW_1, 0, marker, sizeof marker);
    simOverrideGateReadback(2, GATES_VCC, 1);
    uint32_t id = beginImage(sizeof image, FIRMWARE_HARDWARE, 0);
    drive(600000);
    result(id, ROW_CHANGE_FAILED);
    uint8_t stored[8];
    hal_storage_read(PARTITION_FW_1, 0, stored, sizeof stored);
    TEST_ASSERT_EQUAL_MEMORY(marker, stored, sizeof marker);
    bootUnchanged();
    ProgramExecution execution;
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_execution(&execution));
    TEST_ASSERT_FALSE(execution.executing);
}

static void test_bad_crc_does_not_consume_chunk_index(void)
{
    receiving(0);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_firmware_chunk_tag;
    tx.body.firmware_chunk.data.size = 512;
    memcpy(tx.body.firmware_chunk.data.bytes, image, 512);
    uint32_t id = send();
    TEST_ASSERT_EQUAL(sbb_Frame_error_tag, replies[id]);
    tx.body.firmware_chunk.crc32 = crc32_update(0, image, 512);
    id = send();
    TEST_ASSERT_EQUAL(sbb_Frame_ack_tag, replies[id]);
    TEST_ASSERT_EQUAL(1, ackNext[id]);
    bootUnchanged();
}

static void installCounter(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_begin_tag;
    tx.body.load_begin.total_size = sizeof counter_sbp;
    tx.body.load_begin.isa_major = 1;
    tx.body.load_begin.api_level = 1;
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, counter_sbp, sizeof counter_sbp);
    sha256_final(&sha, tx.body.load_begin.sha256);
    strcpy(tx.body.load_begin.name, "preserve");
    uint32_t id = send();
    result(id, ERR_OK);

    for (unsigned offset = 0; offset < sizeof counter_sbp; offset += 512)
    {
        unsigned n = sizeof counter_sbp - offset;
        if (n > 512)
        {
            n = 512;
        }
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_load_chunk_tag;
        tx.body.load_chunk.index = offset / 512;
        tx.body.load_chunk.data.size = n;
        memcpy(tx.body.load_chunk.data.bytes, counter_sbp + offset, n);
        tx.body.load_chunk.crc32 = crc32_update(0, counter_sbp + offset, n);
        id = send();
        TEST_ASSERT_EQUAL(sbb_Frame_ack_tag, replies[id]);
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_end_tag;
    id = send();
    result(id, ERR_OK);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_start_tag;
    id = send();

    /* Keep this same real Flow session alive during the package trial. */
    for (unsigned i = 0; i < 6; i++)
    {
        drive(900000);
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_ping_tag;
        send();
    }
    result(id, ERR_OK);
    TEST_ASSERT_EQUAL(BOARD_MODE_NORMAL, mode());
}

static void test_running_program_is_preserved_and_stays_stopped_on_bad_image(void)
{
    installCounter();
    uint32_t busEpoch = internal_bus_program_epoch();
    receiving(1);
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(busEpoch, internal_bus_program_epoch());
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_start_tag;
    result(send(), PRG_STATE_NOT_ALLOWED);
    chunks();
    uint32_t id = endImage();
    drive(100000);
    result(id, FW_INVALID_IMAGE);
    TEST_ASSERT_EQUAL(BOARD_MODE_STANDBY, mode());
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
    uint8_t bytes[sizeof counter_sbp];
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_PKG_0, 0, bytes, sizeof bytes));
    TEST_ASSERT_EQUAL_MEMORY(counter_sbp, bytes, sizeof bytes);
    uint8_t slot;
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_PACKAGE_ACTIVE_SLOT, &slot, 1, &size));
    TEST_ASSERT_EQUAL(0, slot);
    bootUnchanged();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_start_tag;
    id = send();
    drive(100000);
    result(id, ERR_OK);
    TEST_ASSERT_TRUE(scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(BOARD_MODE_NORMAL, mode());
}

static void test_standby_program_can_update_without_being_started(void)
{
    installCounter();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_stop_tag;
    uint32_t id = send();
    drive(100000);
    result(id, ERR_OK);
    TEST_ASSERT_EQUAL(BOARD_MODE_STANDBY, mode());
    receiving(0);
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
    chunks();
    id = endImage();
    drive(10000);
    result(id, ERR_OK);
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
}

static void test_storage_failure_and_incomplete_end_keep_old_boot(void)
{
    uint32_t id = beginImage(sizeof image, FIRMWARE_HARDWARE, 0);
    simStorageFailNext(0, 1, 0);
    drive(100000);
    result(id, HAL_IO);
    bootUnchanged();
    TEST_ASSERT_FALSE(firmware_update_active());
    receiving(0);
    id = endImage();
    drive(100000);
    result(id, FW_INVALID_IMAGE);
    bootUnchanged();
    TEST_ASSERT_FALSE(firmware_update_active());
    TEST_ASSERT_FALSE(program_manager_reconfiguring());
}

static void test_disconnect_after_commit_still_restarts_into_trial(void)
{
    receiving(0);
    chunks();
    uint32_t id = endImage();
    drive(10000);
    result(id, ERR_OK);
    simUsbConnect(0);
    pump();
    drive(110000);
    TEST_ASSERT_TRUE(simRestartRequested());
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_info(&slot, &trial, &failed));
    TEST_ASSERT_EQUAL(0, slot);
    TEST_ASSERT_EQUAL(0, trial);
    simRestart();
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_info(&slot, &trial, &failed));
    TEST_ASSERT_EQUAL(1, slot);
    TEST_ASSERT_EQUAL(1, trial);
}

static void test_saved_dormant_program_stays_dormant_after_update_abort(void)
{
    installCounter();
    uint8_t safe = 1;
    TEST_ASSERT_EQUAL(ERR_OK, settings_write(SETTING_NEXT_BOOT_SAFE, &safe, 1, LOG_SOURCE_SYSTEM));
    simRestart();
    input_len = 0;
    startFirmware();
    hello();
    TEST_ASSERT_EQUAL(BOARD_MODE_SAFE, mode());
    ProgramExecution execution;
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_execution(&execution));
    TEST_ASSERT_FALSE(execution.loaded);
    TEST_ASSERT_FALSE(execution.executing);
    receiving(1);
    chunks();
    uint32_t id = endImage();
    drive(100000);
    result(id, FW_INVALID_IMAGE);
    TEST_ASSERT_EQUAL(BOARD_MODE_IDLE, mode());
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_execution(&execution));
    TEST_ASSERT_FALSE(execution.loaded);
    TEST_ASSERT_FALSE(execution.executing);
    TEST_ASSERT_EQUAL(PACKAGE_EMPTY, execution.state);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_start_tag;
    result(send(), PRG_STATE_NOT_ALLOWED);
    uint8_t slot;
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_PACKAGE_ACTIVE_SLOT, &slot, 1, &size));
    TEST_ASSERT_EQUAL(0, slot);
    bootUnchanged();
}

static void warmupAndConfirmRemote(void)
{
    for (unsigned i = 0; i < 4; i++)
    {
        drive(900000);
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_ping_tag;
        send();
    }
    uint8_t node;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_node_id(&node));
    uint8_t selectedNode;
    if (node == 2)
    {
        selectedNode = 3;
    }
    else
    {
        selectedNode = 2;
    }
    TEST_ASSERT_EQUAL(ERR_OK,
                      can_bridge_confirm_management_peer(1, 200, selectedNode, hal_time_us()));
}

static void test_remote_upload_is_staged_on_gateway_and_cannot_reboot_it_without_proof(void)
{
    warmupAndConfirmRemote();
    selectedDestination = 200;
    receiving(0);
    chunks();
    uint32_t id = endImage();
    drive(10000);
    TEST_ASSERT_EQUAL(0, replies[id]);
    bootUnchanged();
    uint8_t stored[sizeof image];
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_FW_1, 0, stored, sizeof stored));
    TEST_ASSERT_EQUAL_MEMORY(image, stored, sizeof image);
    TEST_ASSERT_EQUAL(BOARD_MODE_UPDATING, mode());
}

static void test_unknown_remote_and_ambiguous_plan_do_not_erase(void)
{
    uint8_t marker[8] = {0};
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_FW_1, 0, marker, sizeof marker));
    selectedDestination = 999;
    result(beginImage(sizeof image, FIRMWARE_HARDWARE, 0), COM_UNKNOWN_BOARD);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_firmware_begin_tag;
    tx.body.firmware_begin.total_size = sizeof image;
    strcpy(tx.body.firmware_begin.hardware, FIRMWARE_HARDWARE);
    tx.body.firmware_begin.boards_count = 1;
    tx.body.firmware_begin.boards[0] = 200;
    result(send(), COM_INVALID_MESSAGE);
    TEST_ASSERT_FALSE(firmware_update_active());
    bootUnchanged();
    uint8_t stored[8];
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_FW_1, 0, stored, sizeof stored));
    TEST_ASSERT_EQUAL_MEMORY(marker, stored, sizeof marker);
}

static void test_wrong_chunk_or_end_destination_does_not_consume_upload(void)
{
    warmupAndConfirmRemote();
    selectedDestination = 200;
    receiving(0);
    selectedDestination = 0;
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_firmware_chunk_tag;
    tx.body.firmware_chunk.data.size = 512;
    memcpy(tx.body.firmware_chunk.data.bytes, image, 512);
    tx.body.firmware_chunk.crc32 = crc32_update(0, image, 512);
    result(send(), PRG_STATE_NOT_ALLOWED);
    result(endImage(), PRG_STATE_NOT_ALLOWED);
    selectedDestination = 200;
    chunks();
    uint32_t id = endImage();
    drive(10000);
    TEST_ASSERT_EQUAL(0, replies[id]);
    bootUnchanged();
}

static void test_failed_image_record_prevents_slot_selection(void)
{
    receiving(0);
    chunks();
    simStorageFailNext(0, 0, 1);
    uint32_t id = endImage();
    drive(100000);
    result(id, HAL_IO);
    bootUnchanged();
    TEST_ASSERT_FALSE(firmware_update_active());
}

static void test_slow_finalization_keeps_comm_alive_and_defers_reply(void)
{
    receiving(0);
    chunks();
    simBootFinalizeDelay(2500000);
    uint32_t id = endImage();
    drive(10000);
    TEST_ASSERT_EQUAL(0, replies[id]);
    TEST_ASSERT_TRUE(firmware_update_active());

    for (unsigned i = 0; i < 24; i++)
    {
        drive(100000);
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_ping_tag;
        uint32_t ping = send();
        TEST_ASSERT_EQUAL(sbb_Frame_pong_tag, replies[ping]);
        TEST_ASSERT_FALSE(simRestartRequested());
        TEST_ASSERT_EQUAL(BOARD_MODE_UPDATING, mode());
    }
    drive(100000);
    result(id, ERR_OK);
    drive(110000);
    TEST_ASSERT_TRUE(simRestartRequested());
}

static void test_new_epoch_during_finalization_does_not_cancel_or_reply_to_old_end(void)
{
    receiving(0);
    chunks();
    simBootFinalizeDelay(2500000);
    uint32_t id = endImage();
    drive(10000);
    hello();
    drive(2550000);
    TEST_ASSERT_EQUAL(0, replies[id]);
    TEST_ASSERT_TRUE(firmware_update_active());
    drive(110000);
    TEST_ASSERT_TRUE(simRestartRequested());
    simRestart();
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    TEST_ASSERT_EQUAL(ERR_OK, hal_boot_info(&slot, &trial, &failed));
    TEST_ASSERT_EQUAL(1, slot);
    TEST_ASSERT_TRUE(trial);
}

static void test_disconnected_admitted_job_keeps_lease_and_restarts(void)
{
    receiving(0);
    chunks();
    simBootFinalizeDelay(2500000);
    uint32_t id = endImage();
    drive(10000);
    simUsbConnect(0);
    pump();
    drive(2550000);
    TEST_ASSERT_EQUAL(0, replies[id]);
    TEST_ASSERT_TRUE(firmware_update_active());
    TEST_ASSERT_EQUAL(BOARD_MODE_UPDATING, mode());
    drive(110000);
    TEST_ASSERT_TRUE(simRestartRequested());
}

static void test_finalization_allocation_failure_precedes_persistence(void)
{
    receiving(0);
    chunks();
    simBootFinalizeFailCreate(SYS_OUT_OF_MEMORY);
    uint32_t id = endImage();
    drive(100000);
    result(id, SYS_OUT_OF_MEMORY);
    bootUnchanged();
    TEST_ASSERT_FALSE(firmware_update_active());
    uint8_t bytes[48];
    uint16_t size;
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_kv_get(0x53, bytes, 48, &size));
}

static void test_finalization_deadline_triggers_safety_reset_without_success(void)
{
    receiving(0);
    chunks();
    simBootFinalizeDelay(31000000);
    uint32_t id = endImage();
    drive(10000);

    for (unsigned i = 0; i < 301 && !simRestartRequested(); i++)
    {
        drive(100000);
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_ping_tag;
        send();
    }
    TEST_ASSERT_TRUE(simRestartRequested());
    TEST_ASSERT_EQUAL(0, replies[id]);
    TEST_ASSERT_TRUE(firmware_update_active());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_slow_finalization_keeps_comm_alive_and_defers_reply);
    RUN_TEST(test_new_epoch_during_finalization_does_not_cancel_or_reply_to_old_end);
    RUN_TEST(test_disconnected_admitted_job_keeps_lease_and_restarts);
    RUN_TEST(test_finalization_allocation_failure_precedes_persistence);
    RUN_TEST(test_finalization_deadline_triggers_safety_reset_without_success);
    RUN_TEST(test_failed_image_record_prevents_slot_selection);
    RUN_TEST(test_remote_upload_is_staged_on_gateway_and_cannot_reboot_it_without_proof);
    RUN_TEST(test_unknown_remote_and_ambiguous_plan_do_not_erase);
    RUN_TEST(test_wrong_chunk_or_end_destination_does_not_consume_upload);
    RUN_TEST(test_saved_dormant_program_stays_dormant_after_update_abort);
    RUN_TEST(test_storage_failure_and_incomplete_end_keep_old_boot);
    RUN_TEST(test_disconnect_after_commit_still_restarts_into_trial);
    RUN_TEST(test_running_program_is_preserved_and_stays_stopped_on_bad_image);
    RUN_TEST(test_standby_program_can_update_without_being_started);
    RUN_TEST(test_valid_image_commits_trial_and_restarts_after_reply_delay);
    RUN_TEST(test_rejects_wrong_hardware_and_oversize_without_erasing);
    RUN_TEST(test_bad_sha_releases_barrier_and_keeps_old_boot);
    RUN_TEST(test_disconnect_aborts_and_new_session_can_restart_transfer);
    RUN_TEST(test_new_hello_aborts_old_session_without_old_reply);
    RUN_TEST(test_bad_isolation_never_erases_candidate);
    RUN_TEST(test_bad_crc_does_not_consume_chunk_index);
    return UNITY_END();
}
