/** PRG-01..05: full Flow->flash->runtime->NVS lifecycle on simulated hardware. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "program_manager.h"
#include "entry.h"
#include "diagnostics.h"
#include "mode_manager.h"
#include "settings.h"
#include "row_manager.h"
#include "hal_storage.h"
#include "sim_control.h"
#include "interpreter.h"
#include "internal_bus.h"
#include "message_codec.h"
#include "sha256.h"
#include "crc32.h"
#include "error_codes.h"
#include "system_tables.h"
#include "counter_sbp.h"
#include "swap_pair_sbp.h"
#include "topology_discovery.h"
#include "trial_crash_sbp.h"
#include "loader_large_sbp.h"
#include "device_bindings_sbp.h"
#include "device_commands_sbp.h"
#include "device_led_on_sbp.h"
#include "hal_pin.h"
#include "device_health_sbp.h"
#include "device_registry.h"
#include "scheduler.h"
#include "health_supervisor.h"
#include "hal_system.h"
#include "runtime_services.h"
#include "safety_supervisor.h"
#include "flow_channel.h"
/* Runtime boundary used to pause a binding transition in the host test. */
extern ErrorCode program_runtime_detach(void);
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

static PackageState state(void)
{
    PackageState s;
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_state(&s));
    return s;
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

    /* Let real simulated acquisition establish the loader's Safety evidence. */
    for (unsigned step = 0; step < 20; ++step)
    {
        simAdvanceUs(1000);
        simStep(CONTEXT_SAFETY);
        simStep(CONTEXT_COMM);
    }
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    simStep(CONTEXT_SERVICE);
#endif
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

static void begin(const uint8_t *bytes, unsigned size, int badSha)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_begin_tag;
    tx.body.load_begin.total_size = size;
    tx.body.load_begin.isa_major = 1;
    tx.body.load_begin.api_level = 1;
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, bytes, size);
    sha256_final(&sha, tx.body.load_begin.sha256);
    if (badSha)
    {
        tx.body.load_begin.sha256[0] ^= 1;
    }
    strcpy(tx.body.load_begin.name, "acceptance");
    send();
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
}

static void load(const uint8_t *bytes, unsigned size, int badSha)
{
    begin(bytes, size, badSha);

    for (unsigned off = 0; off < size; off += 512)
    {
        unsigned len = size - off;
        if (len > 512)
        {
            len = 512;
        }
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_load_chunk_tag;
        tx.body.load_chunk.index = off / 512;
        tx.body.load_chunk.data.size = len;
        memcpy(tx.body.load_chunk.data.bytes, bytes + off, len);
        tx.body.load_chunk.crc32 = crc32_update(0, bytes + off, len);
        send();
        TEST_ASSERT_EQUAL(sbb_Frame_ack_tag, rx.which_body);
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_end_tag;
    send();
}

static uint32_t start(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_start_tag;
    send();
    return request_id;
}

static void drive(unsigned us)
{
    for (unsigned elapsed = 0; elapsed < us; elapsed += 1000)
    {
        simAdvanceUs(1000);

        for (unsigned n = 0; n < 8; ++n)
        {
            simStep(CONTEXT_SAFETY);
            simStep(CONTEXT_RUNTIME);
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
            for (unsigned job = 0; job < 4 && !runtime_services_registry_idle(); ++job)
            {
                simStep(CONTEXT_SERVICE);
            }
#endif
        }
        pump();
        if ((elapsed + 1000) % 1000000 == 0)
        {
            memset(&tx, 0, sizeof tx);
            tx.which_body = sbb_Frame_ping_tag;
            send();
        }
    }
}

static uint8_t active_slot(void)
{
    uint8_t slot;
    uint16_t len;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(SETTING_PACKAGE_ACTIVE_SLOT, &slot, 1, &len));
    return slot;
}

static void board_mode(BoardMode expected)
{
    BoardMode value;
    TEST_ASSERT_EQUAL(ERR_OK, mode_manager_current(&value));
    TEST_ASSERT_EQUAL(expected, value);
}

static void installGood(void)
{
    load(counter_sbp, sizeof counter_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_READY, state());
    uint32_t id = start();
    drive(5200000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_ACTIVE, state());
    TEST_ASSERT_EQUAL(0, active_slot());
    board_mode(BOARD_MODE_NORMAL);
}

/* TOP-02: these callbacks model a validated immutable registry install. The
 * package is real flash-backed code; the barrier must stop and reload it. */
typedef struct
{
    unsigned installed;
    unsigned restored;
    ErrorCode installError;
    uint8_t selected;
} Configuration;

static ErrorCode configure(void *opaque)
{
    Configuration *c = opaque;
    c->installed++;
    c->selected = 1;
    TEST_ASSERT_EQUAL(0, scheduler_execution_enabled());
    uint8_t count;
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(0, count);

    for (unsigned row = 0; row < 16; row++)
    {
        TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(row));
    }
    return c->installError;
}

static ErrorCode unconfigure(void *opaque)
{
    Configuration *c = opaque;
    c->restored++;
    c->selected = 0;
    TEST_ASSERT_EQUAL(0, scheduler_execution_enabled());
    return ERR_OK;
}

static void test_configuration_waits_for_durable_decision_then_resumes_same_package(void)
{
    installGood();
    Configuration c = {0};
    uint8_t originalSlot = active_slot();
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_reserve());
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, program_manager_reconfigure_reserve());
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_begin(configure, unconfigure, &c));
    TEST_ASSERT_EQUAL(HAL_BUSY, program_manager_reconfigure_poll());
    drive(100000);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_poll());
    TEST_ASSERT_EQUAL(1, c.installed);
    TEST_ASSERT_EQUAL(1, c.selected);
    TEST_ASSERT_EQUAL(0, c.restored);
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(0, ctx->locals[0]);
    /* Even a queued generic scheduler Start cannot bypass the reservation. */
    RuntimeCommand command = {.kind = CMD_START};
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_post_command(&command));
    drive(100000);
    TEST_ASSERT_EQUAL(0, ctx->locals[0]);
    TEST_ASSERT_EQUAL(0, scheduler_execution_enabled());
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_delete_tag;
    tx.body.delete.confirm = 1;
    send();
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, lastResult);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_finish(1));
    drive(100000);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_done());
    TEST_ASSERT_FALSE(program_manager_reconfiguring());
    interpreter_context(0, &ctx);
    TEST_ASSERT_GREATER_THAN(0, ctx->locals[0]);
    TEST_ASSERT_EQUAL(originalSlot, active_slot());
    TEST_ASSERT_EQUAL(PACKAGE_ACTIVE, state());
    uint8_t header[16];
    hal_storage_read(PARTITION_PKG_0, 0, header, sizeof header);
    TEST_ASSERT_EQUAL_MEMORY(counter_sbp, header, sizeof header);
}

static void test_configuration_install_failure_restores_old_runtime_without_erasing_package(void)
{
    installGood();
    Configuration c = {.installError = CAN_TOPOLOGY_MISMATCH};
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_reserve());
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_begin(configure, unconfigure, &c));
    drive(100000);
    TEST_ASSERT_EQUAL(CAN_TOPOLOGY_MISMATCH, program_manager_reconfigure_poll());
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, program_manager_reconfigure_finish(1));
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_finish(0));
    drive(100000);
    TEST_ASSERT_EQUAL(CAN_TOPOLOGY_MISMATCH, program_manager_reconfigure_done());
    TEST_ASSERT_EQUAL(1, c.restored);
    TEST_ASSERT_EQUAL(0, c.selected);
    TEST_ASSERT_EQUAL(0, active_slot());
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    TEST_ASSERT_GREATER_THAN(0, ctx->locals[0]);
}

static void test_configuration_rollback_after_storage_rejection_preserves_global_pause(void)
{
    installGood();
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_pause_all());
    Configuration c = {0};
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_reserve());
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_begin(configure, unconfigure, &c));
    drive(100000);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_poll());
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_finish(0));
    drive(100000);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_done());
    TEST_ASSERT_EQUAL(1, c.restored);
    TEST_ASSERT_TRUE(scheduler_globally_paused());
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(0, ctx->locals[0]);
}

static void test_bad_isolation_rejects_configuration_and_never_calls_install(void)
{
    installGood();
    Configuration c = {0};
    simOverrideGateReadback(2, GATES_VCC, 1);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_reserve());
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_begin(configure, unconfigure, &c));
    drive(600000);
    TEST_ASSERT_EQUAL(ROW_CHANGE_FAILED, program_manager_reconfigure_poll());
    TEST_ASSERT_EQUAL(0, c.installed);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_finish(0));
    drive(100000);
    TEST_ASSERT_EQUAL(ROW_CHANGE_FAILED, program_manager_reconfigure_done());
    TEST_ASSERT_EQUAL(0, c.restored);
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(0, active_slot());
    TEST_ASSERT_EQUAL(PACKAGE_STOPPED, state());
}

static void test_configuration_does_not_restart_a_stopped_package(void)
{
    installGood();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_stop_tag;
    send();
    drive(100000);
    TEST_ASSERT_EQUAL(PACKAGE_STOPPED, state());
    Configuration c = {0};
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_reserve());
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_begin(configure, unconfigure, &c));
    drive(100000);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_poll());
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_finish(1));
    drive(100000);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_done());
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(PACKAGE_STOPPED, state());
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(0, ctx->locals[0]);
}

static void test_health_shutdown_between_install_and_commit_prevents_resume(void)
{
    installGood();
    Configuration c = {0};
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_reserve());
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_begin(configure, unconfigure, &c));
    drive(100000);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_poll());
    (void)health_supervisor_force_restart(SYS_WATCHDOG, PART_CAN);
    TEST_ASSERT_TRUE(health_supervisor_is_stopping());
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_finish(1));
    /* Entry stops ordinary Runtime work during a health shutdown; exercise
       the final boundary directly too, proving it cannot re-enable code. */
    program_manager_runtime_round();
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, program_manager_reconfigure_done());
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(PACKAGE_STOPPED, state());
}

static void test_configuration_reservation_can_be_released_before_stopping(void)
{
    installGood();
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_reserve());
    drive(100000);
    TEST_ASSERT_TRUE(scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_reconfigure_cancel());
    TEST_ASSERT_FALSE(program_manager_reconfiguring());
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, program_manager_reconfigure_cancel());
    load(counter_sbp, sizeof counter_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, program_manager_reconfigure_reserve());
}

static void test_complete_upload_trial_commit_and_boot(void)
{
    installGood();
    uint8_t digest[32];
    uint8_t expected[32];
    uint16_t len;
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, counter_sbp, sizeof counter_sbp);
    sha256_final(&sha, expected);
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(SETTING_PACKAGE_SHA256, digest, 32, &len));
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, digest, 32);
    simRestart();
    input_len = 0;
    startFirmware();
    drive(100000);
    pump();
    TEST_ASSERT_EQUAL(PACKAGE_ACTIVE, state());
    board_mode(BOARD_MODE_NORMAL);
    uint8_t count;
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(1, count);
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(PT_WAITING, ctx->state);
}

static void test_bad_new_program_rolls_back_old(void)
{
    installGood();
    load(trial_crash_sbp, sizeof trial_crash_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    uint32_t id = start();
    drive(1400000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(PRG_TRIAL_FAILED, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_ACTIVE, state());
    TEST_ASSERT_EQUAL(0, active_slot());
    uint8_t bytes[8];
    uint8_t len;
    uint64_t time;
    Quality q;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_read(256, bytes, &len, &time, &q));
    TEST_ASSERT_EQUAL(QUALITY_GOOD, q);
}

static void test_bad_first_program_returns_to_empty(void)
{
    load(trial_crash_sbp, sizeof trial_crash_sbp, 0);
    uint32_t id = start();
    drive(1400000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(PRG_TRIAL_FAILED, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_EMPTY, state());
    uint8_t count;
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(0, count);
}

static void test_old_program_runs_during_receive_and_disconnect(void)
{
    installGood();
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    uint32_t before = ctx->locals[0];
    uint8_t large[1024];
    memset(large, 0, sizeof large);
    memcpy(large, counter_sbp, sizeof counter_sbp);
    begin(large, sizeof large, 0);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_chunk_tag;
    tx.body.load_chunk.data.size = 512;
    memcpy(tx.body.load_chunk.data.bytes, large, 512);
    tx.body.load_chunk.crc32 = crc32_update(0, large, 512);
    send();
    drive(200000);
    TEST_ASSERT_GREATER_THAN(before, ctx->locals[0]);
    simUsbConnect(0);
    pump();
    TEST_ASSERT_EQUAL(PACKAGE_ACTIVE, state());
    TEST_ASSERT_EQUAL(0, active_slot());
    const uint8_t *mapped;
    uint32_t size;
    hal_storage_map(PARTITION_PKG_0, &mapped, &size);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(counter_sbp, mapped, sizeof counter_sbp);
}

static void test_verified_inactive_slot_keeps_old_program_running(void)
{
    installGood();
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(0, &ctx));
    uint32_t before = ctx->locals[0];
    load(loader_large_sbp, sizeof loader_large_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_READY, state());
    TEST_ASSERT_EQUAL(0, active_slot());
    const uint8_t *mapped;
    uint32_t size;
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_map(PARTITION_PKG_1, &mapped, &size));
    TEST_ASSERT_GREATER_OR_EQUAL(sizeof loader_large_sbp, size);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(loader_large_sbp, mapped, sizeof loader_large_sbp);
    drive(200000);
    TEST_ASSERT_GREATER_THAN(before, ctx->locals[0]);
    uint8_t count;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_count(&count));
    TEST_ASSERT_EQUAL(1, count);
    TEST_ASSERT_EQUAL(PACKAGE_READY, state());
    TEST_ASSERT_EQUAL(0, active_slot());
}

/* Observe the existing Runtime binding boundary and keep its real action. */
static unsigned swapPreStartObserved;

static ErrorCode observeSwapBeforeStart(void)
{
    swapPreStartObserved++;
    TEST_ASSERT_EQUAL(0, scheduler_execution_enabled());
    uint8_t count;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_count(&count));

    TEST_ASSERT_EQUAL(2, count); /* replacement only, never old1 + new2 */
    for (uint8_t pt = 0; pt < count; pt++)
    {
        ProtothreadContext *ctx;
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(pt, &ctx));
        TEST_ASSERT_EQUAL(PT_READY, ctx->state);
        TEST_ASSERT_EQUAL(pt, ctx->chapter);
        TEST_ASSERT_EQUAL(0, ctx->instr_count);
        TEST_ASSERT_EQUAL(0, ctx->sp);

        for (unsigned local = 0; local < 16; local++)
        {
            TEST_ASSERT_EQUAL(0, ctx->locals[local]);
        }
    }

    for (unsigned row = 0; row < 16; row++)
    {
        TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(row));
    }
    return topology_discovery_topics_ready();
}

static void test_swap_stops_old_before_binding_and_starting_only_new_contexts(void)
{
    installGood();
    ProtothreadContext *old;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(0, &old));
    uint32_t previous = old->locals[0];
    TEST_ASSERT_GREATER_THAN(10, previous);
    load(swap_pair_sbp, sizeof swap_pair_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    swapPreStartObserved = 0;
    program_manager_set_topics_ready(observeSwapBeforeStart);
    uint32_t id = start();
    simStep(CONTEXT_RUNTIME);
    pump();
    TEST_ASSERT_EQUAL(0, scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_detach_status());
    TEST_ASSERT_EQUAL(0, swapPreStartObserved);
    uint8_t count;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_count(&count));
    TEST_ASSERT_EQUAL(1, count);
    TEST_ASSERT_EQUAL(previous, old->locals[0]);
    TEST_ASSERT_NOT_EQUAL(id, lastResultId); /* isolation not acknowledged */
    drive(100000);
    TEST_ASSERT_EQUAL(1, swapPreStartObserved);
    TEST_ASSERT_EQUAL(1, scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_count(&count));
    TEST_ASSERT_EQUAL(2, count);
    ProtothreadContext *first;
    ProtothreadContext *second;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(0, &first));
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(1, &second));
    TEST_ASSERT_EQUAL(10, first->locals[0]);
    TEST_ASSERT_EQUAL(100, second->locals[0]);
    TEST_ASSERT_EQUAL(PT_WAITING, first->state);
    TEST_ASSERT_EQUAL(PT_WAITING, second->state);
    TEST_ASSERT_EQUAL(PACKAGE_TRIAL, state());
    TEST_ASSERT_EQUAL(0, active_slot());
    drive(5100000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_ACTIVE, state());
    TEST_ASSERT_EQUAL(1, active_slot());
    program_manager_set_topics_ready(topology_discovery_topics_ready);
}

static void test_digest_failure_and_size_boundary(void)
{
    load(counter_sbp, sizeof counter_sbp, 1);
    TEST_ASSERT_EQUAL(PRG_INTEGRITY, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_REJECTED, state());
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_begin_tag;
    tx.body.load_begin.total_size = 131073;
    tx.body.load_begin.isa_major = 1;
    tx.body.load_begin.api_level = 1;
    send();
    TEST_ASSERT_EQUAL(PRG_TOO_LARGE, lastResult);
    tx.body.load_begin.total_size = 70000;
    send();
    TEST_ASSERT_EQUAL(ERR_OK, lastResult); /* 128 KB total, 64 KB code */
}

static void test_stop_resume_delete_and_reboot(void)
{
    installGood();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_stop_tag;
    send();
    drive(100000);
    pump();
    TEST_ASSERT_EQUAL(PACKAGE_STOPPED, state());
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    board_mode(BOARD_MODE_STANDBY);
    uint32_t id = start();
    drive(100000);
    pump();
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(PACKAGE_ACTIVE, state());
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_delete_tag;
    send();
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, lastResult);
    tx.body.delete.confirm = 1;
    send();
    drive(100000);
    pump();
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_EMPTY, state());
    TEST_ASSERT_EQUAL(255, active_slot());
    board_mode(BOARD_MODE_IDLE);

    for (unsigned row = 0; row < 16; row++)
    {
        TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(row));
    }

    for (unsigned slot = 0; slot < 2; slot++)
    {
        const uint8_t *mapped;
        uint32_t size;
        TEST_ASSERT_EQUAL(ERR_OK,
                          hal_storage_map((PartitionId)(PARTITION_PKG_0 + slot), &mapped, &size));
        TEST_ASSERT_EQUAL(131072, size);

        for (uint32_t offset = 0; offset < size; offset++)
        {
            TEST_ASSERT_EQUAL_HEX8(255, mapped[offset]);
        }
    }
    uint8_t bytes[16];

    for (unsigned slot = 0; slot < 2; slot++)
    {
        hal_storage_read((PartitionId)(PARTITION_PKG_0 + slot), 0, bytes, sizeof bytes);

        for (unsigned i = 0; i < sizeof bytes; i++)
        {
            TEST_ASSERT_EQUAL(255, bytes[i]);
        }
    }
    simRestart();
    input_len = 0;
    startFirmware();
    drive(100000);
    pump();
    TEST_ASSERT_EQUAL(PACKAGE_EMPTY, state());
}

static void test_corrupt_saved_slot_does_not_boot(void)
{
    installGood();
    uint8_t zero = 0;
    hal_storage_write(PARTITION_PKG_0, 16, &zero, 1);
    simRestart();
    input_len = 0;
    startFirmware();
    drive(100000);
    pump();
    TEST_ASSERT_EQUAL(PACKAGE_EMPTY, state());
    uint8_t count;
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(0, count);
    board_mode(BOARD_MODE_IDLE);
    uint32_t cursor = 0;
    uint32_t next = 0;
    uint16_t found;
    uint8_t integrityLogged = 0;
    LogRecord records[16];

    do
    {
        TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read(cursor, records, 16, &found, &next));

        for (unsigned i = 0; i < found; i++)
        {
            if (records[i].source == LOG_SOURCE_PROGRAM_MANAGER &&
                records[i].message_id == PRG_INTEGRITY)
            {
                integrityLogged = 1;
            }
        }
        TEST_ASSERT_TRUE(next >= cursor);
        cursor = next;
    } while (found);
    TEST_ASSERT_TRUE(integrityLogged);
}

static void test_disconnect_cancels_queued_start(void)
{
    load(counter_sbp, sizeof counter_sbp, 0);
    start();
    simUsbConnect(0);
    pump();
    drive(100000);
    pump();
    TEST_ASSERT_EQUAL(PACKAGE_EMPTY, state());
    uint8_t count;
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(0, count);
}

static void test_trial_finishes_after_pc_disconnect(void)
{
    load(counter_sbp, sizeof counter_sbp, 0);
    start();
    drive(100000);
    pump();
    simUsbConnect(0);
    pump();
    drive(5200000);
    TEST_ASSERT_EQUAL(PACKAGE_ACTIVE, state());
    TEST_ASSERT_EQUAL(0, active_slot());
}

static void test_storage_write_and_commit_failures_keep_old_slot(void)
{
    installGood();
    begin(counter_sbp, sizeof counter_sbp, 0);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_chunk_tag;
    tx.body.load_chunk.data.size = sizeof counter_sbp;
    memcpy(tx.body.load_chunk.data.bytes, counter_sbp, sizeof counter_sbp);
    tx.body.load_chunk.crc32 = crc32_update(0, counter_sbp, sizeof counter_sbp);
    simStorageFailNext(1, 0, 0);
    send();
    TEST_ASSERT_EQUAL(HAL_IO, lastResult);
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_ack_tag, rx.which_body);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_end_tag;
    send();
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    uint32_t id = start();
    drive(100000);
    pump();
    simStorageFailNext(0, 0, 1);
    drive(5100000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(HAL_IO, lastResult);
    TEST_ASSERT_EQUAL(0, active_slot());
    TEST_ASSERT_EQUAL(PACKAGE_ACTIVE, state());
}

static void test_safety_fault_rolls_back_trial(void)
{
    installGood();
    load(counter_sbp, sizeof counter_sbp, 0);
    uint32_t id = start();
    drive(100000);
    uint8_t fault[8] = {1};
    TEST_ASSERT_EQUAL(
        ERR_OK, internal_bus_publish(TOPIC_SAFETY_FAULT, LOG_SOURCE_SAFETY_SUPERVISOR, fault, 8));
    drive(100000);
    pump();
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(PRG_TRIAL_FAILED, lastResult);
    TEST_ASSERT_EQUAL(0, active_slot());
}

static void test_failed_trial_preserves_stopped_previous_program(void)
{
    installGood();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_stop_tag;
    send();
    drive(100000);
    pump();
    load(trial_crash_sbp, sizeof trial_crash_sbp, 0);
    uint32_t id = start();
    drive(1400000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(PRG_TRIAL_FAILED, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_STOPPED, state());
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(PT_DONE, ctx->state);
}

static void test_multichunk_verification_and_alternating_slots(void)
{
    load(loader_large_sbp, sizeof loader_large_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_READY, state());
    uint32_t id = start();
    drive(5200000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(0, active_slot());
    load(counter_sbp, sizeof counter_sbp, 0);
    id = start();
    drive(5200000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    TEST_ASSERT_EQUAL(1, active_slot());
    uint8_t count;
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(1, count);
    simRestart();
    input_len = 0;
    startFirmware();
    drive(100000);
    pump();
    TEST_ASSERT_EQUAL(PACKAGE_ACTIVE, state());
    TEST_ASSERT_EQUAL(1, active_slot());
}

static void test_unverified_program_cannot_start(void)
{
    uint8_t invalid[sizeof counter_sbp];
    memcpy(invalid, counter_sbp, sizeof invalid);
    uint32_t offset = (uint32_t)invalid[72] | (uint32_t)invalid[73] << 8 |
                      (uint32_t)invalid[74] << 16 | (uint32_t)invalid[75] << 24;
    invalid[offset] = 0xff;
    uint32_t crc = crc32_update(0, invalid + 16, sizeof invalid - 16);

    for (unsigned i = 0; i < 4; i++)
    {
        invalid[12 + i] = (uint8_t)(crc >> (8 * i));
    }
    load(invalid, sizeof invalid, 0);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_REJECTED, state());
    start();
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, lastResult);
    uint8_t count;
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(0, count);
}

static void test_explicit_demo_is_not_overridden_by_saved_program(void)
{
    installGood();
    simRestart();
    input_len = 0;
    boardSensor();
    simAddBackboneExpanders();
    firmware_start_package(trial_crash_sbp, sizeof trial_crash_sbp);
    uint64_t bootReady = hal_time_us();
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    simStep(CONTEXT_SERVICE);
#endif
    drive(100000);
    pump();
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    TEST_ASSERT_UINT64_WITHIN(
        100000, 1000000, ctx->wake_us - bootReady); /* demo, not saved 100 ms counter */
    TEST_ASSERT_EQUAL(0, active_slot());            /* demo did not change persisted selection */
}

/* ROW-02: Delete must neither acknowledge nor erase before readback. */
static void test_delete_waits_for_confirmed_row_isolation(void)
{
    installGood();
    uint8_t saved[16];
    hal_storage_read(PARTITION_PKG_0, 0, saved, sizeof saved);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_delete_tag;
    tx.body.delete.confirm = 1;
    send();
    uint32_t id = request_id;
    simStep(CONTEXT_RUNTIME);
    pump();
    TEST_ASSERT_NOT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(HAL_BUSY, row_manager_detach_status());
    uint8_t current[16];
    hal_storage_read(PARTITION_PKG_0, 0, current, sizeof current);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(saved, current, sizeof saved);
    drive(100000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_EMPTY, state());
}

static void test_bad_isolation_prevents_delete_and_preserves_flash(void)
{
    installGood();
    simOverrideGateReadback(2, GATES_VCC, 1);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_delete_tag;
    tx.body.delete.confirm = 1;
    send();
    uint32_t id = request_id;
    drive(100000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ROW_CHANGE_FAILED, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_EMPTY, state());
    uint8_t header[16];
    hal_storage_read(PARTITION_PKG_0, 0, header, sizeof header);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(counter_sbp, header, sizeof header);
    TEST_ASSERT_EQUAL(0, active_slot());
    uint8_t count;
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(0, count);
}

static void test_two_local_devices_start_separate_driver_instances(void)
{
    DeviceDescription devices[3] = {
        {.device_id = 11,
         .class_id = 5,
         .board = 0,
         .driver_chapter = 1,
         .bus = BUS_I2C_USER,
         .address = 0x48,
         .rows = {2, 0xff, 0xff},
         .first_topic_network = 0x300,
         .topic_count = 1},
        {.device_id = 12,
         .class_id = 5,
         .board = 42,
         .driver_chapter = 1,
         .bus = BUS_I2C_USER,
         .address = 0x49,
         .rows = {3, 0xff, 0xff},
         .first_topic_network = 0x301,
         .topic_count = 1},
        {.device_id = 13,
         .class_id = 0xfedc,
         .board = 99,
         .driver_chapter = 0xffff,
         .bus = 0xff,
         .address = 0xffff,
         .rows = {0xff, 0xff, 0xff}},
    };
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(devices, 3, 42));
    load(device_bindings_sbp, sizeof device_bindings_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    uint32_t id = start();
    drive(5200000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    uint8_t count;
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(3, count);

    for (unsigned pt = 1; pt <= 2; ++pt)
    {
        ProtothreadContext *ctx;
        interpreter_context((uint8_t)pt, &ctx);
        TEST_ASSERT_EQUAL(PT_DONE, ctx->state);
        TEST_ASSERT_EQUAL(1, ctx->chapter);
        TEST_ASSERT_EQUAL(pt + 10, ctx->device);
        TEST_ASSERT_EQUAL(BUS_I2C_USER, ctx->locals[0]);
        TEST_ASSERT_EQUAL(0x47 + pt, ctx->locals[1]);
        TEST_ASSERT_EQUAL(pt + 10, ctx->locals[5]);
        TEST_ASSERT_EQUAL(pt + 10, ctx->locals[7]); /* read of own mapped template topic */
        uint8_t bytes[8];
        uint8_t length;
        uint64_t when;
        Quality quality;
        TEST_ASSERT_EQUAL(
            ERR_OK, internal_bus_read((uint16_t)(0x2ff + pt), bytes, &length, &when, &quality));
        uint32_t value;
        memcpy(&value, bytes, 4);
        TEST_ASSERT_EQUAL(pt + 10, value);
        TopicInfo info;
        internal_bus_info((uint16_t)(0x2ff + pt), &info);
        TEST_ASSERT_EQUAL(OWNER_PROTOTHREAD(pt), info.owner);
    }
    uint64_t board;
    uint8_t instance;
    device_registry_locate(13, &board, &instance);
    TEST_ASSERT_EQUAL(99, board);
    TEST_ASSERT_EQUAL(0xff, instance);
    /* Incompatible code is refused, then the old package rematerializes both
       instances from retained topology rather than losing device metadata. */
    load(counter_sbp, sizeof counter_sbp, 0);
    id = start();
    drive(1400000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_ACTIVE, state());
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(3, count);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_locate(11, &board, &instance));
    TEST_ASSERT_EQUAL(1, instance);
}

static void test_driver_class_mismatch_does_not_create_instances(void)
{
    DeviceDescription d = {.device_id = 11,
                           .class_id = 6,
                           .driver_chapter = 1,
                           .bus = 0xff,
                           .address = 0xffff,
                           .rows = {0xff, 0xff, 0xff}};
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(&d, 1, 42));
    load(device_bindings_sbp, sizeof device_bindings_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    uint32_t id = start();
    drive(1400000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_EMPTY, state());
    DeviceEntry e;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_entry(0, &e));
    TEST_ASSERT_EQUAL(DEVICE_NO_INSTANCE, e.instance);
}

static void test_driver_capacity_is_checked_before_creating_any_instance(void)
{
    DeviceDescription devices[32];

    for (unsigned i = 0; i < 32; ++i)
    {
        devices[i] = (DeviceDescription){.device_id = (uint16_t)(100 + i),
                                         .class_id = 5,
                                         .driver_chapter = 1,
                                         .bus = 0xff,
                                         .address = 0xffff,
                                         .rows = {0xff, 0xff, 0xff}};
    }
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(devices, 32, 42));
    load(device_bindings_sbp, sizeof device_bindings_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    uint32_t id = start();
    drive(1400000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(PRG_LIMITS, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_EMPTY, state());

    for (unsigned i = 0; i < 32; ++i)
    {
        DeviceEntry e;
        device_registry_entry((uint8_t)i, &e);
        TEST_ASSERT_EQUAL(0xff, e.instance);
    }
}

static void test_device_topic_range_is_contiguous_despite_interleaved_package(void)
{
    DeviceDescription d = {.device_id = 11,
                           .class_id = 5,
                           .driver_chapter = 1,
                           .bus = BUS_I2C_USER,
                           .address = 0x48,
                           .rows = {0xff, 0xff, 0xff},
                           .first_topic_network = 0x300,
                           .topic_count = 2};
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(&d, 1, 42));
    load(device_bindings_sbp, sizeof device_bindings_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    uint32_t id = start();
    drive(5200000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    DeviceEntry e;
    device_registry_entry(0, &e);
    uint8_t first;
    uint8_t second;
    uint8_t other;
    internal_bus_find(0x300, &first);
    internal_bus_find(0x301, &second);
    internal_bus_find(0x400, &other);
    TEST_ASSERT_EQUAL(first, e.first_topic);
    TEST_ASSERT_EQUAL(first + 1, second);
    TEST_ASSERT_GREATER_THAN(second, other);
}

static void test_command_descriptor_and_bytecode_reply_through_loader(void)
{
    DeviceDescription d = {.device_id = 7,
                           .class_id = 8,
                           .driver_chapter = 1,
                           .bus = 0xff,
                           .address = 0xffff,
                           .rows = {0xff, 0xff, 0xff}};
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(&d, 1, 42));
    load(device_commands_sbp, sizeof device_commands_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    uint32_t id = start();
    drive(5200000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(PT_DONE, ctx->state);
    TEST_ASSERT_EQUAL(ERR_OK, ctx->locals[0]);
    TEST_ASSERT_EQUAL(123456790, ctx->locals[1]);
    interpreter_context(1, &ctx);
    TEST_ASSERT_EQUAL(DEV_COMMAND_REJECTED, ctx->locals[0]);
    interpreter_context(2, &ctx);
    TEST_ASSERT_EQUAL(1, ctx->locals[3]);
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
}

static void test_led_on_command_executes_bytecode_and_sets_only_declared_output(void)
{
    DeviceDescription d = {.device_id = 7,
                           .class_id = 8,
                           .driver_chapter = 1,
                           .bus = 0xff,
                           .address = 0xffff,
                           .rows = {2, 0xff, 0xff}};
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(&d, 1, 42));
    load(device_led_on_sbp, sizeof device_led_on_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    uint32_t id = start();
    drive(5200000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(0, &ctx));
    TEST_ASSERT_EQUAL(PT_DONE, ctx->state);
    TEST_ASSERT_EQUAL(ERR_OK, ctx->locals[0]);
    TEST_ASSERT_EQUAL(1, ctx->locals[1]);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(1, &ctx));
    TEST_ASSERT_EQUAL(PT_DONE, ctx->state);
    TEST_ASSERT_EQUAL(DEV_COMMAND_REJECTED, ctx->locals[0]);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(2, &ctx));
    TEST_ASSERT_EQUAL(PT_DONE, ctx->state);
    TEST_ASSERT_EQUAL(ERR_OK, ctx->locals[4]);
    TEST_ASSERT_EQUAL(1, ctx->locals[3]);
    RowStatus status;
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_row_state(2, &status));
    TEST_ASSERT_EQUAL(ROW_MODE_OUTPUT, status.mode);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status.state);
    TEST_ASSERT_EQUAL(PIN_OUTPUT, simGetRowPinMode(2));
    uint8_t level;
    TEST_ASSERT_EQUAL(ERR_OK, hal_pin_read(2, &level));
    TEST_ASSERT_EQUAL(1, level);
    TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(2));

    for (unsigned row = 0; row < 16; row++)
    {
        if (row != 2)
        {
            TEST_ASSERT_EQUAL(PIN_INPUT, simGetRowPinMode(row));
            TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(row));
        }
    }
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_quiescent());
}

static void test_driver_report_error_reinit_and_good_publication_recovery(void)
{
    DeviceDescription d = {.device_id = 7,
                           .class_id = 8,
                           .driver_chapter = 1,
                           .bus = 0xff,
                           .address = 0xffff,
                           .rows = {0xff, 0xff, 0xff},
                           .first_topic_network = 0x600,
                           .topic_count = 1};
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(&d, 1, 42));
    load(device_health_sbp, sizeof device_health_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    uint32_t id = start();
    drive(5200000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    ProtothreadContext *ctx;
    interpreter_context(1, &ctx);
    TEST_ASSERT_EQUAL(PT_DONE, ctx->state);
    TEST_ASSERT_EQUAL(ERR_OK, ctx->locals[0]);
    TEST_ASSERT_EQUAL(0, ctx->locals[1]);
    TEST_ASSERT_EQUAL(0xffff, ctx->locals[3]);
    TEST_ASSERT_EQUAL(ERR_OK, ctx->locals[4]);
    TEST_ASSERT_EQUAL(0, ctx->locals[5]);
    TEST_ASSERT_EQUAL(0xffff, ctx->locals[7]);
    DeviceEntry entry;
    device_registry_entry(0, &entry);
    TEST_ASSERT_EQUAL(DEVICE_READY, entry.state);
    TEST_ASSERT_EQUAL(0, entry.retries);
    TEST_ASSERT_EQUAL(ERR_OK, entry.last_error);
    TEST_ASSERT_EQUAL(0, ctx->sp);
}

static void test_next_safe_boot_keeps_program_dormant_until_explicit_flow_action(void)
{
    installGood();
    uint8_t safe = 1;
    TEST_ASSERT_EQUAL(ERR_OK, settings_write(SETTING_NEXT_BOOT_SAFE, &safe, 1, LOG_SOURCE_SYSTEM));
    simRestart();
    input_len = 0;
    startFirmware();
    drive(100000);
    pump();
    board_mode(BOARD_MODE_SAFE);
    uint8_t count;
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(0, count);
    TEST_ASSERT_EQUAL(0, active_slot());
    uint16_t size;
    settings_read(SETTING_NEXT_BOOT_SAFE, &safe, 1, &size);
    TEST_ASSERT_EQUAL(0, safe);
    hello();
    uint32_t id = start();
    drive(100000);
    pump();
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, lastResult);
    board_mode(BOARD_MODE_SAFE);
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(0, count);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_status_tag;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_status_tag, rx.which_body);
    TEST_ASSERT_EQUAL(BOARD_MODE_SAFE, rx.body.status.board_mode);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_delete_tag;
    tx.body.delete.confirm = 1;
    send();
    drive(100000);
    pump();
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    board_mode(BOARD_MODE_IDLE);
    TEST_ASSERT_EQUAL(255, active_slot());
}

static void test_three_crashes_exit_safe_to_standby_without_executing_saved_program(void)
{
    installGood();

    for (unsigned crash = 1; crash <= 3; crash++)
    {
        simSetResetReason(RESET_CRASH);
        simRestart();
        input_len = 0;
        startFirmware();
        drive(100000);
        uint8_t persisted;
        uint16_t size;
        TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_CRASH_COUNT, &persisted, 1, &size));
        TEST_ASSERT_EQUAL(crash, persisted);
        BoardMode selectedExpected;
        if (crash == 3)
        {
            selectedExpected = BOARD_MODE_SAFE;
        }
        else
        {
            selectedExpected = BOARD_MODE_NORMAL;
        }
        board_mode(selectedExpected);
    }
    uint8_t count;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_count(&count));
    TEST_ASSERT_EQUAL(0, count);
    TEST_ASSERT_EQUAL(0, active_slot());
    hello();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_exit_safe_mode_tag;
    tx.body.exit_safe_mode.confirm = 0;
    send();
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, lastResult);
    tx.body.exit_safe_mode.confirm = 1;
    send();
    uint32_t confirmation = request_id;
    drive(100000);
    TEST_ASSERT_EQUAL(confirmation, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    board_mode(BOARD_MODE_STANDBY);
    TEST_ASSERT_EQUAL(PACKAGE_STOPPED, state());
    TEST_ASSERT_EQUAL(0, scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_count(&count));
    TEST_ASSERT_EQUAL(1, count);
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(0, &ctx));
    TEST_ASSERT_EQUAL(0, ctx->locals[0]);
    drive(200000);
    board_mode(BOARD_MODE_STANDBY);
    TEST_ASSERT_EQUAL(0, ctx->locals[0]);

    for (unsigned row = 0; row < 16; row++)
    {
        TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(row));
    }
    uint8_t persisted;
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_CRASH_COUNT, &persisted, 1, &size));
    TEST_ASSERT_EQUAL(0, persisted);
    uint32_t started = start();
    drive(100000);
    TEST_ASSERT_EQUAL(started, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    board_mode(BOARD_MODE_NORMAL);
    TEST_ASSERT_GREATER_THAN(0, ctx->locals[0]);
}

static void enterRepeatedCrashSafeWithSavedProgram(void)
{
    installGood();
    uint8_t crashes = 3;
    TEST_ASSERT_EQUAL(ERR_OK, settings_write(SETTING_CRASH_COUNT, &crashes, 1, LOG_SOURCE_SYSTEM));
    simRestart();
    input_len = 0;
    startFirmware();
    drive(100000);
    board_mode(BOARD_MODE_SAFE);
    hello();
}

static void test_safe_exit_storage_failure_keeps_latch_and_allows_stopped_retry(void)
{
    enterRepeatedCrashSafeWithSavedProgram();
    simStorageFailNext(0, 0, 1);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_exit_safe_mode_tag;
    tx.body.exit_safe_mode.confirm = 1;
    send();
    uint32_t failed = request_id;
    drive(100000);
    TEST_ASSERT_EQUAL(failed, lastResultId);
    TEST_ASSERT_EQUAL(HAL_IO, lastResult);
    board_mode(BOARD_MODE_SAFE);
    TEST_ASSERT_EQUAL(0, scheduler_execution_enabled());
    uint8_t persisted;
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_CRASH_COUNT, &persisted, 1, &size));
    TEST_ASSERT_EQUAL(3, persisted);
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(0, &ctx));
    TEST_ASSERT_EQUAL(0, ctx->locals[0]);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_exit_safe_mode_tag;
    tx.body.exit_safe_mode.confirm = 1;
    send();
    uint32_t retried = request_id;
    drive(100000);
    TEST_ASSERT_EQUAL(retried, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    board_mode(BOARD_MODE_STANDBY);
    TEST_ASSERT_EQUAL(0, ctx->locals[0]);
    TEST_ASSERT_EQUAL(0, scheduler_execution_enabled());
}

static void test_safe_exit_failed_isolation_keeps_saved_slot_and_crash_count(void)
{
    enterRepeatedCrashSafeWithSavedProgram();
    simOverrideGateReadback(2, GATES_VCC, 1);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_exit_safe_mode_tag;
    tx.body.exit_safe_mode.confirm = 1;
    send();
    uint32_t failed = request_id;
    drive(200000);
    TEST_ASSERT_EQUAL(failed, lastResultId);
    TEST_ASSERT_EQUAL(ROW_CHANGE_FAILED, lastResult);
    board_mode(BOARD_MODE_SAFE);
    uint8_t persisted;
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_CRASH_COUNT, &persisted, 1, &size));
    TEST_ASSERT_EQUAL(3, persisted);
    TEST_ASSERT_EQUAL(0, active_slot());
    TEST_ASSERT_EQUAL(0, scheduler_execution_enabled());
    uint8_t count;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_count(&count));
    TEST_ASSERT_EQUAL(0, count);
    simOverrideGateReadback(2, GATES_VCC, 0);
}

static void test_safe_exit_final_commit_failure_preserves_next_boot_safe_fence(void)
{
    enterRepeatedCrashSafeWithSavedProgram();
    /* Persist next-safe=1 and crash_count=0; fail the final next-safe=0 set. */
    TEST_ASSERT_EQUAL(ERR_OK, simStorageFailKvAfter(2));
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_exit_safe_mode_tag;
    tx.body.exit_safe_mode.confirm = 1;
    send();
    uint32_t failed = request_id;
    drive(100000);
    TEST_ASSERT_EQUAL(failed, lastResultId);
    TEST_ASSERT_EQUAL(HAL_IO, lastResult);
    board_mode(BOARD_MODE_SAFE);
    uint8_t value;
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_CRASH_COUNT, &value, 1, &size));
    TEST_ASSERT_EQUAL(0, value);
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_NEXT_BOOT_SAFE, &value, 1, &size));
    TEST_ASSERT_EQUAL(1, value);
    TEST_ASSERT_EQUAL(0, scheduler_execution_enabled());
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(0, &ctx));
    TEST_ASSERT_EQUAL(0, ctx->locals[0]);
    simRestart();
    input_len = 0;
    startFirmware();
    drive(100000);
    board_mode(BOARD_MODE_SAFE);
    uint8_t count;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_count(&count));
    TEST_ASSERT_EQUAL(0, count);
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_CRASH_COUNT, &value, 1, &size));
    TEST_ASSERT_EQUAL(0, value);
}

static void test_status_reads_system_cpu_sample_without_resampling_hal(void)
{
    float sampled = 43.25f;
    simSetCpuLoad(99);
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_publish(
            TOPIC_CPU_LOAD, LOG_SOURCE_HEALTH_SUPERVISOR, (const uint8_t *)&sampled, 4));
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_status_tag;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_status_tag, rx.which_body);
    TEST_ASSERT_EQUAL_FLOAT(sampled, rx.body.status.cpu_load);
}

static void test_package_using_missing_device_is_rejected_without_stopping_old_program(void)
{
    installGood();
    uint32_t epoch = internal_bus_program_epoch();
    load(device_commands_sbp, sizeof device_commands_sbp, 0);
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_REJECTED, state());
    TEST_ASSERT_EQUAL(epoch, internal_bus_program_epoch());
    TEST_ASSERT_EQUAL(0, active_slot());
}

static void test_topology_cannot_remove_a_device_referenced_by_the_attached_program(void)
{
    uint64_t uid;
    hal_unique_id(&uid);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_topology_tag;
    sbb_Topology *t = &tx.body.topology;
    t->version = 257;
    t->boards_count = 1;
    t->boards[0].unique_id = uid;
    t->devices_count = 1;
    t->devices[0] = (sbb_DeviceEntryMsg){.device_id = 7,
                                         .class_id = 8,
                                         .board = uid,
                                         .driver_chapter = 1,
                                         .bus = 0xff,
                                         .address = 0xffff};
    send();
    uint32_t id = request_id;
    drive(100000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    load(device_commands_sbp, sizeof device_commands_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    id = start();
    drive(5200000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    uint32_t epoch = internal_bus_program_epoch();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_topology_tag;
    t = &tx.body.topology;
    t->version = 258;
    t->boards_count = 1;
    t->boards[0].unique_id = uid;
    send();
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, lastResult);
    TEST_ASSERT_EQUAL(epoch, internal_bus_program_epoch());
    uint64_t board;
    uint8_t instance;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_locate(7, &board, &instance));
    TEST_ASSERT_EQUAL(0, active_slot());
    TEST_ASSERT_EQUAL(PACKAGE_ACTIVE, state());
}

static void test_firmware_stop_preserves_package_and_never_resumes_automatically(void)
{
    installGood();
    uint8_t slot = active_slot();
    uint32_t epoch = internal_bus_program_epoch();
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(0, &ctx));
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_update_begin());
    TEST_ASSERT_EQUAL(HAL_BUSY, program_manager_update_poll());
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, program_manager_update_begin());
    drive(100000);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_update_poll());
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(epoch, internal_bus_program_epoch());
    TEST_ASSERT_EQUAL(slot, active_slot());

    for (unsigned row = 0; row < 16; row++)
    {
        TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(row));
    }
    uint8_t bytes[16];
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_PKG_0, 0, bytes, sizeof bytes));
    TEST_ASSERT_EQUAL_MEMORY(counter_sbp, bytes, sizeof bytes);
    uint32_t value = ctx->locals[0];
    drive(100000);
    TEST_ASSERT_EQUAL(value, ctx->locals[0]);
    RuntimeCommand command = {.kind = CMD_START};
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_post_command(&command));
    drive(100000);
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(HAL_BUSY, program_manager_update_end());
    drive(100000);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_update_end());
    TEST_ASSERT_EQUAL(PACKAGE_STOPPED, state());
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
    TEST_ASSERT_FALSE(program_manager_reconfiguring());
    TEST_ASSERT_EQUAL(epoch, internal_bus_program_epoch());
    start();
    drive(100000);
    TEST_ASSERT_TRUE(scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(slot, active_slot());
}

static void test_firmware_stop_rejects_unconfirmed_isolation(void)
{
    installGood();
    simOverrideGateReadback(2, GATES_VCC, 1);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_update_begin());
    drive(600000);
    TEST_ASSERT_EQUAL(ROW_CHANGE_FAILED, program_manager_update_poll());
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(0, active_slot());
    TEST_ASSERT_EQUAL(HAL_BUSY, program_manager_update_end());
    drive(100000);
    TEST_ASSERT_EQUAL(ROW_CHANGE_FAILED, program_manager_update_end());
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(PACKAGE_STOPPED, state());
}

static void test_firmware_stop_survives_flow_session_reset_and_saved_program_reboots(void)
{
    installGood();
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_update_begin());
    hello();
    drive(100000);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_update_poll());
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
    TEST_ASSERT_EQUAL(HAL_BUSY, program_manager_update_end());
    drive(100000);
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_update_end());
    TEST_ASSERT_EQUAL(PACKAGE_STOPPED, state());
    TEST_ASSERT_EQUAL(0, active_slot());
    simRestart();
    input_len = 0;
    startFirmware();
    drive(100000);
    pump();
    TEST_ASSERT_EQUAL(0, active_slot());
    TEST_ASSERT_TRUE(scheduler_execution_enabled());
}

static void test_manual_rows_standby_release_before_restart(void)
{
    installGood();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_set_rows_tag;
    tx.body.set_rows.rows_count = 1;
    tx.body.set_rows.rows[0] = (sbb_RowRequest){2, ROW_MODE_INPUT};
    send();
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, lastResult);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_stop_tag;
    send();
    drive(100000);
    board_mode(BOARD_MODE_STANDBY);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_set_rows_tag;
    tx.body.set_rows.rows_count = 1;
    tx.body.set_rows.rows[0] = (sbb_RowRequest){2, ROW_MODE_INPUT};
    send();
    uint32_t id = request_id;
    drive(50000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    RowStatus row;
    row_manager_row_state(2, &row);
    TEST_ASSERT_EQUAL(ROW_MODE_INPUT, row.mode);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_delete_tag;
    send();
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, lastResult);
    drive(30000);
    row_manager_row_state(2, &row);
    TEST_ASSERT_EQUAL(ROW_MODE_INPUT, row.mode);
    start();
    TEST_ASSERT_EQUAL(HAL_BUSY, lastResult);
    drive(100000);
    row_manager_row_state(2, &row);
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, row.mode);
    id = start();
    drive(100000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    board_mode(BOARD_MODE_NORMAL);
}
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
/* Private lifecycle entry of this module; deliberately withhold the worker. */
extern ErrorCode program_runtime_detach(void);

static void test_detach_waits_for_complete_worker_round_before_unload(void)
{
    load(counter_sbp, sizeof counter_sbp, 0);
    (void)start();
    drive(5200000);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_stop_all());
    drive(100000);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_detach_status());
    uint8_t before = 0;
    uint8_t after = 0;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_count(&before));
    TEST_ASSERT_GREATER_THAN(0, before);
    uint32_t epoch = interpreter_program_epoch();
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_registry_request());
    TEST_ASSERT_EQUAL(HAL_BUSY, program_runtime_detach());
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_count(&after));
    TEST_ASSERT_EQUAL(before, after);
    TEST_ASSERT_EQUAL(epoch, interpreter_program_epoch());

    for (unsigned job = 0; job < 4 && !runtime_services_registry_idle(); ++job)
    {
        simStep(CONTEXT_SERVICE);
    }
    TEST_ASSERT_TRUE(runtime_services_registry_idle());
    TEST_ASSERT_EQUAL(HAL_BUSY, runtime_services_registry_request());
    TEST_ASSERT_EQUAL(ERR_OK, program_runtime_detach());
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_count(&after));
    TEST_ASSERT_EQUAL(0, after);
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_registry_request());
}
#endif

/* Exercise the public wire request rather than inspecting manager internals. */
static sbb_ProgramIdentity readProgramIdentity(uint64_t nonce)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_program_identity_tag;
    tx.body.read_program_identity.request_nonce = nonce;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_program_identity_tag, rx.which_body);
    TEST_ASSERT_EQUAL_UINT64(nonce, rx.body.program_identity.request_nonce);
    TEST_ASSERT_EQUAL(1, rx.body.program_identity.identity_version);
    return rx.body.program_identity;
}

static void assertImage(const sbb_ProgramImageIdentity *image, const uint8_t *bytes, unsigned size)
{
    Sha256 sha;
    uint8_t digest[32];
    sha256_init(&sha);
    sha256_update(&sha, bytes, size);
    sha256_final(&sha, digest);
    TEST_ASSERT_EQUAL(sbb_IdentityAvailability_IDENTITY_KNOWN, image->availability);
    TEST_ASSERT_EQUAL(size, image->size);
    TEST_ASSERT_EQUAL(32, image->sha256.size);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(digest, image->sha256.bytes, 32);
}

static void test_identity_separates_active_candidate_trial_and_commit(void)
{
    TEST_ASSERT_EQUAL(1, rx.body.info.program_identity_version);
    sbb_ProgramIdentity empty = readProgramIdentity(1);
    TEST_ASSERT_EQUAL(sbb_IdentityAvailability_IDENTITY_ABSENT, empty.active.availability);
    installGood();
    sbb_ProgramIdentity a = readProgramIdentity(2);
    assertImage(&a.active, counter_sbp, sizeof counter_sbp);
    load(loader_large_sbp, sizeof loader_large_sbp, 0);
    sbb_ProgramIdentity candidate = readProgramIdentity(3);
    assertImage(&candidate.active, counter_sbp, sizeof counter_sbp);
    TEST_ASSERT_EQUAL_UINT64(a.program_generation, candidate.program_generation);
    TEST_ASSERT_EQUAL(sbb_ProgramStagingIdentity_Phase_STAGING_READY, candidate.staging.phase);
    TEST_ASSERT_EQUAL(sbb_ProgramStagingIdentity_Verification_VERIFICATION_VERIFIED,
                      candidate.staging.verification);
    start();
    sbb_ProgramIdentity queued = readProgramIdentity(31);
    assertImage(&queued.active, counter_sbp, sizeof counter_sbp);
    TEST_ASSERT_EQUAL(sbb_ProgramIdentity_Transition_TRANSITION_STARTING, queued.transition);
    drive(100000);
    sbb_ProgramIdentity trial = readProgramIdentity(4);
    assertImage(&trial.active, loader_large_sbp, sizeof loader_large_sbp);
    TEST_ASSERT_EQUAL(sbb_ProgramIdentity_Transition_TRANSITION_TRIAL, trial.transition);
    TEST_ASSERT_EQUAL(0, active_slot());
    TEST_ASSERT_TRUE(trial.program_generation > a.program_generation);
    drive(5200000);
    sbb_ProgramIdentity committed = readProgramIdentity(5);
    assertImage(&committed.active, loader_large_sbp, sizeof loader_large_sbp);
    TEST_ASSERT_EQUAL(sbb_ProgramIdentity_Transition_TRANSITION_STABLE, committed.transition);
    TEST_ASSERT_EQUAL_UINT64(trial.program_generation, committed.program_generation);
    TEST_ASSERT_EQUAL(1, active_slot());
}

static void test_identity_rollback_and_stopped_vm_preserve_actual_digest(void)
{
    installGood();
    sbb_ProgramIdentity a = readProgramIdentity(10);
    load(trial_crash_sbp, sizeof trial_crash_sbp, 0);
    start();
    drive(1400000);
    sbb_ProgramIdentity restored = readProgramIdentity(11);
    assertImage(&restored.active, counter_sbp, sizeof counter_sbp);
    TEST_ASSERT_TRUE(restored.program_generation > a.program_generation);
    TEST_ASSERT_EQUAL(sbb_ProgramIdentity_Transition_TRANSITION_STABLE, restored.transition);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_stop_tag;
    send();
    drive(100000);
    sbb_ProgramIdentity stopped = readProgramIdentity(12);
    assertImage(&stopped.active, counter_sbp, sizeof counter_sbp);
    TEST_ASSERT_EQUAL(sbb_ProgramIdentity_VmState_VM_LOADED_STOPPED, stopped.vm_state);
}

static void test_identity_disconnect_preserves_same_attempt_and_received_prefix(void)
{
    installGood();
    begin(loader_large_sbp, sizeof loader_large_sbp, 0);
    sbb_ProgramIdentity initial = readProgramIdentity(20);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_chunk_tag;
    tx.body.load_chunk.data.size = 512;
    memcpy(tx.body.load_chunk.data.bytes, loader_large_sbp, 512);
    tx.body.load_chunk.crc32 = crc32_update(0, loader_large_sbp, 512);
    send();
    sbb_ProgramIdentity partial = readProgramIdentity(21);
    TEST_ASSERT_EQUAL_UINT64(initial.staging.attempt, partial.staging.attempt);
    TEST_ASSERT_EQUAL(512, partial.staging.received_prefix);
    simUsbConnect(0);
    pump();
    simUsbConnect(1);
    hello();
    sbb_ProgramIdentity interrupted = readProgramIdentity(22);
    assertImage(&interrupted.active, counter_sbp, sizeof counter_sbp);
    TEST_ASSERT_EQUAL_UINT64(partial.staging.attempt, interrupted.staging.attempt);
    TEST_ASSERT_EQUAL(512, interrupted.staging.received_prefix);
    TEST_ASSERT_EQUAL(sbb_ProgramStagingIdentity_Phase_STAGING_INTERRUPTED,
                      interrupted.staging.phase);
    TEST_ASSERT_EQUAL(sbb_ProgramStagingIdentity_Verification_VERIFICATION_PENDING,
                      interrupted.staging.verification);
}

static void test_identity_rejects_uncorrelated_query_without_starting_vm(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_program_identity_tag;
    send();
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, lastResult);
    sbb_ProgramIdentity image = readProgramIdentity(30);
    TEST_ASSERT_EQUAL(sbb_ProgramIdentity_VmState_VM_ABSENT, image.vm_state);
    TEST_ASSERT_EQUAL(PACKAGE_EMPTY, state());
}

static void test_identity_rebuilds_saved_digest_after_reboot(void)
{
    installGood();
    sbb_ProgramIdentity before = readProgramIdentity(40);
    TEST_ASSERT_EQUAL(sbb_IdentityAvailability_IDENTITY_KNOWN, before.boot_availability);
    TEST_ASSERT_EQUAL(16, before.boot_id.size);
    hello();
    TEST_ASSERT_EQUAL_UINT8_ARRAY(before.boot_id.bytes, rx.body.info.boot_id.bytes, 16);
    sbb_ProgramIdentity sameBoot = readProgramIdentity(43);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(before.boot_id.bytes, sameBoot.boot_id.bytes, 16);
    simRestart();
    input_len = 0;
    startFirmware();
    hello();
    sbb_ProgramIdentity booting = readProgramIdentity(41);
    TEST_ASSERT_EQUAL(16, booting.boot_id.size);
    TEST_ASSERT_NOT_EQUAL(0, memcmp(before.boot_id.bytes, booting.boot_id.bytes, 16));
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_program_identity_tag;
    tx.body.read_program_identity.request_nonce = 44;
    tx.body.read_program_identity.expected_boot_id.size = 16;
    memcpy(tx.body.read_program_identity.expected_boot_id.bytes, before.boot_id.bytes, 16);
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_program_identity_tag, rx.which_body);
    TEST_ASSERT_TRUE(rx.body.program_identity.boot_mismatch);
    TEST_ASSERT_EQUAL(sbb_IdentityAvailability_IDENTITY_UNKNOWN, booting.active.availability);
    TEST_ASSERT_EQUAL(sbb_ProgramIdentity_Transition_TRANSITION_BOOT_RESTORE, booting.transition);
    drive(100000);
    sbb_ProgramIdentity restored = readProgramIdentity(42);
    assertImage(&restored.active, counter_sbp, sizeof counter_sbp);
    TEST_ASSERT_EQUAL_UINT64(before.backbone_uid, restored.backbone_uid);
    TEST_ASSERT_EQUAL(sbb_IdentityAvailability_IDENTITY_UNKNOWN, restored.staging.availability);
}

static void test_identity_during_detach_never_attests_the_previous_binding(void)
{
    installGood();
    TEST_ASSERT_EQUAL(ERR_OK, program_runtime_detach());
    sbb_ProgramIdentity changing = readProgramIdentity(50);
    TEST_ASSERT_EQUAL(sbb_IdentityAvailability_IDENTITY_UNKNOWN, changing.active.availability);
    TEST_ASSERT_EQUAL(sbb_ProgramIdentity_VmState_VM_UNKNOWN, changing.vm_state);
    TEST_ASSERT_EQUAL(sbb_ProgramIdentity_Transition_TRANSITION_STARTING, changing.transition);
}

static void test_identity_query_does_not_consume_storage_operations(void)
{
    installGood();
    simStorageFailNext(0, 1, 0);
    sbb_ProgramIdentity a = readProgramIdentity(60);
    assertImage(&a.active, counter_sbp, sizeof counter_sbp);
    uint8_t count;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_count(&count));
    TEST_ASSERT_EQUAL(1, count);
    TEST_ASSERT_EQUAL(1, scheduler_execution_enabled());
    /* The query must leave the injected erase failure for the explicit deploy. */
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_begin_tag;
    tx.body.load_begin.total_size = sizeof counter_sbp;
    tx.body.load_begin.isa_major = 1;
    tx.body.load_begin.api_level = 1;
    send();
    TEST_ASSERT_NOT_EQUAL(ERR_OK, lastResult);
    sbb_ProgramIdentity stillA = readProgramIdentity(61);
    assertImage(&stillA.active, counter_sbp, sizeof counter_sbp);
}

/* Loader Safety uses the same real Flow codec, storage and Safety owner as deployment. */
static sbb_LoaderSafetyStatus loaderEvidence(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_loader_safety_tag;
    tx.body.read_loader_safety.request_nonce = 123;
    tx.body.read_loader_safety.expected_boot_id.size = 16;
    TEST_ASSERT_TRUE(flow_channel_boot_identity(tx.body.read_loader_safety.expected_boot_id.bytes));
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_loader_safety_status_tag, rx.which_body);
    TEST_ASSERT_EQUAL(123, rx.body.loader_safety_status.request_nonce);
    TEST_ASSERT_FALSE(rx.body.loader_safety_status.boot_mismatch);
    return rx.body.loader_safety_status;
}

static sbb_LoaderSafetyStatus strictBegin(void)
{
    sbb_LoaderSafetyStatus evidence = loaderEvidence();
    TEST_ASSERT_EQUAL(sbb_LoaderWriteDecision_LOADER_WRITE_ALLOWED, evidence.decision);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_begin_tag;
    tx.body.load_begin.total_size = sizeof loader_large_sbp;
    tx.body.load_begin.isa_major = 1;
    tx.body.load_begin.api_level = 1;
    tx.body.load_begin.safety_permit_id.size = 28;
    memcpy(tx.body.load_begin.safety_permit_id.bytes, evidence.safety_permit_id.bytes, 28);
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, loader_large_sbp, sizeof loader_large_sbp);
    sha256_final(&sha, tx.body.load_begin.sha256);
    send();
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    TEST_ASSERT_EQUAL(0, rx.body.result.confirmed_prefix);
    TEST_ASSERT_EQUAL_MEMORY(
        evidence.safety_permit_id.bytes, rx.body.result.safety_permit_id.bytes, 28);
    return loaderEvidence();
}

static void strictChunk(uint64_t attempt, unsigned index)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_chunk_tag;
    tx.body.load_chunk.load_attempt = attempt;
    tx.body.load_chunk.index = index;
    unsigned offset = index * 512;
    unsigned length = sizeof loader_large_sbp - offset;
    if (length > 512)
    {
        length = 512;
    }
    memcpy(tx.body.load_chunk.data.bytes, loader_large_sbp + offset, length);
    tx.body.load_chunk.data.size = length;
    tx.body.load_chunk.crc32 = crc32_update(0, loader_large_sbp + offset, length);
    send();
}

static void test_loader_query_is_read_only_and_stable(void)
{
    uint8_t enabled = scheduler_execution_enabled();
    sbb_LoaderSafetyStatus first = loaderEvidence();
    sbb_LoaderSafetyStatus next = loaderEvidence();
    TEST_ASSERT_EQUAL(sbb_LoaderWriteDecision_LOADER_WRITE_ALLOWED, first.decision);
    TEST_ASSERT_EQUAL_MEMORY(first.safety_permit_id.bytes, next.safety_permit_id.bytes, 28);
    TEST_ASSERT_EQUAL(PACKAGE_EMPTY, state());
    TEST_ASSERT_EQUAL(first.staging.availability, next.staging.availability);
    TEST_ASSERT_EQUAL(enabled, scheduler_execution_enabled());
}

static void test_loader_revocation_after_begin_and_immediate_rearm(void)
{
    sbb_LoaderSafetyStatus admitted = strictBegin();
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_interlock(1));
    sbb_LoaderSafetyStatus revoked = loaderEvidence();
    TEST_ASSERT_EQUAL(sbb_LoaderWriteDecision_LOADER_WRITE_DENIED, revoked.decision);
    TEST_ASSERT_EQUAL(0, revoked.staging.received_prefix);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_interlock(0));
    sbb_LoaderSafetyStatus rearmed = loaderEvidence();
    TEST_ASSERT_EQUAL(sbb_LoaderWriteDecision_LOADER_WRITE_ALLOWED, rearmed.decision);
    TEST_ASSERT_EQUAL(sbb_LoaderWriteDecision_LOADER_WRITE_DENIED, rearmed.attempt_decision);
    TEST_ASSERT_NOT_EQUAL(
        0, memcmp(admitted.safety_permit_id.bytes, rearmed.safety_permit_id.bytes, 28));
    strictChunk(admitted.staging.attempt, 0);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, lastResult);
    TEST_ASSERT_EQUAL(0, loaderEvidence().staging.received_prefix);
    sbb_LoaderSafetyStatus fresh = strictBegin();
    TEST_ASSERT_NOT_EQUAL(admitted.staging.attempt, fresh.staging.attempt);
    strictChunk(fresh.staging.attempt, 0);
    TEST_ASSERT_EQUAL(sbb_Frame_ack_tag, rx.which_body);
}

static void test_loader_revocation_between_chunks_preserves_prefix(void)
{
    sbb_LoaderSafetyStatus admitted = strictBegin();
    strictChunk(admitted.staging.attempt, 0);
    TEST_ASSERT_EQUAL(sbb_Frame_ack_tag, rx.which_body);
    TEST_ASSERT_EQUAL(512, rx.body.ack.confirmed_prefix);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_interlock(1));
    strictChunk(admitted.staging.attempt, 1);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, lastResult);
    TEST_ASSERT_EQUAL(512, rx.body.result.confirmed_prefix);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_interlock(0));
    strictChunk(admitted.staging.attempt, 1);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, lastResult);
    sbb_LoaderSafetyStatus stopped = loaderEvidence();
    TEST_ASSERT_EQUAL(512, stopped.staging.received_prefix);
    TEST_ASSERT_EQUAL(sbb_ProgramStagingIdentity_Phase_STAGING_INTERRUPTED, stopped.staging.phase);
    sbb_LoaderSafetyStatus fresh = strictBegin();
    TEST_ASSERT_NOT_EQUAL(admitted.staging.attempt, fresh.staging.attempt);
    strictChunk(fresh.staging.attempt, 0);
    TEST_ASSERT_EQUAL(sbb_Frame_ack_tag, rx.which_body);
}

static void repeatLoaderRequest(void)
{
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t length;
    uint16_t framed;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &length));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, length, wire, sizeof wire, &framed));
    simUsbInject(wire, framed);
    pump();
}

static void test_loader_revocation_precedes_cached_ack_and_end(void)
{
    sbb_LoaderSafetyStatus admitted = strictBegin();
    strictChunk(admitted.staging.attempt, 0);
    TEST_ASSERT_EQUAL(sbb_Frame_ack_tag, rx.which_body);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_interlock(1));
    repeatLoaderRequest();
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, lastResult);
    TEST_ASSERT_EQUAL(512, rx.body.result.confirmed_prefix);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_interlock(0));
    admitted = strictBegin();
    strictChunk(admitted.staging.attempt, 0);
    strictChunk(admitted.staging.attempt, 1);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_end_tag;
    tx.body.load_end.load_attempt = admitted.staging.attempt;
    tx.body.load_end.safety_permit_id.size = 28;
    memcpy(tx.body.load_end.safety_permit_id.bytes, admitted.safety_permit_id.bytes, 28);
    send();
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    TEST_ASSERT_EQUAL(sizeof loader_large_sbp, rx.body.result.confirmed_prefix);
    TEST_ASSERT_EQUAL(PACKAGE_READY, state());
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_interlock(1));
    repeatLoaderRequest();
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, lastResult);
    TEST_ASSERT_EQUAL(PACKAGE_READY, state());
}

static void test_loader_storage_error_never_advances_confirmed_prefix(void)
{
    sbb_LoaderSafetyStatus admitted = strictBegin();
    simStorageFailNext(1, 0, 0);
    /* Query must not consume the scheduled storage error or alter the attempt. */
    sbb_LoaderSafetyStatus before = loaderEvidence();
    TEST_ASSERT_EQUAL(admitted.staging.attempt, before.staging.attempt);
    strictChunk(admitted.staging.attempt, 0);
    TEST_ASSERT_EQUAL(HAL_IO, lastResult);
    TEST_ASSERT_EQUAL(0, rx.body.result.confirmed_prefix);
    TEST_ASSERT_EQUAL(0, loaderEvidence().staging.received_prefix);
}

static void revokeAdmittedPackageWrite(void *context)
{
    uint8_t *observed = context;
    SafetyLoaderSnapshot snapshot;
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_snapshot(&snapshot));
    TEST_ASSERT_TRUE(snapshot.inFlight);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_interlock(1));
    *observed = 1;
}

static void test_loader_successful_inflight_write_advances_prefix_despite_revocation(void)
{
    sbb_LoaderSafetyStatus admitted = strictBegin();
    uint8_t revoked = 0;
    simStorageAfterNextPackageWrite(revokeAdmittedPackageWrite, &revoked);
    strictChunk(admitted.staging.attempt, 0);
    TEST_ASSERT_TRUE(revoked);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, lastResult);
    TEST_ASSERT_EQUAL(512, rx.body.result.confirmed_prefix);
    sbb_LoaderSafetyStatus evidence = loaderEvidence();
    TEST_ASSERT_EQUAL(512, evidence.staging.received_prefix);
    TEST_ASSERT_EQUAL(sbb_ProgramStagingIdentity_Phase_STAGING_INTERRUPTED, evidence.staging.phase);
    TEST_ASSERT_FALSE(evidence.operation_in_flight);
    uint8_t actual[512];
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_PKG_0, 0, actual, sizeof actual));
    TEST_ASSERT_EQUAL_MEMORY(loader_large_sbp, actual, sizeof actual);
    TEST_ASSERT_EQUAL(ERR_OK, safety_supervisor_loader_interlock(0));
    strictChunk(admitted.staging.attempt, 1);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, lastResult);
    TEST_ASSERT_EQUAL(512, loaderEvidence().staging.received_prefix);
}

static void test_loader_boot_mismatch_reports_unknown_without_changing_attempt(void)
{
    sbb_LoaderSafetyStatus admitted = strictBegin();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_loader_safety_tag;
    tx.body.read_loader_safety.request_nonce = 456;
    tx.body.read_loader_safety.expected_boot_id.size = 16;
    memcpy(tx.body.read_loader_safety.expected_boot_id.bytes, admitted.boot_id.bytes, 16);
    tx.body.read_loader_safety.expected_boot_id.bytes[0] ^= 1;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_loader_safety_status_tag, rx.which_body);
    TEST_ASSERT_TRUE(rx.body.loader_safety_status.boot_mismatch);
    TEST_ASSERT_EQUAL(456, rx.body.loader_safety_status.request_nonce);
    TEST_ASSERT_EQUAL(sbb_LoaderWriteDecision_LOADER_WRITE_UNKNOWN,
                      rx.body.loader_safety_status.decision);
    TEST_ASSERT_EQUAL(sbb_LoaderWriteDecision_LOADER_WRITE_UNKNOWN,
                      rx.body.loader_safety_status.attempt_decision);
    sbb_LoaderSafetyStatus after = loaderEvidence();
    TEST_ASSERT_EQUAL(admitted.staging.attempt, after.staging.attempt);
    TEST_ASSERT_EQUAL_MEMORY(admitted.safety_permit_id.bytes, after.safety_permit_id.bytes, 28);
    TEST_ASSERT_EQUAL(PACKAGE_RECEIVING, state());
}

static void test_loader_wrong_attempt_does_not_retire_current_transfer(void)
{
    sbb_LoaderSafetyStatus admitted = strictBegin();
    strictChunk(admitted.staging.attempt + 1, 0);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, lastResult);
    sbb_LoaderSafetyStatus still = loaderEvidence();
    TEST_ASSERT_EQUAL(sbb_LoaderWriteDecision_LOADER_WRITE_ALLOWED, still.attempt_decision);
    TEST_ASSERT_EQUAL(0, still.staging.received_prefix);
    strictChunk(admitted.staging.attempt, 0);
    TEST_ASSERT_EQUAL(sbb_Frame_ack_tag, rx.which_body);
    TEST_ASSERT_EQUAL(512, rx.body.ack.confirmed_prefix);
}

static void test_loader_new_authority_never_resurrects_previous_attempt(void)
{
    sbb_LoaderSafetyStatus admitted = strictBegin();
    hello();
    sbb_LoaderSafetyStatus after = loaderEvidence();
    TEST_ASSERT_EQUAL(sbb_LoaderWriteDecision_LOADER_WRITE_ALLOWED, after.decision);
    TEST_ASSERT_EQUAL(sbb_LoaderWriteDecision_LOADER_WRITE_DENIED, after.attempt_decision);
    TEST_ASSERT_NOT_EQUAL(
        0, memcmp(admitted.safety_permit_id.bytes, after.safety_permit_id.bytes, 28));
    strictChunk(admitted.staging.attempt, 0);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, lastResult);
    sbb_LoaderSafetyStatus fresh = strictBegin();
    TEST_ASSERT_NOT_EQUAL(admitted.staging.attempt, fresh.staging.attempt);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_loader_query_is_read_only_and_stable);
    RUN_TEST(test_loader_boot_mismatch_reports_unknown_without_changing_attempt);
    RUN_TEST(test_loader_wrong_attempt_does_not_retire_current_transfer);
    RUN_TEST(test_loader_new_authority_never_resurrects_previous_attempt);
#if defined(SBB_LOADER_SAFETY_BENCH) && SBB_LOADER_SAFETY_BENCH
    RUN_TEST(test_loader_revocation_after_begin_and_immediate_rearm);
    RUN_TEST(test_loader_revocation_between_chunks_preserves_prefix);
    RUN_TEST(test_loader_revocation_precedes_cached_ack_and_end);
    RUN_TEST(test_loader_storage_error_never_advances_confirmed_prefix);
    RUN_TEST(test_loader_successful_inflight_write_advances_prefix_despite_revocation);
#endif
    RUN_TEST(test_identity_rebuilds_saved_digest_after_reboot);
    RUN_TEST(test_identity_during_detach_never_attests_the_previous_binding);
    RUN_TEST(test_identity_query_does_not_consume_storage_operations);
    RUN_TEST(test_identity_separates_active_candidate_trial_and_commit);
    RUN_TEST(test_identity_rollback_and_stopped_vm_preserve_actual_digest);
    RUN_TEST(test_identity_disconnect_preserves_same_attempt_and_received_prefix);
    RUN_TEST(test_identity_rejects_uncorrelated_query_without_starting_vm);
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    RUN_TEST(test_detach_waits_for_complete_worker_round_before_unload);
#endif
    RUN_TEST(test_manual_rows_standby_release_before_restart);
    RUN_TEST(test_firmware_stop_survives_flow_session_reset_and_saved_program_reboots);
    RUN_TEST(test_firmware_stop_preserves_package_and_never_resumes_automatically);
    RUN_TEST(test_firmware_stop_rejects_unconfirmed_isolation);
    RUN_TEST(test_package_using_missing_device_is_rejected_without_stopping_old_program);
    RUN_TEST(test_topology_cannot_remove_a_device_referenced_by_the_attached_program);
    RUN_TEST(test_configuration_does_not_restart_a_stopped_package);
    RUN_TEST(test_health_shutdown_between_install_and_commit_prevents_resume);
    RUN_TEST(test_configuration_waits_for_durable_decision_then_resumes_same_package);
    RUN_TEST(test_configuration_install_failure_restores_old_runtime_without_erasing_package);
    RUN_TEST(test_configuration_rollback_after_storage_rejection_preserves_global_pause);
    RUN_TEST(test_bad_isolation_rejects_configuration_and_never_calls_install);
    RUN_TEST(test_configuration_reservation_can_be_released_before_stopping);
    RUN_TEST(test_driver_class_mismatch_does_not_create_instances);
    RUN_TEST(test_status_reads_system_cpu_sample_without_resampling_hal);
    RUN_TEST(test_safe_exit_final_commit_failure_preserves_next_boot_safe_fence);
    RUN_TEST(test_safe_exit_failed_isolation_keeps_saved_slot_and_crash_count);
    RUN_TEST(test_safe_exit_storage_failure_keeps_latch_and_allows_stopped_retry);
    RUN_TEST(test_three_crashes_exit_safe_to_standby_without_executing_saved_program);
    RUN_TEST(test_next_safe_boot_keeps_program_dormant_until_explicit_flow_action);
    RUN_TEST(test_driver_report_error_reinit_and_good_publication_recovery);
    RUN_TEST(test_led_on_command_executes_bytecode_and_sets_only_declared_output);
    RUN_TEST(test_command_descriptor_and_bytecode_reply_through_loader);
    RUN_TEST(test_device_topic_range_is_contiguous_despite_interleaved_package);
    RUN_TEST(test_driver_capacity_is_checked_before_creating_any_instance);
    RUN_TEST(test_two_local_devices_start_separate_driver_instances);
    RUN_TEST(test_explicit_demo_is_not_overridden_by_saved_program);
    RUN_TEST(test_multichunk_verification_and_alternating_slots);
    RUN_TEST(test_unverified_program_cannot_start);
    RUN_TEST(test_storage_write_and_commit_failures_keep_old_slot);
    RUN_TEST(test_safety_fault_rolls_back_trial);
    RUN_TEST(test_failed_trial_preserves_stopped_previous_program);
    RUN_TEST(test_complete_upload_trial_commit_and_boot);
    RUN_TEST(test_bad_new_program_rolls_back_old);
    RUN_TEST(test_bad_first_program_returns_to_empty);
    RUN_TEST(test_old_program_runs_during_receive_and_disconnect);
    RUN_TEST(test_swap_stops_old_before_binding_and_starting_only_new_contexts);
    RUN_TEST(test_verified_inactive_slot_keeps_old_program_running);
    RUN_TEST(test_digest_failure_and_size_boundary);
    RUN_TEST(test_stop_resume_delete_and_reboot);
    RUN_TEST(test_corrupt_saved_slot_does_not_boot);
    RUN_TEST(test_disconnect_cancels_queued_start);
    RUN_TEST(test_trial_finishes_after_pc_disconnect);
    RUN_TEST(test_delete_waits_for_confirmed_row_isolation);
    RUN_TEST(test_bad_isolation_prevents_delete_and_preserves_flash);
    return UNITY_END();
}
