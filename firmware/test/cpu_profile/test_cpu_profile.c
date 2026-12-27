/** Diagnostic arithmetic and isolation from the existing CPU sampler. */
#include <string.h>
#include <stdio.h>
#include "entry.h"
#include "diagnostics.h"
#include "system_tables.h"
#include "unity.h"
#include "test_support.h"
#include "sim_control.h"
#include "hal_platform_services.h"
#include "hal_cpu_profile_window.h"

void setUp(void)
{
    test_reset_all();
}

void tearDown(void)
{
}

static void firstAndIndependentCores(void)
{
    HalCpuProfileAnchor a = {0};
    HalCpuProfileSnapshot s = {.elapsed_us = 123, .idle_us = {4, 5}};
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_cpu_profile_window(&a, 100, 10, 20, 32, &s));
    TEST_ASSERT_EQUAL_UINT64(123, s.elapsed_us);
    TEST_ASSERT_EQUAL(ERR_OK, hal_cpu_profile_window(&a, 1100, 110, 920, 32, &s));
    TEST_ASSERT_EQUAL_UINT64(1000, s.elapsed_us);
    TEST_ASSERT_EQUAL_UINT64(100, s.idle_us[0]);
    TEST_ASSERT_EQUAL_UINT64(900, s.idle_us[1]);
}

static void wrapAndInvalidReanchor(void)
{
    HalCpuProfileAnchor a = {0};
    HalCpuProfileSnapshot s = {0};
    TEST_ASSERT_EQUAL(HAL_BUSY,
                      hal_cpu_profile_window(&a, 10, UINT32_MAX - 49, UINT32_MAX - 99, 32, &s));
    TEST_ASSERT_EQUAL(ERR_OK, hal_cpu_profile_window(&a, 1010, 50, 100, 32, &s));
    TEST_ASSERT_EQUAL_UINT64(100, s.idle_us[0]);
    TEST_ASSERT_EQUAL_UINT64(200, s.idle_us[1]);
    HalCpuProfileSnapshot saved = s;
    TEST_ASSERT_EQUAL(HAL_IO, hal_cpu_profile_window(&a, 1020, 500, 101, 32, &s));
    TEST_ASSERT_EQUAL_MEMORY(&saved, &s, sizeof s);
    TEST_ASSERT_EQUAL(ERR_OK, hal_cpu_profile_window(&a, 1120, 510, 111, 32, &s));
    TEST_ASSERT_EQUAL_UINT64(10, s.idle_us[0]);
    TEST_ASSERT_EQUAL(HAL_IO, hal_cpu_profile_window(&a, 1, 0, 0, 32, &s));
    TEST_ASSERT_EQUAL(ERR_OK, hal_cpu_profile_window(&a, 101, 10, 20, 32, &s));
}

static void fullWrapSameTimeAndBadArguments(void)
{
    HalCpuProfileAnchor a = {0};
    HalCpuProfileSnapshot s = {0};
    TEST_ASSERT_EQUAL(HAL_BUSY,
                      hal_cpu_profile_window(&a, 0, UINT64_MAX - 9, UINT64_MAX - 19, 64, &s));
    TEST_ASSERT_EQUAL(ERR_OK, hal_cpu_profile_window(&a, 100, 10, 20, 64, &s));
    TEST_ASSERT_EQUAL_UINT64(20, s.idle_us[0]);
    TEST_ASSERT_EQUAL_UINT64(40, s.idle_us[1]);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_cpu_profile_window(&a, 100, 10, 20, 64, &s));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_cpu_profile_window(&a, 200, 0, 0, 16, &s));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_cpu_profile_window(&a, 200, 0, 0, 32, NULL));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_cpu_profile_window(NULL, 200, 0, 0, 32, &s));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_cpu_profile_window(&(HalCpuProfileAnchor){0}, 0, 0, 0, 32, &s));
    a = (HalCpuProfileAnchor){.sampled = 1};
    TEST_ASSERT_EQUAL(HAL_IO, hal_cpu_profile_window(&a, UINT64_C(0x100000000), 0, 0, 32, &s));
}

static void backendIsolationAndOffContract(void)
{
    HalCpuProfileSnapshot s = {.elapsed_us = 123};
    uint8_t load = 0;
    simSetCpuLoad(25);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_cpu_profile_read(NULL));
    TEST_ASSERT_EQUAL(ERR_OK, hal_cpu_load(&load));
    TEST_ASSERT_EQUAL(25, load);
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_cpu_profile_read(&s));
    TEST_ASSERT_EQUAL_UINT64(123, s.elapsed_us);
    simAdvanceUs(2000000);
    TEST_ASSERT_EQUAL(ERR_OK, hal_cpu_profile_read(&s));
    TEST_ASSERT_EQUAL_UINT64(2000000, s.elapsed_us);
    TEST_ASSERT_EQUAL_UINT64(1500000, s.idle_us[0]);
    TEST_ASSERT_EQUAL_UINT64(1500000, s.idle_us[1]);
#else
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, hal_cpu_profile_read(&s));
    TEST_ASSERT_EQUAL_UINT64(123, s.elapsed_us);
#endif
    TEST_ASSERT_EQUAL(ERR_OK, hal_cpu_load(&load));
    TEST_ASSERT_EQUAL(25, load);
}
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
static void realContextProfileRecords(void)
{
    static uint8_t regs[16];
    memset(regs, 0, sizeof regs);
    regs[4] = 0x0a;
    regs[5] = 0x50;
    regs[8] = 6;
    regs[9] = 0x40;
    TEST_ASSERT_EQUAL(ERR_OK, simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, regs, sizeof regs));
    simAddBackboneExpanders();
    firmware_start();

    while (hal_time_us() < 6500000)
    {
        simAdvanceUs(1000);

        for (unsigned n = 0; n < 4; ++n)
        {
            simStep(CONTEXT_SAFETY);
            simStep(CONTEXT_RUNTIME);
        }
        simStep(CONTEXT_COMM);
        simStep(CONTEXT_CAN);
        simStep(CONTEXT_SYSTEM);
    }
    TEST_ASSERT_FALSE(simRestartRequested());
    LogRecord records[512];
    uint16_t count;
    uint32_t next;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read(0, records, 512, &count, &next));
    unsigned owners = 0;
    uint32_t times[64];
    unsigned nr = 0;

    for (unsigned n = 0; n < count; ++n)
    {
        LogRecord *v = &records[n];
        if (v->message_id == LOG_MSG_CPU_PROFILE_WINDOW)
        {
            TEST_ASSERT_GREATER_OR_EQUAL(2000000, v->arg1);
            owners |= 1u << (v->arg0 & 3);
        }
        if (v->message_id >= 0xf070 && v->message_id <= 0xf077)
        {
            TEST_ASSERT_LESS_THAN(64, nr);
            times[nr++] = v->time_ms;
        }
    }
    TEST_ASSERT_EQUAL(7, owners);

    for (unsigned i = 0; i < nr; ++i)
    {
        unsigned within = 0;

        for (unsigned j = 0; j < nr; ++j)
        {
            if ((uint32_t)(times[j] - times[i]) < 1000)
            {
                ++within;
            }
        }
        TEST_ASSERT_LESS_OR_EQUAL(8, within);
    }
    FILE *f = fopen("cpu-profile-sim-logs.bin", "wb");
    TEST_ASSERT_NOT_NULL(f);
    TEST_ASSERT_EQUAL(count, fwrite(records, sizeof *records, count, f));
    TEST_ASSERT_EQUAL(0, fclose(f));
}
#endif
int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(firstAndIndependentCores);
    RUN_TEST(wrapAndInvalidReanchor);
    RUN_TEST(fullWrapSameTimeAndBadArguments);
    RUN_TEST(backendIsolationAndOffContract);
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    RUN_TEST(realContextProfileRecords);
#endif
    return UNITY_END();
}
