/** Actual diagnostic handlers + actual SIM storage; no injected HAL results. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "unity.h"
#include "bench.h"
#include "hal_storage.h"
#include "sim_control.h"
#include "error_codes.h"
static uint8_t zeros[3 * 4096];

void setUp(void)
{
    simReset();
}

void tearDown(void)
{
    simReset();
}

static void test_real_storage_cross_sector_text_and_restart_console_results(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_PKG_1, 0, zeros, sizeof zeros));
    char *write[] = {
        "part_write",
        "1",
        "4094",
        "ciao",
    };
    TEST_ASSERT_EQUAL(ERR_OK, benchPartWrite(4, write));
    uint8_t data[4];
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_PKG_1, 4094, data, 4));
    TEST_ASSERT_EQUAL_MEMORY("ciao", data, 4);
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_PKG_1, 8192, data, 1));
    TEST_ASSERT_EQUAL(0, data[0]);
    char *kv[] = {
        "kv_set",
        "0x11",
        "42",
    };
    TEST_ASSERT_EQUAL(ERR_OK, benchKvSet(3, kv));
    char *ret[] = {
        "retained_write",
        "abc",
    };
    TEST_ASSERT_EQUAL(ERR_OK, benchRetainedWrite(2, ret));
    simRestart();
    FILE *capture = tmpfile();
    TEST_ASSERT_NOT_NULL(capture);
    int saved = dup(STDOUT_FILENO);
    TEST_ASSERT_GREATER_OR_EQUAL(0, saved);
    fflush(stdout);
    dup2(fileno(capture), STDOUT_FILENO);
    char *get[] = {
        "kv_get",
        "0x11",
    };
    char *readRet[] = {"retained_read"};
    char *readPart[] = {
        "part_read",
        "1",
        "4094",
        "4",
    };
    ErrorCode a = benchKvGet(2, get);
    ErrorCode b = benchRetainedRead(1, readRet);
    ErrorCode c = benchPartRead(4, readPart);
    fflush(stdout);
    dup2(saved, STDOUT_FILENO);
    close(saved);
    rewind(capture);
    char observed[80] = {0};
    fread(observed, 1, sizeof observed - 1, capture);
    fclose(capture);
    TEST_ASSERT_EQUAL(ERR_OK, a);
    TEST_ASSERT_EQUAL(ERR_OK, b);
    TEST_ASSERT_EQUAL(ERR_OK, c);
    TEST_ASSERT_EQUAL_STRING("42 (4 bytes)\nabc\nciao\n", observed);
}

static void test_real_invalid_tail_write_keeps_previous_flash_and_secret_is_not_generic_kv(void)
{
    const uint8_t *map;
    uint32_t size;
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_map(PARTITION_PKG_1, &map, &size));
    TEST_ASSERT_GREATER_THAN(4096, size);
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_PKG_1, size - 4096, zeros, 4096));
    char offset[16];
    snprintf(offset, sizeof offset, "%lu", (unsigned long)(size - 1));
    char *write[] = {
        "part_write",
        "1",
        offset,
        "ciao",
    };
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, benchPartWrite(4, write));
    uint8_t byte;
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(PARTITION_PKG_1, size - 4096, &byte, 1));
    TEST_ASSERT_EQUAL(0, byte);
    char *kv[] = {
        "kv_set",
        "0x70",
        "42",
    };
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, benchKvSet(3, kv));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_real_storage_cross_sector_text_and_restart_console_results);
    RUN_TEST(test_real_invalid_tail_write_keeps_previous_flash_and_secret_is_not_generic_kv);
    return UNITY_END();
}
