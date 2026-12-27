/** DBG-01: protocol positions/capacity, VM isolation and session ownership. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "debug_control.h"
#include "interpreter.h"
#include "interpreter_private.h"
#include "debug_wait_sbp.h"
#include "debug_trap_sbp.h"
#include "scheduler.h"
#include "flow_channel.h"
#include "message_codec.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "sim_control.h"
#include "error_codes.h"
#include "isa.h"
#include "system_tables.h"
#include "debug_points_sbp.h"
#include "debug_third_sbp.h"
static uint32_t expectedPt;
static uint32_t expectedPc;
static uint32_t expectedReason;
static uint32_t lastSequence;
static HalQueue *queue;
static sbb_Frame tx;
static sbb_Frame rx;
static sbb_Frame decoded;
static unsigned notices;
static uint8_t bytes[16384];
static uint8_t answered;
static uint8_t run_debug;
static unsigned used;
static uint32_t ids;
static uint32_t wanted;

static void pump(void)
{
    UsbEvent event;

    while (hal_queue_receive(queue, &event, 0) == ERR_OK)
    {
        flow_channel_on_usb(&event);
    }
    if (run_debug)
    {
        TEST_ASSERT_EQUAL(ERR_OK, debug_control_round());
    }
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_round());
    used += simUsbTake(bytes + used, sizeof bytes - used);
    unsigned at = 0;

    while (at < used)
    {
        unsigned end = at;

        while (end < used && bytes[end])
        {
            end++;
        }
        if (end == used)
        {
            break;
        }
        uint8_t raw[600];
        uint16_t size;
        TEST_ASSERT_EQUAL(ERR_OK,
                          message_codec_unframe(bytes + at, end - at, raw, sizeof raw, &size));
        TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, size, &decoded));
        at = end + 1;
        if (decoded.request_id == wanted && wanted)
        {
            rx = decoded;
            answered = 1;
        }
        if (decoded.which_body == sbb_Frame_stopped_at_tag)
        {
            notices++;
            lastSequence = decoded.body.stopped_at.sequence;
            TEST_ASSERT_NOT_EQUAL(0, lastSequence);
            TEST_ASSERT_EQUAL(0, decoded.request_id);
            TEST_ASSERT_EQUAL(expectedPt, decoded.body.stopped_at.protothread);
            TEST_ASSERT_EQUAL(expectedPc, decoded.body.stopped_at.position);
            TEST_ASSERT_EQUAL(expectedReason, decoded.body.stopped_at.reason);
        }
    }
    memmove(bytes, bytes + at, used - at);
    used -= at;
}

static void sendOnly(void)
{
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t n;
    uint16_t size;
    tx.request_id = wanted = ++ids;
    answered = 0;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &size));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, size, wire, sizeof wire, &n));
    simUsbInject(wire, n);
}

static void request(void)
{
    sendOnly();

    for (unsigned i = 0; i < 100 && !answered; i++)
    {
        pump();
    }
    TEST_ASSERT_TRUE(answered);
}

static ErrorCode point(uint32_t pt, uint32_t pc)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_breakpoint_tag;
    tx.body.breakpoint.protothread = pt;
    tx.body.breakpoint.position = pc;
    request();
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    TEST_ASSERT_EQUAL(rx.body.result.error == ERR_OK, rx.body.result.ok);
    return rx.body.result.error;
}

static void hello(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    request();
}

void setUp(void)
{
    test_reset_all();
    diagnostics_init(0);
    internal_bus_init();
    interpreter_init();
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(debug_points_sbp, sizeof debug_points_sbp));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_init(NULL));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(16, sizeof(UsbEvent), &queue));
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_init(queue));
    TEST_ASSERT_EQUAL(ERR_OK, debug_control_init());
    used = ids = wanted = notices = 0;
    expectedPt = expectedPc = expectedReason = lastSequence = 0;
    run_debug = 1;
    hello();
}

void tearDown(void)
{
}

static void test_positions_are_chapter_local_instruction_starts(void)
{
    TEST_ASSERT_EQUAL(DBG_INVALID_POSITION, point(0, 1));  /* PUSH operand */
    TEST_ASSERT_EQUAL(DBG_INVALID_POSITION, point(0, 23)); /* next chapter */
    TEST_ASSERT_EQUAL(DBG_INVALID_POSITION, point(2, 0));
    TEST_ASSERT_EQUAL(DBG_INVALID_POSITION, point(0x100, 0));
    TEST_ASSERT_EQUAL(DBG_INVALID_POSITION, point(0, UINT32_MAX));
    TEST_ASSERT_EQUAL(ERR_OK, point(0, 5));
}

static void test_sixteen_ids_and_freed_slot_reuse(void)
{
    for (unsigned i = 0; i < 16; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, point(0, 6 + i));
        TEST_ASSERT_EQUAL(i, rx.body.result.position);
    }
    TEST_ASSERT_EQUAL(DBG_TOO_MANY, point(0, 0));
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_remove_breakpoint_tag;
    tx.body.remove_breakpoint.id = 7;
    request();
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.result.error);
    TEST_ASSERT_EQUAL(ERR_OK, point(0, 0));
    TEST_ASSERT_EQUAL(7, rx.body.result.position);
    tx.which_body = sbb_Frame_remove_breakpoint_tag;
    tx.body.remove_breakpoint.id = 256;
    request();
    TEST_ASSERT_EQUAL(DBG_INVALID_POSITION, rx.body.result.error);
}

static void test_breakpoint_stops_before_instruction_and_other_pt_runs(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, point(0, 0));
    TurnResult result;
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(0, &result));
    TEST_ASSERT_EQUAL(TURN_WAITING, result);
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(0, ctx->pc);
    TEST_ASSERT_EQUAL(0, ctx->sp);
    TEST_ASSERT_EQUAL(0, ctx->instr_count);
    TEST_ASSERT_TRUE(ctx->debug_flags & 1);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(1, &result));
    TEST_ASSERT_EQUAL(TURN_READY, result);
    interpreter_context(1, &ctx);
    TEST_ASSERT_EQUAL(1, ctx->locals[0]);
    pump();
    TEST_ASSERT_EQUAL(1, notices);
    interpreter_run_turn(0, &result);
    pump();
    TEST_ASSERT_EQUAL(1, notices);
}

static void test_comm_never_mutates_vm_and_old_program_request_is_refused(void)
{
    run_debug = 0;
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_breakpoint_tag;
    sendOnly();
    pump();
    TEST_ASSERT_FALSE(answered);
    TurnResult result;
    interpreter_run_turn(0, &result);
    TEST_ASSERT_EQUAL(TURN_FINISHED, result);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_remove_user_topics());
    interpreter_load(debug_points_sbp, sizeof debug_points_sbp);
    run_debug = 1;
    pump();
    TEST_ASSERT_TRUE(answered);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, rx.body.result.error);
    interpreter_run_turn(0, &result);
    TEST_ASSERT_EQUAL(TURN_FINISHED, result);
    TEST_ASSERT_EQUAL(0, notices);
}

static void test_disconnect_releases_only_debug_pauses_and_stale_commands(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, point(0, 0));
    TurnResult result;
    interpreter_run_turn(0, &result);
    simUsbConnect(0);
    pump();
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    TEST_ASSERT_EQUAL(0, ctx->debug_flags);
    interpreter_run_turn(0, &result);
    TEST_ASSERT_EQUAL(TURN_FINISHED, result);
    simUsbConnect(1);
    pump();
    hello();
    TEST_ASSERT_EQUAL(ERR_OK, point(0, 0));
    /* A new program clears the old table even if its topic table was empty. */
    interpreter_load(debug_points_sbp, sizeof debug_points_sbp);
    interpreter_run_turn(0, &result);
    TEST_ASSERT_EQUAL(TURN_FINISHED, result);
    TEST_ASSERT_EQUAL(ERR_OK, point(0, 0));
    TEST_ASSERT_EQUAL(0, rx.body.result.position);
}

/* DBG-05: timeout is exactly 3 s; Comm wakes Runtime without mutating VM. */
static void test_timeout_cleans_debug_at_runtime_boundary_and_reuses_all_ids(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, point(0, 0));
    TurnResult result;
    interpreter_run_turn(0, &result);
    pump();
    run_debug = 0;
    uint8_t linked;
    simAdvanceUs(2999999);
    pump();
    flow_channel_linked(&linked);
    TEST_ASSERT_TRUE(linked);
    TEST_ASSERT_EQUAL(1, contexts[0].debug_flags);
    simAdvanceUs(1);
    pump();
    flow_channel_linked(&linked);
    TEST_ASSERT_FALSE(linked);
    TEST_ASSERT_EQUAL(1, contexts[0].debug_flags); /* Comm has not touched the VM. */
    debug_control_round();
    TEST_ASSERT_EQUAL(0, contexts[0].debug_flags);
    TEST_ASSERT_FALSE(vm_debug_active);
    interpreter_run_turn(0, &result);
    TEST_ASSERT_EQUAL(TURN_FINISHED, result);
    run_debug = 1;
    hello();

    for (unsigned id = 0; id < 16; id++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, point(0, 6 + id));
        TEST_ASSERT_EQUAL(id, rx.body.result.position);
    }
}

static ErrorCode globalPauseResult;

static void globalPauseReply(uint32_t token, ErrorCode error)
{
    (void)token;
    globalPauseResult = error;
}

static void test_cleanup_preserves_real_wait_terminal_state_and_independent_global_pause(void)
{
    contexts[0].state = PT_WAITING;
    contexts[0].wait_reason = WAIT_OPERATION;
    contexts[0].operation_id = 1234;
    contexts[0].wake_us = 5000000;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_debug_control(0, DEBUG_PAUSE));
    contexts[1].state = PT_ERROR;
    contexts[1].error_code = VM_DIVISION_BY_ZERO;
    scheduler_command(CMD_PAUSE_ALL, 0, globalPauseReply);
    scheduler_round();
    TEST_ASSERT_EQUAL(ERR_OK, globalPauseResult);
    simUsbConnect(0);
    pump();
    pump();
    TEST_ASSERT_EQUAL(0, contexts[0].debug_flags);
    TEST_ASSERT_EQUAL(PT_WAITING, contexts[0].state);
    TEST_ASSERT_EQUAL(WAIT_OPERATION, contexts[0].wait_reason);
    TEST_ASSERT_EQUAL(1234, contexts[0].operation_id);
    TEST_ASSERT_EQUAL(5000000, contexts[0].wake_us);
    TEST_ASSERT_EQUAL(PT_ERROR, contexts[1].state);
    TEST_ASSERT_EQUAL(VM_DIVISION_BY_ZERO, contexts[1].error_code);
    scheduler_command(CMD_RESUME_ALL, 0, globalPauseReply);
    scheduler_round();
    TEST_ASSERT_EQUAL(ERR_OK, globalPauseResult);
}

static void test_disconnect_discards_queued_pause_and_pending_step(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_debug_control(0, DEBUG_PAUSE));
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_debug_control(0, DEBUG_STEP));
    TEST_ASSERT_EQUAL(2, contexts[0].debug_flags);
    run_debug = 0;
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_pause_tag;
    sendOnly();
    pump();
    TEST_ASSERT_FALSE(answered);
    simUsbConnect(0);
    pump();
    debug_control_round();
    TEST_ASSERT_EQUAL(0, contexts[0].debug_flags);
    TEST_ASSERT_FALSE(vm_debug_active);
    run_debug = 1;
    simUsbConnect(1);
    pump();
    hello();
    TurnResult result;
    interpreter_run_turn(0, &result);
    TEST_ASSERT_EQUAL(TURN_FINISHED, result);
    TEST_ASSERT_EQUAL(0, contexts[0].debug_flags);
}

static void test_stopped_notice_retries_full_reply_queue(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, point(0, 0));
    simUsbSetSendLimit(0);
    sbb_Frame reply = sbb_Frame_init_zero;
    reply.which_body = sbb_Frame_result_tag;
    unsigned n = 0;

    while (flow_channel_send(CHANNEL_USB, &reply, PRIORITY_REPLY) == ERR_OK)
    {
        n++;
    }
    TEST_ASSERT_GREATER_THAN(0, n);
    TurnResult result;
    interpreter_run_turn(0, &result);
    pump();
    TEST_ASSERT_EQUAL(0, notices);
    simUsbSetSendLimit(UINT16_MAX);

    for (unsigned i = 0; i < 200 && !notices; i++)
    {
        pump();
    }
    TEST_ASSERT_EQUAL(1, notices);
}

static ErrorCode conditional(const uint8_t *condition, unsigned len, uint32_t count,
                             uint8_t log_only)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_breakpoint_tag;
    tx.body.breakpoint.condition.size = len;
    if (len)
    {
        memcpy(tx.body.breakpoint.condition.bytes, condition, len);
    }
    tx.body.breakpoint.count = count;
    tx.body.breakpoint.log_only = log_only;
    request();
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    return rx.body.result.error;
}

static unsigned countLog(uint16_t message)
{
    LogRecord records[32];
    uint16_t count;
    uint32_t next;
    unsigned found = 0;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read(0, records, 32, &count, &next));

    for (unsigned i = 0; i < count; i++)
    {
        if (records[i].source == LOG_SOURCE_DEBUG_CONTROL && records[i].message_id == message)
        {
            found++;
            TEST_ASSERT_EQUAL(0, records[i].arg0);
            TEST_ASSERT_EQUAL(0, records[i].arg1);
        }
    }
    return found;
}

static void test_only_true_conditions_count_and_third_true_visit_stops(void)
{
    uint8_t greater[] = {
        OP_PUSH_I8,
        10,
        OP_LOAD_L,
        0,
        OP_LT_I,
        OP_HALT,
    };
    TEST_ASSERT_EQUAL(ERR_OK, conditional(greater, sizeof greater, 3, 0));
    const unsigned values[] = {
        11,
        5,
        11,
        5,
        11,
    };

    for (unsigned i = 0; i < 5; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_reset_context(0));
        ProtothreadContext *ctx;
        interpreter_context(0, &ctx);
        ctx->locals[0] = values[i];
        TurnResult result;
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(0, &result));
        UNITY_INT selectedExpected;
        if (i == 4)
        {
            selectedExpected = TURN_WAITING;
        }
        else
        {
            selectedExpected = TURN_FINISHED;
        }
        TEST_ASSERT_EQUAL(selectedExpected, result);
    }
    pump();
    TEST_ASSERT_EQUAL(1, notices);
}

static void test_log_only_continues_after_count_threshold_and_counter_saturates(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, conditional(NULL, 0, 3, 1));

    for (unsigned i = 0; i < 4; i++)
    {
        interpreter_reset_context(0);
        TurnResult result;
        interpreter_run_turn(0, &result);
        TEST_ASSERT_EQUAL(TURN_FINISHED, result);
    }
    TEST_ASSERT_EQUAL(2, countLog(LOG_MSG_BREAKPOINT_HIT));
    pump();
    TEST_ASSERT_EQUAL(0, notices);
    /* Remove the prior point in this session; no hit-count wrap at 65535. */
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_remove_breakpoint_tag;
    tx.body.remove_breakpoint.id = 0;
    request();
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.result.error);
    TEST_ASSERT_EQUAL(ERR_OK, conditional(NULL, 0, UINT16_MAX, 1));

    for (unsigned i = 0; i < 65540; i++)
    {
        interpreter_reset_context(0);
        TurnResult result;
        interpreter_run_turn(0, &result);
        TEST_ASSERT_EQUAL(TURN_FINISHED, result);
    }
    TEST_ASSERT_EQUAL(8, countLog(LOG_MSG_BREAKPOINT_HIT));
}

static void test_bad_condition_or_wide_count_never_allocates_a_slot(void)
{
    uint8_t store[] = {
        OP_PUSH_I8,
        1,
        OP_STORE_G,
        0,
        OP_HALT,
    };
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION, conditional(store, sizeof store, 0, 0));
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION, conditional(NULL, 0, 65536, 0));
    TEST_ASSERT_EQUAL(ERR_OK, point(0, 0));
    TEST_ASSERT_EQUAL(0, rx.body.result.position);
}

static void test_condition_math_failure_is_false_warns_once_and_can_recover(void)
{
    uint8_t divide[] = {
        OP_PUSH_I8,
        1,
        OP_LOAD_L,
        0,
        OP_DIV_I,
        OP_HALT,
    };
    TEST_ASSERT_EQUAL(ERR_OK, conditional(divide, sizeof divide, 0, 0));

    for (unsigned i = 0; i < 3; i++)
    {
        interpreter_reset_context(0);
        TurnResult result;
        interpreter_run_turn(0, &result);
        TEST_ASSERT_EQUAL(TURN_FINISHED, result);
    }
    TEST_ASSERT_EQUAL(1, countLog(DBG_INVALID_CONDITION));
    interpreter_reset_context(0);
    ProtothreadContext *ctx;
    interpreter_context(0, &ctx);
    ctx->locals[0] = 1;
    TurnResult result;
    interpreter_run_turn(0, &result);
    TEST_ASSERT_EQUAL(TURN_WAITING, result);
    TEST_ASSERT_EQUAL(0, ctx->error_code);
    pump();
    TEST_ASSERT_EQUAL(1, notices);
}

static ErrorCode control(uint16_t kind, uint32_t pt)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = kind;
    if (kind == sbb_Frame_step_tag)
    {
        tx.body.step.protothread = pt;
    }
    else if (kind == sbb_Frame_resume_tag)
    {
        tx.body.resume.protothread = pt;
    }
    else
    {
        tx.body.pause.protothread = pt;
    }
    request();
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    return rx.body.result.error;
}

static void readVars(uint32_t pt, uint32_t snapshot, uint32_t offset, uint32_t count)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_variables_tag;
    tx.body.read_variables.protothread = pt;
    tx.body.read_variables.snapshot = snapshot;
    tx.body.read_variables.offset = offset;
    tx.body.read_variables.count = count;
    request();
}

static void test_step_then_resume_skips_only_the_already_hit_breakpoint(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, point(0, 0));
    TurnResult result;
    interpreter_run_turn(0, &result);
    pump();
    expectedPc = 5;
    expectedReason = 1;
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_step_tag, 0));
    uint32_t fence = rx.body.result.position;
    interpreter_run_turn(0, &result);
    TEST_ASSERT_EQUAL(TURN_WAITING, result);
    pump();
    TEST_ASSERT_GREATER_THAN(fence, lastSequence);
    TEST_ASSERT_EQUAL(5, contexts[0].pc);
    TEST_ASSERT_EQUAL(1, contexts[0].sp);
    TEST_ASSERT_EQUAL(7, contexts[0].stack[0]);
    TEST_ASSERT_EQUAL(ERR_OK, point(0, 5));
    expectedReason = 0;
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_resume_tag, 0));
    interpreter_run_turn(0, &result);
    TEST_ASSERT_EQUAL(TURN_WAITING, result);
    TEST_ASSERT_EQUAL(1, contexts[0].sp);
    pump();
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_resume_tag, 0));
    interpreter_run_turn(0, &result);
    TEST_ASSERT_EQUAL(TURN_FINISHED, result);
    TEST_ASSERT_EQUAL(0, contexts[0].sp);
    TEST_ASSERT_EQUAL(3, notices);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, control(sbb_Frame_step_tag, 0));
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, control(sbb_Frame_resume_tag, 0));
    readVars(0, 0, 0, 0);
    TEST_ASSERT_EQUAL(sbb_Frame_variables_tag, rx.which_body);
    TEST_ASSERT_EQUAL(PT_DONE, rx.body.variables.state);
}

/* Original DBG-03 rows: actual zero-based PT2 and one-byte NOP. */
static void test_third_pt_step_moves_one_byte_and_other_two_keep_running(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(debug_third_sbp, sizeof debug_third_sbp));
    pump();
    const uint32_t start = contexts[2].pc;
    expectedPt = 2;
    expectedPc = start;
    expectedReason = 2;
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_pause_tag, 2));
    TEST_ASSERT_EQUAL(1, notices);
    TEST_ASSERT_EQUAL(start, contexts[2].pc);
    TurnResult result;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(2, &result));
    TEST_ASSERT_EQUAL(TURN_WAITING, result);

    for (unsigned pt = 0; pt < 2; pt++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(pt, &result));
        TEST_ASSERT_EQUAL(1, contexts[pt].locals[0]);
    }
    expectedPc = start + 1;
    expectedReason = 1;
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_step_tag, 2));
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(2, &result));
    TEST_ASSERT_EQUAL(TURN_WAITING, result);
    pump();
    TEST_ASSERT_EQUAL(2, notices);
    TEST_ASSERT_EQUAL(start + 1, contexts[2].pc);
    TEST_ASSERT_EQUAL(1, contexts[2].instr_count);
    TEST_ASSERT_TRUE(contexts[2].debug_flags & 1);

    for (unsigned pt = 0; pt < 2; pt++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(pt, &result));
        TEST_ASSERT_EQUAL(2, contexts[pt].locals[0]);
    }
    TEST_ASSERT_EQUAL(start + 1, contexts[2].pc);
}

static void test_pause_idempotence_and_step_wait_preserve_the_real_deadline(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(debug_wait_sbp, sizeof debug_wait_sbp));
    pump();
    expectedReason = 2;
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_pause_tag, 0));
    TEST_ASSERT_EQUAL(1, notices);
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_pause_tag, 0));
    TEST_ASSERT_EQUAL(1, notices);
    expectedReason = 1;
    expectedPc = 2;
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_step_tag, 0));
    TurnResult result;
    interpreter_run_turn(0, &result);
    pump();
    expectedPc = 5;
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_step_tag, 0));
    interpreter_run_turn(0, &result);
    pump();
    TEST_ASSERT_EQUAL(PT_WAITING, contexts[0].state);
    TEST_ASSERT_EQUAL(WAIT_TIME, contexts[0].wait_reason);
    uint64_t deadline = contexts[0].wake_us;
    unsigned before = notices;
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_step_tag, 0));
    scheduler_round();
    pump();
    TEST_ASSERT_EQUAL(PT_WAITING, contexts[0].state);
    TEST_ASSERT_EQUAL(deadline, contexts[0].wake_us);
    TEST_ASSERT_EQUAL(before, notices);
    simAdvanceUs(20000);
    expectedPc = 7;
    scheduler_round();
    pump();
    TEST_ASSERT_EQUAL(PT_READY, contexts[0].state);
    TEST_ASSERT_TRUE(contexts[0].debug_flags & 1);
    TEST_ASSERT_EQUAL(1, contexts[0].sp);
    TEST_ASSERT_EQUAL(7, contexts[0].stack[0]);
    TEST_ASSERT_EQUAL(before + 1, notices);
    expectedPc = 8;
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_step_tag, 0));
    interpreter_run_turn(0, &result);
    pump();
    TEST_ASSERT_EQUAL(TURN_FINISHED, result);
    TEST_ASSERT_EQUAL(PT_DONE, contexts[0].state);
}

static void test_resume_does_not_make_an_operation_ready_and_step_trap_stays_error(void)
{
    uint16_t operation;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_begin_operation(0, 100000, &operation));
    expectedReason = 2;
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_pause_tag, 0));
    uint64_t deadline = contexts[0].wake_us;
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_resume_tag, 0));
    TEST_ASSERT_EQUAL(PT_WAITING, contexts[0].state);
    TEST_ASSERT_EQUAL(operation, contexts[0].operation_id);
    TEST_ASSERT_EQUAL(deadline, contexts[0].wake_us);
    TEST_ASSERT_EQUAL(WAIT_OPERATION, contexts[0].wait_reason);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_operation_done(operation, 0, 0));
    TEST_ASSERT_EQUAL(PT_READY, contexts[0].state);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(debug_trap_sbp, sizeof debug_trap_sbp));
    pump();
    expectedPc = 0;
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_pause_tag, 0));
    expectedReason = 1;
    TurnResult result;

    for (unsigned pc = 2; pc <= 5;)
    {
        expectedPc = pc;
        TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_step_tag, 0));
        interpreter_run_turn(0, &result);
        pump();

        if (pc == 2)
        {
            pc += 2;
        }
        else
        {
            pc += 1;
        }
    }
    TEST_ASSERT_EQUAL(TURN_ERROR, result);
    TEST_ASSERT_EQUAL(PT_ERROR, contexts[0].state);
    TEST_ASSERT_EQUAL(VM_DIVISION_BY_ZERO, contexts[0].error_code);
    readVars(0, 0, 0, 0);
    TEST_ASSERT_EQUAL(sbb_Frame_variables_tag, rx.which_body);
    TEST_ASSERT_EQUAL(VM_DIVISION_BY_ZERO, rx.body.variables.error_code);
    TEST_ASSERT_EQUAL(4, rx.body.variables.error_position);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, control(sbb_Frame_resume_tag, 0));
}

static void test_variable_pages_are_one_frozen_snapshot_and_fit_worst_cell_values(void)
{
    for (unsigned i = 0; i < VM_STACK_CELLS; i++)
    {
        contexts[0].stack[i] = UINT32_MAX;
    }
    contexts[0].sp = VM_STACK_CELLS;

    for (unsigned i = 0; i < VM_LOCALS; i++)
    {
        contexts[0].locals[i] = UINT32_MAX;
    }

    for (unsigned i = 0; i < VM_GLOBALS; i++)
    {
        globals[i] = UINT32_MAX;
    }
    expectedReason = 2;
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_pause_tag, 0));
    readVars(0, 0, 0, 0);
    TEST_ASSERT_EQUAL(sbb_Frame_variables_tag, rx.which_body);
    uint32_t snapshot = rx.body.variables.snapshot;
    TEST_ASSERT_NOT_EQUAL(0, snapshot);
    TEST_ASSERT_EQUAL(32, rx.body.variables.globals_count);
    TEST_ASSERT_EQUAL(256, rx.body.variables.total_globals);
    TEST_ASSERT_EQUAL(32, rx.body.variables.stack_count);
    TEST_ASSERT_EQUAL(16, rx.body.variables.locals_count);
    TEST_ASSERT_TRUE(rx.body.variables.debug_flags & 1);
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_resume_tag, 0));
    memset(globals, 0, sizeof globals);
    memset(contexts[0].stack, 0, sizeof contexts[0].stack);

    for (unsigned offset = 32; offset < 256; offset += 32)
    {
        readVars(0, snapshot, offset, 32);
        TEST_ASSERT_EQUAL(sbb_Frame_variables_tag, rx.which_body);
        const sbb_Variables *v = &rx.body.variables;
        TEST_ASSERT_EQUAL(snapshot, v->snapshot);
        TEST_ASSERT_EQUAL(offset, v->offset);
        TEST_ASSERT_EQUAL(offset + 32, v->next_offset);
        TEST_ASSERT_EQUAL(offset == 224, v->last);
        TEST_ASSERT_EQUAL(UINT32_MAX, v->stack[0]);
        TEST_ASSERT_EQUAL(UINT32_MAX, v->locals[15]);

        for (unsigned i = 0; i < v->globals_count; i++)
        {
            TEST_ASSERT_EQUAL(UINT32_MAX, v->globals[i]);
        }
    }
    readVars(0, snapshot, 256, 32);
    TEST_ASSERT_EQUAL(sbb_Frame_variables_tag, rx.which_body);
    TEST_ASSERT_EQUAL(0, rx.body.variables.globals_count);
    TEST_ASSERT_TRUE(rx.body.variables.last);
    readVars(0, 0, 0, 0);
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, rx.body.result.error);
    readVars(0, snapshot, 0, 33);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, rx.body.result.error);
    readVars(256, snapshot, 0, 0);
    TEST_ASSERT_EQUAL(DBG_INVALID_POSITION, rx.body.result.error);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(debug_points_sbp, sizeof debug_points_sbp));
    pump();
    readVars(0, snapshot, 32, 32);
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, rx.body.result.error);
}

static void fillReplyQueue(void)
{
    simUsbSetSendLimit(0);
    sbb_Frame reply = sbb_Frame_init_zero;
    reply.which_body = sbb_Frame_result_tag;
    unsigned n = 0;

    while (flow_channel_send(CHANNEL_USB, &reply, PRIORITY_REPLY) == ERR_OK)
    {
        n++;
    }
    TEST_ASSERT_GREATER_THAN(0, n);
}

static void beginDeferredVariables(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_variables_tag;
    sendOnly();
    pump();
    TEST_ASSERT_FALSE(answered);
}

static void drainReply(void)
{
    simUsbSetSendLimit(UINT16_MAX);

    for (unsigned i = 0; i < 200 && !answered; i++)
    {
        pump();
    }
    TEST_ASSERT_TRUE(answered);
}

static void test_deferred_snapshot_is_not_recopied_and_program_change_invalidates_reply(void)
{
    expectedReason = 2;
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_pause_tag, 0));
    globals[0] = 42;
    fillReplyQueue();
    beginDeferredVariables();
    globals[0] = 99;
    drainReply();
    TEST_ASSERT_EQUAL(sbb_Frame_variables_tag, rx.which_body);
    TEST_ASSERT_EQUAL(42, rx.body.variables.globals[0]);
    fillReplyQueue();
    beginDeferredVariables();
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(debug_points_sbp, sizeof debug_points_sbp));
    drainReply();
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, rx.body.result.error);
}

static void test_reset_context_clears_a_pending_resume_skip_and_empty_debug_path(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, point(0, 0));
    TurnResult result;
    interpreter_run_turn(0, &result);
    pump();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_remove_breakpoint_tag;
    tx.body.remove_breakpoint.id = 0;
    request();
    TEST_ASSERT_EQUAL(ERR_OK, control(sbb_Frame_resume_tag, 0));
    TEST_ASSERT_TRUE(vm_debug_active);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_reset_context(0));
    TEST_ASSERT_FALSE(vm_debug_active);
    interpreter_run_turn(0, &result);
    TEST_ASSERT_EQUAL(TURN_FINISHED, result);
}

static void test_scheduler_debug_boundary_and_full_queue_have_no_late_side_effect(void)
{
    const RuntimeCommand trigger = {.kind = CMD_DEBUG};

    for (unsigned i = 0; i < 16; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, scheduler_post_command(&trigger));
    }
    expectedReason = 2;
    TEST_ASSERT_EQUAL(HAL_QUEUE_FULL, control(sbb_Frame_pause_tag, 0));
    TEST_ASSERT_EQUAL(0, contexts[0].debug_flags);
    TEST_ASSERT_EQUAL(0, notices);
    scheduler_round();
    TEST_ASSERT_EQUAL(0, contexts[0].debug_flags);
    TEST_ASSERT_EQUAL(0, notices);
    interpreter_reset_context(0);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_pause_tag;
    sendOnly();
    UsbEvent event;

    while (hal_queue_receive(queue, &event, 0) == ERR_OK)
    {
        flow_channel_on_usb(&event);
    }
    /* Do not poll DebugControl directly: CMD_DEBUG must apply it before VM. */
    scheduler_round();
    TEST_ASSERT_TRUE(contexts[0].debug_flags & 1);
    TEST_ASSERT_EQUAL(0, contexts[0].pc);
    pump();
    TEST_ASSERT_TRUE(answered);
    TEST_ASSERT_TRUE(rx.body.result.ok);
    TEST_ASSERT_EQUAL(1, notices);
}

static void test_evicted_stopped_notification_is_retried_without_duplicate_or_samples_lease(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, point(0, 0));
    simUsbSetSendLimit(0);
    TurnResult result;
    interpreter_run_turn(0, &result);
    pump();
    TEST_ASSERT_EQUAL(0, notices);
    /* Stop was accepted, then replies evict it while the link is blocked. */
    sbb_Frame reply = sbb_Frame_init_zero;
    reply.which_body = sbb_Frame_result_tag;

    while (flow_channel_send(CHANNEL_USB, &reply, PRIORITY_REPLY) == ERR_OK)
    {
    }
    pump();
    TEST_ASSERT_EQUAL(0, notices);
    simUsbSetSendLimit(UINT16_MAX);

    for (unsigned i = 0; i < 200 && !notices; i++)
    {
        pump();
    }
    TEST_ASSERT_EQUAL(1, notices);

    for (unsigned i = 0; i < 10; i++)
    {
        pump();
    }
    TEST_ASSERT_EQUAL(1, notices);
    uint8_t pending_stop;
    uint8_t delivered;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        flow_channel_stop_state(0, flow_channel_epoch(), lastSequence, &pending_stop, &delivered));
    TEST_ASSERT_FALSE(pending_stop);
    TEST_ASSERT_TRUE(delivered);
    TEST_ASSERT_FALSE(flow_channel_retained_pending(flow_channel_epoch()));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_third_pt_step_moves_one_byte_and_other_two_keep_running);
    RUN_TEST(test_evicted_stopped_notification_is_retried_without_duplicate_or_samples_lease);
    RUN_TEST(test_scheduler_debug_boundary_and_full_queue_have_no_late_side_effect);
    RUN_TEST(test_deferred_snapshot_is_not_recopied_and_program_change_invalidates_reply);
    RUN_TEST(test_reset_context_clears_a_pending_resume_skip_and_empty_debug_path);
    RUN_TEST(test_step_then_resume_skips_only_the_already_hit_breakpoint);
    RUN_TEST(test_pause_idempotence_and_step_wait_preserve_the_real_deadline);
    RUN_TEST(test_resume_does_not_make_an_operation_ready_and_step_trap_stays_error);
    RUN_TEST(test_variable_pages_are_one_frozen_snapshot_and_fit_worst_cell_values);
    RUN_TEST(test_only_true_conditions_count_and_third_true_visit_stops);
    RUN_TEST(test_log_only_continues_after_count_threshold_and_counter_saturates);
    RUN_TEST(test_bad_condition_or_wide_count_never_allocates_a_slot);
    RUN_TEST(test_condition_math_failure_is_false_warns_once_and_can_recover);
    RUN_TEST(test_positions_are_chapter_local_instruction_starts);
    RUN_TEST(test_sixteen_ids_and_freed_slot_reuse);
    RUN_TEST(test_breakpoint_stops_before_instruction_and_other_pt_runs);
    RUN_TEST(test_comm_never_mutates_vm_and_old_program_request_is_refused);
    RUN_TEST(test_timeout_cleans_debug_at_runtime_boundary_and_reuses_all_ids);
    RUN_TEST(test_cleanup_preserves_real_wait_terminal_state_and_independent_global_pause);
    RUN_TEST(test_disconnect_discards_queued_pause_and_pending_step);
    RUN_TEST(test_disconnect_releases_only_debug_pauses_and_stale_commands);
    RUN_TEST(test_stopped_notice_retries_full_reply_queue);
    return UNITY_END();
}
