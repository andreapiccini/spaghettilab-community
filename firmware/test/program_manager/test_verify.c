/** Independent malformed-format and typed CFG tests. PRG-02 V1..V7. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "program_manager.h"
#include "device_registry.h"
#include "internal_bus.h"
#include "../../app/program_manager/verify_devices.h"
#include "crc32.h"
#include "isa.h"
#include "sim_control.h"
#include "error_codes.h"
#include "counter_sbp.h"
#include "verify_functions_sbp.h"
#include "control_sbp.h"
#include "verify_global_conflict_sbp.h"
#include "verify_recursive_sbp.h"
static uint8_t package[4096];
static uint32_t size;

static void u16(uint8_t *p, uint16_t n)
{
    p[0] = (uint8_t)n;
    p[1] = (uint8_t)(n >> 8);
}

static void u32(uint8_t *p, uint32_t n)
{
    for (unsigned i = 0; i < 4; i++)
    {
        p[i] = (uint8_t)(n >> (8 * i));
    }
}

static uint32_t rd(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void crc(void)
{
    u32(package + 12, crc32_update(0, package + 16, size - 16));
}

static ErrorCode verify(uint32_t *position)
{
    return program_manager_verify(package, size, position);
}

static void code(const uint8_t *bytes, unsigned len)
{
    static const unsigned widths[] = {
        16,
        8,
        8,
        8,
        12,
        8,
        4,
        1,
    };
    memset(package, 0, sizeof package);
    memcpy(package, "SBBP", 4);
    package[4] = 1;
    u16(package + 6, 1);
    size = 96 + len;
    u32(package + 8, size);

    for (unsigned i = 0; i < 8; i++)
    {
        uint32_t selectedN;
        if (i)
        {
            selectedN = 96;
        }
        else
        {
            selectedN = 80;
        }
        u32(package + 16 + 8 * i, selectedN);
        u16(package + 16 + 8 * i + 6, widths[i]);
    }
    u16(package + 20, 1);
    u16(package + 16 + 7 * 8 + 4, len);
    package[81] = 1;
    u32(package + 88, len);
    memcpy(package + 96, bytes, len);
    crc();
}

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_init());
    memcpy(package, counter_sbp, sizeof counter_sbp);
    size = sizeof counter_sbp;
}

void tearDown(void)
{
}

static void test_valid_packages_and_repeated_scratch_release(void)
{
    uint32_t at;

    for (unsigned i = 0; i < 100; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, verify(&at));
    }
    TEST_ASSERT_EQUAL(
        ERR_OK, program_manager_verify(verify_functions_sbp, sizeof verify_functions_sbp, &at));
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_verify(control_sbp, sizeof control_sbp, &at));
    TEST_ASSERT_EQUAL(
        ERR_OK, program_manager_verify(verify_recursive_sbp, sizeof verify_recursive_sbp, &at));
}

static void test_header_versions_crc_and_overlapping_sections(void)
{
    uint32_t at;
    package[0] ^= 1;
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
    package[0] ^= 1;
    package[4] = 2;
    TEST_ASSERT_EQUAL(PRG_INCOMPATIBLE, verify(&at));
    package[4] = 1;
    package[size - 1] ^= 1;
    TEST_ASSERT_EQUAL(PRG_INTEGRITY, verify(&at));
    package[size - 1] ^= 1;
    u32(package + 16 + 7 * 8, 80);
    crc();
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
}

static void test_bad_codes_jumps_and_indexes(void)
{
    uint32_t at;
    uint8_t bad[] = {0xff};
    code(bad, sizeof bad);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
    TEST_ASSERT_EQUAL(0, at);
    uint8_t jump[] = {
        OP_JMP,
        0xfe,
        0xff,
        OP_HALT,
    };
    code(jump, sizeof jump);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
    TEST_ASSERT_EQUAL(0, at);
    uint8_t local[] = {
        OP_LOAD_L,
        16,
        OP_HALT,
    };
    code(local, sizeof local);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
    uint8_t service[] = {
        OP_SYSCALL,
        0xff,
        0xff,
        OP_HALT,
    };
    code(service, sizeof service);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
    uint8_t missingTopic[] = {
        OP_PUSH_I32,
        0,
        3,
        0,
        0,
        OP_PUSH_I8,
        1,
        OP_SYSCALL,
        0,
        4,
        OP_HALT,
    };
    code(missingTopic, sizeof missingTopic);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
    uint8_t truncated[] = {
        OP_PUSH_I32,
        1,
    };
    code(truncated, sizeof truncated);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
}

static void test_stack_underflow_overflow_and_types(void)
{
    uint32_t at;
    uint8_t drop[] = {
        OP_DROP,
        OP_HALT,
    };
    code(drop, sizeof drop);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
    uint8_t pushes[67];

    for (unsigned i = 0; i < 33; i++)
    {
        pushes[2 * i] = OP_PUSH_I8;
        pushes[2 * i + 1] = 1;
    }
    pushes[66] = OP_HALT;
    code(pushes, sizeof pushes);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
    TEST_ASSERT_EQUAL(64, at);
    uint8_t wrong[] = {
        OP_PUSH_F32,
        0,
        0,
        0,
        0,
        OP_PUSH_I8,
        1,
        OP_ADD_I,
        OP_HALT,
    };
    code(wrong, sizeof wrong);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
    TEST_ASSERT_EQUAL(7, at);
    uint8_t branch[] = {
        OP_PUSH_I8,
        0,
        OP_JZ,
        2,
        0,
        OP_PUSH_I8,
        1,
        OP_HALT,
    };
    code(branch, sizeof branch);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
    uint8_t syscall[] = {
        OP_PUSH_F32,
        0,
        0,
        0,
        0,
        OP_SYSCALL,
        2,
        0,
        OP_HALT,
    };
    code(syscall, sizeof syscall);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
}

static void test_global_conflict_and_resource_permissions(void)
{
    uint32_t at;
    TEST_ASSERT_EQUAL(
        PRG_VERIFY_FAILED,
        program_manager_verify(verify_global_conflict_sbp, sizeof verify_global_conflict_sbp, &at));
    TEST_ASSERT_EQUAL(10, at);
    uint8_t globals[] = {
        OP_PUSH_I8,
        1,
        OP_STORE_G,
        0,
        OP_PUSH_F32,
        0,
        0,
        0,
        0,
        OP_STORE_G,
        0,
        OP_HALT,
    };
    code(globals, sizeof globals);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
    TEST_ASSERT_EQUAL(9, at);
    memcpy(package, counter_sbp, sizeof counter_sbp);
    size = sizeof counter_sbp;
    /* Replace the empty resources section with one entry in spare test space. */
    uint32_t off = size;
    size += 8;
    memset(package + off, 0, 8);
    package[off] = 1;
    package[off + 1] = 16;
    u16(package + off + 4, 0xffff);
    u32(package + 16 + 5 * 8, off);
    u16(package + 16 + 5 * 8 + 4, 1);
    u32(package + 8, size);
    crc();
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
    package[off] = 2;
    package[off + 1] = 0;
    u16(package + off + 2, 0x40);
    crc();
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
}

static void test_limits_and_mutated_inputs_do_not_escape_bounds(void)
{
    uint32_t at;
    uint32_t offset = rd(package + 16);
    u16(package + 20, 33);
    crc();
    TEST_ASSERT_NOT_EQUAL(ERR_OK, verify(&at));
    (void)offset;
    uint32_t seed = 0x5bb;

    for (unsigned i = 0; i < 300; i++)
    {
        memcpy(package, counter_sbp, sizeof counter_sbp);
        size = sizeof counter_sbp;
        seed = seed * 1664525u + 1013904223u;
        unsigned pos = seed % size;
        package[pos] ^= (uint8_t)(1u << (seed % 8));
        crc();
        (void)verify(&at);
    }
}

static void test_buffer_limits_and_maximum_code_workspace(void)
{
    uint32_t at;
    uint32_t off = size;
    memset(package + off, 0, 8);
    u32(package + off, 4097);
    size += 8;
    u32(package + 16 + 3 * 8, off);
    u16(package + 16 + 3 * 8 + 4, 1);
    u32(package + 8, size);
    crc();
    TEST_ASSERT_EQUAL(PRG_LIMITS, verify(&at));
    package[off + 4] = 1;
    u32(package + off, 768u * 1024u + 1u);
    crc();
    TEST_ASSERT_EQUAL(PRG_LIMITS, verify(&at));
    u32(package + off, 64);
    crc();
    TEST_ASSERT_EQUAL(ERR_OK, verify(&at));
    static uint8_t maximum[96 + 65535];
    static const unsigned widths[] = {
        16,
        8,
        8,
        8,
        12,
        8,
        4,
        1,
    };
    memset(maximum, 0, sizeof maximum);
    memcpy(maximum, "SBBP", 4);
    maximum[4] = 1;
    u16(maximum + 6, 1);
    u32(maximum + 8, sizeof maximum);

    for (unsigned i = 0; i < 8; i++)
    {
        uint32_t selectedN2;
        if (i)
        {
            selectedN2 = 96;
        }
        else
        {
            selectedN2 = 80;
        }
        u32(maximum + 16 + 8 * i, selectedN2);
        u16(maximum + 16 + 8 * i + 6, widths[i]);
    }
    u16(maximum + 20, 1);
    maximum[81] = 1;
    u32(maximum + 88, 65535);
    u16(maximum + 16 + 7 * 8 + 4, 65535);
    maximum[sizeof maximum - 1] = OP_HALT;
    u32(maximum + 12, crc32_update(0, maximum + 16, sizeof maximum - 16));
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_verify(maximum, sizeof maximum, &at));
}

static void test_type_pool_exhaustion_fails_closed_and_releases_scratch(void)
{
    uint8_t bytes[2048];
    unsigned n = 0;
    unsigned previous = 0;

    /* 128 distinct local-type states using one changed Gray-code bit. */
    for (unsigned i = 1; i <= 128; i++)
    {
        unsigned gray = i ^ (i >> 1);
        unsigned changed = gray ^ previous;
        unsigned local = 0;

        while (!(changed & (1u << local)))
        {
            local++;
        }
        if (gray & (1u << local))
        {
            bytes[n++] = OP_PUSH_F32;
            bytes[n++] = 0;
            bytes[n++] = 0;
            bytes[n++] = 128;
            bytes[n++] = 63;
        }
        else
        {
            bytes[n++] = OP_PUSH_I8;
            bytes[n++] = 0;
        }
        bytes[n++] = OP_STORE_L;
        bytes[n++] = (uint8_t)local;
        bytes[n++] = OP_JMP;
        bytes[n++] = 0;
        bytes[n++] = 0;
        previous = gray;
    }
    bytes[n++] = OP_HALT;
    code(bytes, n);
    uint32_t at;
    uint32_t before;
    uint32_t after;
    TEST_ASSERT_EQUAL(ERR_OK, verify(&at));
    simBigMemoryUsage(&before, NULL);
    simSetBigMemoryLimit(before + 10000);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, verify(&at));
    TEST_ASSERT_LESS_THAN(n, at);
    simBigMemoryUsage(&after, NULL);
    TEST_ASSERT_EQUAL(before, after);
    simSetBigMemoryLimit(0);
    TEST_ASSERT_EQUAL(ERR_OK, verify(&at));
}

static void test_demo_block_service_is_rejected_by_production_verifier(void)
{
    const uint8_t bytes[] = {
        OP_SYSCALL,
        0xf0,
        0xff,
        OP_HALT,
    };
    uint32_t at;
    code(bytes, sizeof bytes);
    TEST_ASSERT_EQUAL(PRG_VERIFY_FAILED, verify(&at));
}

static void test_known_device_literals_and_prospective_topology_are_checked(void)
{
    uint8_t bytes[] = {
        OP_PUSH_I8,
        7,
        OP_PUSH_I8,
        1,
        OP_PUSH_I8,
        0,
        OP_SYSCALL,
        0,
        9,
        OP_DROP,
        OP_DROP,
        OP_HALT,
    };
    code(bytes, sizeof bytes);
    uint32_t at;
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, verify(&at));
    TEST_ASSERT_EQUAL(6, at);
    DeviceDescription d = {
        .device_id = 7, .board = 1, .bus = 0xff, .address = 0xffff, .rows = {0xff, 0xff, 0xff}};
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(&d, 1, 1));
    TEST_ASSERT_EQUAL(ERR_OK, verify(&at));
    uint16_t ids[] = {7};
    TEST_ASSERT_EQUAL(ERR_OK, program_package_check_devices(package, size, ids, 1, &at));
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, program_package_check_devices(package, size, NULL, 0, &at));
    /* Loading another argument does not hide the first constant resource. */
    bytes[4] = OP_LOAD_L;
    bytes[5] = 0;
    code(bytes, sizeof bytes);
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, program_package_check_devices(package, size, NULL, 0, &at));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_known_device_literals_and_prospective_topology_are_checked);
    RUN_TEST(test_type_pool_exhaustion_fails_closed_and_releases_scratch);
    RUN_TEST(test_demo_block_service_is_rejected_by_production_verifier);
    RUN_TEST(test_buffer_limits_and_maximum_code_workspace);
    RUN_TEST(test_valid_packages_and_repeated_scratch_release);
    RUN_TEST(test_header_versions_crc_and_overlapping_sections);
    RUN_TEST(test_bad_codes_jumps_and_indexes);
    RUN_TEST(test_stack_underflow_overflow_and_types);
    RUN_TEST(test_global_conflict_and_resource_permissions);
    RUN_TEST(test_limits_and_mutated_inputs_do_not_escape_bounds);
    return UNITY_END();
}
