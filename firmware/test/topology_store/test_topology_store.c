/** TOP-02: power loss boundaries, corruption fallback and partition isolation. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "topology_store.h"
#include "hal_storage.h"
#include "sim_control.h"
#include "error_codes.h"
static const uint8_t first[] = {
    1,
    2,
    3,
    4,
    5,
};
static const uint8_t second[] = {
    10,
    20,
    30,
    40,
    50,
    60,
};
static TopologyStoreTicket old;
static TopologyStoreTicket newer;

void setUp(void)
{
    test_reset_all();
}

void tearDown(void)
{
}

static void saveFirst(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_prepare(first, sizeof first, 257, &old));
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_commit(&old));
}

static void check(const uint8_t *expected, uint32_t length, uint32_t version)
{
    const uint8_t *payload;
    TopologyStoreTicket ticket;
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_load(&payload, &ticket));
    TEST_ASSERT_EQUAL(length, ticket.length);
    TEST_ASSERT_EQUAL(version, ticket.version);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, payload, length);
}

static void test_commit_last_survives_restart_and_abandoned_prepare(void)
{
    const uint8_t *payload;
    TopologyStoreTicket ticket;
    TEST_ASSERT_EQUAL(HAL_EMPTY, topology_store_load(&payload, &ticket));
    TEST_ASSERT_NULL(payload);
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_prepare(first, sizeof first, 257, &old));
    simRestart();
    TEST_ASSERT_EQUAL(HAL_EMPTY, topology_store_load(&payload, &ticket));
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_commit(&old));
    check(first, sizeof first, 257);
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_prepare(second, sizeof second, 65535, &newer));
    simRestart();
    check(first, sizeof first, 257);
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_commit(&newer));
    simRestart();
    check(second, sizeof second, 65535);
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_commit(&newer));
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, topology_store_commit(&old));
}

static void test_prepare_failures_leave_previous_commit(void)
{
    saveFirst();
    simStorageFailNext(0, 1, 0);
    TEST_ASSERT_NOT_EQUAL(ERR_OK, topology_store_prepare(second, sizeof second, 258, &newer));
    check(first, sizeof first, 257);
    simStorageFailNext(1, 0, 0);
    TEST_ASSERT_NOT_EQUAL(ERR_OK, topology_store_prepare(second, sizeof second, 258, &newer));
    check(first, sizeof first, 257);
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_prepare(second, sizeof second, 258, &newer));
    simStorageFailNext(1, 0, 0);
    TEST_ASSERT_NOT_EQUAL(ERR_OK, topology_store_commit(&newer));
    simRestart();
    check(first, sizeof first, 257);
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_commit(&newer));
    check(second, sizeof second, 258);
}

static void test_corruption_falls_back_without_touching_other_partitions(void)
{
    const uint8_t guard[] = {
        0x12,
        0x34,
        0x56,
        0x78,
    };
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_PKG_0, 0, guard, sizeof guard));
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_BLACKBOX, 0, guard, sizeof guard));
    saveFirst();
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_prepare(second, sizeof second, 258, &newer));
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_commit(&newer));
    const uint8_t zero = 0;
    TEST_ASSERT_EQUAL(ERR_OK,
                      hal_storage_write(PARTITION_TOPOLOGY, newer.bank * 32768u + 32, &zero, 1));
    simRestart();
    check(first, sizeof first, 257);
    uint8_t actual[4];
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_PKG_0, 0, actual, 4));
    TEST_ASSERT_EQUAL_MEMORY(guard, actual, 4);
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_BLACKBOX, 0, actual, 4));
    TEST_ASSERT_EQUAL_MEMORY(guard, actual, 4);
    TEST_ASSERT_EQUAL(ERR_OK,
                      hal_storage_write(PARTITION_TOPOLOGY, old.bank * 32768u + 32, &zero, 1));
    const uint8_t *payload;
    TopologyStoreTicket ticket;
    TEST_ASSERT_EQUAL(PRG_INTEGRITY, topology_store_load(&payload, &ticket));
    TEST_ASSERT_NULL(payload);
    TEST_ASSERT_EQUAL(PRG_INTEGRITY, topology_store_prepare(first, sizeof first, 259, &ticket));
}

static void test_stale_ticket_cannot_commit_replaced_preparation(void)
{
    saveFirst();
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_prepare(second, sizeof second, 258, &newer));
    TopologyStoreTicket replacement;
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_prepare(first, sizeof first, 259, &replacement));
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, topology_store_commit(&newer));
    check(first, sizeof first, 257);
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_commit(&replacement));
    check(first, sizeof first, 259);
}

static void test_torn_initial_header_is_recoverable_until_footer_commit(void)
{
    const uint8_t torn[] = {
        0x53,
        0x42,
    };
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_TOPOLOGY, 0, torn, sizeof torn));
    const uint8_t *payload;
    TopologyStoreTicket ticket;
    simRestart();
    TEST_ASSERT_EQUAL(HAL_EMPTY, topology_store_load(&payload, &ticket));
    saveFirst();
    check(first, sizeof first, 257);
}

static void test_maximum_payload_bounds_and_flash_pointer_rejection(void)
{
    static uint8_t full[TOPOLOGY_STORE_MAX_PAYLOAD];

    for (unsigned i = 0; i < sizeof full; i++)
    {
        full[i] = (uint8_t)(i * 37);
    }
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_prepare(full, sizeof full, UINT32_MAX, &old));
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_commit(&old));
    check(full, sizeof full, UINT32_MAX);
    const uint8_t *mapped;
    TopologyStoreTicket ticket;
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_load(&mapped, &ticket));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_store_prepare(mapped, ticket.length, 0, &newer));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_store_prepare(full, sizeof full + 1, 0, &newer));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_store_prepare(full, 0, 0, &newer));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_store_load(NULL, &ticket));
    check(full, sizeof full, UINT32_MAX);
}

static void test_explicit_repair_keeps_corrupt_other_bank_until_new_commit(void)
{
    saveFirst();
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_prepare(second, sizeof second, 258, &newer));
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_commit(&newer));
    const uint8_t zero = 0;
    hal_storage_write(PARTITION_TOPOLOGY, 32, &zero, 1);
    hal_storage_write(PARTITION_TOPOLOGY, 32768u + 32, &zero, 1);
    const uint8_t *payload;
    TopologyStoreTicket ticket;
    TEST_ASSERT_EQUAL(PRG_INTEGRITY, topology_store_load(&payload, &ticket));
    TEST_ASSERT_EQUAL(PRG_INTEGRITY, topology_store_prepare(second, sizeof second, 300, &newer));
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_prepare_repair(second, sizeof second, 300, &newer));
    TEST_ASSERT_TRUE(newer.repair);
    TEST_ASSERT_EQUAL(PRG_INTEGRITY, topology_store_load(&payload, &ticket));
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_commit(&newer));
    simRestart();
    check(second, sizeof second, 300);
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_commit(&newer));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_explicit_repair_keeps_corrupt_other_bank_until_new_commit);
    RUN_TEST(test_commit_last_survives_restart_and_abandoned_prepare);
    RUN_TEST(test_prepare_failures_leave_previous_commit);
    RUN_TEST(test_corruption_falls_back_without_touching_other_partitions);
    RUN_TEST(test_stale_ticket_cannot_commit_replaced_preparation);
    RUN_TEST(test_torn_initial_header_is_recoverable_until_footer_commit);
    RUN_TEST(test_maximum_payload_bounds_and_flash_pointer_rejection);
    return UNITY_END();
}
