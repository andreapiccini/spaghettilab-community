#include "unity.h"
#include "test_support.h"
#include "vm_timing_probe.h"
#include "diagnostics.h"
#include "scheduler.h"
#include "interpreter.h"
#include "internal_bus.h"
#include "sim_control.h"
#include "hal_platform_services.h"
#include "error_codes.h"
#include "system_tables.h"
#include "services_sbp.h"
void setUp(void) {test_reset_all();diagnostics_init(0);internal_bus_init();interpreter_init();scheduler_init(NULL);}
void tearDown(void) {}
#if defined(SBB_DIAG_VM_TIMING) && SBB_DIAG_VM_TIMING
static void load(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,interpreter_load(services_sbp,sizeof services_sbp));
    for(uint8_t i=0;i<7;i++) {ProtothreadContext *ctx;interpreter_context(i,&ctx);ctx->state=PT_DONE;}
}
static void timer(uint64_t due)
{
    interpreter_reset_context(0);ProtothreadContext *ctx;interpreter_context(0,&ctx);
    ctx->state=PT_WAITING;ctx->wait_reason=WAIT_TIME;ctx->wake_us=due;
}
static unsigned packets(LogRecord *out)
{
    LogRecord all[64];uint16_t n;uint32_t next;diagnostics_read(0,all,64,&n,&next);unsigned used=0;
    for(unsigned i=0;i<n;i++)if(all[i].message_id>=0xF094 && all[i].message_id<=0xF097)out[used++]=all[i];
    return used;
}
static void sample(uint32_t queue,uint32_t maintenance,uint64_t due)
{
    timer(due);vm_timing_probe_wait(1000);sim_advance_us(queue);vm_timing_probe_return(HAL_TIMEOUT);
    sim_advance_us(maintenance);vm_timing_probe_scheduler();scheduler_round();vm_timing_probe_end();
}
static void test_worst_sample_and_max_four_records_per_second(void)
{
    load();vm_timing_probe_init();sample(100,50,100);sample(100,250,250);
    LogRecord out[32];TEST_ASSERT_EQUAL(0,packets(out));sim_advance_us(1000000);vm_timing_probe_end();
    TEST_ASSERT_EQUAL(4,packets(out));TEST_ASSERT_EQUAL(250,(uint32_t)out[0].arg1);
    TEST_ASSERT_EQUAL(150,(uint32_t)out[1].arg0);TEST_ASSERT_EQUAL(250,(uint32_t)out[1].arg1);
    TEST_ASSERT_EQUAL(500,(uint32_t)out[2].arg0);TEST_ASSERT_EQUAL(500,(uint32_t)out[3].arg0);
    vm_timing_probe_end();TEST_ASSERT_EQUAL(4,packets(out));
}
static void test_gate_off_has_no_records(void)
{
    load();vm_timing_probe_init();diagnostics_set_level(LOG_SOURCE_SCHEDULER,LOG_WARNING);
    sample(1000000,1,1);LogRecord out[32];TEST_ASSERT_EQUAL(0,packets(out));
}
static void test_epoch_change_is_declared_missing(void)
{
    load();vm_timing_probe_init();vm_timing_probe_wait(1000);sim_advance_us(100);
    vm_timing_probe_return(HAL_TIMEOUT);load();timer(100);vm_timing_probe_scheduler();scheduler_round();
    sim_advance_us(1000000);vm_timing_probe_end();LogRecord out[32];TEST_ASSERT_EQUAL(4,packets(out));
    TEST_ASSERT_EQUAL(3,(uint32_t)out[0].arg0&3);TEST_ASSERT_TRUE((uint32_t)out[0].arg0&(1u<<14));
}
static void test_clock_wrap_and_zero_deadline_is_real(void)
{
    load();vm_timing_probe_init();sim_advance_us(UINT64_MAX-49);sample(100,50,0);
    sim_advance_us(1000000);vm_timing_probe_end();LogRecord out[32];TEST_ASSERT_EQUAL(4,packets(out));
    TEST_ASSERT_EQUAL(0,(uint32_t)out[0].arg1);TEST_ASSERT_EQUAL(0,(uint32_t)out[0].arg0&3);
    TEST_ASSERT_FALSE((uint32_t)out[0].arg0&(1u<<14));
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_DIAG_VM_TIMING) && SBB_DIAG_VM_TIMING
    RUN_TEST(test_worst_sample_and_max_four_records_per_second);
    RUN_TEST(test_gate_off_has_no_records);RUN_TEST(test_epoch_change_is_declared_missing);
    RUN_TEST(test_clock_wrap_and_zero_deadline_is_real);
#else
    LogRecord out[4];uint16_t n;uint32_t next;diagnostics_read(0,out,4,&n,&next);TEST_ASSERT_EQUAL(0,n);
#endif
    return UNITY_END();
}
