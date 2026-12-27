/**
 * @file test_platform_sim.c
 * @brief Tests of the simulated platform. Backlog: HAL-02 (one test per
 *        acceptance row, plus a few extra checks).
 */
#include <string.h>

#include "unity.h"
#include "test_support.h"

#include "error_codes.h"
#include "hal_bus.h"
#include "hal_platform_services.h"
#include "hal_rows.h"
#include "hal_pwm_capture.h"
#include "hal_storage.h"
#include "hal_system.h"
#include "sim_control.h"

void setUp(void)
{
    test_reset_all();
}

void tearDown(void)
{
}

/* HAL-02: sim_reset, then simAdvanceUs(1500) -> hal_time_us() = 1500. */
static void test_time_advances(void)
{
    simAdvanceUs(1500);
    TEST_ASSERT_EQUAL_UINT64(1500, hal_time_us());
}

/* HAL-02: fake I2C device answers register 0 with 0x12. */
static void test_i2c_device_read(void)
{
    static uint8_t regs[4] = {
        0x12,
        0,
        0,
        0,
    };
    HalQueue *q;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_queue_create(4, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, simAddI2cDevice(BUS_I2C_USER, 0x48, regs, sizeof regs));
    uint8_t tx[1] = {0x00};
    uint8_t rx[1] = {0};
    TEST_ASSERT_EQUAL_UINT16(
        ERR_OK, hal_bus_transfer(BUS_I2C_USER, 0x48, tx, 1, rx, 1, (Completion){q, 7}));
    HalCompletion c;
    TEST_ASSERT_EQUAL_UINT16(HAL_TIMEOUT, hal_queue_receive(q, &c, 0));
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL_UINT16(7, c.operation_id);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, c.status);
    TEST_ASSERT_EQUAL_HEX8(0x12, rx[0]);
}

/* HAL-02: no device at 0x49 -> HAL_NO_ACK. */
static void test_i2c_no_ack(void)
{
    HalQueue *q;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_queue_create(4, sizeof(HalCompletion), &q));
    uint8_t rx[1];
    TEST_ASSERT_EQUAL_UINT16(
        ERR_OK, hal_bus_transfer(BUS_I2C_USER, 0x49, NULL, 0, rx, 1, (Completion){q, 1}));
    simAdvanceUs(100);
    HalCompletion c;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL_UINT16(HAL_NO_ACK, c.status);
}

/* HAL-02: key-value survives sim_restart. */
static void test_scheduled_kv_failure_is_one_shot_preserves_data_and_resets(void)
{
    uint8_t value = 1;
    uint8_t actual = 0;
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(0x11, &value, 1));
    TEST_ASSERT_EQUAL(ERR_OK, simStorageFailKvAfter(2));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_kv_set(0x11, NULL, 1));
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_kv_set(0x70, &value, 1));
    value = 2;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(0x11, &value, 1));
    value = 3;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(0x11, &value, 1));
    value = 4;
    TEST_ASSERT_EQUAL(HAL_IO, hal_kv_set(0x11, &value, 1));
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(0x11, &actual, 1, &size));
    TEST_ASSERT_EQUAL(1, size);
    TEST_ASSERT_EQUAL(3, actual);
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(0x11, &value, 1));
    TEST_ASSERT_EQUAL(ERR_OK, simStorageFailKvAfter(0));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, simStorageFailKvAfter(UINT32_MAX));
    value = 5;
    TEST_ASSERT_EQUAL(HAL_IO, hal_kv_set(0x11, &value, 1));
    TEST_ASSERT_EQUAL(ERR_OK, simStorageFailKvAfter(0));
    simRestart();
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(0x11, &value, 1));
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(0x11, &actual, 1, &size));
    TEST_ASSERT_EQUAL(5, actual);
}

static void test_kv_survives_restart(void)
{
    const uint8_t value[2] = {
        0x2C,
        0x01,
    };
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_kv_set(0x11, value, 2));
    simRestart();
    uint8_t out[8];
    uint16_t len = 0;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_kv_get(0x11, out, sizeof out, &len));
    TEST_ASSERT_EQUAL_UINT16(2, len);
    TEST_ASSERT_EQUAL_MEMORY(value, out, 2);
    simReset();
    TEST_ASSERT_EQUAL_UINT16(HAL_UNKNOWN_ID, hal_kv_get(0x11, out, sizeof out, &len));
}

/* TOP-02: topology tests distinguish board identity from volatile boot state. */
static void test_board_identity_survives_restart_and_rejects_zero(void)
{
    uint64_t original;
    uint64_t id;
    TEST_ASSERT_EQUAL(ERR_OK, hal_unique_id(&original));
    const uint64_t boardB = UINT64_C(0xfedcba9876543210);
    TEST_ASSERT_EQUAL(ERR_OK, simSetUniqueId(boardB));
    TEST_ASSERT_EQUAL(ERR_OK, hal_unique_id(&id));
    TEST_ASSERT_EQUAL_UINT64(boardB, id);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, simSetUniqueId(0));
    TEST_ASSERT_EQUAL(ERR_OK, hal_unique_id(&id));
    TEST_ASSERT_EQUAL_UINT64(boardB, id);
    simRestart();
    TEST_ASSERT_EQUAL(ERR_OK, hal_unique_id(&id));
    TEST_ASSERT_EQUAL_UINT64(boardB, id);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_unique_id(NULL));
    simReset();
    TEST_ASSERT_EQUAL(ERR_OK, hal_unique_id(&id));
    TEST_ASSERT_EQUAL_UINT64(original, id);
}

/* HAL-02: timer 1000 us, advance 10000 us -> 10 ticks. */
static void test_timer_ticks(void)
{
    HalQueue *q;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_queue_create(16, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_timer_start(1000, q));
    simAdvanceUs(10000);
    HalCompletion c;
    int ticks = 0;

    while (hal_queue_receive(q, &c, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL_HEX16(HAL_OPERATION_TIMER, c.operation_id);
        ticks++;
    }
    TEST_ASSERT_EQUAL_INT(10, ticks);
}

/* Extra: gates change, storage map/write/erase, interrupt ring. */
static void test_gates_storage_irq(void)
{
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_row_set_gates(3, GATES_VCC, (Completion){NULL, 0}));
    simAdvanceUs(200);
    TEST_ASSERT_EQUAL_INT(GATES_VCC, simGetGates(3));

    const uint8_t *map;
    uint32_t size;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_storage_map(PARTITION_PKG_0, &map, &size));
    TEST_ASSERT_EQUAL_UINT32(128u * 1024u, size);
    TEST_ASSERT_EQUAL_HEX8(0xFF, map[0]);
    const uint8_t data[2] = {
        0xAB,
        0xCD,
    };
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_storage_write(PARTITION_PKG_0, 0, data, 2));
    TEST_ASSERT_EQUAL_HEX8(0xAB, map[0]);
    TEST_ASSERT_EQUAL_UINT16(HAL_INVALID_PARAM, hal_storage_erase(PARTITION_PKG_0, 1, 4096));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_storage_erase(PARTITION_PKG_0, 0, 4096));
    TEST_ASSERT_EQUAL_HEX8(0xFF, map[0]);

    HalQueue *q;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_queue_create(4, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_irq_set_notify(q));
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_interrupt_register((PinRef){0, 5}, EDGE_RISING, 0x0015));
    simAdvanceUs(42);
    simTriggerEdge(5, 1);
    IrqEvent ev;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_irq_take(&ev));
    TEST_ASSERT_EQUAL_HEX16(0x0015, ev.network);
    TEST_ASSERT_EQUAL_UINT32(1, ev.value);
    TEST_ASSERT_EQUAL_UINT64(242, ev.timestamp_us);
    TEST_ASSERT_EQUAL_UINT16(HAL_EMPTY, hal_irq_take(&ev));
    simTriggerEdge(5, 0); /* falling edge: not registered */
    TEST_ASSERT_EQUAL_UINT16(HAL_EMPTY, hal_irq_take(&ev));
}

/* Backlog: HAL-12. 100 edges nobody reads -> 64 kept, 36 lost. */
static void test_irq_ring_overflow(void)
{
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_interrupt_register((PinRef){0, 2}, EDGE_BOTH, 0x0012));

    for (int i = 0; i < 100; i++)
    {
        simTriggerEdge(2, (uint8_t)((i + 1) & 1));
    }
    uint32_t lost = 0;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, hal_irq_lost(&lost));
    TEST_ASSERT_EQUAL_UINT32(36, lost);
    IrqEvent ev;
    int kept = 0;

    while (hal_irq_take(&ev) == ERR_OK)
    {
        TEST_ASSERT_EQUAL_HEX16(0x0012, ev.network);
        kept++;
    }
    TEST_ASSERT_EQUAL_INT(64, kept);
}

static int rounds;

static void countRound(void)
{
    rounds++;
}

/* Extra: contexts run one round per sim_step. */
static void test_context_step(void)
{
    rounds = 0;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK,
                             hal_context_create(countRound, CONTEXT_SYSTEM, GROUP_SYSTEM, 2, 8192));
    simStep(CONTEXT_SYSTEM);
    simStep(CONTEXT_SYSTEM);
    simStep(CONTEXT_SAFETY); /* not created: nothing happens */
    TEST_ASSERT_EQUAL_INT(2, rounds);
}

/* ROW-01: every intermediate physical latch must avoid P-low/N-high. */
static void test_gate_break_before_make_and_completion(void)
{
    HalQueue *q;
    hal_queue_create(8, sizeof(HalCompletion), &q);

    for (unsigned row = 0; row < 16; ++row)
    {
        for (unsigned transition = 0; transition < 9; ++transition)
        {
            unsigned mode = transition % 3;
            TEST_ASSERT_EQUAL(
                ERR_OK, hal_row_set_gates(row, (GateState)(transition / 3), (Completion){q, 41}));
            simAdvanceUs(200);
            HalCompletion seeded;
            TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &seeded, 0));
            TEST_ASSERT_EQUAL(ERR_OK, hal_row_set_gates(row, (GateState)mode, (Completion){q, 42}));
            HalCompletion c;
            TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive(q, &c, 0));
            simAdvanceUs(100);
            TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(row));
            TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive(q, &c, 0));
            simAdvanceUs(100);
            TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
            TEST_ASSERT_EQUAL(42, c.operation_id);
            TEST_ASSERT_EQUAL(mode, simGetGates(row));
        }
    }
    SimGateWrite trace[1024];
    unsigned count = simGateWrites(trace, 1024);
    TEST_ASSERT_EQUAL(576, count);

    for (unsigned i = 0; i < count; ++i)
    {
        uint16_t v = trace[i].latch;
        TEST_ASSERT_EQUAL_HEX16(0, (~v & (v >> 1) & 0x5555));
    }
    GateState out = GATES_HIZ;
    TEST_ASSERT_EQUAL(ERR_OK, hal_row_read_gates(15, &out, (Completion){q, 43}));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_row_read_gates(15, &out, (Completion){q, 44}));
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL(GATES_GND, out);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, hal_row_set_gates(0, (GateState)3, (Completion){0}));
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_row_set_gates(16, GATES_VCC, (Completion){0}));
}

/* ROW-03: decode actual signal history, not the encoder's output array. */
static void test_matrix_serial_edges_and_v1_restrictions(void)
{
    HalQueue *q;
    hal_queue_create(4, sizeof(HalCompletion), &q);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, hal_matrix_connect(3, 6, 1, (Completion){q, 44}));
    TEST_ASSERT_EQUAL(ERR_OK, hal_matrix_connect(3, 7, 1, (Completion){q, 44}));
    simAdvanceUs(1000);
    TEST_ASSERT_EQUAL(0, simGetMatrix(3, 7));
    HalCompletion c;
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive(q, &c, 0));
    simAdvanceUs(1600);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(44, c.operation_id);
    TEST_ASSERT_EQUAL(1, simGetMatrix(3, 7));
    SimMatrixWrite writes[32];
    unsigned count = simMatrixWrites(writes, 32);
    TEST_ASSERT_EQUAL(26, count);
    TEST_ASSERT_EQUAL(1, writes[0].level);
    TEST_ASSERT_TRUE(writes[1].timestamp_us > writes[0].timestamp_us);
    unsigned address = 0;
    unsigned clocks = 0;
    unsigned strobes = 0;
    uint8_t previous = 0;

    for (unsigned i = 2; i < count; ++i)
    {
        uint8_t level = writes[i].level;
        TEST_ASSERT_EQUAL(0, level & 1);
        if (!(previous & 4) && (level & 4))
        {
            address = (address << 1) | ((level >> 1) & 1);
            clocks++;
        }
        if (!(previous & 8) && (level & 8))
        {
            strobes++;
            TEST_ASSERT_EQUAL(7, clocks);
            TEST_ASSERT_TRUE(level & 2);
        }
        previous = level;
    }
    TEST_ASSERT_EQUAL(0x73, address);
    TEST_ASSERT_EQUAL(7, clocks);
    TEST_ASSERT_EQUAL(1, strobes);
    TEST_ASSERT_EQUAL(ERR_OK, hal_matrix_connect(3, 7, 0, (Completion){q, 45}));
    simAdvanceUs(2400);
    TEST_ASSERT_EQUAL(0, simGetMatrix(3, 7));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));

    for (unsigned row = 0; row < 16; ++row)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_matrix_connect(row, 7, 1, (Completion){q, 46}));
        simAdvanceUs(2400);
        TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
        SimMatrixWrite history[512];
        unsigned n = simMatrixWrites(history, 512);
        unsigned decoded = 0;
        unsigned edges = 0;
        uint8_t prior = 0;

        for (unsigned j = n - 24; j < n; ++j)
        {
            uint8_t level = history[j].level;
            if (!(prior & 4) && (level & 4))
            {
                decoded = (decoded << 1) | ((level >> 1) & 1);
                edges++;
            }
            prior = level;
        }
        TEST_ASSERT_EQUAL(7, edges);
        TEST_ASSERT_EQUAL(0x70 | row, decoded);
        TEST_ASSERT_EQUAL(1, simGetMatrix(row, 7));
    }
}

static void test_row_completion_backpressure_does_not_repeat_writes(void)
{
    HalQueue *q;
    hal_queue_create(1, sizeof(HalCompletion), &q);
    HalCompletion c = {100, ERR_OK, 0};
    hal_queue_send(q, &c);
    hal_row_set_gates(2, GATES_VCC, (Completion){q, 101});
    simAdvanceUs(200);
    TEST_ASSERT_EQUAL(GATES_VCC, simGetGates(2));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_row_set_gates(3, GATES_VCC, (Completion){q, 102}));
    hal_queue_receive(q, &c, 0);
    TEST_ASSERT_EQUAL(100, c.operation_id);
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(q, &c, 0));
    TEST_ASSERT_EQUAL(101, c.operation_id);
    SimGateWrite writes[8];
    TEST_ASSERT_EQUAL(2, simGateWrites(writes, 8));
}

static void test_pwm_slots_duty_snapshot_stop_and_safety(void)
{
    uint32_t hz;
    uint16_t duty;

    for (unsigned row = 0; row < 4; ++row)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_pwm_start((PinRef){0, (uint8_t)row}, 10000, 300, &hz));
    }
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_pwm_start((PinRef){0, 4}, 10000, 300, &hz));
    TEST_ASSERT_EQUAL(ERR_OK, hal_pwm_start((PinRef){0, 1}, 20000, 1000, &hz));
    TEST_ASSERT_EQUAL(ERR_OK, simGetPwm((PinRef){0, 1}, &hz, &duty));
    TEST_ASSERT_EQUAL(20000, hz);
    TEST_ASSERT_EQUAL(1000, duty);
    TEST_ASSERT_EQUAL(ERR_OK, hal_pwm_stop((PinRef){0, 1}));
    TEST_ASSERT_EQUAL(HAL_EMPTY, simGetPwm((PinRef){0, 1}, &hz, &duty));
    TEST_ASSERT_EQUAL(ERR_OK, hal_pwm_start((PinRef){0, 4}, 10000, 0, &hz));
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_pwm_start((PinRef){0, 16}, 10000, 300, &hz));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_pwm_start((PinRef){0, 1}, 10000, 1001, &hz));
    HalQueue *alert;
    hal_queue_create(1, sizeof(HalCompletion), &alert);
    hal_safety_alert_arm(alert);
    TEST_ASSERT_EQUAL(ERR_OK, hal_safety_output_inhibit());
    TEST_ASSERT_EQUAL(SAF_OVERCURRENT, hal_pwm_start((PinRef){0, 1}, 10000, 300, &hz));
    TEST_ASSERT_EQUAL(ERR_OK, hal_pwm_stop((PinRef){0, 4}));
    simReset();
    TEST_ASSERT_EQUAL(HAL_EMPTY, simGetPwm((PinRef){0, 0}, &hz, &duty));
}

static void test_startup_wait_advances_only_to_completion_and_does_not_cancel(void)
{
    uint8_t regs[2] = {
        17,
        99,
    };
    uint8_t reg = 1;
    uint8_t rx = 0;
    HalQueue *queue;
    HalCompletion notice;
    hal_queue_create(1, sizeof notice, &queue);
    simAddI2cDevice(BUS_I2C_USER, 0x33, regs, 2);
    hal_bus_transfer(BUS_I2C_USER, 0x33, &reg, 1, &rx, 1, (Completion){queue, 71});
    uint64_t before = hal_time_us();
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive(queue, &notice, 1000));
    TEST_ASSERT_EQUAL(before, hal_time_us());
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_wait_startup(queue, &notice, 1000));
    TEST_ASSERT_EQUAL(71, notice.operation_id);
    TEST_ASSERT_EQUAL(99, rx);
    TEST_ASSERT_LESS_THAN(1000, hal_time_us() - before);
    rx = 0;
    hal_bus_transfer(BUS_I2C_USER, 0x33, &reg, 1, &rx, 1, (Completion){queue, 72});
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_wait_startup(queue, &notice, 1));
    TEST_ASSERT_EQUAL(0, rx);
    simAdvanceUs(1000);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &notice, 0));
    TEST_ASSERT_EQUAL(72, notice.operation_id);
    TEST_ASSERT_EQUAL(99, rx);
}

static void test_i2c_models_cover_full_7_bit_domain_and_route_each_device(void)
{
    static uint8_t regs[128][2];
    HalQueue *queue;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(2, sizeof(HalCompletion), &queue));

    for (unsigned address = 0; address < 128; ++address)
    {
        regs[address][0] = (uint8_t)address;
        regs[address][1] = (uint8_t)(address ^ 0x5a);
        TEST_ASSERT_EQUAL(ERR_OK,
                          simAddI2cDevice(BUS_I2C_USER, (uint16_t)address, regs[address], 2));
    }
    uint8_t reg = 0;
    uint8_t rx[2];
    HalCompletion notice;

    for (unsigned address = 0; address < 128; ++address)
    {
        TEST_ASSERT_EQUAL(ERR_OK,
                          hal_bus_transfer(BUS_I2C_USER,
                                           (uint16_t)address,
                                           &reg,
                                           1,
                                           rx,
                                           2,
                                           (Completion){queue, (uint16_t)(address + 1)}));
        simAdvanceUs(100);
        TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &notice, 0));
        TEST_ASSERT_EQUAL(ERR_OK, notice.status);
        TEST_ASSERT_EQUAL(address + 1, notice.operation_id);
        TEST_ASSERT_EQUAL(2, notice.length);
        TEST_ASSERT_EQUAL_MEMORY(regs[address], rx, 2);
    }
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, simAddI2cDevice(BUS_I2C_USER, 128, regs[0], 2));
    TEST_ASSERT_EQUAL(
        HAL_INVALID_PARAM,
        hal_bus_transfer(BUS_I2C_USER, 128, &reg, 1, rx, 2, (Completion){queue, 200}));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      hal_bus_transfer(BUS_I2C_USER, 0, &reg, 0, rx, 0, (Completion){queue, 201}));
}

static void test_spi_chip_select_is_async_invalid_and_idle_line_is_not_i2c_nack(void)
{
    uint8_t regs[2] = {
        1,
        2,
    };
    uint8_t tx = 0;
    uint8_t rx[3] = {
        0xaa,
        0xaa,
        0xaa,
    };
    HalQueue *queue;
    HalCompletion c;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, simAddI2cDevice(BUS_SPI_EXP, 1, regs, 2));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(2, sizeof c, &queue));
    TEST_ASSERT_EQUAL(ERR_OK,
                      hal_bus_transfer(BUS_SPI_EXP, 1, &tx, 1, rx, 2, (Completion){queue, 301}));
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive(queue, &c, 0));
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, c.status);
    TEST_ASSERT_EQUAL(0, c.length);
    TEST_ASSERT_EQUAL(0xaa, rx[0]);
    TEST_ASSERT_EQUAL(ERR_OK,
                      hal_bus_transfer(BUS_SPI_EXP, 0, &tx, 1, rx, 2, (Completion){queue, 302}));
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
    TEST_ASSERT_EQUAL(2, c.length);
    TEST_ASSERT_EQUAL(0xff, rx[0]);
    TEST_ASSERT_EQUAL(0xff, rx[1]);
    TEST_ASSERT_EQUAL(0xaa, rx[2]);
}

static void test_uart_ignores_address_and_absent_receive_times_out_with_zero_bytes(void)
{
    uint8_t regs[2] = {
        0x31,
        0x32,
    };
    uint8_t reg = 0;
    uint8_t rx[2] = {
        0xaa,
        0xaa,
    };
    HalQueue *queue;
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, simAddI2cDevice(BUS_UART_EXP, 0x40, regs, 2));
    TEST_ASSERT_EQUAL(HAL_BUSY, simAddI2cDevice(BUS_UART_EXP, 0x41, regs, 2));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(2, sizeof c, &queue));
    TEST_ASSERT_EQUAL(
        ERR_OK, hal_bus_transfer(BUS_UART_EXP, 0xffff, &reg, 1, rx, 2, (Completion){queue, 310}));
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
    TEST_ASSERT_EQUAL_MEMORY(regs, rx, 2);
    TEST_ASSERT_EQUAL(ERR_OK, simRemoveI2cDevice(BUS_UART_EXP, 0xbeef));
    rx[0] = rx[1] = 0xaa;
    TEST_ASSERT_EQUAL(ERR_OK,
                      hal_bus_transfer(BUS_UART_EXP, 1, &reg, 1, rx, 2, (Completion){queue, 311}));
    simAdvanceUs(49999);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive(queue, &c, 0));
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, c.status);
    TEST_ASSERT_EQUAL(0, c.length);
    TEST_ASSERT_EQUAL(0xaa, rx[0]);
    TEST_ASSERT_EQUAL(
        ERR_OK, hal_bus_transfer(BUS_UART_EXP, 42, &reg, 1, NULL, 0, (Completion){queue, 312}));
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
    TEST_ASSERT_EQUAL(0, c.length);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_spi_chip_select_is_async_invalid_and_idle_line_is_not_i2c_nack);
    RUN_TEST(test_uart_ignores_address_and_absent_receive_times_out_with_zero_bytes);
    RUN_TEST(test_i2c_models_cover_full_7_bit_domain_and_route_each_device);
    RUN_TEST(test_board_identity_survives_restart_and_rejects_zero);
    RUN_TEST(test_startup_wait_advances_only_to_completion_and_does_not_cancel);
    RUN_TEST(test_pwm_slots_duty_snapshot_stop_and_safety);
    RUN_TEST(test_time_advances);
    RUN_TEST(test_i2c_device_read);
    RUN_TEST(test_i2c_no_ack);
    RUN_TEST(test_scheduled_kv_failure_is_one_shot_preserves_data_and_resets);
    RUN_TEST(test_kv_survives_restart);
    RUN_TEST(test_timer_ticks);
    RUN_TEST(test_gates_storage_irq);
    RUN_TEST(test_gate_break_before_make_and_completion);
    RUN_TEST(test_matrix_serial_edges_and_v1_restrictions);
    RUN_TEST(test_row_completion_backpressure_does_not_repeat_writes);
    RUN_TEST(test_irq_ring_overflow);
    RUN_TEST(test_context_step);
    return UNITY_END();
}
