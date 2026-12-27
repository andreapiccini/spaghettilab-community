/**
 * @file test_interpreter.c
 * @brief Unit tests of the interpreter module.
 *
 * Backlog: FND-01 (init), VM-01 (load, contexts, buffers, driver instances),
 *          VM-03 (turns), VM-04 (jumps, calls), VM-06 (traps).
 */
#include <string.h>
#include "isa.h"
#include "unity.h"
#include "test_support.h"
#include "diagnostics.h"
#include "error_codes.h"
#include "internal_bus.h"
#include "system_tables.h"
#include "interpreter.h"
#include "control_sbp.h"
#include "nops_sbp.h"
#include "three_protothreads_sbp.h"
#include "turns_sbp.h"
#include "too_many_protothreads_sbp.h"
#include "vm_acceptance_sbp.h"

#if defined(SBB_EXPERIMENT_VM_CODE_FAST_TAIL) && SBB_EXPERIMENT_VM_CODE_FAST_TAIL
#include "vm_fast_tail_full_sbp.h"
#include "vm_fast_tail_partial_sbp.h"
extern volatile uint32_t sbb_vm_code_tail_bytes;
extern volatile uint32_t sbb_vm_code_tail_offset;
extern volatile uint32_t sbb_vm_code_tail_available;
#endif

static uint8_t big_zone[4096];

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_init(0));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_init());
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_set_big_zone(big_zone, sizeof big_zone));
}

void tearDown(void)
{
}

/* VM-01 row 1: 3 protothreads -> 3 contexts at their entry points. */
static void test_three_protothreads(void)
{
    TEST_ASSERT_EQUAL_UINT16(
        ERR_OK, interpreter_load(three_protothreads_sbp, sizeof three_protothreads_sbp));
    uint8_t count = 0;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_count(&count));
    TEST_ASSERT_EQUAL_UINT8(3, count);
    /* code: first = NOP HALT (0..1), second = YIELD YIELD HALT (2..4),
     * sensor = HALT (5), third = HALT (6) */
    const uint32_t entry[3] = {
        0,
        2,
        6,
    };
    const uint16_t chapter[3] = {
        0,
        1,
        3,
    };
    const uint8_t state[3] = {
        PT_READY,
        PT_READY,
        PT_DONE,
    };

    for (uint8_t pt = 0; pt < 3; pt++)
    {
        ProtothreadContext *ctx;
        TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_context(pt, &ctx));
        TEST_ASSERT_EQUAL_UINT32(entry[pt], ctx->pc);
        TEST_ASSERT_EQUAL_UINT16(chapter[pt], ctx->chapter);
        TEST_ASSERT_EQUAL_UINT8(state[pt], ctx->state);
        TEST_ASSERT_EQUAL_UINT8(0, ctx->sp);
        TEST_ASSERT_EQUAL_UINT16(VM_NO_DEVICE, ctx->device);
    }
}

/* VM-01 row 2: 33 protothreads -> PRG_LIMITS. */
static void test_too_many_protothreads(void)
{
    TEST_ASSERT_EQUAL_UINT16(
        PRG_LIMITS, interpreter_load(too_many_protothreads_sbp, sizeof too_many_protothreads_sbp));
}

static void test_driver_instance_and_reset(void)
{
    TEST_ASSERT_EQUAL_UINT16(
        ERR_OK, interpreter_load(three_protothreads_sbp, sizeof three_protothreads_sbp));
    uint8_t pt;
    TEST_ASSERT_EQUAL_UINT16(SYS_INVALID_VALUE, interpreter_add_instance(0, 1, &pt));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_add_instance(2, 7, &pt));
    TEST_ASSERT_EQUAL_UINT8(3, pt);
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_context(pt, &ctx));
    TEST_ASSERT_EQUAL_UINT32(5, ctx->pc);
    TEST_ASSERT_EQUAL_UINT16(7, ctx->device);
    ctx->pc = 99;
    ctx->sp = 3;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_reset_context(pt));
    TEST_ASSERT_EQUAL_UINT32(5, ctx->pc);
    TEST_ASSERT_EQUAL_UINT8(0, ctx->sp);
    TEST_ASSERT_EQUAL_UINT16(7, ctx->device);
}

static void test_big_buffer_needs_zone(void)
{
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_set_big_zone(NULL, 0));
    TEST_ASSERT_EQUAL_UINT16(
        PRG_LIMITS, interpreter_load(three_protothreads_sbp, sizeof three_protothreads_sbp));
}

static void test_truncated_package_refused(void)
{
    TEST_ASSERT_EQUAL_UINT16(PRG_VERIFY_FAILED, interpreter_load(three_protothreads_sbp, 40));
}

/* ---- VM-03 ---- */
static TurnResult turn(uint8_t pt)
{
    TurnResult r = TURN_ERROR;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_run_turn(pt, &r));
    return r;
}

/* Row 1: 2500 NOP then HALT -> ready, ready, finished; pc right each time. */
static void test_turn_instruction_budget(void)
{
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_load(nops_sbp, sizeof nops_sbp));
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_context(0, &ctx));
    TEST_ASSERT_EQUAL_INT(TURN_READY, turn(0));
    TEST_ASSERT_EQUAL_UINT32(1000, ctx->pc);
    TEST_ASSERT_EQUAL_INT(TURN_READY, turn(0));
    TEST_ASSERT_EQUAL_UINT32(2000, ctx->pc);
    TEST_ASSERT_EQUAL_INT(TURN_FINISHED, turn(0));
    TEST_ASSERT_EQUAL_UINT32(2501, ctx->pc);
    TEST_ASSERT_EQUAL_UINT8(PT_DONE, ctx->state);
    TurnResult r;
    TEST_ASSERT_EQUAL_UINT16(SYS_INVALID_VALUE, interpreter_run_turn(0, &r));
}

/* Row 2: PUSH 1, YIELD, PUSH 2, HALT -> ready [1], finished [1, 2]. */
static void test_turn_yield(void)
{
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_load(turns_sbp, sizeof turns_sbp));
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_context(0, &ctx));
    TEST_ASSERT_EQUAL_INT(TURN_READY, turn(0));
    TEST_ASSERT_EQUAL_UINT8(1, ctx->sp);
    TEST_ASSERT_EQUAL_UINT32(1, ctx->stack[0]);
    TEST_ASSERT_EQUAL_INT(TURN_FINISHED, turn(0));
    TEST_ASSERT_EQUAL_UINT8(2, ctx->sp);
    TEST_ASSERT_EQUAL_UINT32(2, ctx->stack[1]);
}

/* Rows 3 and 4: division by zero / invalid code -> error with position. */
static void test_turn_traps(void)
{
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_load(turns_sbp, sizeof turns_sbp));
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL_INT(TURN_ERROR, turn(1));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_context(1, &ctx));
    TEST_ASSERT_EQUAL_HEX16(VM_DIVISION_BY_ZERO, ctx->error_code);
    TEST_ASSERT_EQUAL_UINT32(10, ctx->error_pc); /* DIV_I */
    TEST_ASSERT_EQUAL_UINT8(PT_ERROR, ctx->state);
    TEST_ASSERT_EQUAL_INT(TURN_ERROR, turn(2));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_context(2, &ctx));
    TEST_ASSERT_EQUAL_HEX16(VM_INVALID_CODE, ctx->error_code);
    TEST_ASSERT_EQUAL_UINT32(13, ctx->error_pc); /* byte 0xEE */
}

/* Every operand-bearing/invalid opcode must trap at a one-byte chapter.
 * Reload without Init to exercise cache lifetime, including invalid sentinels. */
static void test_all_truncated_or_invalid_opcodes_preserve_trap(void)
{
    uint8_t bytes[sizeof turns_sbp];
    memcpy(bytes, turns_sbp, sizeof bytes);
    const unsigned idx = 16u + 7u * 8u;
    const uint32_t code_offset = (uint32_t)bytes[idx] | ((uint32_t)bytes[idx + 1] << 8) |
                                 ((uint32_t)bytes[idx + 2] << 16) |
                                 ((uint32_t)bytes[idx + 3] << 24);

    for (unsigned op = 0; op < 256; ++op)
    {
        if (opcode_table[op].operand_bytes == 0)
        {
            continue;
        }
        bytes[code_offset + 13u] = (uint8_t)op;
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(bytes, sizeof bytes));
        TEST_ASSERT_EQUAL(TURN_ERROR, turn(2));
        ProtothreadContext *ctx;
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(2, &ctx));
        TEST_ASSERT_EQUAL_HEX16(VM_INVALID_CODE, ctx->error_code);
        TEST_ASSERT_EQUAL_UINT32(13, ctx->error_pc);
    }
}

/* Row 5: A in error, B healthy, alternated turns -> B keeps running. */
static void test_turn_error_is_isolated(void)
{
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_load(turns_sbp, sizeof turns_sbp));
    TurnResult r;
    TEST_ASSERT_EQUAL_INT(TURN_ERROR, turn(1));
    TEST_ASSERT_EQUAL_INT(TURN_READY, turn(3));
    TEST_ASSERT_EQUAL_UINT16(SYS_INVALID_VALUE, interpreter_run_turn(1, &r));
    TEST_ASSERT_EQUAL_INT(TURN_READY, turn(3));
    TEST_ASSERT_EQUAL_INT(TURN_READY, turn(3));
    TEST_ASSERT_EQUAL_INT(TURN_FINISHED, turn(3));
}

/* ---- VM-04 ---- */
/* Row 1: loop with JNZ 10 times -> counter 10 (then a CALL doubles it). */
static void test_jnz_loop_and_call(void)
{
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_load(control_sbp, sizeof control_sbp));
    TEST_ASSERT_EQUAL_INT(TURN_FINISHED, turn(0));
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_context(0, &ctx));
    TEST_ASSERT_EQUAL_UINT32(20, ctx->locals[0]);
    TEST_ASSERT_EQUAL_UINT32(0, ctx->locals[1]);
    TEST_ASSERT_EQUAL_UINT8(0, ctx->rsp);
}

/* Row 2: nested CALL beyond the limit -> VM_NESTING. */
static void test_call_nesting(void)
{
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_load(control_sbp, sizeof control_sbp));
    TEST_ASSERT_EQUAL_INT(TURN_ERROR, turn(1));
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_context(1, &ctx));
    TEST_ASSERT_EQUAL_HEX16(VM_NESTING, ctx->error_code);
    TEST_ASSERT_EQUAL_UINT8(VM_RETURN_LEVELS, ctx->rsp);
}

/* Row 3: RET without caller -> protothread finished. */
static void test_ret_without_caller(void)
{
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_load(control_sbp, sizeof control_sbp));
    TEST_ASSERT_EQUAL_INT(TURN_FINISHED, turn(2));
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_context(2, &ctx));
    TEST_ASSERT_EQUAL_UINT8(PT_DONE, ctx->state);
}

/* ---- VM-06 ---- */
/* Row 1: protothread divides by zero -> event with pt, code, position; log.
 * Row 2: the others keep running. (turns.sbs: divider is pt 1.) */
static void test_trap_event_and_log(void)
{
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, interpreter_load(turns_sbp, sizeof turns_sbp));
    uint8_t x;
    TEST_ASSERT_EQUAL_UINT16(
        ERR_OK, internal_bus_add_subscriber(LOG_SOURCE_SYSTEM, SUBSCRIBER_DRIVER, NULL, &x));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_subscribe(TOPIC_PROTOTHREAD_ERROR, x, NULL));
    TEST_ASSERT_EQUAL_INT(TURN_ERROR, turn(1));
    Event e;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, internal_bus_next_event(x, &e));
    TEST_ASSERT_EQUAL_UINT8(8, e.len);
    TEST_ASSERT_EQUAL_UINT8(1, e.data[0]);
    TEST_ASSERT_EQUAL_HEX16(VM_DIVISION_BY_ZERO, (uint16_t)(e.data[2] | (e.data[3] << 8)));
    TEST_ASSERT_EQUAL_UINT8(10, e.data[4]);
    LogRecord r;
    uint16_t count;
    uint32_t next;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_read(0, &r, 1, &count, &next));
    TEST_ASSERT_EQUAL_UINT16(1, count);
    TEST_ASSERT_EQUAL_HEX16(VM_DIVISION_BY_ZERO, r.message_id);
    TEST_ASSERT_EQUAL_UINT8(LOG_SOURCE_INTERPRETER, r.source);
    TEST_ASSERT_EQUAL_INT32(1, r.arg0);
    TEST_ASSERT_EQUAL_INT32(10, r.arg1);
    TEST_ASSERT_EQUAL_INT(TURN_READY, turn(3));
    TEST_ASSERT_EQUAL_INT(TURN_READY, turn(0));
}

static void test_exact_jnz_counter_reaches_ten(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(vm_acceptance_sbp, sizeof vm_acceptance_sbp));
    TEST_ASSERT_EQUAL(TURN_FINISHED, turn(0));
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(0, &ctx));
    TEST_ASSERT_EQUAL(10, ctx->locals[0]);
    TEST_ASSERT_EQUAL(0, ctx->locals[1]);
}

static void test_exact_pt2_division_trap_reports_full_position_and_isolates_healthy_pt(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(vm_acceptance_sbp, sizeof vm_acceptance_sbp));
    uint8_t subscriber;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_add_subscriber(LOG_SOURCE_SYSTEM, SUBSCRIBER_DRIVER, NULL, &subscriber));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(TOPIC_PROTOTHREAD_ERROR, subscriber, NULL));
    TEST_ASSERT_EQUAL(TURN_ERROR, turn(2));
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(2, &ctx));
    TEST_ASSERT_EQUAL(VM_DIVISION_BY_ZERO, ctx->error_code);
    TEST_ASSERT_EQUAL(39, ctx->error_pc);
    Event event;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(subscriber, &event));
    TEST_ASSERT_EQUAL(8, event.len);
    TEST_ASSERT_EQUAL(2, event.data[0]);
    uint16_t code = (uint16_t)event.data[2] | ((uint16_t)event.data[3] << 8);
    uint32_t pc = (uint32_t)event.data[4] | ((uint32_t)event.data[5] << 8) |
                  ((uint32_t)event.data[6] << 16) | ((uint32_t)event.data[7] << 24);
    TEST_ASSERT_EQUAL(VM_DIVISION_BY_ZERO, code);
    TEST_ASSERT_EQUAL(39, pc);
    LogRecord record;
    uint16_t count;
    uint32_t next;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read(0, &record, 1, &count, &next));
    TEST_ASSERT_EQUAL(1, count);
    TEST_ASSERT_EQUAL(VM_DIVISION_BY_ZERO, record.message_id);
    TEST_ASSERT_EQUAL(LOG_SOURCE_INTERPRETER, record.source);
    TEST_ASSERT_EQUAL(2, record.arg0);
    TEST_ASSERT_EQUAL(39, record.arg1);

    for (unsigned n = 0; n < 3; ++n)
    {
        TEST_ASSERT_EQUAL(TURN_READY, turn(3));
    }
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(2, &ctx));
    TEST_ASSERT_EQUAL(PT_ERROR, ctx->state);
}
#if defined(SBB_EXPERIMENT_VM_STATUS_REVISION) && SBB_EXPERIMENT_VM_STATUS_REVISION
static void test_status_revision_tracks_alive_changes_and_failed_replacement(void)
{
    uint32_t previous = interpreter_status_revision();
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(vm_acceptance_sbp, sizeof vm_acceptance_sbp));
    TEST_ASSERT_NOT_EQUAL(previous, interpreter_status_revision());
    previous = interpreter_status_revision();
    TEST_ASSERT_EQUAL(TURN_READY, turn(3)); /* Alive before/after, no telemetry change. */
    TEST_ASSERT_EQUAL(previous, interpreter_status_revision());
    TEST_ASSERT_EQUAL(TURN_FINISHED, turn(0));
    TEST_ASSERT_NOT_EQUAL(previous, interpreter_status_revision());
    previous = interpreter_status_revision();
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_reset_context(0));
    TEST_ASSERT_NOT_EQUAL(previous, interpreter_status_revision());
    previous = interpreter_status_revision();
    TEST_ASSERT_EQUAL(TURN_ERROR, turn(2));
    TEST_ASSERT_NOT_EQUAL(previous, interpreter_status_revision());
    previous = interpreter_status_revision();
    TEST_ASSERT_NOT_EQUAL(ERR_OK, interpreter_load(nops_sbp, 1));
    TEST_ASSERT_NOT_EQUAL(previous, interpreter_status_revision());
    previous = interpreter_status_revision();
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_unload());
    TEST_ASSERT_NOT_EQUAL(previous, interpreter_status_revision());
}
#endif
#if defined(SBB_EXPERIMENT_VM_CODE_FAST_TAIL) && SBB_EXPERIMENT_VM_CODE_FAST_TAIL
static void test_fast_tail_full_user_capacity_keeps_last_byte_and_falls_back(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,
                      interpreter_load(vm_fast_tail_full_sbp, sizeof vm_fast_tail_full_sbp));
    TEST_ASSERT_EQUAL(0, sbb_vm_code_tail_bytes);
    TEST_ASSERT_EQUAL(VM_FAST_BUFFER_BYTES, sbb_vm_code_tail_offset);
    TEST_ASSERT_EQUAL(0, sbb_vm_code_tail_available);
    TEST_ASSERT_EQUAL(TURN_FINISHED, turn(0));
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(0, &ctx));
    TEST_ASSERT_EQUAL(42, ctx->locals[0]);
}

static void test_fast_tail_copy_preserves_declared_buffer_and_repeated_lifecycle(void)
{
    for (unsigned n = 0; n < 16; ++n)
    {
        TEST_ASSERT_EQUAL(
            ERR_OK, interpreter_load(vm_fast_tail_partial_sbp, sizeof vm_fast_tail_partial_sbp));
        TEST_ASSERT_GREATER_THAN(0, sbb_vm_code_tail_bytes);
        TEST_ASSERT_EQUAL(32, sbb_vm_code_tail_offset);
        TEST_ASSERT_EQUAL(VM_FAST_BUFFER_BYTES - 32, sbb_vm_code_tail_available);
        TEST_ASSERT_LESS_OR_EQUAL(sbb_vm_code_tail_available, sbb_vm_code_tail_bytes);
        TEST_ASSERT_EQUAL(TURN_FINISHED, turn(0));
        ProtothreadContext *ctx;
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(0, &ctx));
        TEST_ASSERT_EQUAL(42, ctx->locals[0]);
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_unload());
        uint8_t count = 99;
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_count(&count));
        TEST_ASSERT_EQUAL(0, count);
    }
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_EXPERIMENT_VM_CODE_FAST_TAIL) && SBB_EXPERIMENT_VM_CODE_FAST_TAIL
    RUN_TEST(test_fast_tail_full_user_capacity_keeps_last_byte_and_falls_back);
    RUN_TEST(test_fast_tail_copy_preserves_declared_buffer_and_repeated_lifecycle);
#endif
#if defined(SBB_EXPERIMENT_VM_STATUS_REVISION) && SBB_EXPERIMENT_VM_STATUS_REVISION
    RUN_TEST(test_status_revision_tracks_alive_changes_and_failed_replacement);
#endif
    RUN_TEST(test_exact_jnz_counter_reaches_ten);
    RUN_TEST(test_exact_pt2_division_trap_reports_full_position_and_isolates_healthy_pt);
    RUN_TEST(test_three_protothreads);
    RUN_TEST(test_too_many_protothreads);
    RUN_TEST(test_driver_instance_and_reset);
    RUN_TEST(test_big_buffer_needs_zone);
    RUN_TEST(test_truncated_package_refused);
    RUN_TEST(test_turn_instruction_budget);
    RUN_TEST(test_turn_yield);
    RUN_TEST(test_turn_traps);
    RUN_TEST(test_all_truncated_or_invalid_opcodes_preserve_trap);
    RUN_TEST(test_turn_error_is_isolated);
    RUN_TEST(test_jnz_loop_and_call);
    RUN_TEST(test_call_nesting);
    RUN_TEST(test_ret_without_caller);
    RUN_TEST(test_trap_event_and_log);
    return UNITY_END();
}
