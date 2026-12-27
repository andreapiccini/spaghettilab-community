/** PWR-02: announced budgets, identity fencing and idempotent row claims. */
#include <string.h>
#include "unity.h"
#include "power.h"
#include "can_bridge.h"
#include "flow_channel.h"
#include "sim_control.h"
#include "test_support.h"
#include "hal_platform_services.h"
#include "error_codes.h"
#include "diagnostics.h"
#include "system_tables.h"
static CanHandler receiveHook;
static CanManagementPeer identities[126];
static uint8_t known[126];
static uint8_t linked;
static FlowChannel channel;
static uint64_t stamp;
static uint8_t active;
static uint8_t currentNode;
static ErrorCode publishError;
static uint8_t published[4];
static unsigned publishes;
static HalQueue *queue;

uint8_t flow_channel_gateway_linked(void)
{
    return linked && flow_channel_is_gateway(channel);
}

ErrorCode flow_channel_linked(uint8_t *out)
{
    *out = linked;
    return ERR_OK;
}

FlowChannel flow_channel_active_channel(void)
{
    return channel;
}

ErrorCode can_bridge_management_source(uint8_t node, CanManagementPeer *out)
{
    if (node < 1 || node > 125 || !known[node])
    {
        return COM_UNKNOWN_BOARD;
    }
    *out = identities[node];
    return ERR_OK;
}

ErrorCode can_bridge_message_received_at(uint8_t node, uint16_t subject, uint64_t *at)
{
    if (!active || node != currentNode || subject != 1990 || !at)
    {
        return HAL_INVALID_PARAM;
    }
    *at = stamp;
    return ERR_OK;
}

ErrorCode can_bridge_subscribe(uint16_t subject, uint16_t extent, CanHandler callback)
{
    TEST_ASSERT_EQUAL(1990, subject);
    TEST_ASSERT_GREATER_OR_EQUAL(4, extent);
    receiveHook = callback;
    return ERR_OK;
}

ErrorCode can_bridge_publish(uint16_t subject, uint8_t priority, const uint8_t *data, uint16_t len)
{
    TEST_ASSERT_EQUAL(1990, subject);
    TEST_ASSERT_EQUAL(4, priority);
    TEST_ASSERT_EQUAL(4, len);
    if (publishError)
    {
        return publishError;
    }
    memcpy(published, data, 4);
    publishes++;
    return ERR_OK;
}

static void boot(uint64_t uid)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(0));
    memset(identities, 0, sizeof identities);
    memset(known, 0, sizeof known);
    memset(published, 0, sizeof published);
    linked = active = currentNode = 0;
    channel = CHANNEL_USB;
    stamp = publishes = 0;
    receiveHook = NULL;
    publishError = ERR_OK;
    TEST_ASSERT_EQUAL(ERR_OK, simSetUniqueId(uid));
    TEST_ASSERT_EQUAL(ERR_OK, power_quota_init());
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(16, sizeof(CanFrame), &queue));
    TEST_ASSERT_EQUAL(ERR_OK, power_can_init(queue));
}

void setUp(void)
{
    boot(100);
}

void tearDown(void)
{
}

static void peer(uint8_t node, uint64_t uid, uint32_t lifetime)
{
    known[node] = 1;
    identities[node] = (CanManagementPeer){
        .unique_id = uid, .node = node, .lifetime = lifetime, .confirmed_at_us = hal_time_us()};
}

static void announceAt(uint8_t node, uint16_t reserved, uint16_t available, uint64_t at)
{
    uint8_t bytes[4] = {
        (uint8_t)reserved,
        (uint8_t)(reserved >> 8),
        (uint8_t)available,
        (uint8_t)(available >> 8),
    };
    stamp = at;
    currentNode = node;
    active = 1;
    receiveHook(node, bytes, 4, 0);
    active = 0;
}

static void announce(uint8_t node, uint16_t reserved, uint16_t available)
{
    announceAt(node, reserved, available, hal_time_us());
}

static void snapshot(uint16_t own, uint16_t total)
{
    uint16_t reserved = 65535;
    uint16_t available = 0;
    TEST_ASSERT_EQUAL(ERR_OK, power_quota_snapshot(&reserved, &available));
    TEST_ASSERT_EQUAL(own, reserved);
    TEST_ASSERT_EQUAL(total, available);
}

static unsigned value(unsigned offset)
{
    return published[offset] | ((unsigned)published[offset + 1] << 8);
}

static void test_normative_one_amp_total_eight_hundred_used_denies_five_hundred(void)
{
    peer(10, 1000, 1);
    announce(10, 800, 1000);
    snapshot(0, 1000);
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(500));
    snapshot(0, 1000);
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(200));
    snapshot(200, 1000);
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(1));
    TEST_ASSERT_EQUAL(ERR_OK, power_release_quota(200));
    snapshot(0, 1000);
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(500));
}

static void test_row_preview_is_pure_and_dispatch_reservation_is_idempotent(void)
{
    for (unsigned i = 0; i < 20; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, power_row_quota_check(2));
    }
    snapshot(0, 1500);

    for (unsigned i = 0; i < 20; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, power_row_quota_reserve(2));
    }
    snapshot(300, 1500);

    for (unsigned row = 3; row < 7; row++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, power_row_quota_reserve(row));
    }
    snapshot(1500, 1500);
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_row_quota_check(7));
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_row_quota_reserve(7));
    power_row_quota_release(2);
    power_row_quota_release(2);
    snapshot(1200, 1500);
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(300));
    snapshot(1500, 1500);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, power_release_quota(301));
    snapshot(1500, 1500);
    TEST_ASSERT_EQUAL(ERR_OK, power_release_quota(300));
    snapshot(1200, 1500);
    TEST_ASSERT_EQUAL(ROW_UNKNOWN, power_row_quota_reserve(16));
}

static void test_node_replacement_discards_old_quota_and_rejects_preconfirmation_frame(void)
{
    peer(10, 1000, 1);
    announce(10, 800, 1000);
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(200));
    simAdvanceUs(100);
    peer(10, 2000, 2);
    announceAt(10, 65535, 1, 0);
    snapshot(200, 1500);
    uint16_t reserved = 55;
    TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD, power_peer_quota(10, &reserved));
    TEST_ASSERT_EQUAL(55, reserved);
    announce(10, 500, 1000);
    snapshot(200, 1000);
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(301));
    TEST_ASSERT_EQUAL(ERR_OK, power_peer_quota(10, &reserved));
    TEST_ASSERT_EQUAL(500, reserved);
}

static void test_silent_announcement_is_not_freed_while_identity_stays_present(void)
{
    peer(10, 1000, 1);
    announce(10, 800, 1000);
    simAdvanceUs(3000000);
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(1));
    uint16_t reserved = 55;
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_peer_quota(10, &reserved));
    TEST_ASSERT_EQUAL(55, reserved);
    announce(10, 0, 1000);
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(100));
    snapshot(100, 1000);
    known[10] = 0;
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(1400));
    snapshot(1500, 1500);
}

static void test_empty_inventory_repopulates_and_expiry_remains_uncertain(void)
{
    peer(10, 1000, 1);
    announce(10, 800, 1000);
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(500));
    known[10] = 0;
    snapshot(0, 1500);
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(500));
    TEST_ASSERT_EQUAL(ERR_OK, power_release_quota(500));
    peer(10, 2000, 2);
    announce(10, 800, 1000);
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(500));
    simAdvanceUs(3000000);
    peer(10, 2000, 2);
    /* Live identity with stale quota stays reserved and uncertain on every call. */
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(1));
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(1));
    known[10] = 0;
    snapshot(0, 1500);
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(500));
}

static void test_bad_or_unconfirmed_announcements_do_not_change_budget(void)
{
    uint8_t bytes[5] = {
        255,
        255,
        1,
        0,
        0,
    };
    peer(10, 1000, 1);
    receiveHook(10, bytes, 4, 0); /* no matching callback metadata */
    currentNode = 10;
    stamp = 0;
    active = 1;
    receiveHook(10, bytes, 3, 0);
    receiveHook(10, bytes, 5, 0);
    active = 0;
    announce(11, 65535, 1);
    announceAt(10, 65535, 1, hal_time_us() + 1);
    simAdvanceUs(3000000);
    announceAt(10, 65535, 1, 0);
    snapshot(0, 1500);
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(1500));
    snapshot(1500, 1500);
}

static void test_only_usb_controller_announces_a_total_and_master_selection_is_deterministic(void)
{
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, power_set_available_ma(1000));
    linked = 1;
    channel = CHANNEL_CAN_TUNNEL;
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, power_set_available_ma(1000));
    TEST_ASSERT_EQUAL(ERR_OK, power_can_round());
    TEST_ASSERT_EQUAL(0, value(2));
    channel = CHANNEL_USB;
    TEST_ASSERT_EQUAL(ERR_OK, power_set_available_ma(1000));
    TEST_ASSERT_EQUAL(ERR_OK, power_can_round());
    TEST_ASSERT_EQUAL(1000, value(2));
    snapshot(0, 1000);
    peer(10, 50, 1);
    peer(11, 20, 2);
    announce(10, 100, 800);
    announce(11, 100, 900);
    snapshot(0, 900);
    announce(10, 100, 800);
    snapshot(0, 900);
    known[11] = 0;
    snapshot(0, 800);
    known[10] = 0;
    snapshot(0, 1000);
    linked = 0;
    TEST_ASSERT_EQUAL(ERR_OK, power_can_round());
    TEST_ASSERT_EQUAL(0, value(2));
    snapshot(0, 1500);
}

static void test_changed_quota_wakes_can_and_failed_publish_retries_without_undoing_claim(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, power_can_round());
    TEST_ASSERT_EQUAL(1, publishes);
    TEST_ASSERT_EQUAL(ERR_OK, power_can_round());
    TEST_ASSERT_EQUAL(1, publishes);
    simAdvanceUs(999999);
    TEST_ASSERT_EQUAL(ERR_OK, power_can_round());
    TEST_ASSERT_EQUAL(1, publishes);
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(ERR_OK, power_can_round());
    TEST_ASSERT_EQUAL(2, publishes);
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(100));
    CanFrame event;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &event, 0));
    TEST_ASSERT_EQUAL_HEX32(UINT32_MAX, event.id);
    TEST_ASSERT_EQUAL(ERR_OK, power_can_round());
    TEST_ASSERT_EQUAL(3, publishes);
    TEST_ASSERT_EQUAL(100, value(0));
    publishError = CAN_QUEUE_FULL;
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(100));
    TEST_ASSERT_EQUAL(CAN_QUEUE_FULL, power_can_round());
    snapshot(200, 1500);
    TEST_ASSERT_EQUAL(3, publishes);
    publishError = ERR_OK;
    TEST_ASSERT_EQUAL(ERR_OK, power_can_round());
    TEST_ASSERT_EQUAL(4, publishes);
    TEST_ASSERT_EQUAL(200, value(0));
    TEST_ASSERT_EQUAL(ERR_OK, power_can_round());
    TEST_ASSERT_EQUAL(4, publishes);
}

static void test_claim_arithmetic_does_not_wrap_or_release_row_claims_as_manual(void)
{
    linked = 1;
    TEST_ASSERT_EQUAL(ERR_OK, power_set_available_ma(65535));
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(60000));
    TEST_ASSERT_EQUAL(ERR_OK, power_row_quota_reserve(2));
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(6000));
    snapshot(60300, 65535);
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(5235));
    snapshot(65535, 65535);
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(1));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, power_release_quota(65535));
    snapshot(65535, 65535);
    TEST_ASSERT_EQUAL(ERR_OK, power_release_quota(65235));
    snapshot(300, 65535);
    power_row_quota_release(2);
    snapshot(0, 65535);
}

static void test_all_thirty_one_peers_and_lost_slot_replacement_are_bounded(void)
{
    for (unsigned node = 1; node <= 31; node++)
    {
        peer(node, 1000 + node, node);
        announce(node, 10, 0);
    }
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(1190));
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(1));
    known[1] = 0;
    peer(32, 1032, 32);
    announce(32, 10, 0);
    uint16_t reserved = 0;
    TEST_ASSERT_EQUAL(ERR_OK, power_peer_quota(32, &reserved));
    TEST_ASSERT_EQUAL(10, reserved);
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(1));
}

static uint64_t observedUid;
static uint16_t observedMa;
static unsigned observedCount;

static void quotaObserver(uint64_t uid, uint16_t ma)
{
    observedUid = uid;
    observedMa = ma;
    observedCount++;
    uint16_t reserved;
    uint16_t available;
    TEST_ASSERT_EQUAL(ERR_OK, power_quota_snapshot(&reserved, &available));
}

static void test_inventory_observer_runs_outside_lock_for_remote_and_local_claims(void)
{
    observedCount = 0;
    power_set_quota_observer(quotaObserver);
    peer(10, 1000, 1);
    announce(10, 100, 0);
    TEST_ASSERT_EQUAL(1, observedCount);
    TEST_ASSERT_EQUAL(1000, observedUid);
    TEST_ASSERT_EQUAL(100, observedMa);
    TEST_ASSERT_EQUAL(ERR_OK, power_request_quota(300));
    TEST_ASSERT_EQUAL(ERR_OK, power_can_round());
    TEST_ASSERT_EQUAL(2, observedCount);
    TEST_ASSERT_EQUAL(100, observedUid);
    TEST_ASSERT_EQUAL(300, observedMa);
}

static void test_full_uint64_uid_range_is_not_a_missing_master_sentinel(void)
{
    boot(UINT64_MAX);
    linked = 1;
    TEST_ASSERT_EQUAL(ERR_OK, power_set_available_ma(1000));
    snapshot(0, 1000);
    boot(100);
    peer(10, UINT64_MAX, 1);
    announce(10, 800, 1000);
    snapshot(0, 1000);
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(500));
}

static void test_denial_is_reported_to_flow_log_without_repeated_preview_flood(void)
{
    peer(10, 1000, 1);
    announce(10, 800, 1000);

    for (unsigned i = 0; i < 100; i++)
    {
        TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_request_quota(500));
    }
    LogRecord records[8];
    uint16_t count = 0;
    uint32_t next = 0;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read(0, records, 8, &count, &next));
    TEST_ASSERT_EQUAL(1, count);
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, records[0].message_id);
    TEST_ASSERT_EQUAL(LOG_SOURCE_POWER, records[0].source);
    TEST_ASSERT_EQUAL(500, records[0].arg0);
    TEST_ASSERT_EQUAL(1000, records[0].arg1);
    simAdvanceUs(1000000);
    TEST_ASSERT_EQUAL(PWR_QUOTA_DENIED, power_row_quota_check(2));
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read(0, records, 8, &count, &next));
    TEST_ASSERT_EQUAL(2, count);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_empty_inventory_repopulates_and_expiry_remains_uncertain);
    RUN_TEST(test_denial_is_reported_to_flow_log_without_repeated_preview_flood);
    RUN_TEST(test_full_uint64_uid_range_is_not_a_missing_master_sentinel);
    RUN_TEST(test_inventory_observer_runs_outside_lock_for_remote_and_local_claims);
    RUN_TEST(test_normative_one_amp_total_eight_hundred_used_denies_five_hundred);
    RUN_TEST(test_row_preview_is_pure_and_dispatch_reservation_is_idempotent);
    RUN_TEST(test_node_replacement_discards_old_quota_and_rejects_preconfirmation_frame);
    RUN_TEST(test_silent_announcement_is_not_freed_while_identity_stays_present);
    RUN_TEST(test_bad_or_unconfirmed_announcements_do_not_change_budget);
    RUN_TEST(test_only_usb_controller_announces_a_total_and_master_selection_is_deterministic);
    RUN_TEST(test_changed_quota_wakes_can_and_failed_publish_retries_without_undoing_claim);
    RUN_TEST(test_claim_arithmetic_does_not_wrap_or_release_row_claims_as_manual);
    RUN_TEST(test_all_thirty_one_peers_and_lost_slot_replacement_are_bounded);
    return UNITY_END();
}
