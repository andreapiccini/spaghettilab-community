#include <string.h>
#include "unity.h"
#include "firmware_plan.h"
#include "error_codes.h"
static FirmwarePlan plan;

void setUp(void)
{
    memset(&plan, 0, sizeof plan);
}

void tearDown(void)
{
}

static void test_three_board_plan_moves_master_last_and_requires_each_completion(void)
{
    uint64_t boards[] = {
        100,
        200,
        300,
    };
    uint64_t board = 0;
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_init(&plan, 100, boards, 3));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_next(&plan, &board));
    TEST_ASSERT_EQUAL_UINT64(200, board);
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_plan_next(&plan, &board));
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, firmware_plan_complete(&plan, 300, ERR_OK));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_current(&plan, &board));
    TEST_ASSERT_EQUAL_UINT64(200, board);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_complete(&plan, 200, ERR_OK));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_next(&plan, &board));
    TEST_ASSERT_EQUAL_UINT64(300, board);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_complete(&plan, 300, ERR_OK));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_next(&plan, &board));
    TEST_ASSERT_EQUAL_UINT64(100, board);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_complete(&plan, 100, ERR_OK));
    TEST_ASSERT_EQUAL(BUS_EMPTY, firmware_plan_next(&plan, &board));
}

static void test_disconnect_allows_only_current_target_to_finish(void)
{
    uint64_t boards[] = {
        200,
        300,
        100,
    };
    uint64_t board;
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_init(&plan, 100, boards, 3));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_next(&plan, &board));
    firmware_plan_disconnect(&plan);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_current(&plan, &board));
    TEST_ASSERT_EQUAL_UINT64(200, board);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_complete(&plan, 200, ERR_OK));
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_plan_next(&plan, &board));
    TEST_ASSERT_EQUAL(BUS_EMPTY, firmware_plan_current(&plan, &board));
}

static void test_failed_destination_prevents_master_reboot(void)
{
    uint64_t boards[] = {
        100,
        200,
    };
    uint64_t board;
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_init(&plan, 100, boards, 2));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_next(&plan, &board));
    TEST_ASSERT_EQUAL(FW_BOOT_FAILED, firmware_plan_complete(&plan, 200, FW_BOOT_FAILED));
    TEST_ASSERT_EQUAL(FW_BOOT_FAILED, firmware_plan_next(&plan, &board));
    TEST_ASSERT_EQUAL_UINT64(200, board);
}

static void test_maximum_plan_and_full_width_uids(void)
{
    uint64_t boards[32];
    boards[0] = UINT64_MAX;

    for (unsigned i = 1; i < 32; i++)
    {
        boards[i] = i;
    }
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_init(&plan, UINT64_MAX, boards, 32));

    for (unsigned i = 1; i < 32; i++)
    {
        uint64_t board;
        TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_next(&plan, &board));
        TEST_ASSERT_EQUAL_UINT64(i, board);
        TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_complete(&plan, board, ERR_OK));
    }
    uint64_t board;
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_next(&plan, &board));
    TEST_ASSERT_EQUAL_UINT64(UINT64_MAX, board);
}

static void test_bad_plan_does_not_replace_active_reservation(void)
{
    uint64_t initial[] = {200};
    uint64_t board;
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_init(&plan, 100, initial, 1));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_next(&plan, &board));
    FirmwarePlan before = plan;
    uint64_t duplicate[] = {
        200,
        200,
    };
    uint64_t zero[] = {0};
    uint64_t tooManyRemote[32];
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, firmware_plan_init(&plan, 100, duplicate, 2));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, firmware_plan_init(&plan, 100, zero, 1));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, firmware_plan_init(&plan, 0, initial, 1));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, firmware_plan_init(&plan, 100, initial, 0));

    for (unsigned i = 0; i < 32; i++)
    {
        tooManyRemote[i] = i + 200;
    }
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, firmware_plan_init(&plan, 100, tooManyRemote, 32));
    TEST_ASSERT_EQUAL_MEMORY(&before, &plan, sizeof plan);
}

static void test_single_local_or_remote_target_and_disconnect_before_start(void)
{
    uint64_t local[] = {100};
    uint64_t remote[] = {200};
    uint64_t board = 999;
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_init(&plan, 100, local, 1));
    firmware_plan_disconnect(&plan);
    TEST_ASSERT_EQUAL(HAL_BUSY, firmware_plan_next(&plan, &board));
    TEST_ASSERT_EQUAL_UINT64(999, board);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_init(&plan, 100, remote, 1));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_next(&plan, &board));
    TEST_ASSERT_EQUAL_UINT64(200, board);
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_complete(&plan, 200, ERR_OK));
    TEST_ASSERT_EQUAL(BUS_EMPTY, firmware_plan_next(&plan, &board));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_init(&plan, 100, local, 1));
    TEST_ASSERT_EQUAL(ERR_OK, firmware_plan_next(&plan, &board));
    TEST_ASSERT_EQUAL_UINT64(100, board);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_three_board_plan_moves_master_last_and_requires_each_completion);
    RUN_TEST(test_disconnect_allows_only_current_target_to_finish);
    RUN_TEST(test_failed_destination_prevents_master_reboot);
    RUN_TEST(test_maximum_plan_and_full_width_uids);
    RUN_TEST(test_bad_plan_does_not_replace_active_reservation);
    RUN_TEST(test_single_local_or_remote_target_and_disconnect_before_start);
    return UNITY_END();
}
