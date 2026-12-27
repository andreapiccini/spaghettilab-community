#include "unity.h"
#include "../../platform/esp32s3/hal_can_esp32s3.c"

void setUp(void)
{
    memset(&fake_node, 0, sizeof fake_node);
    fakeNow = 1000000;
    fakeHeapError = fakeNewError = fakeAborts = 0;
    fakeNotify = fakeRecover = fakeTransmits = fakeSendError = fakeQueueFull = fakeReceived = 0;
    slots = calloc(CAN_SLOTS, sizeof *slots);
    TEST_ASSERT_NOT_NULL(slots);
    active = -1;
    ready = starting = init_finished = 1;
    init_result = ERR_OK;
    serial = 0;
    recovering = recovered = 0;
    receiver = NULL;
    worker = (void *)1;
    TEST_ASSERT_EQUAL(ERR_OK, createDriver());
}

void tearDown(void)
{
    free(slots);
    slots = NULL;
}

static void complete(int success)
{
    TEST_ASSERT_NOT_NULL(fake_node.current);
    twai_tx_done_event_data_t event = {success, fake_node.current};
    fake_node.callbacks.on_tx_done(node, &event, NULL);
    fake_node.current = NULL; /* SDK finishes this ISR before worker can run */
}

static void change(twai_error_state_t next)
{
    twai_state_change_event_data_t event = {fake_node.state, next};
    fake_node.state = next;
    fake_node.callbacks.on_state_change(node, &event, NULL);
    if (event.old_sta == TWAI_ERROR_BUS_OFF && next == TWAI_ERROR_ACTIVE)
    {
        fake_node.current = NULL;
    }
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

static void test_admission_copies_payload_and_only_actual_completion_has_time(void)
{
    uint8_t bytes[8] = {
        1,
        2,
        3,
        4,
        5,
        6,
        7,
        8,
    };
    uint64_t at;
    ErrorCode code;
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(0x1234, bytes, 8, 2000000, 42));
    memset(bytes, 0, 8);
    TEST_ASSERT_EQUAL(0, fakeTransmits);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_can_tx_result(42, &at, &code));
    canPump();
    TEST_ASSERT_EQUAL(1, fakeTransmits);
    TEST_ASSERT_EQUAL(1, fake_node.current->buffer[0]);
    fakeNow += 400;
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_can_tx_result(42, &at, &code));
    complete(1);
    result(42, ERR_OK, fakeNow);
}

static void test_exact_sixteen_owned_slots_and_backpressure_until_result_consumed(void)
{
    for (unsigned i = 1; i <= 16; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(i, NULL, 0, 2000000, i));
    }
    TEST_ASSERT_EQUAL(HAL_QUEUE_FULL, hal_can_send(17, NULL, 0));
    canPump();
    complete(1);
    TEST_ASSERT_EQUAL(HAL_QUEUE_FULL, hal_can_send_until(17, NULL, 0, 2000000, 17));
    result(1, ERR_OK, fakeNow);
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(17, NULL, 0, 2000000, 17));

    for (unsigned i = 2; i <= 16; i++)
    {
        canPump();
        TEST_ASSERT_EQUAL(i, fake_node.current->header.id);
        complete(1);
        result(i, ERR_OK, fakeNow);
    }
    canPump();
    TEST_ASSERT_EQUAL(17, fake_node.current->header.id);
    complete(1);
    result(17, ERR_OK, fakeNow);
}

static void test_expired_queued_frame_is_never_submitted_and_active_late_tx_is_reported(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(1, NULL, 0, fakeNow + 100, 1));
    fakeNow += 100;
    canPump();
    TEST_ASSERT_EQUAL(0, fakeTransmits);
    result(1, IO_TIMEOUT, 0);
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(2, NULL, 0, fakeNow + 100, 2));
    canPump();
    fakeNow += 101;
    complete(1);
    result(2, IO_TIMEOUT, 0);
}

static void test_busoff_fences_active_descriptor_and_never_queues_anything_in_sdk(void)
{
    uint64_t at;
    ErrorCode code;
    hal_can_send_until(1, NULL, 0, 2000000, 1);
    hal_can_send_until(2, NULL, 0, 1000100, 2);
    hal_can_send_until(3, NULL, 0, 2000000, 3);
    canPump();
    const twai_frame_t *held = fake_node.current;
    change(TWAI_ERROR_BUS_OFF);
    fakeNow += 200;
    canPump();
    TEST_ASSERT_EQUAL(1, fakeRecover);
    TEST_ASSERT_EQUAL_PTR(held, fake_node.current);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_can_tx_result(1, &at, &code));
    result(2, IO_TIMEOUT, 0);
    TEST_ASSERT_EQUAL(HAL_IO, hal_can_send(4, NULL, 0));
    canPump();
    TEST_ASSERT_EQUAL(1, fakeRecover);
    change(TWAI_ERROR_ACTIVE);
    canPump();
    result(1, HAL_IO, 0);
    TEST_ASSERT_EQUAL(3, fake_node.current->header.id);
    complete(1);
    result(3, ERR_OK, fakeNow);
}

static void test_wrong_completion_and_failed_driver_admission_do_not_forge_success(void)
{
    uint64_t at;
    ErrorCode code;
    twai_frame_t wrong = {0};
    hal_can_send_until(1, NULL, 0, 2000000, 1);
    canPump();
    twai_tx_done_event_data_t event = {true, &wrong};
    tx_done(node, &event, NULL);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_can_tx_result(1, &at, &code));
    complete(0);
    result(1, HAL_IO, 0);
    fakeSendError = 1;
    hal_can_send_until(2, NULL, 0, 2000000, 2);
    canPump();
    result(2, HAL_IO, 0);
    TEST_ASSERT_NULL(fake_node.current);
}

static void test_rx_timestamp_is_sampled_in_callback_and_standard_or_rtr_frames_are_ignored(void)
{
    uint8_t data[8] = {
        8,
        7,
        6,
        5,
    };
    fakeRx = (twai_frame_t){
        .header = {.id = 0x456, .dlc = 4, .ide = 1}, .buffer = data, .buffer_len = 4};
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_set_receiver((HalQueue *)1));
    fakeNow += 1234;
    TEST_ASSERT_TRUE(rx_done(node, NULL, NULL));
    TEST_ASSERT_EQUAL(1, fakeReceived);
    TEST_ASSERT_EQUAL_UINT64(fakeNow, fakeDelivered.timestamp_us);
    TEST_ASSERT_EQUAL_UINT32(0x456, fakeDelivered.id);
    TEST_ASSERT_EQUAL_MEMORY(data, fakeDelivered.data, 4);
    TEST_ASSERT_EQUAL(4, fakeDelivered.len);
    fakeRx.header.ide = 0;
    TEST_ASSERT_FALSE(rx_done(node, NULL, NULL));
    fakeRx.header.ide = 1;
    fakeRx.header.rtr = 1;
    TEST_ASSERT_FALSE(rx_done(node, NULL, NULL));
    TEST_ASSERT_EQUAL(1, fakeReceived);
    fakeRx.header.rtr = 0;
    fakeQueueFull = 1;
    TEST_ASSERT_FALSE(rx_done(node, NULL, NULL));
}

static void test_duplicate_tokens_validation_and_nonwrapping_order_fail_closed(void)
{
    uint64_t at;
    ErrorCode code;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_can_send(0x20000000, NULL, 0));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_can_send(1, NULL, 1));
    TEST_ASSERT_EQUAL(IO_TIMEOUT, hal_can_send_until(1, NULL, 0, fakeNow, 1));
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(1, NULL, 0, 2000000, 1));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_can_send_until(1, NULL, 0, 2000000, 1));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_can_tx_result(0, &at, &code));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_can_tx_result(1, NULL, &code));
    serial = UINT64_MAX;
    TEST_ASSERT_EQUAL(HAL_QUEUE_FULL, hal_can_send(2, NULL, 0));
}

static void test_completion_from_busoff_recovery_cannot_be_reported_as_success(void)
{
    hal_can_send_until(1, NULL, 0, 2000000, 1);
    canPump();
    const twai_frame_t *held = fake_node.current;
    change(TWAI_ERROR_BUS_OFF);
    canPump();
    change(TWAI_ERROR_ACTIVE);
    /* Simulate SDK TX event in the same recovery ISR after state callback. */
    twai_tx_done_event_data_t event = {true, held};
    tx_done(node, &event, NULL);
    result(1, HAL_IO, 0);
    canPump();
    TEST_ASSERT_EQUAL(-1, active);
    TEST_ASSERT_EQUAL(1, fakeTransmits);
}

static void test_internal_pool_and_sdk_allocation_failures_are_latched_without_live_storage(void)
{
    free(slots);
    slots = NULL;
    node = NULL;
    ready = 0;
    fakeHeapError = 1;
    canWorker(NULL);
    TEST_ASSERT_NULL(slots);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, init_result);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, hal_can_send(1, NULL, 0));
    CanState health;
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_state(&health));
    TEST_ASSERT_EQUAL(CAN_BUS_OFF, health);
    fakeHeapError = 0;
    fakeNewError = 1;
    init_finished = ready = 0;
    canWorker(NULL);
    TEST_ASSERT_NULL(slots);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, init_result);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, hal_can_send(1, NULL, 0));
}

static void test_legacy_capacity_is_sixteen_waiting_plus_one_hardware_inflight(void)
{
    for (unsigned i = 1; i <= 16; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_can_send(i, NULL, 0));
    }
    TEST_ASSERT_EQUAL(HAL_QUEUE_FULL, hal_can_send(17, NULL, 0));
    canPump();
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send(17, NULL, 0));
    TEST_ASSERT_EQUAL(HAL_QUEUE_FULL, hal_can_send(18, NULL, 0));

    for (unsigned i = 1; i <= 17; i++)
    {
        TEST_ASSERT_EQUAL_UINT32(i, fake_node.current->header.id);
        complete(1);
        canPump();
    }
    TEST_ASSERT_EQUAL(17, fakeTransmits);
    TEST_ASSERT_NULL(fake_node.current);
}

static void test_expired_active_request_is_aborted_once_but_owned_until_irq(void)
{
    uint64_t at;
    ErrorCode code;
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(1, NULL, 0, fakeNow + 100, 1));
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(2, NULL, 0, fakeNow + 1000, 2));
    canPump();
    const twai_frame_t *held = fake_node.current;
    int owned = active;
    fakeNow += 99;
    canPump();
    TEST_ASSERT_EQUAL(0, fakeAborts);
    fakeNow++;
    canPump();
    TEST_ASSERT_EQUAL(1, fakeAborts);
    TEST_ASSERT_EQUAL_PTR(held, fake_node.current);
    TEST_ASSERT_EQUAL(owned, active);
    TEST_ASSERT_EQUAL(SLOT_ACTIVE, slots[owned].state);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_can_tx_result(1, &at, &code));
    canPump();
    canPump();
    TEST_ASSERT_EQUAL(1, fakeAborts);
    TEST_ASSERT_EQUAL(1, fakeTransmits);
    complete(1); /* Aborting sets TCS: SDK can report success. It must stay timeout. */
    result(1, IO_TIMEOUT, 0);
    canPump();
    TEST_ASSERT_EQUAL(2, fake_node.current->header.id);
    complete(1);
    result(2, ERR_OK, fakeNow);
}

static void test_abort_poison_survives_busoff_and_standard_recovery(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(1, NULL, 0, fakeNow + 100, 1));
    canPump();
    fakeNow += 100;
    canPump();
    TEST_ASSERT_EQUAL(1, fakeAborts);
    change(TWAI_ERROR_BUS_OFF);
    canPump();
    TEST_ASSERT_EQUAL(1, fakeRecover);
    TEST_ASSERT_EQUAL(1, fakeAborts);
    change(TWAI_ERROR_ACTIVE);
    canPump();
    result(1, IO_TIMEOUT, 0);
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(2, NULL, 0, fakeNow + 100, 2));
    canPump();
    complete(1);
    result(2, ERR_OK, fakeNow); /* Reused slot cannot inherit cancellation. */
}

static void test_busoff_expiry_does_not_issue_register_abort_or_bypass_recovery(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(1, NULL, 0, fakeNow + 100, 1));
    canPump();
    change(TWAI_ERROR_BUS_OFF);
    fakeNow += 100;
    canPump();
    TEST_ASSERT_EQUAL(0, fakeAborts);
    TEST_ASSERT_EQUAL(1, fakeRecover);
    change(TWAI_ERROR_ACTIVE);
    canPump();
    result(1, HAL_IO, 0);
    TEST_ASSERT_EQUAL(0, fakeAborts);
    TEST_ASSERT_NULL(fake_node.current);
}

static void test_untracked_active_expiry_also_keeps_descriptor_until_abort_completion(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_can_send_until(1, NULL, 0, fakeNow + 1, 0));
    canPump();
    int owned = active;
    fakeNow++;
    canPump();
    TEST_ASSERT_EQUAL(1, fakeAborts);
    TEST_ASSERT_EQUAL(SLOT_ACTIVE, slots[owned].state);
    complete(0);
    TEST_ASSERT_EQUAL(SLOT_FREE, slots[owned].state);
    TEST_ASSERT_EQUAL(-1, active);
    canPump();
    TEST_ASSERT_EQUAL(1, fakeTransmits);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_admission_copies_payload_and_only_actual_completion_has_time);
    RUN_TEST(test_exact_sixteen_owned_slots_and_backpressure_until_result_consumed);
    RUN_TEST(test_expired_queued_frame_is_never_submitted_and_active_late_tx_is_reported);
    RUN_TEST(test_busoff_fences_active_descriptor_and_never_queues_anything_in_sdk);
    RUN_TEST(test_wrong_completion_and_failed_driver_admission_do_not_forge_success);
    RUN_TEST(test_rx_timestamp_is_sampled_in_callback_and_standard_or_rtr_frames_are_ignored);
    RUN_TEST(test_duplicate_tokens_validation_and_nonwrapping_order_fail_closed);
    RUN_TEST(test_completion_from_busoff_recovery_cannot_be_reported_as_success);
    RUN_TEST(test_internal_pool_and_sdk_allocation_failures_are_latched_without_live_storage);
    RUN_TEST(test_legacy_capacity_is_sixteen_waiting_plus_one_hardware_inflight);
    RUN_TEST(test_expired_active_request_is_aborted_once_but_owned_until_irq);
    RUN_TEST(test_abort_poison_survives_busoff_and_standard_recovery);
    RUN_TEST(test_busoff_expiry_does_not_issue_register_abort_or_bypass_recovery);
    RUN_TEST(test_untracked_active_expiry_also_keeps_descriptor_until_abort_completion);
    return UNITY_END();
}
