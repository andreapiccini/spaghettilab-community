/** Optional assembly contract at the actual SIM HAL boundary. */
#include "unity.h"
#include "test_support.h"
#include "hal_rows.h"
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

static void test_absent_connect_refused_disconnect_completes_without_writes(void)
{
    HalQueue *queue;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(1, sizeof(HalCompletion), &queue));
    TEST_ASSERT_EQUAL(ERR_OK, hal_matrix_presence_set(MATRIX_ABSENT));
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_matrix_connect(0, 7, 1, (Completion){queue, 17}));
    HalCompletion result;
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive(queue, &result, 0));
    TEST_ASSERT_EQUAL(ERR_OK, hal_matrix_connect(0, 7, 0, (Completion){queue, 18}));
    TEST_ASSERT_EQUAL(HAL_QUEUE_FULL, hal_matrix_connect(1, 7, 0, (Completion){queue, 19}));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &result, 0));
    TEST_ASSERT_EQUAL(18, result.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, result.status);
    TEST_ASSERT_EQUAL(0, simMatrixWrites(NULL, 0xffff));
    TEST_ASSERT_EQUAL(ERR_OK, hal_matrix_connect(0, 7, 0, (Completion){0}));
}

static void test_presence_unknown_refuses_connect_and_invalid_input_preserves_state(void)
{
    MatrixPresence p;
    TEST_ASSERT_EQUAL(ERR_OK, hal_matrix_presence_set(MATRIX_UNKNOWN));
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_matrix_connect(0, 7, 1, (Completion){0}));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_matrix_presence_set((MatrixPresence)255));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_matrix_presence(NULL));
    TEST_ASSERT_EQUAL(ERR_OK, hal_matrix_presence(&p));
    TEST_ASSERT_EQUAL(MATRIX_UNKNOWN, p);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_matrix_connect(16, 7, 0, (Completion){0}));
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, hal_matrix_connect(0, 6, 0, (Completion){0}));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_absent_connect_refused_disconnect_completes_without_writes);
    RUN_TEST(test_presence_unknown_refuses_connect_and_invalid_input_preserves_state);
    return UNITY_END();
}
