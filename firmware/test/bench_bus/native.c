/** Actual bench commands + actual native HAL engine; no mocked completions. */
#define _POSIX_C_SOURCE 200809L
#include <time.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "unity.h"
#include "bench.h"
#include "hal_bus.h"
#include "sim_control.h"
#include "error_codes.h"
static uint8_t registers[512];
static uint8_t userRegisters[32][2];

void setUp(void)
{
    simReset();
    memset(registers, 0, sizeof registers);
    registers[510] = 0x22;
    registers[511] = 0x60;
    TEST_ASSERT_EQUAL(ERR_OK,
                      simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, registers, sizeof registers));

    for (unsigned n = 0; n < 32; ++n)
    {
        userRegisters[n][0] = (uint8_t)(n + 8);
        userRegisters[n][1] = (uint8_t)((n + 8) ^ 0x5a);
        TEST_ASSERT_EQUAL(ERR_OK,
                          simAddI2cDevice(BUS_I2C_USER, (uint16_t)(n + 8), userRegisters[n], 2));
    }
}

void tearDown(void)
{
    simReset();
}

static ErrorCode read_id(char *bus, char *address)
{
    char *args[] = {
        "i2c",
        bus,
        address,
        "0xFF",
        "2",
    };
    return bench_i2c(5, args);
}

static void test_real_engine_identity_nack_two_requests_and_late_rx(void)
{
    FILE *capture = tmpfile();
    TEST_ASSERT_NOT_NULL(capture);
    int saved = dup(STDOUT_FILENO);
    TEST_ASSERT_GREATER_OR_EQUAL(0, saved);
    fflush(stdout);
    dup2(fileno(capture), STDOUT_FILENO);
    ErrorCode err = read_id("0", "0x40");
    fflush(stdout);
    dup2(saved, STDOUT_FILENO);
    close(saved);
    rewind(capture);
    char text[64] = {0};
    fread(text, 1, sizeof text - 1, capture);
    fclose(capture);
    TEST_ASSERT_EQUAL(ERR_OK, err);
    TEST_ASSERT_EQUAL_STRING("0x22 0x60 \n", text);
    capture = tmpfile();
    TEST_ASSERT_NOT_NULL(capture);
    saved = dup(STDOUT_FILENO);
    TEST_ASSERT_GREATER_OR_EQUAL(0, saved);
    fflush(stdout);
    dup2(fileno(capture), STDOUT_FILENO);
    char expected[512] = {0};
    unsigned written = 0;

    for (unsigned n = 0; n < 32; ++n)
    {
        char address[12];
        snprintf(address, sizeof address, "%u", n + 8);
        char *readArgs[] = {
            "i2c",
            "1",
            address,
            "0",
            "2",
        };
        err = bench_i2c(5, readArgs);
        if (err != ERR_OK)
        {
            break;
        }
        written += (unsigned)snprintf(expected + written,
                                      sizeof expected - written,
                                      "0x%02X 0x%02X \n",
                                      userRegisters[n][0],
                                      userRegisters[n][1]);
    }
    fflush(stdout);
    dup2(saved, STDOUT_FILENO);
    close(saved);
    rewind(capture);
    char observed[512] = {0};
    fread(observed, 1, sizeof observed - 1, capture);
    fclose(capture);
    TEST_ASSERT_EQUAL(ERR_OK, err);
    TEST_ASSERT_EQUAL_STRING(expected, observed);
    TEST_ASSERT_EQUAL(HAL_NO_ACK, read_id("1", "0x55"));
    char *args[] = {"bus_return_time"};
    TEST_ASSERT_EQUAL(ERR_OK, benchBusReturnTime(1, args));
    TEST_ASSERT_EQUAL(ERR_OK, simSetBusLatency(BUS_I2C_INTERNAL, 1500000));
    TEST_ASSERT_EQUAL(IO_TIMEOUT, read_id("0", "0x40"));
    TEST_ASSERT_EQUAL(HAL_BUSY, read_id("0", "0x40"));
    TEST_ASSERT_EQUAL(ERR_OK, simSetBusLatency(BUS_I2C_INTERNAL, 100));
    /* Let the actual engine perform its original delayed write/notice. The next
     * command, not the test, consumes it before reusing the diagnostic buffers. */
    uint64_t deadline = hal_time_us() + 2000000;

    do
    {
        err = read_id("0", "0x40");
        if (err == HAL_BUSY)
        {
            struct timespec delay = {0, 1000000};
            nanosleep(&delay, NULL);
        }
    } while (err == HAL_BUSY && hal_time_us() < deadline);
    TEST_ASSERT_EQUAL(ERR_OK, err);
}

/* Static borrowed buffers remain valid even if an assertion exits the test. */
static uint8_t transportRegs[2] = {
    0x31,
    0x32,
};
static uint8_t transportTx;
static uint8_t transportRx[3];

static void test_native_spi_uart_address_and_absent_peer_semantics(void)
{
    HalQueue *queue;
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, simAddI2cDevice(BUS_UART_EXP, 0x40, transportRegs, 2));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(2, sizeof c, &queue));
    memset(transportRx, 0xaa, sizeof transportRx);
    TEST_ASSERT_EQUAL(
        ERR_OK,
        hal_bus_transfer(
            BUS_UART_EXP, 0xffff, &transportTx, 1, transportRx, 2, (Completion){queue, 401}));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_wait_startup(queue, &c, 1000000));
    TEST_ASSERT_EQUAL(401, c.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
    TEST_ASSERT_EQUAL(2, c.length);
    TEST_ASSERT_EQUAL_MEMORY(transportRegs, transportRx, 2);
    TEST_ASSERT_EQUAL(0xaa, transportRx[2]);
    TEST_ASSERT_EQUAL(ERR_OK, simRemoveI2cDevice(BUS_UART_EXP, 0xbeef));
    memset(transportRx, 0xaa, sizeof transportRx);
    TEST_ASSERT_EQUAL(
        ERR_OK,
        hal_bus_transfer(
            BUS_UART_EXP, 1, &transportTx, 1, transportRx, 2, (Completion){queue, 402}));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_wait_startup(queue, &c, 1000000));
    TEST_ASSERT_EQUAL(402, c.operation_id);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, c.status);
    TEST_ASSERT_EQUAL(0, c.length);
    TEST_ASSERT_EQUAL(0xaa, transportRx[0]);
    TEST_ASSERT_EQUAL(
        ERR_OK,
        hal_bus_transfer(BUS_UART_EXP, 42, &transportTx, 1, NULL, 0, (Completion){queue, 403}));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_wait_startup(queue, &c, 1000000));
    TEST_ASSERT_EQUAL(403, c.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
    TEST_ASSERT_EQUAL(0, c.length);
    TEST_ASSERT_EQUAL(
        ERR_OK,
        hal_bus_transfer(
            BUS_SPI_EXP, 1, &transportTx, 1, transportRx, 2, (Completion){queue, 404}));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_wait_startup(queue, &c, 1000000));
    TEST_ASSERT_EQUAL(404, c.operation_id);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, c.status);
    TEST_ASSERT_EQUAL(0, c.length);
    TEST_ASSERT_EQUAL(0xaa, transportRx[0]);
    TEST_ASSERT_EQUAL(
        ERR_OK,
        hal_bus_transfer(
            BUS_SPI_EXP, 0, &transportTx, 1, transportRx, 2, (Completion){queue, 405}));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_wait_startup(queue, &c, 1000000));
    TEST_ASSERT_EQUAL(405, c.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
    TEST_ASSERT_EQUAL(2, c.length);
    TEST_ASSERT_EQUAL(0xff, transportRx[0]);
    TEST_ASSERT_EQUAL(0xff, transportRx[1]);
    TEST_ASSERT_EQUAL(0xaa, transportRx[2]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_native_spi_uart_address_and_absent_peer_semantics);
    RUN_TEST(test_real_engine_identity_nack_two_requests_and_late_rx);
    return UNITY_END();
}
