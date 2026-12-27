#include "unity.h"
#include "test_support.h"
#include "hal_comm.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "error_codes.h"

void setUp(void)
{
    test_reset_all();
}

void tearDown(void)
{
}

static void result(uint32_t token, ErrorCode expected, uint64_t time)
{
    uint64_t at = UINT64_MAX;
    ErrorCode code = ERR_OK;
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_tx_result(token, &at, &code));
    TEST_ASSERT_EQUAL(expected, code);
    TEST_ASSERT_EQUAL_UINT64(time, at);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_can_tx_result(token, &at, &code));
}

static void test_completion_is_at_model_take_not_admission_and_payload_is_copied(void)
{
    uint64_t at;
    ErrorCode code;
    CanFrame f;
    uint8_t bytes[8] = {
        7,
        6,
        5,
    };
    uint64_t start = hal_time_us();
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(0x1234, bytes, 8, start + 10000, 1));
    bytes[0] = 0;
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_can_tx_result(1, &at, &code));
    simAdvanceUs(400);
    TEST_ASSERT_TRUE(simCanTake(&f));
    TEST_ASSERT_EQUAL(7, f.data[0]);
    TEST_ASSERT_EQUAL_UINT64(start + 400, f.timestamp_us);
    result(1, ERR_OK, start + 400);
}

static void test_queued_deadline_is_preserved_and_expired_frame_is_not_delivered(void)
{
    CanFrame f;
    uint64_t now = hal_time_us();
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(1, NULL, 0, now + 100, 1));
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(2, NULL, 0, now + 1000, 2));
    simAdvanceUs(100);
    TEST_ASSERT_TRUE(simCanTake(&f));
    TEST_ASSERT_EQUAL_UINT32(2, f.id);
    result(1, IO_TIMEOUT, 0);
    result(2, ERR_OK, now + 100);
    TEST_ASSERT_FALSE(simCanTake(&f));
}

static void test_busoff_fails_queued_frames_and_recovery_cannot_replay_them(void)
{
    CanFrame f;
    uint64_t now = hal_time_us();
    hal_can_send_until(1, NULL, 0, now + 10000, 1);
    simCanSetState(CAN_BUS_OFF);
    TEST_ASSERT_EQUAL(HAL_IO, hal_can_send(2, NULL, 0));
    simCanSetState(CAN_ACTIVE);
    TEST_ASSERT_FALSE(simCanTake(&f));
    result(1, HAL_IO, 0);
}

static void test_tracked_results_are_bounded_and_backpressure_until_consumed(void)
{
    CanFrame f;
    uint64_t now = hal_time_us();

    for (unsigned i = 1; i <= 16; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(i, NULL, 0, now + 10000, i));
    }
    TEST_ASSERT_EQUAL(HAL_QUEUE_FULL, hal_can_send_until(17, NULL, 0, now + 10000, 17));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_can_send_until(1, NULL, 0, now + 10000, 1));
    TEST_ASSERT_TRUE(simCanTake(&f));
    TEST_ASSERT_EQUAL(HAL_QUEUE_FULL, hal_can_send_until(17, NULL, 0, now + 10000, 17));
    result(1, ERR_OK, now);
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(17, NULL, 0, now + 10000, 17));
}

static void test_invalid_ids_tokens_deadlines_and_reset_do_not_leave_old_results(void)
{
    uint64_t at;
    ErrorCode code;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_can_send(0x20000000, NULL, 0));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_can_send(1, NULL, 1));
    TEST_ASSERT_EQUAL(IO_TIMEOUT, hal_can_send_until(1, NULL, 0, hal_time_us(), 1));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_can_tx_result(0, &at, &code));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_can_tx_result(1, NULL, &code));
    hal_can_send_until(1, NULL, 0, hal_time_us() + 1000, 1);
    test_reset_all();
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_can_tx_result(1, &at, &code));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_completion_is_at_model_take_not_admission_and_payload_is_copied);
    RUN_TEST(test_queued_deadline_is_preserved_and_expired_frame_is_not_delivered);
    RUN_TEST(test_busoff_fails_queued_frames_and_recovery_cannot_replay_them);
    RUN_TEST(test_tracked_results_are_bounded_and_backpressure_until_consumed);
    RUN_TEST(test_invalid_ids_tokens_deadlines_and_reset_do_not_leave_old_results);
    return UNITY_END();
}
