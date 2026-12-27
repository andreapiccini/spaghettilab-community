/**
 * @file test_bsp_backbone.c
 * @brief Consistency checks of the Backbone tables. Backlog: HAL-11.
 */
#include <string.h>

#include "unity.h"
#include "test_support.h"

#include "board.h"

void setUp(void)
{
    test_reset_all();
}

void tearDown(void)
{
}

/* HAL-11: 16 rows from PORT_A0 to UP8, unique names. */
static void test_rows_and_names(void)
{
    TEST_ASSERT_EQUAL_STRING("PORT_A0", board_rows[0].name);
    TEST_ASSERT_EQUAL_STRING("UP8", board_rows[15].name);

    for (int i = 0; i < BOARD_ROW_COUNT; i++)
    {
        for (int j = i + 1; j < BOARD_ROW_COUNT; j++)
        {
            TEST_ASSERT_TRUE(strcmp(board_rows[i].name, board_rows[j].name) != 0);
        }
    }
}

/* HAL-11: no P or N bit used twice on the same expander. */
static void test_gate_bits_unique(void)
{
    for (int i = 0; i < BOARD_ROW_COUNT; i++)
    {
        TEST_ASSERT_TRUE(board_rows[i].p_bit < 16 && board_rows[i].n_bit < 16);
        TEST_ASSERT_NOT_EQUAL(board_rows[i].p_bit, board_rows[i].n_bit);

        for (int j = i + 1; j < BOARD_ROW_COUNT; j++)
        {
            if (board_rows[i].expander_addr != board_rows[j].expander_addr)
            {
                continue;
            }
            uint8_t a[2] = {
                board_rows[i].p_bit,
                board_rows[i].n_bit,
            };
            uint8_t b[2] = {
                board_rows[j].p_bit,
                board_rows[j].n_bit,
            };

            for (int x = 0; x < 2; x++)
            {
                for (int y = 0; y < 2; y++)
                {
                    TEST_ASSERT_NOT_EQUAL(a[x], b[y]);
                }
            }
        }
    }
}

/* HAL-11: no MCU pin used twice among rows and signals. */
static void test_mcu_pins_unique(void)
{
    uint8_t pins[BOARD_ROW_COUNT + BOARD_SIGNAL_COUNT];
    int n = 0;

    for (int i = 0; i < BOARD_ROW_COUNT; i++)
    {
        pins[n++] = board_rows[i].mcu_pin;
    }

    for (int i = 0; i < BOARD_SIGNAL_COUNT; i++)
    {
        pins[n++] = board_signals[i].mcu_pin;
    }

    for (int i = 0; i < n; i++)
    {
        for (int j = i + 1; j < n; j++)
        {
            TEST_ASSERT_NOT_EQUAL(pins[i], pins[j]);
        }
    }
}

/* HAL-11: limits from the map. */
static void test_limits(void)
{
    TEST_ASSERT_EQUAL_UINT16(1700, board_limits.fixed_limit_ma);
    TEST_ASSERT_EQUAL_UINT16(2048, board_limits.full_scale_ma);
    TEST_ASSERT_EQUAL_UINT16(40, board_limits.shunt_mohm);
    TEST_ASSERT_EQUAL_UINT8(0x21, board_matrix.expander_addr);
}

/* HAL-11: independent fixture transcribed from the authoritative map table.
 * ADC1 GPIO1..10/ch0..9, ADC2 GPIO11..20/ch0..9; no guessed UART pins.
 */
static void test_all_row_fields_match_authoritative_hardware_map(void)
{
    const RowPin expected[16] = {
        {"PORT_A0", 32, 0, 1, 7, 1, 6},
        {"PORT_A1", 32, 2, 3, 8, 1, 7},
        {"PORT_A2", 32, 4, 5, 10, 1, 9},
        {"PORT_A3", 32, 6, 7, 9, 1, 8},
        {"PORT_A4", 32, 8, 9, 1, 1, 0},
        {"PORT_A5", 32, 10, 11, 2, 1, 1},
        {"PORT_A6", 32, 12, 13, 3, 1, 2},
        {"PORT_A7", 32, 14, 15, 4, 1, 3},
        {"UP1", 34, 0, 1, 5, 1, 4},
        {"UP2", 34, 2, 3, 6, 1, 5},
        {"UP3", 34, 4, 5, 17, 2, 6},
        {"UP4", 34, 6, 7, 18, 2, 7},
        {"UP5", 34, 8, 9, 15, 2, 4},
        {"UP6", 34, 10, 11, 16, 2, 5},
        {"UP7", 34, 12, 13, 14, 2, 3},
        {"UP8", 34, 14, 15, 13, 2, 2},
    };

    for (unsigned i = 0; i < 16; i++)
    {
        TEST_ASSERT_EQUAL_STRING(expected[i].name, board_rows[i].name);
        TEST_ASSERT_EQUAL(expected[i].expander_addr, board_rows[i].expander_addr);
        TEST_ASSERT_EQUAL(expected[i].p_bit, board_rows[i].p_bit);
        TEST_ASSERT_EQUAL(expected[i].n_bit, board_rows[i].n_bit);
        TEST_ASSERT_EQUAL(expected[i].mcu_pin, board_rows[i].mcu_pin);
        TEST_ASSERT_EQUAL(expected[i].adc_unit, board_rows[i].adc_unit);
        TEST_ASSERT_EQUAL(expected[i].adc_channel, board_rows[i].adc_channel);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_all_row_fields_match_authoritative_hardware_map);
    RUN_TEST(test_rows_and_names);
    RUN_TEST(test_gate_bits_unique);
    RUN_TEST(test_mcu_pins_unique);
    RUN_TEST(test_limits);
    return UNITY_END();
}
