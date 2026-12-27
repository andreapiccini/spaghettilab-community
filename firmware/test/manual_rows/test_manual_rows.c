/** PRG-01..05: full Flow->flash->runtime->NVS lifecycle on simulated hardware. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "program_manager.h"
#include "entry.h"
#include "mode_manager.h"
#include "settings.h"
#include "row_manager.h"
#include "meter.h"
#include "hal_storage.h"
#include "sim_control.h"
#include "interpreter.h"
#include "internal_bus.h"
#include "message_codec.h"
#include "flow_channel.h"
#include "sha256.h"
#include "crc32.h"
#include "error_codes.h"
#include "system_tables.h"
#include "device_registry.h"
#include "scheduler.h"
#include "health_supervisor.h"
#include "hal_system.h"
static sbb_Frame tx;
static sbb_Frame rx;
static uint8_t input[8192];
static unsigned input_len;
static uint32_t request_id;
static uint32_t lastResultId;
static ErrorCode lastResult;

/* PRG-01: no direct loader calls; use the real comm queue and codec. */
static void pump(void)
{
    for (unsigned i = 0; i < 12; i++)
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
            uint16_t len;
            TEST_ASSERT_EQUAL(ERR_OK,
                              message_codec_unframe(input + at, end - at, raw, sizeof raw, &len));
            TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len, &rx));
            if (rx.which_body == sbb_Frame_result_tag)
            {
                lastResultId = rx.request_id;
                lastResult = (ErrorCode)rx.body.result.error;
            }
        }
        at = end + 1;
    }
    memmove(input, input + at, input_len - at);
    input_len -= at;
}

static void send(void)
{
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t len;
    uint16_t framed;
    tx.request_id = ++request_id;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &len));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, len, wire, sizeof wire, &framed));
    simUsbInject(wire, framed);
    pump();
}

static void hello(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
}

/* Healthy-board fixture: actual word registers used by power and alert setup. */
static uint8_t powerRegs[16];

static void boardSensor(void)
{
    memset(powerRegs, 0, sizeof powerRegs);
    powerRegs[4] = 0x0a;
    powerRegs[5] = 0x50;
    powerRegs[8] = 6;
    powerRegs[9] = 0x40;
    TEST_ASSERT_EQUAL(ERR_OK,
                      simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, powerRegs, sizeof powerRegs));
}

static void startFirmware(void)
{
    boardSensor();
    simAddBackboneExpanders();
    firmware_start();
}

void setUp(void)
{
    test_reset_all();
    input_len = request_id = lastResultId = 0;
    lastResult = 0xffff;
    startFirmware();
    hello();
}

void tearDown(void)
{
}

static void drive(unsigned us)
{
    for (unsigned n = 0; n < us; n += 1000)
    {
        simAdvanceUs(1000);

        for (unsigned j = 0; j < 4; j++)
        {
            simStep(CONTEXT_SAFETY);
            simStep(CONTEXT_RUNTIME);
        }
        pump();
    }
}

static RowStatus row(unsigned n)
{
    RowStatus s;
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_row_state(n, &s));
    return s;
}

static uint32_t change(unsigned n, unsigned mode)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_set_rows_tag;
    tx.body.set_rows.rows_count = 1;
    tx.body.set_rows.rows[0] = (sbb_RowRequest){n, mode};
    send();
    return request_id;
}

static void test_deferred_readback_and_free(void)
{
    drive(100000);
    uint32_t id = change(2, ROW_MODE_INPUT);
    TEST_ASSERT_NOT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(2).mode);
    drive(50000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    TEST_ASSERT_EQUAL(ROW_MODE_INPUT, row(2).mode);
    TEST_ASSERT_EQUAL(OWNER_FLOW, row(2).owner);
    id = change(2, ROW_MODE_FREE);
    drive(50000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(2).mode);
}

static void test_new_hello_cancels_queued_command_without_old_reply(void)
{
    drive(100000);
    uint32_t id = change(2, ROW_MODE_OUTPUT);
    hello();
    drive(100000);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(2).mode);
    TEST_ASSERT_NOT_EQUAL(id, lastResultId);
    id = change(2, ROW_MODE_INPUT);
    drive(50000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
}

static void test_disconnect_isolates_completed_and_partial_rows(void)
{
    drive(100000);
    change(2, ROW_MODE_OUTPUT);
    drive(50000);
    TEST_ASSERT_EQUAL(ROW_MODE_OUTPUT, row(2).mode);
    change(3, ROW_MODE_INPUT);
    simStep(CONTEXT_RUNTIME);
    simUsbConnect(0);
    pump();
    drive(100000);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(2).mode);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(3).mode);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_status());
}

static void test_invalid_batch_has_no_partial_side_effect(void)
{
    drive(100000);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_set_rows_tag;
    tx.body.set_rows.rows_count = 2;
    tx.body.set_rows.rows[0] = (sbb_RowRequest){2, ROW_MODE_OUTPUT};
    tx.body.set_rows.rows[1] = (sbb_RowRequest){16, ROW_MODE_INPUT};
    send();
    TEST_ASSERT_EQUAL(ROW_UNKNOWN, lastResult);
    drive(30000);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(2).mode);
    tx.body.set_rows.rows[1] = (sbb_RowRequest){2, ROW_MODE_INPUT};
    send();
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, lastResult);
    tx.body.set_rows.rows_count = 0;
    send();
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, lastResult);
}

static void test_mode_changes_before_execution_are_rechecked(void)
{
    drive(100000);
    uint32_t id = change(2, ROW_MODE_OUTPUT);
    uint32_t mode = BOARD_MODE_UPDATING;
    internal_bus_publish(TOPIC_BOARD_MODE, LOG_SOURCE_MODE_MANAGER, (uint8_t *)&mode, 4);
    simStep(CONTEXT_RUNTIME);
    pump();
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, lastResult);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(2).mode);
}

static void test_failed_readback_cleans_all_batch_rows(void)
{
    drive(100000);
    simSetRowMv(3, 1000);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_set_rows_tag;
    tx.body.set_rows.rows_count = 2;
    tx.body.set_rows.rows[0] = (sbb_RowRequest){2, ROW_MODE_OUTPUT};
    tx.body.set_rows.rows[1] = (sbb_RowRequest){3, ROW_MODE_GROUND};
    send();
    uint32_t id = request_id;
    drive(200000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_NOT_EQUAL(ERR_OK, lastResult);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(2).mode);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(3).mode);
}

static void test_update_and_factory_invalidate_queued_mutation(void)
{
    drive(100000);
    uint32_t id = change(2, ROW_MODE_OUTPUT);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_update_begin());
    drive(100000);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(2).mode);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, lastResult);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_update_poll());
    TEST_ASSERT_EQUAL(HAL_BUSY, program_manager_update_end());
    drive(100000);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_update_end());
    id = change(3, ROW_MODE_OUTPUT);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_factory_begin());
    drive(100000);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(3).mode);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, lastResult);
}

static void test_duplicate_pending_and_completed_request_are_idempotent(void)
{
    drive(100000);
    uint32_t id = change(2, ROW_MODE_INPUT);
    request_id--;
    send();
    TEST_ASSERT_NOT_EQUAL(id, lastResultId);
    drive(50000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    uint8_t bytes[8];
    uint8_t length;
    uint64_t before;
    uint64_t after;
    Quality quality;
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_read(TOPIC_ROW_CHANGED, bytes, &length, &before, &quality));
    request_id = id - 1;
    send();
    drive(30000);
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_read(TOPIC_ROW_CHANGED, bytes, &length, &after, &quality));
    TEST_ASSERT_EQUAL_UINT64(before, after);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
}

static void test_new_owner_must_wait_for_previous_rows_to_isolate(void)
{
    drive(100000);
    change(2, ROW_MODE_OUTPUT);
    drive(50000);
    hello();
    uint32_t blocked = change(3, ROW_MODE_INPUT);
    TEST_ASSERT_EQUAL(blocked, lastResultId);
    TEST_ASSERT_EQUAL(HAL_BUSY, lastResult);
    drive(100000);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(2).mode);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(3).mode);
    uint32_t id = change(3, ROW_MODE_INPUT);
    drive(50000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
}

static void test_full_sixteen_row_batch_and_foreign_owner(void)
{
    drive(100000);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_set_rows_tag;
    tx.body.set_rows.rows_count = 16;

    for (unsigned n = 0; n < 16; n++)
    {
        tx.body.set_rows.rows[n] = (sbb_RowRequest){n, ROW_MODE_INPUT};
    }
    send();
    uint32_t id = request_id;
    drive(300000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);

    for (unsigned n = 0; n < 16; n++)
    {
        TEST_ASSERT_EQUAL(ROW_MODE_INPUT, row(n).mode);
    }
    simUsbConnect(0);
    pump();
    drive(100000);
    hello();
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_configure_row(2, ROW_MODE_OUTPUT, OWNER_CAN, 0));
    drive(50000);
    id = change(2, ROW_MODE_INPUT);
    drive(50000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ROW_FORBIDDEN, lastResult);
    TEST_ASSERT_EQUAL(ROW_MODE_OUTPUT, row(2).mode);
    TEST_ASSERT_EQUAL(OWNER_CAN, row(2).owner);
}

static void test_usb_takeover_cancels_can_queued_command(void)
{
    drive(100000);
    simUsbConnect(0);
    pump();
    memset(&tx, 0, sizeof tx);
    tx.request_id = 77;
    tx.which_body = sbb_Frame_set_rows_tag;
    tx.body.set_rows.rows_count = 1;
    tx.body.set_rows.rows[0] = (sbb_RowRequest){2, ROW_MODE_OUTPUT};
    uint8_t raw[600];
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &size));
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_on_tunnel(25, raw, size));
    TEST_ASSERT_EQUAL(CHANNEL_CAN_TUNNEL, flow_channel_active_channel());
    hello();
    TEST_ASSERT_EQUAL(CHANNEL_USB, flow_channel_active_channel());
    drive(100000);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(2).mode);
    TEST_ASSERT_NOT_EQUAL(77, lastResultId);
}

static void test_active_capture_blocks_row_reconfiguration_and_cancels_on_disconnect(void)
{
    drive(100000);
    change(2, ROW_MODE_INPUT);
    drive(50000);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_capture_tag;
    tx.body.capture = (sbb_Capture){.rows = 4, .rate_hz = 1000, .duration_ms = 4000};
    send();
    drive(30000);
    TEST_ASSERT_EQUAL(HAL_BUSY, meter_quiescent());
    uint32_t id = change(2, ROW_MODE_OUTPUT);
    drive(30000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(HAL_BUSY, lastResult);
    TEST_ASSERT_EQUAL(ROW_MODE_INPUT, row(2).mode);
    simUsbConnect(0);
    pump();
    drive(100000);
    TEST_ASSERT_EQUAL(ERR_OK, meter_quiescent());
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_status());
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row(2).mode);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_active_capture_blocks_row_reconfiguration_and_cancels_on_disconnect);
    RUN_TEST(test_full_sixteen_row_batch_and_foreign_owner);
    RUN_TEST(test_usb_takeover_cancels_can_queued_command);
    RUN_TEST(test_new_owner_must_wait_for_previous_rows_to_isolate);
    RUN_TEST(test_update_and_factory_invalidate_queued_mutation);
    RUN_TEST(test_duplicate_pending_and_completed_request_are_idempotent);
    RUN_TEST(test_deferred_readback_and_free);
    RUN_TEST(test_new_hello_cancels_queued_command_without_old_reply);
    RUN_TEST(test_disconnect_isolates_completed_and_partial_rows);
    RUN_TEST(test_invalid_batch_has_no_partial_side_effect);
    RUN_TEST(test_mode_changes_before_execution_are_rechecked);
    RUN_TEST(test_failed_readback_cleans_all_batch_rows);
    return UNITY_END();
}
