#include <string.h>
#include "unity.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "error_codes.h"
static void *owner[9];

void setUp(void)
{
    simReset();
}

void tearDown(void)
{
}

static void test_reinit_reservation_is_idempotent_and_rejects_normal_free(void)
{
    uint32_t before;
    uint32_t after;
    simBigMemoryUsage(&before, NULL);
    TEST_ASSERT_EQUAL(ERR_OK, hal_big_static_alloc(64, &owner[0]));
    void *first = owner[0];
    memset(first, 0x5a, 64);
    owner[0] = NULL;
    TEST_ASSERT_EQUAL(ERR_OK, hal_big_static_alloc(64, &owner[0]));
    TEST_ASSERT_EQUAL_PTR(first, owner[0]);
    TEST_ASSERT_EQUAL_HEX8(0x5a, ((unsigned char *)owner[0])[63]);
    simBigMemoryUsage(&after, NULL);
    TEST_ASSERT_EQUAL(before + 64, after);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_big_free(owner[0]));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_big_static_alloc(128, &owner[0]));
    TEST_ASSERT_NULL(owner[0]);
    TEST_ASSERT_EQUAL(ERR_OK, hal_big_static_alloc(64, &owner[0]));
    TEST_ASSERT_EQUAL_PTR(first, owner[0]);
    TEST_ASSERT_EQUAL(ERR_OK, hal_big_static_release(&owner[0]));
    TEST_ASSERT_NULL(owner[0]);
    simBigMemoryUsage(&after, NULL);
    TEST_ASSERT_EQUAL(before, after);
}

static void test_reset_never_frees_another_new_boot_allocation(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_big_static_alloc(64, &owner[0]));
    simReset();
    void *other = NULL;
    TEST_ASSERT_EQUAL(ERR_OK, hal_big_alloc(64, &other));
    memset(other, 0xa5, 64);
    TEST_ASSERT_EQUAL(ERR_OK, hal_big_static_alloc(64, &owner[0]));
    TEST_ASSERT_NOT_EQUAL(other, owner[0]);
    TEST_ASSERT_EQUAL_HEX8(0xa5, ((unsigned char *)other)[63]);
    uint32_t used;
    simBigMemoryUsage(&used, NULL);
    TEST_ASSERT_EQUAL(128, used);
    TEST_ASSERT_EQUAL(ERR_OK, hal_big_static_release(&owner[0]));
    TEST_ASSERT_EQUAL_HEX8(0xa5, ((unsigned char *)other)[0]);
    TEST_ASSERT_EQUAL(ERR_OK, hal_big_free(other));
}

static void test_failure_and_capacity_do_not_leak_or_publish_stale_pointer(void)
{
    simSetBigMemoryLimit(1);
    owner[0] = (void *)1;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, hal_big_static_alloc(64, &owner[0]));
    TEST_ASSERT_NULL(owner[0]);
    uint32_t used;
    simBigMemoryUsage(&used, NULL);
    TEST_ASSERT_EQUAL(0, used);
    simSetBigMemoryLimit(0);

    for (unsigned i = 0; i < 8; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_big_static_alloc(64, &owner[i]));
    }
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, hal_big_static_alloc(64, &owner[8]));
    TEST_ASSERT_NULL(owner[8]);

    for (unsigned i = 0; i < 8; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_big_static_release(&owner[i]));
    }
    simBigMemoryUsage(&used, NULL);
    TEST_ASSERT_EQUAL(0, used);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_reinit_reservation_is_idempotent_and_rejects_normal_free);
    RUN_TEST(test_reset_never_frees_another_new_boot_allocation);
    RUN_TEST(test_failure_and_capacity_do_not_leak_or_publish_stale_pointer);
    return UNITY_END();
}
