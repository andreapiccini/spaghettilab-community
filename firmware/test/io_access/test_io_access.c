/** IO-01/02: declarations, physical state, FIFO and completion backpressure. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "io_access.h"
#include "row_manager.h"
#include "hal_platform_services.h"
#include "hal_pin.h"
#include "hal_system.h"
#include "hal_pulse.h"
#include "sim_control.h"
#include "error_codes.h"
#include "settings.h"
#include "system_tables.h"
static RowStatus states[16];
static HalQueue *queue;
static uint8_t regs[8];
static const uint8_t resources[] = {RES_ROW,
                                    2,
                                    ROW_MODE_INPUT,
                                    0,
                                    1,
                                    0,
                                    0,
                                    0,
                                    RES_ROW,
                                    3,
                                    ROW_MODE_OUTPUT,
                                    0,
                                    0xff,
                                    0xff,
                                    0,
                                    0,
                                    RES_ROW,
                                    4,
                                    ROW_MODE_POWER,
                                    0,
                                    1,
                                    0,
                                    0,
                                    0,
                                    RES_ROW,
                                    2,
                                    ROW_MODE_OUTPUT,
                                    0,
                                    2,
                                    0,
                                    0,
                                    0,
                                    RES_BUS,
                                    BUS_I2C_USER,
                                    0x48,
                                    0,
                                    1,
                                    0,
                                    0,
                                    0,
                                    RES_BUS,
                                    BUS_I2C_USER,
                                    0x49,
                                    0,
                                    2,
                                    0,
                                    0,
                                    0,
                                    RES_BUS,
                                    BUS_SPI_EXP,
                                    0,
                                    0,
                                    0xff,
                                    0xff,
                                    0,
                                    0,
                                    RES_BUS,
                                    BUS_UART_EXP,
                                    0,
                                    0,
                                    0xff,
                                    0xff,
                                    0,
                                    0,
                                    RES_PULSE,
                                    3,
                                    0,
                                    0,
                                    0xff,
                                    0xff,
                                    0,
                                    0,
                                    RES_PULSE,
                                    2,
                                    0,
                                    0,
                                    1,
                                    0,
                                    0,
                                    0};

void row_manager_note_voltage(RowId row, float value)
{
    (void)row;
    (void)value;
}

ErrorCode row_manager_row_state(RowId row, RowStatus *out)
{
    if (row >= 16)
    {
        return ROW_UNKNOWN;
    }
    *out = states[row];
    return ERR_OK;
}

void setUp(void)
{
    test_reset_all();
    memset(states, 0, sizeof states);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(1, sizeof(HalCompletion), &queue));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_init(queue));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_load(resources, sizeof resources / 8));
    for (unsigned i = 0; i < sizeof regs; ++i)
    {
        regs[i] = (uint8_t)(0x40 + i);
    }
    TEST_ASSERT_EQUAL(ERR_OK, simAddI2cDevice(BUS_I2C_USER, 0x48, regs, sizeof regs));
    states[2] = (RowStatus){.mode = ROW_MODE_INPUT, .state = ROW_STATE_CONNECTED};
    states[3] = (RowStatus){.mode = ROW_MODE_OUTPUT, .state = ROW_STATE_CONNECTED};
    states[4] = (RowStatus){.mode = ROW_MODE_POWER, .state = ROW_STATE_CONNECTED};
    TEST_ASSERT_EQUAL(ERR_OK, hal_pin_mode(3, PIN_OUTPUT));
}

void tearDown(void)
{
}

static void test_row_permissions_and_current_state(void)
{
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, io_access_check_row(0, 1, 5, ROW_MODE_INPUT));
    uint8_t level;
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, io_access_pin_read(0, 1, 5, &level));
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, io_access_check_row(0, 0, 2, ROW_MODE_INPUT));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_check_row(0, 1, 2, ROW_MODE_INPUT));
    TEST_ASSERT_EQUAL(IO_ROW_MODE, io_access_check_row(0, 1, 2, ROW_MODE_OUTPUT));
    TEST_ASSERT_EQUAL(IO_ROW_MODE, io_access_check_row(0, 2, 2, ROW_MODE_OUTPUT));
    for (unsigned s = ROW_STATE_CHANGING; s <= ROW_STATE_FAULT; ++s)
    {
        if (s == ROW_STATE_CONNECTED)
        {
            continue;
        }
        states[2].state = (RowState)s;
        TEST_ASSERT_EQUAL(IO_ROW_MODE, io_access_check_row(0, 1, 2, ROW_MODE_INPUT));
    }
    states[2].state = ROW_STATE_FREE;
    TEST_ASSERT_EQUAL(IO_ROW_MODE, io_access_check_row(0, 1, 2, ROW_MODE_INPUT));
}

static void test_voltage_uses_current_factory_adc_gain(void)
{
    simSetRowMv(2, 2000);
    float gain = 1.1f, value;
    TEST_ASSERT_EQUAL(ERR_OK, settings_write(SETTING_CAL_ROW_ADC_GAIN, (const uint8_t *)&gain, 4,
                                             SETTINGS_FACTORY_OWNER));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_pin_voltage(0, 1, 2, &value));
    TEST_ASSERT_FLOAT_WITHIN(.0001f, 2.2f, value);
    gain = .9f;
    TEST_ASSERT_EQUAL(ERR_OK, settings_write(SETTING_CAL_ROW_ADC_GAIN, (const uint8_t *)&gain, 4,
                                             SETTINGS_FACTORY_OWNER));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_pin_voltage(0, 1, 2, &value));
    TEST_ASSERT_FLOAT_WITHIN(.0001f, 1.8f, value);
}

static void test_pin_reads_voltage_and_power_write_refused(void)
{
    simSetRowMv(2, 2000);
    float volts = 0;
    TEST_ASSERT_EQUAL(ERR_OK, io_access_pin_voltage(0, 1, 2, &volts));
    TEST_ASSERT_FLOAT_WITHIN(.03f, 2.0f, volts);
    uint8_t level;
    TEST_ASSERT_EQUAL(ERR_OK, io_access_pin_read(0, 1, 2, &level));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_pin_write(0, 1, 3, 1));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_pin_read(0, 1, 3, &level));
    TEST_ASSERT_EQUAL(1, level);
    TEST_ASSERT_EQUAL(IO_ROW_MODE, io_access_pin_write(0, 1, 4, 1));
    TEST_ASSERT_EQUAL(IO_ROW_MODE, io_access_pin_voltage(0, 1, 3, &volts));
    TEST_ASSERT_EQUAL(IO_ROW_MODE, io_access_pin_read(0, 1, 4, &level));
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, io_access_pin_read(0, 0, 2, &level));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, io_access_pin_write(0, 1, 3, 2));
    TEST_ASSERT_EQUAL(ERR_OK, hal_safety_alert_arm(queue));
    simTriggerAlert();
    TEST_ASSERT_EQUAL(SAF_OVERCURRENT, io_access_pin_write(0, 1, 3, 1));
}

static void test_bus_fifo_across_addresses(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, io_access_acquire(0, 1, RES_BUS, BUS_I2C_USER, 0x48, 10));
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, io_access_acquire(1, 1, RES_BUS, BUS_I2C_USER, 0x49, 11));
    TEST_ASSERT_EQUAL(IO_BUSY, io_access_acquire(1, 2, RES_BUS, BUS_I2C_USER, 0x49, 11));
    TEST_ASSERT_EQUAL(IO_BUSY, io_access_acquire(2, 1, RES_BUS, BUS_I2C_USER, 0x48, 12));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, io_access_release(1, RES_BUS, BUS_I2C_USER, 0x49));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_release(0, RES_BUS, BUS_I2C_USER, 0x48));
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(11, c.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
    TEST_ASSERT_EQUAL(ERR_OK, io_access_acquire(1, 2, RES_BUS, BUS_I2C_USER, 0x49, 13));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_release(1, RES_BUS, BUS_I2C_USER, 0x49));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(12, c.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, io_access_acquire(2, 1, RES_BUS, BUS_I2C_USER, 0x48, 14));
}

static void test_backpressure_and_wait_cancellation(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, io_access_acquire(0, 0, RES_BUS, BUS_SPI_EXP, 0, 1));
    TEST_ASSERT_EQUAL(IO_BUSY, io_access_acquire(1, 0, RES_BUS, BUS_SPI_EXP, 0, 2));
    TEST_ASSERT_EQUAL(IO_BUSY, io_access_acquire(2, 0, RES_BUS, BUS_SPI_EXP, 0, 3));
    HalCompletion c = {99, ERR_OK, 0};
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_send(queue, &c));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_release(0, RES_BUS, BUS_SPI_EXP, 0));
    TEST_ASSERT_EQUAL(1, io_access_cancel_wait(2)); /* reserved grant while queue full */
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(99, c.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, io_access_round());
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(3, c.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, io_access_round());
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(2, io_access_cancel_wait(3)); /* delivered grant, retry not run */
    TEST_ASSERT_EQUAL(ERR_OK, io_access_acquire(4, 0, RES_BUS, BUS_SPI_EXP, 0, 4));
}

static void test_all_resource_slots_retry_in_order_and_reload_discards_pending(void)
{
    uint8_t declarations[227 * 8] = {0};
    const uint8_t buses[3] = {BUS_I2C_USER, BUS_SPI_EXP, BUS_UART_EXP};
    for (unsigned i = 0; i < 227; ++i)
    {
        uint8_t *d = &declarations[i * 8];
        d[4] = d[5] = 0xff;
        if (i < 16)
        {
            d[0] = RES_ROW;
            d[1] = (uint8_t)i;
            d[2] = ROW_MODE_INPUT;
        }
        else if (i < 19)
        {
            d[0] = RES_BUS;
            d[1] = buses[i - 16];
        }
        else if (i < 35)
        {
            d[0] = RES_PULSE;
            d[1] = (uint8_t)(i - 19);
        }
        else
        {
            d[0] = RES_SUBSCRIBE;
            d[2] = (uint8_t)(i - 35);
        }
    }
    TEST_ASSERT_EQUAL(ERR_OK, io_access_load(declarations, 227));
    HalCompletion c = {99, ERR_OK, 0};
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_send(queue, &c));
    for (unsigned i = 0; i < 227; ++i)
    {
        const uint8_t *d = &declarations[i * 8];
        uint16_t b = d[2] | ((uint16_t)d[3] << 8);
        TEST_ASSERT_EQUAL(
            ERR_OK, io_access_acquire(0, 0, (ResourceKind)d[0], d[1], b, (uint16_t)(1000 + i)));
        TEST_ASSERT_EQUAL(
            IO_BUSY, io_access_acquire(1, 0, (ResourceKind)d[0], d[1], b, (uint16_t)(2000 + i)));
        TEST_ASSERT_EQUAL(ERR_OK, io_access_release(0, (ResourceKind)d[0], d[1], b));
    }
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(99, c.operation_id);
    for (unsigned i = 0; i < 227; ++i)
    {
        TEST_ASSERT_EQUAL(ERR_OK, io_access_round());
        TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
        TEST_ASSERT_EQUAL(2000 + i, c.operation_id);
    }
    TEST_ASSERT_EQUAL(ERR_OK, io_access_round());
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive(queue, &c, 0));
    /* A new package must not inherit an index or notification from the old one. */
    c = (HalCompletion){99, ERR_OK, 0};
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_send(queue, &c));
    TEST_ASSERT_EQUAL(IO_BUSY, io_access_acquire(2, 0, RES_SUBSCRIBE, 0, 191, 3000));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_release(1, RES_SUBSCRIBE, 0, 191));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_load(resources, sizeof resources / 8));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_round());
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive(queue, &c, 0));
}

static void test_waiter_bounds_duplicates_and_reload(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, io_access_acquire(0, 0, RES_PULSE, 3, 0, 1));
    for (unsigned pt = 1; pt <= 8; ++pt)
    {
        TEST_ASSERT_EQUAL(IO_BUSY, io_access_acquire(pt, 0, RES_PULSE, 3, 0, pt + 1));
    }
    TEST_ASSERT_EQUAL(IO_BUSY, io_access_acquire(1, 0, RES_PULSE, 3, 0, 2));
    TEST_ASSERT_EQUAL(PRG_LIMITS, io_access_acquire(9, 0, RES_PULSE, 3, 0, 10));
    TEST_ASSERT_EQUAL(1, io_access_cancel_wait(5));
    TEST_ASSERT_EQUAL(IO_BUSY, io_access_acquire(9, 0, RES_PULSE, 3, 0, 10));
    TEST_ASSERT_EQUAL(0, io_access_cancel_wait(5));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_load(NULL, 0));
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, io_access_acquire(0, 0, RES_PULSE, 3, 0, 1));
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, io_access_check_row(0, 1, 2, ROW_MODE_INPUT));
}

static void test_transfer_stages_bytes_and_copies_only_on_completion(void)
{
    uint8_t tx = 2, rx[2] = {0xaa, 0xbb};
    TEST_ASSERT_EQUAL(ERR_OK, io_access_bus_transfer(0, 1, BUS_I2C_USER, 0x48, &tx, 1, rx, 2, 100));
    tx = 6;
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL_HEX8(0xaa, rx[0]);
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(1, io_access_on_completion(&c));
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
    TEST_ASSERT_EQUAL_HEX8(0x42, rx[0]);
    TEST_ASSERT_EQUAL_HEX8(0x43, rx[1]);
    TEST_ASSERT_EQUAL(0, io_access_on_completion(&c));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_acquire(1, 2, RES_BUS, BUS_I2C_USER, 0x49, 101));
}

static void test_timeout_detaches_rx_and_does_not_release_next_owner(void)
{
    uint8_t tx = 0, rx = 0xaa;
    TEST_ASSERT_EQUAL(ERR_OK,
                      io_access_bus_transfer(0, 1, BUS_I2C_USER, 0x48, &tx, 1, &rx, 1, 100));
    TEST_ASSERT_EQUAL(1, io_access_cancel_operation(100));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_acquire(1, 2, RES_BUS, BUS_I2C_USER, 0x49, 101));
    simAdvanceUs(100);
    HalCompletion c;
    hal_queue_receive(queue, &c, 0);
    TEST_ASSERT_EQUAL(1, io_access_on_completion(&c));
    TEST_ASSERT_EQUAL(IO_TIMEOUT, c.status);
    TEST_ASSERT_EQUAL_HEX8(0xaa, rx);
    TEST_ASSERT_EQUAL(IO_BUSY, io_access_acquire(2, 1, RES_BUS, BUS_I2C_USER, 0x48, 102));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_release(1, RES_BUS, BUS_I2C_USER, 0x49));
}

static void test_unload_and_late_completion_leave_new_data_untouched(void)
{
    uint8_t tx = 0, rx = 0xaa;
    TEST_ASSERT_EQUAL(ERR_OK,
                      io_access_bus_transfer(0, 1, BUS_I2C_USER, 0x48, &tx, 1, &rx, 1, 100));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_load(resources, sizeof resources / 8));
    rx = 0xcc;
    simAdvanceUs(100);
    HalCompletion c;
    hal_queue_receive(queue, &c, 0);
    TEST_ASSERT_EQUAL(1, io_access_on_completion(&c));
    TEST_ASSERT_EQUAL_HEX8(0xcc, rx);
    TEST_ASSERT_EQUAL(ERR_OK, io_access_acquire(1, 2, RES_BUS, BUS_I2C_USER, 0x49, 101));
}

static void test_no_ack_deadline_and_completion_backpressure(void)
{
    uint8_t tx = 0, rx = 0xaa;
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK,
                      io_access_bus_transfer(1, 2, BUS_I2C_USER, 0x49, &tx, 1, &rx, 1, 100));
    simAdvanceUs(100);
    hal_queue_receive(queue, &c, 0);
    io_access_on_completion(&c);
    TEST_ASSERT_EQUAL(IO_NO_ACK, c.status);
    TEST_ASSERT_EQUAL_HEX8(0xaa, rx);
    TEST_ASSERT_EQUAL(ERR_OK,
                      io_access_bus_transfer(0, 1, BUS_I2C_USER, 0x48, &tx, 1, &rx, 1, 101));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_set_deadline(101, hal_time_us() + 50));
    c = (HalCompletion){99, ERR_OK, 0};
    hal_queue_send(queue, &c);
    simAdvanceUs(100);
    hal_queue_receive(queue, &c, 0);
    TEST_ASSERT_EQUAL(99, c.operation_id);
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(101, c.operation_id);
    io_access_on_completion(&c);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, c.status);
    TEST_ASSERT_EQUAL_HEX8(0xaa, rx);
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED,
                      io_access_bus_transfer(0, 1, BUS_I2C_INTERNAL, 0x40, &tx, 1, &rx, 1, 102));
}

static void test_completion_backpressure_never_repeats_receive(void)
{
    uint8_t tx = 0, rx = 0xaa;
    HalCompletion c = {99, ERR_OK, 0};
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_send(queue, &c));
    TEST_ASSERT_EQUAL(ERR_OK,
                      io_access_bus_transfer(0, 1, BUS_I2C_USER, 0x48, &tx, 1, &rx, 1, 100));
    simAdvanceUs(100);
    regs[0] = 0xdd;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    io_access_on_completion(&c);
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
    TEST_ASSERT_EQUAL_HEX8(0x40, rx);
}

static void test_spi_uart_and_allocation_failure_release_bus(void)
{
    uint8_t tx = 1, rx = 0;
    HalCompletion c;
    for (unsigned bus = BUS_SPI_EXP; bus <= BUS_UART_EXP; ++bus)
    {
        TEST_ASSERT_EQUAL(ERR_OK, simAddI2cDevice((BusId)bus, 0, regs, sizeof regs));
        TEST_ASSERT_EQUAL(ERR_OK, io_access_bus_transfer(0, 1, (BusId)bus, 0, &tx, 1, &rx, 1,
                                                         (uint16_t)(100 + bus)));
        simAdvanceUs(100);
        TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
        TEST_ASSERT_EQUAL(1, io_access_on_completion(&c));
        TEST_ASSERT_EQUAL(ERR_OK, c.status);
        TEST_ASSERT_EQUAL_HEX8(0x41, rx);
    }
    void *sentinel = NULL;
    TEST_ASSERT_EQUAL(ERR_OK, hal_big_alloc(1, &sentinel));
    uint32_t used = 0;
    simBigMemoryUsage(&used, NULL);
    TEST_ASSERT_GREATER_THAN(0, used);
    simSetBigMemoryLimit(used);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,
                      io_access_bus_transfer(0, 1, BUS_I2C_USER, 0x48, &tx, 1, &rx, 1, 200));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_acquire(1, 2, RES_BUS, BUS_I2C_USER, 0x49, 201));
    simSetBigMemoryLimit(0);
    TEST_ASSERT_EQUAL(ERR_OK, hal_big_free(sentinel));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_quiescent());
}

static void test_pulse_limit_permissions_and_receive_fixture(void)
{
    uint32_t items[2] = {0x800003e8u, 2000}, out[4] = {0};
    TEST_ASSERT_EQUAL(IO_SEQUENCE_TOO_LONG, io_access_pulse_send(0, 1, 3, items, 257, 100));
    TEST_ASSERT_EQUAL(IO_ROW_MODE, io_access_pulse_send(0, 1, 2, items, 2, 100));
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, io_access_pulse_receive(0, 0, 2, out, 4, 50, 10000, 100));
    TEST_ASSERT_EQUAL(ERR_OK, simSetPulseInput(2, items, 2));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_pulse_receive(0, 1, 2, out, 4, 50, 10000, 100));
    simAdvanceUs(350);
    TEST_ASSERT_EQUAL(0, out[0]);
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(3, io_access_on_completion(&c));
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
    TEST_ASSERT_EQUAL(2, c.length);
    TEST_ASSERT_EQUAL_UINT32_ARRAY(items, out, 2);
}

static void test_pulse_send_cancellation_and_notice_backpressure(void)
{
    uint32_t items[2] = {0x800f4240u, 1000000};
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, io_access_pulse_send(0, 1, 3, items, 2, 100));
    TEST_ASSERT_EQUAL(HAL_BUSY, io_access_pin_write(0, 1, 3, 1));
    TEST_ASSERT_EQUAL(2, io_access_cancel_operation(100));
    TEST_ASSERT_EQUAL(HAL_BUSY, io_access_quiescent());
    c = (HalCompletion){99, ERR_OK, 0};
    hal_queue_send(queue, &c);
    simAdvanceUs(1000);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_pulse_quiescent(3));
    hal_queue_receive(queue, &c, 0);
    simAdvanceUs(1000);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(2, io_access_on_completion(&c));
    TEST_ASSERT_EQUAL(IO_TIMEOUT, c.status);
    TEST_ASSERT_EQUAL(ERR_OK, io_access_quiescent());
    TEST_ASSERT_EQUAL(PIN_INPUT, simGetRowPinMode(3));
}

static void test_pulse_timeout_and_unload_cannot_write_program_buffer(void)
{
    uint32_t out[2] = {0xaaaaaaaau, 0xbbbbbbbbu};
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, io_access_pulse_receive(0, 1, 2, out, 2, 50, 1000, 100));
    simAdvanceUs(1000);
    hal_queue_receive(queue, &c, 0);
    TEST_ASSERT_EQUAL(3, io_access_on_completion(&c));
    TEST_ASSERT_EQUAL(IO_TIMEOUT, c.status);
    TEST_ASSERT_EQUAL_HEX32(0xaaaaaaaa, out[0]);
    uint32_t wave[2] = {0x80000064u, 100};
    simSetPulseInput(2, wave, 2);
    TEST_ASSERT_EQUAL(ERR_OK, io_access_pulse_receive(0, 1, 2, out, 2, 50, 1000, 101));
    io_access_load(NULL, 0);
    simAdvanceUs(1000);
    hal_queue_receive(queue, &c, 0);
    TEST_ASSERT_EQUAL(3, io_access_on_completion(&c));
    TEST_ASSERT_EQUAL(IO_TIMEOUT, c.status);
    TEST_ASSERT_EQUAL_HEX32(0xaaaaaaaa, out[0]);
    TEST_ASSERT_EQUAL(ERR_OK, io_access_quiescent());
}

static void test_pulse_staging_allocation_failure_releases_reservation(void)
{
    void *sentinel = NULL;
    TEST_ASSERT_EQUAL(ERR_OK, hal_big_alloc(1, &sentinel));
    uint32_t used = 0;
    simBigMemoryUsage(&used, NULL);
    simSetBigMemoryLimit(used);
    uint32_t out[2] = {0};
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, io_access_pulse_receive(0, 1, 2, out, 2, 50, 1000, 100));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_quiescent());
    simSetBigMemoryLimit(0);
    TEST_ASSERT_EQUAL(ERR_OK, hal_big_free(sentinel));
}

static void test_pulse_staging_lifetime_matches_physical_completion(void)
{
    uint32_t base = 0, used = 0, items[2] = {0x800f4240u, 1000000}, out[2] = {0};
    simBigMemoryUsage(&base, NULL);
    TEST_ASSERT_EQUAL(ERR_OK, io_access_pulse_send(0, 1, 3, items, 2, 100));
    simBigMemoryUsage(&used, NULL);
    TEST_ASSERT_EQUAL(base, used);
    TEST_ASSERT_EQUAL(2, io_access_cancel_operation(100));
    simAdvanceUs(1000);
    HalCompletion completion;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &completion, 0));
    TEST_ASSERT_EQUAL(2, io_access_on_completion(&completion));
    TEST_ASSERT_EQUAL(ERR_OK, io_access_pulse_receive(0, 1, 2, out, 2, 50, 10000, 101));
    simBigMemoryUsage(&used, NULL);
    TEST_ASSERT_EQUAL(base + 8, used);
    TEST_ASSERT_EQUAL(3, io_access_cancel_operation(101));
    simBigMemoryUsage(&used, NULL);
    TEST_ASSERT_EQUAL(base + 8, used);
    simAdvanceUs(1000);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &completion, 0));
    TEST_ASSERT_EQUAL(3, io_access_on_completion(&completion));
    simBigMemoryUsage(&used, NULL);
    TEST_ASSERT_EQUAL(base, used);
}

static void test_pulse_byte_buffers_at_every_unaligned_offset(void)
{
    const uint32_t wave[2] = {0x800003e8u, 2000};
    _Alignas(uint32_t) uint8_t tx[16], rx[16];
    for (unsigned offset = 1; offset < 4; ++offset)
    {
        memset(tx, 0xa5, sizeof tx);
        memcpy(tx + offset, wave, sizeof wave);
        TEST_ASSERT_EQUAL(
            ERR_OK, io_access_pulse_send(0, 1, 3, tx + offset, 2, (uint16_t)(100 + 2 * offset)));
        memset(tx, 0, sizeof tx); /* Send snapshots before admission returns. */
        simAdvanceUs(350);
        HalCompletion completion;
        TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &completion, 0));
        TEST_ASSERT_EQUAL(2, io_access_on_completion(&completion));
        TEST_ASSERT_EQUAL(ERR_OK, completion.status);
        memset(rx, 0xa5, sizeof rx);
        TEST_ASSERT_EQUAL(ERR_OK, simSetPulseInput(2, wave, 2));
        TEST_ASSERT_EQUAL(ERR_OK, io_access_pulse_receive(0, 1, 2, rx + offset, 2, 50, 10000,
                                                          (uint16_t)(101 + 2 * offset)));
        simAdvanceUs(350);
        for (unsigned n = 0; n < sizeof rx; ++n)
        {
            TEST_ASSERT_EQUAL_HEX8(0xa5, rx[n]);
        }
        TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &completion, 0));
        TEST_ASSERT_EQUAL(3, io_access_on_completion(&completion));
        TEST_ASSERT_EQUAL(ERR_OK, completion.status);
        TEST_ASSERT_EQUAL(2, completion.length);
        TEST_ASSERT_EQUAL_MEMORY(wave, rx + offset, sizeof wave);
        for (unsigned n = 0; n < sizeof rx; ++n)
        {
            if (n < offset || n >= offset + sizeof wave)
            {
                TEST_ASSERT_EQUAL_HEX8(0xa5, rx[n]);
            }
        }
        TEST_ASSERT_EQUAL(ERR_OK, io_access_quiescent());
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_pulse_byte_buffers_at_every_unaligned_offset);
    RUN_TEST(test_voltage_uses_current_factory_adc_gain);
    RUN_TEST(test_pulse_staging_allocation_failure_releases_reservation);
    RUN_TEST(test_pulse_staging_lifetime_matches_physical_completion);
    RUN_TEST(test_pulse_limit_permissions_and_receive_fixture);
    RUN_TEST(test_pulse_send_cancellation_and_notice_backpressure);
    RUN_TEST(test_pulse_timeout_and_unload_cannot_write_program_buffer);
    RUN_TEST(test_completion_backpressure_never_repeats_receive);
    RUN_TEST(test_spi_uart_and_allocation_failure_release_bus);
    RUN_TEST(test_transfer_stages_bytes_and_copies_only_on_completion);
    RUN_TEST(test_timeout_detaches_rx_and_does_not_release_next_owner);
    RUN_TEST(test_unload_and_late_completion_leave_new_data_untouched);
    RUN_TEST(test_no_ack_deadline_and_completion_backpressure);
    RUN_TEST(test_row_permissions_and_current_state);
    RUN_TEST(test_pin_reads_voltage_and_power_write_refused);
    RUN_TEST(test_bus_fifo_across_addresses);
    RUN_TEST(test_backpressure_and_wait_cancellation);
    RUN_TEST(test_all_resource_slots_retry_in_order_and_reload_discards_pending);
    RUN_TEST(test_waiter_bounds_duplicates_and_reload);
    return UNITY_END();
}
