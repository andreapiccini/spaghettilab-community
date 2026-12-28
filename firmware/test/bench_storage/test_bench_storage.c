/** Actual storage diagnostic bodies, bounded NOR/retained HAL model. */
#include <string.h>
#include "unity.h"
#include "bench.h"
#include "hal_storage.h"
#include "error_codes.h"
static uint8_t flash[3 * 4096];
static uint8_t rtc[256];
static uint8_t kv[64];
static uint8_t *retainedPointer;
static uint32_t retainedSize;
static uint32_t erasedOffset;
static uint32_t erasedLength;
static uint16_t keySeen;
static uint16_t kvLength;
static unsigned reads;
static unsigned erases;
static unsigned writes;
static unsigned sets;
static unsigned kvGetCalls;
static unsigned boots;
static unsigned retainedCalls;
static ErrorCode readError;
static ErrorCode eraseError;
static ErrorCode writeError;
static ErrorCode kvError;
static ErrorCode retainedError;
static ErrorCode bootError;

void setUp(void)
{
    memset(flash, 0, sizeof flash);
    memset(rtc, 0xa5, sizeof rtc);
    memset(kv, 0, sizeof kv);
    retainedPointer = rtc;
    retainedSize = sizeof rtc;
    kvLength = 4;
    reads = erases = writes = sets = kvGetCalls = boots = retainedCalls = 0;
    readError = eraseError = writeError = kvError = retainedError = bootError = ERR_OK;
}

void tearDown(void)
{
}

static ErrorCode range(PartitionId p, uint32_t off, uint32_t n)
{
    if ((unsigned)p > PARTITION_FW_1)
    {
        return HAL_UNKNOWN_ID;
    }
    if ((uint64_t)off + n > sizeof flash)
    {
        return HAL_INVALID_PARAM;
    }
    else
    {
        return ERR_OK;
    }
}

ErrorCode hal_storage_read(PartitionId p, uint32_t off, uint8_t *data, uint32_t n)
{
    ++reads;
    if (readError)
    {
        return readError;
    }
    ErrorCode e = range(p, off, n);
    if (e)
    {
        return e;
    }
    memcpy(data, flash + off, n);
    return ERR_OK;
}

ErrorCode hal_storage_erase(PartitionId p, uint32_t off, uint32_t n)
{
    ++erases;
    erasedOffset = off;
    erasedLength = n;
    if (eraseError)
    {
        return eraseError;
    }
    ErrorCode e = range(p, off, n);
    if (e)
    {
        return e;
    }
    TEST_ASSERT_EQUAL(0, off % 4096);
    TEST_ASSERT_EQUAL(0, n % 4096);
    memset(flash + off, 255, n);
    return ERR_OK;
}

ErrorCode hal_storage_write(PartitionId p, uint32_t off, const uint8_t *data, uint32_t n)
{
    ++writes;
    if (writeError)
    {
        return writeError;
    }
    ErrorCode e = range(p, off, n);
    if (e)
    {
        return e;
    }

    for (uint32_t i = 0; i < n; ++i)
    {
        if (data[i] & ~flash[off + i])
        {
            return HAL_IO;
        }
    }

    for (uint32_t i = 0; i < n; ++i)
    {
        flash[off + i] &= data[i];
    }
    return ERR_OK;
}

ErrorCode hal_kv_set(uint16_t key, const uint8_t *data, uint16_t n)
{
    ++sets;
    keySeen = key;
    if (kvError)
    {
        return kvError;
    }
    if (key == 0x70)
    {
        return HAL_NOT_SUPPORTED;
    }
    TEST_ASSERT_EQUAL(4, n);
    memcpy(kv, data, n);
    kvLength = n;
    return ERR_OK;
}

ErrorCode hal_kv_get(uint16_t key, uint8_t *data, uint16_t max, uint16_t *n)
{
    ++kvGetCalls;
    keySeen = key;
    if (kvError)
    {
        return kvError;
    }
    TEST_ASSERT_EQUAL(64, max);
    size_t selectedLength;
    if (kvLength > max)
    {
        selectedLength = max;
    }
    else
    {
        selectedLength = kvLength;
    }
    memcpy(data, kv, selectedLength);
    *n = kvLength;
    return ERR_OK;
}

ErrorCode hal_retained(uint8_t **zone, uint32_t *size)
{
    ++retainedCalls;
    if (retainedError)
    {
        return retainedError;
    }
    *zone = retainedPointer;
    *size = retainedSize;
    return ERR_OK;
}

ErrorCode hal_boot_info(uint8_t *slot, uint8_t *trial, uint8_t *failed)
{
    ++boots;
    if (bootError)
    {
        return bootError;
    }
    *slot = 1;
    *trial = 1;
    *failed = 0;
    return ERR_OK;
}

static ErrorCode kv_set(char *key, char *value)
{
    char *a[] = {
        "kv_set",
        key,
        value,
    };
    return benchKvSet(3, a);
}

static ErrorCode part_write(char *p, char *off, char *text)
{
    char *a[] = {
        "part_write",
        p,
        off,
        text,
    };
    return benchPartWrite(4, a);
}

static ErrorCode part_read(char *p, char *off, char *n)
{
    char *a[] = {
        "part_read",
        p,
        off,
        n,
    };
    return benchPartRead(4, a);
}

static ErrorCode retained_write(char *text)
{
    char *a[] = {
        "retained_write",
        text,
    };
    return benchRetainedWrite(2, a);
}

static ErrorCode retained_read(void)
{
    char *a[] = {"retained_read"};
    return benchRetainedRead(1, a);
}

static void test_invalid_inputs_never_modify_storage(void)
{
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, kv_set("65536", "42"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, kv_set("1", "4294967296"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, kv_set("1", "-1"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, part_write("6", "0", "ciao"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, part_write("1", "12bad", "ciao"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, part_write("1", "0", ""));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, part_read("1", "0", "65"));
    TEST_ASSERT_EQUAL(0, sets + reads + erases + writes);
}

static void test_kv_exact_little_endian_and_hal_errors(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, kv_set("0x11", "42"));
    TEST_ASSERT_EQUAL(0x11, keySeen);
    uint8_t expected[4] = {
        42,
        0,
        0,
        0,
    };
    TEST_ASSERT_EQUAL_MEMORY(expected, kv, 4);
    char *a[] = {
        "kv_get",
        "0x11",
    };
    TEST_ASSERT_EQUAL(ERR_OK, benchKvGet(2, a));
    TEST_ASSERT_EQUAL(ERR_OK, kv_set("65535", "4294967295"));

    for (unsigned i = 0; i < 4; ++i)
    {
        TEST_ASSERT_EQUAL(255, kv[i]);
    }
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, kv_set("0x70", "1"));
    TEST_ASSERT_EQUAL(0x70, keySeen);
    kvError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, kv_set("1", "1"));
    TEST_ASSERT_EQUAL(HAL_IO, benchKvGet(2, a));
    kvError = ERR_OK;
    kvLength = 65;
    TEST_ASSERT_EQUAL(HAL_IO, benchKvGet(2, a));
}

static void test_cross_sector_text_erases_both_sectors_and_no_third(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, part_write("1", "4094", "ciao"));
    TEST_ASSERT_EQUAL(1, reads);
    TEST_ASSERT_EQUAL(1, erases);
    TEST_ASSERT_EQUAL(0, erasedOffset);
    TEST_ASSERT_EQUAL(8192, erasedLength);
    TEST_ASSERT_EQUAL_MEMORY("ciao", flash + 4094, 4);
    TEST_ASSERT_EQUAL(255, flash[0]);
    TEST_ASSERT_EQUAL(255, flash[8191]);
    TEST_ASSERT_EQUAL(0, flash[8192]);
    TEST_ASSERT_EQUAL(ERR_OK, part_read("1", "4094", "4"));
}

static void test_out_of_range_preflight_cannot_erase_a_valid_prefix(void)
{
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, part_write("1", "12287", "ciao"));
    TEST_ASSERT_EQUAL(1, reads);
    TEST_ASSERT_EQUAL(0, erases + writes);
    TEST_ASSERT_EQUAL(0, flash[8192]);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, part_write("1", "4294967295", "ciao"));
    TEST_ASSERT_EQUAL(1, reads);
    TEST_ASSERT_EQUAL(0, erases + writes);
}

static void test_read_erase_and_write_errors_stop_without_retry(void)
{
    readError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, part_write("1", "0", "ciao"));
    TEST_ASSERT_EQUAL(0, erases + writes);
    readError = ERR_OK;
    eraseError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, part_write("1", "0", "ciao"));
    TEST_ASSERT_EQUAL(0, writes);
    eraseError = ERR_OK;
    writeError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, part_write("1", "0", "ciao"));
    TEST_ASSERT_EQUAL(1, writes);
    TEST_ASSERT_EQUAL(255, flash[0]);
}

static void test_single_sector_acceptance_and_read_limit(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, part_write("1", "0", "ciao"));
    TEST_ASSERT_EQUAL(4096, erasedLength);
    TEST_ASSERT_EQUAL_MEMORY("ciao", flash, 4);
    TEST_ASSERT_EQUAL(ERR_OK, part_read("1", "0", "4"));
    TEST_ASSERT_EQUAL(ERR_OK, part_read("1", "0", "64"));
    readError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, part_read("1", "0", "4"));
}

static void test_retained_bounds_and_guards(void)
{
    retainedSize = 3;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, retained_write("abc"));
    TEST_ASSERT_EQUAL(0xa5, rtc[0]);
    TEST_ASSERT_EQUAL(ERR_OK, retained_write("ab"));
    TEST_ASSERT_EQUAL(2, rtc[0]);
    TEST_ASSERT_EQUAL_MEMORY("ab", rtc + 1, 2);
    TEST_ASSERT_EQUAL(0xa5, rtc[3]);
    TEST_ASSERT_EQUAL(ERR_OK, retained_read());
    rtc[0] = 3;
    TEST_ASSERT_EQUAL(HAL_IO, retained_read());
    retainedSize = 0;
    TEST_ASSERT_EQUAL(HAL_IO, retained_read());
    TEST_ASSERT_EQUAL(HAL_IO, retained_write("a"));
    retainedPointer = NULL;
    retainedSize = 256;
    TEST_ASSERT_EQUAL(HAL_IO, retained_write("a"));
    TEST_ASSERT_EQUAL(HAL_IO, retained_read());
}

static void test_retained_maximum_and_corrupt_length(void)
{
    char text[252];
    memset(text, 'x', sizeof text);
    text[250] = 0;
    TEST_ASSERT_EQUAL(ERR_OK, retained_write(text));
    TEST_ASSERT_EQUAL(250, rtc[0]);
    TEST_ASSERT_EQUAL(0xa5, rtc[251]);
    TEST_ASSERT_EQUAL(ERR_OK, retained_read());
    text[250] = 'x';
    text[251] = 0;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, retained_write(text));
    TEST_ASSERT_EQUAL(250, rtc[0]);
    rtc[0] = 251;
    TEST_ASSERT_EQUAL(HAL_IO, retained_read());
    retainedError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, retained_read());
    TEST_ASSERT_EQUAL(HAL_IO, retained_write("abc"));
}

static void test_boot_info_errors_and_argument_counts(void)
{
    char *a[] = {
        "boot_info",
        "extra",
    };
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, benchBootInfo(2, a));
    TEST_ASSERT_EQUAL(0, boots);
    TEST_ASSERT_EQUAL(ERR_OK, benchBootInfo(1, a));
    bootError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, benchBootInfo(1, a));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, benchRetainedRead(2, a));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, benchKvSet(2, a));
}

/* Use exactly the wrapper included by both production platform backends. */
#include "../../platform/storage_fence.inc"

typedef struct
{
    uint8_t denied;
    uint8_t revokeAfterAdmission;
    unsigned admitted;
    unsigned completed;
    ErrorCode result;
} FenceProbe;

static ErrorCode probeBegin(void *context)
{
    FenceProbe *probe = context;
    if (probe->denied)
    {
        return HAL_FORBIDDEN;
    }
    ++probe->admitted;
    if (probe->revokeAfterAdmission)
    {
        probe->denied = 1;
    }
    return ERR_OK;
}

static void probeEnd(void *context, ErrorCode result)
{
    FenceProbe *probe = context;
    ++probe->completed;
    probe->result = result;
}

static void test_fence_revocation_allows_only_already_admitted_operation(void)
{
    FenceProbe probe = {0};
    probe.revokeAfterAdmission = 1;
    flash[0] = 255;
    HalStorageFence fence = {probeBegin, probeEnd, &probe};
    const uint8_t data[] = {42};
    TEST_ASSERT_EQUAL(ERR_OK,
                      hal_storage_write_fenced(PARTITION_PKG_0, 0, data, sizeof data, &fence));
    TEST_ASSERT_EQUAL(1, writes);
    TEST_ASSERT_EQUAL(1, probe.admitted);
    TEST_ASSERT_EQUAL(1, probe.completed);
    TEST_ASSERT_EQUAL(42, flash[0]);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN,
                      hal_storage_write_fenced(PARTITION_PKG_0, 1, data, sizeof data, &fence));
    TEST_ASSERT_EQUAL(1, writes);
    TEST_ASSERT_EQUAL(1, probe.completed);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, hal_storage_erase_fenced(PARTITION_PKG_0, 0, 4096, &fence));
    TEST_ASSERT_EQUAL(0, erases);
}

static void test_fence_backend_failure_releases_reservation_once(void)
{
    FenceProbe probe = {0};
    HalStorageFence fence = {probeBegin, probeEnd, &probe};
    writeError = HAL_IO;
    const uint8_t data[] = {42};
    TEST_ASSERT_EQUAL(HAL_IO,
                      hal_storage_write_fenced(PARTITION_PKG_0, 0, data, sizeof data, &fence));
    TEST_ASSERT_EQUAL(1, probe.admitted);
    TEST_ASSERT_EQUAL(1, probe.completed);
    TEST_ASSERT_EQUAL(HAL_IO, probe.result);
    TEST_ASSERT_EQUAL(0, flash[0]);
}

int main(int argc, char **argv)
{
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_fence_revocation_allows_only_already_admitted_operation);
    RUN_TEST(test_fence_backend_failure_releases_reservation_once);
    if (argc > 1)
    {
        RUN_TEST(test_invalid_inputs_never_modify_storage);
        RUN_TEST(test_cross_sector_text_erases_both_sectors_and_no_third);
        return UNITY_END();
    }
    RUN_TEST(test_invalid_inputs_never_modify_storage);
    RUN_TEST(test_kv_exact_little_endian_and_hal_errors);
    RUN_TEST(test_cross_sector_text_erases_both_sectors_and_no_third);
    RUN_TEST(test_out_of_range_preflight_cannot_erase_a_valid_prefix);
    RUN_TEST(test_read_erase_and_write_errors_stop_without_retry);
    RUN_TEST(test_single_sector_acceptance_and_read_limit);
    RUN_TEST(test_retained_bounds_and_guards);
    RUN_TEST(test_retained_maximum_and_corrupt_length);
    RUN_TEST(test_boot_info_errors_and_argument_counts);
    return UNITY_END();
}
