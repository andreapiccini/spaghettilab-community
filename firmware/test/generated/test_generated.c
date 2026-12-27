/**
 * @file test_generated.c
 * @brief Checks of the generated tables. Backlog: FND-02 (acceptance rows
 *        that can be checked in C; YAML errors are tested by
 *        tools/gen/test_gen.py).
 */
#include "halt_sbp.h"
#include "isa.h"
#include "unity.h"
#include "test_support.h"

#include "can_ids.h"
#include "decisions.h"
#include "error_codes.h"
#include "flow.pb.h"
#include "services.h"
#include "system_tables.h"

void setUp(void)
{
    test_reset_all();
}

void tearDown(void)
{
}

/* FND-02: every catalogue code exists with name and severity. */
static void test_error_catalogue_complete(void)
{
    const ErrorInfo *info = NULL;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, error_codes_find(HAL_UNKNOWN_ID, &info));
    TEST_ASSERT_NOT_NULL(info);
    TEST_ASSERT_EQUAL_STRING("HAL_UNKNOWN_ID", info->name);
    TEST_ASSERT_EQUAL_UINT16(0x0F01, info->code);
    TEST_ASSERT_EQUAL_UINT8(SEVERITY_ERROR, info->severity);

    TEST_ASSERT_EQUAL_UINT16(ERR_OK, error_codes_find(SAF_SHORT_CIRCUIT, &info));
    TEST_ASSERT_EQUAL_UINT8(SEVERITY_FAULT, info->severity);

    TEST_ASSERT_EQUAL_UINT16(HAL_UNKNOWN_ID, error_codes_find(0x7777, &info));
    TEST_ASSERT_NULL(info);
    TEST_ASSERT_EQUAL_UINT(80, error_count);
}

/* FND-02: the error table is sorted (binary search relies on it). */
static void test_error_table_sorted(void)
{
    for (unsigned i = 1; i < error_count; i++)
    {
        TEST_ASSERT_TRUE(error_table[i - 1].code < error_table[i].code);
    }
}

/* FND-02: D15 has a constant whose name cites D15. */
static void test_decision_constant(void)
{
    TEST_ASSERT_EQUAL_INT(100, D15_BUS_TIMEOUT_MS);
    TEST_ASSERT_EQUAL_INT(1000, D10_INSTRUCTIONS_PER_TURN);
}

/* FND-02: service table sorted by id, with the right arity. */
static void test_service_table(void)
{
    TEST_ASSERT_EQUAL_HEX16(0x0200, SERVICE_BUS_TRANSFER);

    for (unsigned i = 0; i < service_count; i++)
    {
        if (i > 0)
        {
            TEST_ASSERT_TRUE(service_table[i - 1].id < service_table[i].id);
        }
        if (service_table[i].id == SERVICE_BUS_TRANSFER)
        {
            TEST_ASSERT_EQUAL_UINT8(7, service_table[i].arg_count);
            TEST_ASSERT_EQUAL_UINT8(1, service_table[i].result_count);
            TEST_ASSERT_EQUAL_UINT8(1, service_table[i].waits);
        }
    }
}

/* FND-02: system topics, settings, CAN ids. */
static void test_system_tables(void)
{
    TEST_ASSERT_EQUAL_HEX16(0x0001, TOPIC_VPORT_VOLTAGE);
    TEST_ASSERT_EQUAL_HEX16(0x001F, TOPIC_ROW_EDGE_15);
    TEST_ASSERT_EQUAL_HEX16(0x0011, SETTING_USER_CURRENT_LIMIT_MA);
    int found = 0;

    for (unsigned i = 0; i < setting_count; i++)
    {
        if (setting_table[i].id == SETTING_USER_CURRENT_LIMIT_MA)
        {
            TEST_ASSERT_EQUAL_INT64(300, setting_table[i].def);
            found = 1;
        }
    }
    TEST_ASSERT_TRUE(found);
    TEST_ASSERT_EQUAL_UINT(7509, CAN_HEARTBEAT_SUBJECT);
}

/* FND-02: nanopb message numbers match dati_10. */
static void test_flow_messages(void)
{
    TEST_ASSERT_EQUAL_INT(62, sbb_Frame_exit_safe_mode_tag);
    TEST_ASSERT_EQUAL_INT(63, sbb_Frame_topology_transfer_tag);
    TEST_ASSERT_EQUAL_INT(64, sbb_Frame_radio_control_tag);
    TEST_ASSERT_EQUAL_INT(65, sbb_Frame_radio_handshake_tag);
    sbb_RadioHandshake handshake = sbb_RadioHandshake_init_zero;
    TEST_ASSERT_EQUAL(32, sizeof handshake.client_nonce.bytes);
    TEST_ASSERT_EQUAL(32, sizeof handshake.proof.bytes);
    TEST_ASSERT_EQUAL_INT(10, sbb_Frame_hello_tag);
    sbb_LoadChunk chunk = sbb_LoadChunk_init_zero;
    TEST_ASSERT_EQUAL_UINT(512, sizeof chunk.data.bytes);
}

/* VM-00: opcode table generated from isa.yaml; assembled test program. */
static void test_isa_and_program(void)
{
    TEST_ASSERT_EQUAL_UINT8(4, opcode_table[OP_PUSH_I32].operand_bytes);
    TEST_ASSERT_EQUAL_INT8(1, opcode_table[OP_PUSH_I32].stack_delta);
    TEST_ASSERT_EQUAL_UINT8(2, opcode_table[OP_JMP].operand_bytes);
    TEST_ASSERT_EQUAL_UINT8(OPCODE_INVALID, opcode_table[0xFF].operand_bytes);
    TEST_ASSERT_EQUAL_UINT8(OPCODE_INVALID, opcode_table[0x09].operand_bytes);
    TEST_ASSERT_EQUAL_MEMORY("SBBP", halt_sbp, 4);
    TEST_ASSERT_EQUAL_UINT8(ISA_MAJOR, halt_sbp[4]);
    TEST_ASSERT_EQUAL_UINT8(OP_HALT, halt_sbp[sizeof halt_sbp - 1]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_error_catalogue_complete);
    RUN_TEST(test_error_table_sorted);
    RUN_TEST(test_decision_constant);
    RUN_TEST(test_service_table);
    RUN_TEST(test_system_tables);
    RUN_TEST(test_flow_messages);
    RUN_TEST(test_isa_and_program);
    return UNITY_END();
}
