/**
 * @file test_ops_local.c
 * @brief Tests of the local instructions (run_local), one per instruction
 *        and one per error. Backlog: VM-02.
 */
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "unity.h"
#include "test_support.h"
#include "interpreter_private.h"
#include "isa.h"

static ProtothreadContext ctx;
static uint8_t constant_bytes[2 * CONSTANT_ENTRY];

void setUp(void)
{
    test_reset_all();
    memset(&ctx, 0, sizeof ctx);
    memset(globals, 0, sizeof globals);
    /* constants: 0 = int -5, 1 = real 2.5 */
    memset(constant_bytes, 0, sizeof constant_bytes);
    const int32_t k0 = -5;
    const float k1 = 2.5f;
    memcpy(constant_bytes + 4, &k0, 4);
    constant_bytes[CONSTANT_ENTRY] = 1;
    memcpy(constant_bytes + CONSTANT_ENTRY + 4, &k1, 4);
    memset(&package, 0, sizeof package);
    package.constants = constant_bytes;
    package.n_constants = 2;
    package.n_buffers = 1;
    buffers[0] = (VmBuffer){fast_buffers, 4};
    memset(fast_buffers, 0, 4);
}

void tearDown(void)
{
}

static ErrorCode op(uint8_t code)
{
    return run_local(&ctx, code, NULL);
}

static ErrorCode op1(uint8_t code, uint8_t operand)
{
    const uint8_t bytes[1] = {operand};
    return run_local(&ctx, code, bytes);
}

static void push_i(int32_t v)
{
    uint8_t bytes[4];
    memcpy(bytes, &v, 4);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, run_local(&ctx, OP_PUSH_I32, bytes));
}

static void push_f(float v)
{
    uint8_t bytes[4];
    memcpy(bytes, &v, 4);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, run_local(&ctx, OP_PUSH_F32, bytes));
}

static int32_t top_i(void)
{
    return (int32_t)ctx.stack[ctx.sp - 1];
}

static float top_f(void)
{
    float f;
    memcpy(&f, &ctx.stack[ctx.sp - 1], 4);
    return f;
}

static int32_t int_op(int32_t a, int32_t b, uint8_t code)
{
    ctx.sp = 0;
    push_i(a);
    push_i(b);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(code));
    TEST_ASSERT_EQUAL_UINT8(1, ctx.sp);
    return top_i();
}

static uint32_t float_op(float a, float b, uint8_t code)
{
    ctx.sp = 0;
    push_f(a);
    push_f(b);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(code));
    TEST_ASSERT_EQUAL_UINT8(1, ctx.sp);
    return ctx.stack[0];
}

/* ---- acceptance rows ---- */
static void test_mod_7_3(void)
{
    TEST_ASSERT_EQUAL_INT32(1, int_op(7, 3, OP_MOD_I));
}

static void test_f2i_1_5(void)
{
    push_f(1.5f);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_F2I));
    TEST_ASSERT_EQUAL_INT32(1, top_i());
}

static void test_load_l_16_out_of_bounds(void)
{
    TEST_ASSERT_EQUAL_UINT16(VM_OUT_OF_BOUNDS, op1(OP_LOAD_L, 16));
}

static void test_dup_on_full_stack(void)
{
    ctx.sp = VM_STACK_CELLS;
    TEST_ASSERT_EQUAL_UINT16(VM_STACK, op(OP_DUP));
    TEST_ASSERT_EQUAL_UINT8(VM_STACK_CELLS, ctx.sp);
}

static void test_add_wraps(void)
{
    ctx.sp = 0;
    push_i(2147483647);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op1(OP_PUSH_I8, 1));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_ADD_I));
    TEST_ASSERT_EQUAL_INT32(INT32_MIN, top_i());
}

static void test_f2i_minus_1_7(void)
{
    push_f(-1.7f);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_F2I));
    TEST_ASSERT_EQUAL_INT32(-1, top_i());
}

/* ---- one test per instruction group ---- */
static void test_stack_and_constants(void)
{
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_NOP));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op1(OP_PUSH_I8, 0xFE));
    TEST_ASSERT_EQUAL_INT32(-2, top_i());
    const uint8_t k1[2] = {1, 0};
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, run_local(&ctx, OP_PUSH_K, k1));
    TEST_ASSERT_EQUAL_FLOAT(2.5f, top_f());
    const uint8_t k0[2] = {0, 0};
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, run_local(&ctx, OP_PUSH_K, k0));
    TEST_ASSERT_EQUAL_INT32(-5, top_i());
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_SWAP));
    TEST_ASSERT_EQUAL_FLOAT(2.5f, top_f());
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_DROP));
    TEST_ASSERT_EQUAL_INT32(-5, top_i());
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_DUP));
    TEST_ASSERT_EQUAL_UINT8(3, ctx.sp);
    const uint8_t k2[2] = {2, 0};
    TEST_ASSERT_EQUAL_UINT16(VM_OUT_OF_BOUNDS, run_local(&ctx, OP_PUSH_K, k2));
    const uint8_t b0[2] = {0, 0}, b1[2] = {1, 0};
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, run_local(&ctx, OP_PUSH_B, b0));
    TEST_ASSERT_EQUAL_UINT16(VM_OUT_OF_BOUNDS, run_local(&ctx, OP_PUSH_B, b1));
}

static void test_integers(void)
{
    TEST_ASSERT_EQUAL_INT32(5, int_op(2, 3, OP_ADD_I));
    TEST_ASSERT_EQUAL_INT32(-1, int_op(2, 3, OP_SUB_I));
    TEST_ASSERT_EQUAL_INT32(-6, int_op(2, -3, OP_MUL_I));
    TEST_ASSERT_EQUAL_INT32(-2, int_op(-7, 3, OP_DIV_I));   /* toward zero */
    TEST_ASSERT_EQUAL_INT32(-1, int_op(-7, 3, OP_MOD_I));   /* sign of dividend */
    TEST_ASSERT_EQUAL_INT32(INT32_MIN, int_op(INT32_MIN, -1, OP_DIV_I));
    TEST_ASSERT_EQUAL_INT32(0, int_op(INT32_MIN, -1, OP_MOD_I));
    ctx.sp = 0;
    push_i(INT32_MIN);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_NEG_I));
    TEST_ASSERT_EQUAL_INT32(INT32_MIN, top_i());
}

static void test_division_by_zero(void)
{
    push_i(1);
    push_i(0);
    TEST_ASSERT_EQUAL_UINT16(VM_DIVISION_BY_ZERO, op(OP_DIV_I));
    TEST_ASSERT_EQUAL_UINT16(VM_DIVISION_BY_ZERO, op(OP_MOD_I));
    TEST_ASSERT_EQUAL_UINT8(2, ctx.sp); /* context unchanged */
}

static void test_reals_and_conversions(void)
{
    float r;
    uint32_t v = float_op(1.5f, 2.0f, OP_ADD_F);
    memcpy(&r, &v, 4);
    TEST_ASSERT_EQUAL_FLOAT(3.5f, r);
    v = float_op(1.5f, 2.0f, OP_SUB_F);
    memcpy(&r, &v, 4);
    TEST_ASSERT_EQUAL_FLOAT(-0.5f, r);
    v = float_op(1.5f, 2.0f, OP_MUL_F);
    memcpy(&r, &v, 4);
    TEST_ASSERT_EQUAL_FLOAT(3.0f, r);
    v = float_op(1.0f, 0.0f, OP_DIV_F);
    memcpy(&r, &v, 4);
    TEST_ASSERT_TRUE(isinf(r));
    ctx.sp = 0;
    push_f(2.0f);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_NEG_F));
    TEST_ASSERT_EQUAL_FLOAT(-2.0f, top_f());
    push_i(-3);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_I2F));
    TEST_ASSERT_EQUAL_FLOAT(-3.0f, top_f());
    push_f(NAN);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_F2I));
    TEST_ASSERT_EQUAL_INT32(0, top_i());
    push_f(1e20f);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_F2I));
    TEST_ASSERT_EQUAL_INT32(INT32_MAX, top_i());
    push_f(-1e20f);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_F2I));
    TEST_ASSERT_EQUAL_INT32(INT32_MIN, top_i());
}

static void test_comparisons(void)
{
    TEST_ASSERT_EQUAL_INT32(1, int_op(3, 3, OP_EQ_I));
    TEST_ASSERT_EQUAL_INT32(0, int_op(3, 3, OP_NE_I));
    TEST_ASSERT_EQUAL_INT32(1, int_op(-1, 3, OP_LT_I));
    TEST_ASSERT_EQUAL_INT32(0, int_op(3, -1, OP_LE_I));
    TEST_ASSERT_EQUAL_UINT32(1, float_op(1.0f, 1.0f, OP_EQ_F));
    TEST_ASSERT_EQUAL_UINT32(1, float_op(1.0f, 2.0f, OP_NE_F));
    TEST_ASSERT_EQUAL_UINT32(1, float_op(-1.0f, 2.0f, OP_LT_F));
    TEST_ASSERT_EQUAL_UINT32(0, float_op(2.5f, 2.0f, OP_LE_F));
}

static void test_bits(void)
{
    TEST_ASSERT_EQUAL_HEX32(0x0F00, (uint32_t)int_op(0x0FF0, 0xFF00, OP_AND));
    TEST_ASSERT_EQUAL_HEX32(0xFFF0, (uint32_t)int_op(0x0FF0, 0xFF00, OP_OR));
    TEST_ASSERT_EQUAL_HEX32(0xF0F0, (uint32_t)int_op(0x0FF0, 0xFF00, OP_XOR));
    TEST_ASSERT_EQUAL_HEX32(0x2, (uint32_t)int_op(1, 33, OP_SHL)); /* modulo 32 */
    TEST_ASSERT_EQUAL_HEX32(0x7FFFFFFF, (uint32_t)int_op(-1, 1, OP_SHR)); /* logical */
    ctx.sp = 0;
    push_i(0);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_NOT));
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFFFF, (uint32_t)top_i());
}

static void test_variables(void)
{
    push_i(42);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op1(OP_STORE_L, 15));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op1(OP_LOAD_L, 15));
    TEST_ASSERT_EQUAL_INT32(42, top_i());
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op1(OP_STORE_G, 255));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op1(OP_LOAD_G, 255));
    TEST_ASSERT_EQUAL_INT32(42, top_i());
    TEST_ASSERT_EQUAL_UINT16(VM_OUT_OF_BOUNDS, op1(OP_STORE_L, 16));
    ctx.sp = 0;
    TEST_ASSERT_EQUAL_UINT16(VM_STACK, op1(OP_STORE_G, 0));
}

static void test_buffers(void)
{
    push_i(0);     /* buffer 0 */
    push_i(3);     /* index */
    push_i(0x1AB); /* only the low byte is written */
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_BUF_SET));
    TEST_ASSERT_EQUAL_UINT8(0, ctx.sp);
    push_i(0);
    push_i(3);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_BUF_GET));
    TEST_ASSERT_EQUAL_INT32(0xAB, top_i());
    push_i(0);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, op(OP_BUF_LEN));
    TEST_ASSERT_EQUAL_INT32(4, top_i());
    ctx.sp = 0;
    push_i(0);
    push_i(4);
    TEST_ASSERT_EQUAL_UINT16(VM_OUT_OF_BOUNDS, op(OP_BUF_GET));
    ctx.sp = 0;
    push_i(1); /* no buffer 1 */
    TEST_ASSERT_EQUAL_UINT16(VM_OUT_OF_BOUNDS, op(OP_BUF_LEN));
}

static void test_stack_underflow_and_invalid(void)
{
    TEST_ASSERT_EQUAL_UINT16(VM_STACK, op(OP_ADD_I));
    TEST_ASSERT_EQUAL_UINT16(VM_STACK, op(OP_DROP));
    TEST_ASSERT_EQUAL_UINT16(VM_INVALID_CODE, op(0xFF));
    TEST_ASSERT_EQUAL_UINT16(VM_INVALID_CODE, op(OP_JMP)); /* not local */
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_mod_7_3);
    RUN_TEST(test_f2i_1_5);
    RUN_TEST(test_load_l_16_out_of_bounds);
    RUN_TEST(test_dup_on_full_stack);
    RUN_TEST(test_add_wraps);
    RUN_TEST(test_f2i_minus_1_7);
    RUN_TEST(test_stack_and_constants);
    RUN_TEST(test_integers);
    RUN_TEST(test_division_by_zero);
    RUN_TEST(test_reals_and_conversions);
    RUN_TEST(test_comparisons);
    RUN_TEST(test_bits);
    RUN_TEST(test_variables);
    RUN_TEST(test_buffers);
    RUN_TEST(test_stack_underflow_and_invalid);
    return UNITY_END();
}
