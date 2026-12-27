#include <pthread.h>
#include <stdatomic.h>
#include "unity.h"
#include "../../platform/syscall_trace_private.h"
static SyscallPublication publication;
static atomic_uint done;

void setUp(void)
{
    atomic_init(&publication.sequence, 0);
    atomic_init(&publication.meta, 0);
    atomic_init(&publication.pc, 0);
    atomic_init(&done, 0);
}

void tearDown(void)
{
}

static void *writer(void *arg)
{
    (void)arg;

    for (uint32_t n = 1; n <= 100000; ++n)
    {
        syscallPublish(&publication, n, ~n);
        syscallPublish(&publication, 0, 0);
    }
    atomic_store(&done, 1);
    return 0;
}

static void test_real_concurrent_publication_never_exposes_mixed_context(void)
{
    pthread_t thread;
    TEST_ASSERT_EQUAL(0, pthread_create(&thread, 0, writer, 0));
    uint32_t valid = 0;

    do
    {
        uint32_t before = atomic_load(&publication.sequence);
        uint32_t meta = 0;
        uint32_t pc = 0;
        if (syscallSnapshot(&publication, before, &meta, &pc))
        {
            uint32_t selectedExpected;
            if (meta)
            {
                selectedExpected = ~meta;
            }
            else
            {
                selectedExpected = 0;
            }
            TEST_ASSERT_EQUAL_UINT32(selectedExpected, pc);
            ++valid;
        }
    } while (!atomic_load(&done));
    TEST_ASSERT_EQUAL(0, pthread_join(thread, 0));
    TEST_ASSERT_GREATER_THAN(0, valid);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_real_concurrent_publication_never_exposes_mixed_context);
    return UNITY_END();
}
