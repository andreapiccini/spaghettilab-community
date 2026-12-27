/** Explicit previous-TX vs previous-RX standard clock transcript. No equal boot
 * clocks, no HAL wall-clock change and no transport/Flow implementation here. */
#include <string.h>
#include <limits.h>
#include "unity.h"
#include "clock_core.h"
#include "error_codes.h"
static CanClock clock;

static void root(CanClock *c)
{
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_establish_epoch(c, 0, 0));
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_publisher(c, 1));
}

static void wire(uint64_t at, uint8_t bytes[7])
{
    for (unsigned i = 0; i < 7; i++)
    {
        bytes[i] = (uint8_t)(at >> (8 * i));
    }
}

static ErrorCode rx(uint8_t node, uint8_t tid, uint64_t previous, uint64_t at)
{
    uint8_t bytes[7];
    wire(previous, bytes);
    return can_clock_receive(&clock, node, tid, bytes, at, at);
}

void setUp(void)
{
    can_clock_init(&clock, 10);
}

void tearDown(void)
{
}

static void test_previous_tx_is_correlated_to_previous_rx_not_current_packet(void)
{
    uint64_t time;
    TEST_ASSERT_EQUAL(HAL_BUSY, can_clock_common(&clock, 10000000, &time));
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(2, 7, 0, 10000000));
    TEST_ASSERT_EQUAL(ERR_OK, rx(2, 8, 1000000, 11000000));
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_common(&clock, 11500000, &time));
    TEST_ASSERT_EQUAL_UINT64(2500000, time);
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_decode_ms(&clock, 2400, 11500000, &time));
    TEST_ASSERT_EQUAL_UINT64(11400000, time);
    TEST_ASSERT_TRUE(can_clock_fresh(&clock, 12000000));
}

static void test_newer_receiver_boot_and_ms_rollover_are_translated_back_to_local_time(void)
{
    uint64_t time;
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(2, 30, 0, 500000));
    TEST_ASSERT_EQUAL(ERR_OK, rx(2, 31, 65530000, 1500000));
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_decode_ms(&clock, (uint16_t)66500, 1500000, &time));
    TEST_ASSERT_EQUAL_UINT64(1470000, time);
    TEST_ASSERT_EQUAL(ERR_OK, rx(2, 0, 66530000, 2500000)); /* five-bit TID wraps */
}

static void test_zero_gap_wrong_tid_and_duplicates_cannot_make_fake_phase_updates(void)
{
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(2, 0, 0, 100000));
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(2, 1, 0, 1100000));
    TEST_ASSERT_FALSE(clock.mapped);
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(2, 3, 200000, 2100000));
    TEST_ASSERT_FALSE(clock.mapped);
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, rx(2, 3, 1, 2200000));
    TEST_ASSERT_EQUAL_UINT64(2100000, clock.previousRx);
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, rx(2, 2, 1, 2300000));
    TEST_ASSERT_EQUAL(ERR_OK, rx(2, 4, 300000, 3100000));
    int64_t phase = clock.phase;
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(2, 5, 999999, 4200001));
    TEST_ASSERT_EQUAL(phase, clock.phase);
}

static void test_lower_master_and_expiry_need_new_pair_and_keep_holdover_mapping(void)
{
    uint64_t time;
    rx(8, 0, 0, 1000000);
    TEST_ASSERT_EQUAL(ERR_OK, rx(8, 1, 100000, 2000000));
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(9, 0, 0, 2500000));
    TEST_ASSERT_EQUAL(8, clock.master);
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(3, 10, 555, 2500001));
    TEST_ASSERT_EQUAL(3, clock.master);
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_common(&clock, 2600000, &time));
    TEST_ASSERT_EQUAL_UINT64(1700000, time);
    TEST_ASSERT_EQUAL(ERR_OK, rx(3, 11, 1700000, 3500001));
    TEST_ASSERT_FALSE(can_clock_fresh(&clock, 6500002));
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(9, 3, 0, 6500002));
    TEST_ASSERT_EQUAL(9, clock.master);
}

static void test_master_uses_only_actual_matching_successful_completion(void)
{
    uint8_t bytes[7];
    uint32_t ticket;
    uint32_t second;
    root(&clock);
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_prepare_tx(&clock, 1000000, 31, bytes, &ticket));
    uint8_t zero[7] = {0};
    TEST_ASSERT_EQUAL_MEMORY(zero, bytes, 7);
    TEST_ASSERT_EQUAL(HAL_BUSY, can_clock_prepare_tx(&clock, 1000001, 31, bytes, &second));
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID,
                      can_clock_complete_tx(&clock, ticket + 1, 1000400, 1000500, ERR_OK));
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_complete_tx(&clock, ticket, 1000400, 1000500, ERR_OK));
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_prepare_tx(&clock, 2000000, 0, bytes, &second));
    uint8_t expected[7];
    wire(1000400, expected);
    TEST_ASSERT_EQUAL_MEMORY(expected, bytes, 7);
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_reject_tx(&clock, second));
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_prepare_tx(&clock, 2000001, 0, bytes, &second));
    TEST_ASSERT_EQUAL_MEMORY(expected, bytes, 7);
    TEST_ASSERT_EQUAL(HAL_IO, can_clock_complete_tx(&clock, second, 0, 2000001, HAL_IO));
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_prepare_tx(&clock, 3000000, 1, bytes, &second));
    TEST_ASSERT_EQUAL_MEMORY(zero, bytes, 7);
}

static void
test_owner_loss_cancels_pending_without_changing_shared_epoch_and_ticket_does_not_wrap(void)
{
    uint8_t bytes[7];
    uint32_t ticket;
    uint32_t newTicket;
    rx(2, 0, 0, 10000000);
    rx(2, 1, 1000000, 11000000);
    int64_t phase = clock.phase;
    can_clock_publisher(&clock, 1);
    can_clock_prepare_tx(&clock, 11000000, 0, bytes, &ticket);
    can_clock_publisher(&clock, 0);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID,
                      can_clock_complete_tx(&clock, ticket, 11000100, 11000200, ERR_OK));
    TEST_ASSERT_EQUAL(phase, clock.phase);
    can_clock_publisher(&clock, 1);
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_prepare_tx(&clock, 11000300, 1, bytes, &newTicket));
    TEST_ASSERT_GREATER_THAN(ticket, newTicket);
    can_clock_reject_tx(&clock, newTicket);
    clock.serial = UINT32_MAX;
    TEST_ASSERT_EQUAL(HAL_BUSY, can_clock_prepare_tx(&clock, 11000400, 2, bytes, &newTicket));
}

static void test_ambiguous_half_range_and_stale_previous_transmission_fail_closed(void)
{
    uint64_t time;
    root(&clock);
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,
                      can_clock_decode_ms(&clock, (uint16_t)(50000 + 32768), 50000000, &time));
    uint8_t bytes[7];
    uint8_t zero[7] = {0};
    uint32_t ticket;
    can_clock_prepare_tx(&clock, 1000000, 0, bytes, &ticket);
    can_clock_complete_tx(&clock, ticket, 1000400, 1000500, ERR_OK);
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_prepare_tx(&clock, 2000401, 1, bytes, &ticket));
    TEST_ASSERT_EQUAL_MEMORY(zero, bytes, 7);
}

static void test_publisher_does_not_follow_higher_id_and_keeps_epoch_on_lower_master_loss(void)
{
    uint64_t time;
    root(&clock);
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(11, 0, 0, 1000000));
    TEST_ASSERT_FALSE(clock.masterValid);
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(11, 1, 1, 2000000));
    TEST_ASSERT_EQUAL_INT64(0, clock.phase);
    TEST_ASSERT_TRUE(can_clock_fresh(&clock, 2000000));
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(2, 0, 0, 3000000));
    TEST_ASSERT_FALSE(can_clock_fresh(&clock, 3000000));
    TEST_ASSERT_EQUAL(ERR_OK, rx(2, 1, 4000000, 4000000));
    TEST_ASSERT_EQUAL_INT64(1000000, clock.phase);
    TEST_ASSERT_TRUE(can_clock_fresh(&clock, 7000001)); /* lower master expired; retain its epoch */
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_common(&clock, 7000001, &time));
    TEST_ASSERT_EQUAL_UINT64(8000001, time);
    TEST_ASSERT_FALSE(can_clock_fresh(&clock, UINT64_MAX));
}

static void test_master_change_keeps_holdover_but_requires_new_pair_for_freshness(void)
{
    rx(8, 0, 0, 1000000);
    rx(8, 1, 2000000, 2000000);
    TEST_ASSERT_TRUE(can_clock_fresh(&clock, 2000000));
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(3, 10, 123, 2100000));
    TEST_ASSERT_TRUE(clock.mapped);
    TEST_ASSERT_FALSE(can_clock_fresh(&clock, 2100000));
    TEST_ASSERT_EQUAL(ERR_OK, rx(3, 11, 3100000, 3100000));
    TEST_ASSERT_TRUE(can_clock_fresh(&clock, 3100000));
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(9, 0, 0, 6100001));
    TEST_ASSERT_FALSE(can_clock_fresh(&clock, 6100001));
}

static void test_bad_inputs_do_not_mutate_clock_or_refresh_master_lease(void)
{
    uint8_t bytes[7];
    wire(2000000, bytes);
    rx(2, 0, 0, 1000000);
    rx(2, 1, 2000000, 2000000);
    CanClock before = clock;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_receive(&clock, 0, 2, bytes, 3000000, 3000000));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      can_clock_receive(&clock, 126, 2, bytes, 3000000, 3000000));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_receive(&clock, 10, 2, bytes, 3000000, 3000000));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_receive(&clock, 2, 32, bytes, 3000000, 3000000));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_receive(&clock, 2, 2, NULL, 3000000, 3000000));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_receive(&clock, 2, 2, bytes, 3000001, 3000000));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_receive(&clock, 2, 2, bytes, 3000000, 4000001));
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, rx(2, 2, 2000000, 1999999));
    TEST_ASSERT_EQUAL_MEMORY(&before, &clock, sizeof clock);
}

static void test_conversion_boundaries_never_wrap_and_round_only_first_local_millisecond(void)
{
    uint64_t out;
    clock.mapped = 1;
    clock.phase = 65530001;
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_decode_ms(&clock, 65530, 0, &out));
    TEST_ASSERT_EQUAL_UINT64(0, out);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_decode_ms(&clock, 65529, 0, &out));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_common(&clock, UINT64_MAX, &out));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_local(&clock, UINT64_MAX, &out));
    clock.phase = -65530001;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_common(&clock, 65530000, &out));
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_common(&clock, 65530001, &out));
    TEST_ASSERT_EQUAL_UINT64(0, out);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_local(&clock, UINT64_MAX, &out));
    clock.phase = INT64_MIN;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_common(&clock, INT64_MAX, &out));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_local(&clock, 0, &out));
    clock.phase = 0;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, can_clock_decode_ms(&clock, 65535, 0, &out));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_decode_ms(&clock, 0, 0, NULL));
}

static void test_completion_time_validation_and_wire_limit_are_not_silent_truncation(void)
{
    uint8_t bytes[7];
    uint32_t ticket;
    root(&clock);
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_prepare_tx(&clock, 1000000, 0, bytes, &ticket));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      can_clock_complete_tx(&clock, ticket, 999999, 1001000, ERR_OK));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      can_clock_complete_tx(&clock, ticket, 1001001, 1001000, ERR_OK));
    TEST_ASSERT_EQUAL_UINT32(ticket, clock.pending);
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_complete_tx(&clock, ticket, 1000100, 1001000, ERR_OK));
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID,
                      can_clock_complete_tx(&clock, ticket, 1000200, 1001000, ERR_OK));
    uint64_t now = CAN_CLOCK_WIRE_MAX + 1;
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_prepare_tx(&clock, now, 1, bytes, &ticket));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_complete_tx(&clock, ticket, now, now, ERR_OK));
    TEST_ASSERT_FALSE(clock.previousTxValid);
    TEST_ASSERT_EQUAL_UINT32(0, clock.pending);
    can_clock_init(&clock, 0);
    can_clock_establish_epoch(&clock, 0, 0);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_publisher(&clock, 1));
    clock.publisher = 1;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_prepare_tx(&clock, 1000000, 0, bytes, &ticket));
}

/* Two independent core instances. The sender's enqueue time, actual TX and
 * receiver's local RX are deliberately different. This models propagation,
 * not the HAL, SDK interrupts, bus arbitration or the authority policy. */
static void test_two_clock_transcript_uses_actual_tx_across_many_ms_and_tid_rollovers(void)
{
    CanClock master;
    can_clock_init(&master, 2);
    root(&master);
    const uint64_t bootDelta = UINT64_C(90000000);
    const uint64_t enqueueDelay = 400;
    const uint64_t propagation = 37;

    for (unsigned sequence = 0; sequence < 400; sequence++)
    {
        uint64_t enqueue = UINT64_C(1000000) + (uint64_t)sequence * 900000;
        uint64_t tx = enqueue + enqueueDelay;
        uint64_t at = tx + bootDelta + propagation;
        uint8_t bytes[7];
        uint32_t ticket;
        TEST_ASSERT_EQUAL(ERR_OK,
                          can_clock_prepare_tx(&master, enqueue, sequence & 31, bytes, &ticket));
        TEST_ASSERT_EQUAL(ERR_OK, can_clock_complete_tx(&master, ticket, tx, tx + 100, ERR_OK));
        ErrorCode err = can_clock_receive(&clock, 2, sequence & 31, bytes, at, at + 200);
        UNITY_INT selectedExpected;
        if (sequence)
        {
            selectedExpected = ERR_OK;
        }
        else
        {
            selectedExpected = HAL_BUSY;
        }
        TEST_ASSERT_EQUAL(selectedExpected, err);
        if (sequence)
        {
            uint64_t common;
            uint64_t origin;
            TEST_ASSERT_EQUAL(ERR_OK, can_clock_common(&clock, at, &common));
            TEST_ASSERT_EQUAL_UINT64(tx, common);
            /* Value was sampled 100ms before TX. TX completion was NOT enqueue. */
            uint64_t sampled = tx - 100000;
            TEST_ASSERT_EQUAL(ERR_OK,
                              can_clock_decode_ms(&clock, (uint16_t)(sampled / 1000), at, &origin));
            TEST_ASSERT_EQUAL_UINT64((sampled / 1000) * 1000 + bootDelta + propagation, origin);
            TEST_ASSERT_TRUE(can_clock_fresh(&clock, at));
        }
    }
}

static void test_epoch_creation_is_explicit_and_never_resets_a_live_network(void)
{
    TEST_ASSERT_EQUAL(HAL_BUSY, can_clock_publisher(&clock, 1));
    TEST_ASSERT_FALSE(clock.mapped);
    TEST_ASSERT_FALSE(clock.publisher);
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_establish_epoch(&clock, 10000000, 1000000));
    TEST_ASSERT_EQUAL_INT64(-9000000, clock.phase);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, can_clock_establish_epoch(&clock, 0, 0));
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_publisher(&clock, 1));
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_publisher(&clock, 0));
    TEST_ASSERT_EQUAL_INT64(-9000000, clock.phase);
    can_clock_init(&clock, 10);
    rx(2, 0, 0, 1000000);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, can_clock_establish_epoch(&clock, 0, 0));
    TEST_ASSERT_EQUAL(HAL_BUSY, can_clock_publisher(&clock, 1));
    TEST_ASSERT_EQUAL(ERR_OK, rx(2, 1, 100000, 2000000));
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_publisher(&clock, 1));
}

static void test_rebooted_master_cannot_replace_retained_epoch_by_an_older_boot_clock(void)
{
    rx(2, 0, 0, 1000000);
    TEST_ASSERT_EQUAL(ERR_OK, rx(2, 1, 10000000, 2000000));
    CanClock before = clock;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, rx(2, 2, 1000000, 3000000));
    TEST_ASSERT_EQUAL_MEMORY(&before, &clock, sizeof clock);
    uint64_t common;
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_common(&clock, 3000000, &common));
    TEST_ASSERT_EQUAL_UINT64(12000000, common);
    /* Small corrections remain valid within the bounded witness uncertainty. */
    TEST_ASSERT_EQUAL(ERR_OK, rx(2, 2, 10900000, 3000000));
    TEST_ASSERT_EQUAL_INT64(8900000, clock.phase);
}

static void test_witness_reconciliation_advances_only_and_retires_old_tx_correlation(void)
{
    root(&clock);
    uint8_t bytes[7];
    uint32_t ticket;
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_prepare_tx(&clock, 1000000, 0, bytes, &ticket));
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_advance_epoch(&clock, 1000000, 91000000));
    TEST_ASSERT_EQUAL_INT64(90000000, clock.phase);
    TEST_ASSERT_TRUE(clock.publisher);
    TEST_ASSERT_EQUAL_UINT32(0, clock.pending);
    TEST_ASSERT_FALSE(clock.previousTxValid);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID,
                      can_clock_complete_tx(&clock, ticket, 1000100, 1000200, ERR_OK));
    CanClock before = clock;
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, can_clock_advance_epoch(&clock, 1000001, 91000000));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_clock_advance_epoch(&clock, UINT64_MAX, 0));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      can_clock_advance_epoch(&clock, 1, CAN_CLOCK_WIRE_MAX + 1));
    TEST_ASSERT_EQUAL_MEMORY(&before, &clock, sizeof clock);
    uint32_t next;
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_prepare_tx(&clock, 1000300, 1, bytes, &next));
    TEST_ASSERT_GREATER_THAN(ticket, next);
}

static void test_backward_epoch_comparison_cannot_overflow_signed_arithmetic(void)
{
    clock.mapped = 1;
    clock.phase = INT64_MAX; /* public arithmetic boundary fixture */
    TEST_ASSERT_EQUAL(HAL_BUSY, rx(2, 0, 0, INT64_MAX - 1000001));
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, rx(2, 1, 1, INT64_MAX - 1));
    TEST_ASSERT_EQUAL_INT64(INT64_MAX, clock.phase);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_previous_tx_is_correlated_to_previous_rx_not_current_packet);
    RUN_TEST(test_newer_receiver_boot_and_ms_rollover_are_translated_back_to_local_time);
    RUN_TEST(test_zero_gap_wrong_tid_and_duplicates_cannot_make_fake_phase_updates);
    RUN_TEST(test_lower_master_and_expiry_need_new_pair_and_keep_holdover_mapping);
    RUN_TEST(test_master_uses_only_actual_matching_successful_completion);
    RUN_TEST(
        test_owner_loss_cancels_pending_without_changing_shared_epoch_and_ticket_does_not_wrap);
    RUN_TEST(test_ambiguous_half_range_and_stale_previous_transmission_fail_closed);
    RUN_TEST(test_publisher_does_not_follow_higher_id_and_keeps_epoch_on_lower_master_loss);
    RUN_TEST(test_master_change_keeps_holdover_but_requires_new_pair_for_freshness);
    RUN_TEST(test_bad_inputs_do_not_mutate_clock_or_refresh_master_lease);
    RUN_TEST(test_conversion_boundaries_never_wrap_and_round_only_first_local_millisecond);
    RUN_TEST(test_completion_time_validation_and_wire_limit_are_not_silent_truncation);
    RUN_TEST(test_two_clock_transcript_uses_actual_tx_across_many_ms_and_tid_rollovers);
    RUN_TEST(test_epoch_creation_is_explicit_and_never_resets_a_live_network);
    RUN_TEST(test_rebooted_master_cannot_replace_retained_epoch_by_an_older_boot_clock);
    RUN_TEST(test_witness_reconciliation_advances_only_and_retires_old_tx_correlation);
    RUN_TEST(test_backward_epoch_comparison_cannot_overflow_signed_arithmetic);
    return UNITY_END();
}
