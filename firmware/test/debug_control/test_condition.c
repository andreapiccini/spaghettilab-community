/** DBG-02: independent 8-cell expression flow, bounds and scalar semantics. */
#include <limits.h>
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "interpreter_private.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "isa.h"
#include "condition_data_sbp.h"
#include "debug_stress_sbp.h"

void setUp(void)
{
    test_reset_all();
    diagnostics_init(0);
    internal_bus_init();
    interpreter_init();
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(condition_data_sbp, sizeof condition_data_sbp));
}

void tearDown(void)
{
}

static int32_t eval(const uint8_t *code, unsigned len)
{
    int32_t result;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_eval_condition(0, code, (uint8_t)len, &result));
    return result;
}

static void test_locals_globals_and_live_context_are_read_only(void)
{
    contexts[0].locals[0] = 5;
    globals[255] = 10;
    contexts[0].sp = VM_STACK_CELLS;

    for (unsigned i = 0; i < VM_STACK_CELLS; i++)
    {
        contexts[0].stack[i] = 0x12340000u + i;
    }
    ProtothreadContext before = contexts[0];
    uint32_t oldGlobals[VM_GLOBALS];
    memcpy(oldGlobals, globals, sizeof globals);
    uint8_t compare[] = {
        OP_LOAD_G,
        255,
        OP_LOAD_L,
        0,
        OP_LT_I,
        OP_HALT,
    };
    TEST_ASSERT_EQUAL(0, eval(compare, sizeof compare));
    contexts[0].locals[0] = 11;
    before.locals[0] = 11;
    TEST_ASSERT_EQUAL(1, eval(compare, sizeof compare));
    TEST_ASSERT_EQUAL_MEMORY(&before, &contexts[0], sizeof before);
    TEST_ASSERT_EQUAL_MEMORY(oldGlobals, globals, sizeof globals);
    TEST_ASSERT_EQUAL(1, eval(NULL, 0));
}

static void test_forward_branches_end_and_all_reachable_stack_depths(void)
{
    uint8_t choose[] = {
        OP_LOAD_L,
        0,
        OP_JZ,
        5,
        0,
        OP_PUSH_I8,
        1,
        OP_JMP,
        2,
        0,
        OP_PUSH_I8,
        0,
        OP_HALT,
    };
    TEST_ASSERT_EQUAL(0, eval(choose, sizeof choose));
    contexts[0].locals[0] = 1;
    TEST_ASSERT_EQUAL(1, eval(choose, sizeof choose));
    uint8_t depths[] = {
        OP_LOAD_L,
        0,
        OP_JZ,
        2,
        0,
        OP_PUSH_I8,
        8,
        OP_PUSH_I8,
        9,
        OP_HALT,
    };
    TEST_ASSERT_EQUAL(9, eval(depths, sizeof depths));
    contexts[0].locals[0] = 0;
    TEST_ASSERT_EQUAL(9, eval(depths, sizeof depths));
    uint8_t end[] = {
        OP_PUSH_I8,
        7,
    };
    TEST_ASSERT_EQUAL(7, eval(end, sizeof end));
    uint8_t endJump[] = {
        OP_PUSH_I8,
        7,
        OP_JMP,
        0,
        0,
    };
    TEST_ASSERT_EQUAL(7, eval(endJump, sizeof endJump));
}

static void test_invalid_opcodes_targets_and_side_effects_are_refused(void)
{
    uint8_t forbidden[] = {
        OP_NOP,
        OP_STORE_L,
        OP_STORE_G,
        OP_SYSCALL,
        OP_CALL,
        OP_RET,
        OP_YIELD,
        OP_BUF_SET,
        OP_BUF_GET,
        OP_BUF_LEN,
        OP_DUP,
        OP_DROP,
        OP_SWAP,
        0xff,
    };

    for (unsigned i = 0; i < sizeof forbidden; i++)
    {
        uint8_t code[] = {
            OP_PUSH_I8,
            1,
            forbidden[i],
            0,
            0,
            OP_HALT,
        };
        TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION, interpreter_validate_condition(code, sizeof code));
    }
    uint8_t back[] = {
        OP_PUSH_I8,
        1,
        OP_JMP,
        0xfb,
        0xff,
    };
    uint8_t middle[] = {
        OP_JMP,
        1,
        0,
        OP_PUSH_I32,
        0,
        0,
        0,
        0,
        OP_HALT,
    };
    uint8_t outside[] = {
        OP_JMP,
        100,
        0,
        OP_PUSH_I8,
        1,
    };
    uint8_t truncated[] = {
        OP_PUSH_I32,
        0,
    };
    uint8_t badLocal[] = {
        OP_LOAD_L,
        16,
        OP_HALT,
    };
    uint8_t deadStore[] = {
        OP_PUSH_I8,
        1,
        OP_HALT,
        OP_STORE_G,
        0,
    };
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION, interpreter_validate_condition(back, sizeof back));
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION, interpreter_validate_condition(middle, sizeof middle));
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION,
                      interpreter_validate_condition(outside, sizeof outside));
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION,
                      interpreter_validate_condition(truncated, sizeof truncated));
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION,
                      interpreter_validate_condition(badLocal, sizeof badLocal));
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION,
                      interpreter_validate_condition(deadStore, sizeof deadStore));
}

static void test_eight_cell_limit_every_branch_and_byte_limit(void)
{
    uint8_t code[65];

    for (unsigned i = 0; i < 8; i++)
    {
        code[2 * i] = OP_PUSH_I8;
        code[2 * i + 1] = 1;
    }
    code[16] = OP_HALT;
    TEST_ASSERT_EQUAL(1, eval(code, 17));
    code[16] = OP_PUSH_I8;
    code[17] = 1;
    code[18] = OP_HALT;
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION, interpreter_validate_condition(code, 19));
    uint8_t underflow[] = {
        OP_ADD_I,
        OP_HALT,
    };
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION,
                      interpreter_validate_condition(underflow, sizeof underflow));
    uint8_t emptyBranch[] = {
        OP_LOAD_L,
        0,
        OP_JZ,
        2,
        0,
        OP_PUSH_I8,
        1,
        OP_HALT,
    };
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION,
                      interpreter_validate_condition(emptyBranch, sizeof emptyBranch));
    code[0] = OP_PUSH_I8;
    code[1] = 1;
    memset(code + 2, OP_NEG_I, 62);
    TEST_ASSERT_EQUAL(1, eval(code, 64));
    code[64] = OP_HALT;
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION, interpreter_validate_condition(code, 65));
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION, interpreter_validate_condition(NULL, 1));
}

static void test_package_constant_and_buffer_indices_are_checked(void)
{
    uint8_t constant[] = {
        OP_PUSH_K,
        0,
        0,
        OP_HALT,
    };
    uint8_t buffer[] = {
        OP_PUSH_B,
        0,
        0,
        OP_HALT,
    };
    TEST_ASSERT_EQUAL(42, eval(constant, sizeof constant));
    TEST_ASSERT_EQUAL(0, eval(buffer, sizeof buffer));
    constant[1] = buffer[1] = 1;
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION,
                      interpreter_validate_condition(constant, sizeof constant));
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION, interpreter_validate_condition(buffer, sizeof buffer));
}

static void test_signed_wrap_float_conversion_and_failed_math_do_not_trap_vm(void)
{
    uint8_t division[] = {
        OP_PUSH_I32,
        0,
        0,
        0,
        0x80,
        OP_PUSH_I8,
        0xff,
        OP_DIV_I,
        OP_HALT,
    };
    TEST_ASSERT_EQUAL(INT32_MIN, eval(division, sizeof division));
    uint8_t real[] = {
        OP_PUSH_F32,
        0,
        0,
        0x90,
        0x40,
        OP_PUSH_F32,
        0,
        0,
        0,
        0x40,
        OP_ADD_F,
        OP_F2I,
        OP_HALT,
    };
    TEST_ASSERT_EQUAL(6, eval(real, sizeof real));
    uint8_t nan[] = {
        OP_PUSH_F32,
        0,
        0,
        0xc0,
        0x7f,
        OP_F2I,
        OP_HALT,
    };
    TEST_ASSERT_EQUAL(0, eval(nan, sizeof nan));
    uint8_t zero[] = {
        OP_PUSH_I8,
        1,
        OP_PUSH_I8,
        0,
        OP_DIV_I,
        OP_HALT,
    };
    ProtothreadContext before = contexts[0];
    int32_t result = 99;
    TEST_ASSERT_EQUAL(DBG_INVALID_CONDITION,
                      interpreter_eval_condition(0, zero, sizeof zero, &result));
    TEST_ASSERT_EQUAL(0, result);
    TEST_ASSERT_EQUAL_MEMORY(&before, &contexts[0], sizeof before);
}

static void test_condition_work_yields_between_real_instructions_without_stalling(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(debug_stress_sbp, sizeof debug_stress_sbp));
    Breakpoint bp = {.id = 0, .protothread = 0, .pc = 0, .condition_len = 64, .log_only = 1};
    bp.condition[0] = OP_PUSH_I8;
    bp.condition[1] = 1;
    memset(bp.condition + 2, OP_NEG_I, 62);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_set_breakpoint(&bp));
    TurnResult result;

    for (unsigned i = 0; i < 3; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(0, &result));
        TEST_ASSERT_EQUAL(TURN_READY, result);
        TEST_ASSERT_GREATER_THAN(0, contexts[0].instr_count);
        TEST_ASSERT_LESS_THAN(1000, contexts[0].instr_count);
        TEST_ASSERT_FALSE(contexts[0].debug_flags & 1);
        TEST_ASSERT_LESS_THAN(4, contexts[0].pc);
    }
}

static void test_sixteen_unconditional_log_points_also_have_a_work_bound(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(debug_stress_sbp, sizeof debug_stress_sbp));

    for (unsigned id = 0; id < 16; id++)
    {
        Breakpoint bp = {.id = (uint8_t)id, .protothread = 0, .pc = 0, .log_only = 1};
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_set_breakpoint(&bp));
    }

    for (unsigned i = 0; i < 2; i++)
    {
        TurnResult result;
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(0, &result));
        TEST_ASSERT_EQUAL(TURN_READY, result);
        TEST_ASSERT_GREATER_THAN(0, contexts[0].instr_count);
        TEST_ASSERT_LESS_THAN(1000, contexts[0].instr_count);
        TEST_ASSERT_FALSE(contexts[0].debug_flags & 1);
    }
}
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
static void test_fragments_preserve_the_condition_work_budget_across_interruptions(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(debug_stress_sbp, sizeof debug_stress_sbp));
    Breakpoint bp = {.id = 0, .protothread = 0, .pc = 0, .condition_len = 64, .log_only = 1};
    bp.condition[0] = OP_PUSH_I8;
    bp.condition[1] = 1;
    memset(bp.condition + 2, OP_NEG_I, 62);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_set_breakpoint(&bp));
    TurnResult result;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(0, &result));
    ProtothreadContext expected = contexts[0];
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(debug_stress_sbp, sizeof debug_stress_sbp));
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_set_breakpoint(&bp));
    uint8_t open = 0;
    unsigned fragments = 0;

    do
    {
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_fragment(0, &result, 16, 0, &open));
        TEST_ASSERT_LESS_THAN(64, ++fragments);
    } while (open);
    TEST_ASSERT_GREATER_THAN(1, fragments);
    TEST_ASSERT_EQUAL_MEMORY(&expected, &contexts[0], sizeof expected);
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    RUN_TEST(test_fragments_preserve_the_condition_work_budget_across_interruptions);
#endif
    RUN_TEST(test_sixteen_unconditional_log_points_also_have_a_work_bound);
    RUN_TEST(test_locals_globals_and_live_context_are_read_only);
    RUN_TEST(test_forward_branches_end_and_all_reachable_stack_depths);
    RUN_TEST(test_invalid_opcodes_targets_and_side_effects_are_refused);
    RUN_TEST(test_eight_cell_limit_every_branch_and_byte_limit);
    RUN_TEST(test_package_constant_and_buffer_indices_are_checked);
    RUN_TEST(test_signed_wrap_float_conversion_and_failed_math_do_not_trap_vm);
    RUN_TEST(test_condition_work_yields_between_real_instructions_without_stalling);
    return UNITY_END();
}
