/** HLT-02: exact boundaries, both heaps, event contract and live watchdog. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "health_supervisor.h"
#include "hal_system.h"
#include "diagnostics.h"
#include "internal_bus.h"
#include "system_tables.h"
#include "sim_control.h"
#include "error_codes.h"
static uint8_t subscriber;
void setUp(void)
{
    test_reset_all();diagnostics_init(0);internal_bus_init();
    TEST_ASSERT_EQUAL(ERR_OK,internal_bus_add_subscriber(LOG_SOURCE_HEALTH_SUPERVISOR,SUBSCRIBER_PROTOTHREAD,NULL,&subscriber));
    TEST_ASSERT_EQUAL(ERR_OK,internal_bus_subscribe(TOPIC_HEALTH_WARNING,subscriber,NULL));
}
void tearDown(void) {}
static ErrorCode tick(void) {sim_advance_us(1000000);return health_supervisor_round();}
static float value(uint16_t topic)
{
    uint8_t bytes[8],size;uint64_t when;Quality quality;float result;
    TEST_ASSERT_EQUAL(ERR_OK,internal_bus_read(topic,bytes,&size,&when,&quality));TEST_ASSERT_EQUAL(4,size);
    TEST_ASSERT_EQUAL(QUALITY_GOOD,quality);memcpy(&result,bytes,4);return result;
}
static void event(uint16_t code,int32_t percent)
{
    Event item;TEST_ASSERT_EQUAL(ERR_OK,internal_bus_next_event(subscriber,&item));TEST_ASSERT_EQUAL(6,item.len);
    TEST_ASSERT_EQUAL(code,item.data[0]|(uint16_t)item.data[1]<<8);
    uint32_t n=0;for(unsigned i=0;i<4;++i)n|=(uint32_t)item.data[2+i]<<(8*i);TEST_ASSERT_EQUAL(percent,(int32_t)n);
}
static void empty(void) {Event item;TEST_ASSERT_EQUAL(BUS_EMPTY,internal_bus_next_event(subscriber,&item));}
static void test_internal_pressure_is_not_hidden_by_free_psram(void)
{
    sim_set_memory_free(200u*1024u*15/100,2u*1024u*1024u);
    TEST_ASSERT_EQUAL(ERR_OK,tick());TEST_ASSERT_FLOAT_WITHIN(0.001f,85,value(TOPIC_MEMORY_USED));event(LOG_MSG_MEMORY_PRESSURE,85);
    TEST_ASSERT_EQUAL(ERR_OK,tick());empty(); /* no repeated warning storm */
    sim_set_memory_free(200u*1024u,2u*1024u*1024u);TEST_ASSERT_EQUAL(ERR_OK,tick());event(LOG_MSG_MEMORY_PRESSURE,0);
    TEST_ASSERT_FALSE(sim_watchdog_fired());TEST_ASSERT_FALSE(sim_restart_requested());
}
static void test_exact_boundaries_and_fractional_event_rounding(void)
{
    sim_set_memory_total(1000,0);sim_set_memory_free(200,0);TEST_ASSERT_EQUAL(ERR_OK,health_supervisor_init());
    TEST_ASSERT_EQUAL(ERR_OK,tick());empty();
    sim_set_memory_free(199,0);TEST_ASSERT_EQUAL(ERR_OK,tick());event(LOG_MSG_MEMORY_PRESSURE,81);
    sim_set_memory_free(50,0);TEST_ASSERT_EQUAL(ERR_OK,tick());empty(); /* exactly95 remains warning */
    sim_set_memory_free(49,0);TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,tick());event(SYS_OUT_OF_MEMORY,96);
    TEST_ASSERT_FALSE(health_supervisor_is_stopping());TEST_ASSERT_FALSE(sim_restart_requested());
}
static void test_psram_critical_and_error_log_then_recovery(void)
{
    sim_set_memory_free(200u*1024u,0);TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,tick());event(SYS_OUT_OF_MEMORY,100);
    TEST_ASSERT_EQUAL_FLOAT(100,value(TOPIC_MEMORY_USED));
    LogRecord records[4];uint16_t count;uint32_t next;diagnostics_read(0,records,4,&count,&next);
    TEST_ASSERT_EQUAL(1,count);TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,records[0].message_id);TEST_ASSERT_EQUAL(LOG_ERROR,records[0].level_boot&3);
    sim_set_memory_free(200u*1024u,2u*1024u*1024u);TEST_ASSERT_EQUAL(ERR_OK,tick());event(LOG_MSG_MEMORY_PRESSURE,0);
}
static void test_cpu_pressure_is_diagnostic_and_does_not_restart(void)
{
    sim_set_cpu_load(85);TEST_ASSERT_EQUAL(ERR_OK,tick());event(LOG_MSG_CPU_PRESSURE,85);TEST_ASSERT_EQUAL_FLOAT(85,value(TOPIC_CPU_LOAD));
    sim_set_cpu_load(96);TEST_ASSERT_EQUAL(ERR_OK,tick());event(LOG_MSG_CPU_PRESSURE,96);
    sim_set_cpu_load(0);TEST_ASSERT_EQUAL(ERR_OK,tick());event(LOG_MSG_CPU_PRESSURE,0);
    TEST_ASSERT_FALSE(sim_watchdog_fired());TEST_ASSERT_FALSE(health_supervisor_is_stopping());
}
static void test_capacity_math_and_poll_period(void)
{
    sim_set_memory_total(UINT32_MAX,0);sim_set_memory_free(0,0);TEST_ASSERT_EQUAL(ERR_OK,health_supervisor_init());
    sim_advance_us(999999);TEST_ASSERT_EQUAL(ERR_OK,health_supervisor_round());empty();
    sim_advance_us(1);TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,health_supervisor_round());event(SYS_OUT_OF_MEMORY,100);
    sim_set_memory_total(1000,0);sim_set_memory_free(UINT32_MAX,0);TEST_ASSERT_EQUAL(ERR_OK,health_supervisor_init());
    TEST_ASSERT_EQUAL(ERR_OK,tick());TEST_ASSERT_EQUAL_FLOAT(0,value(TOPIC_MEMORY_USED));
    sim_set_memory_total(0,0);TEST_ASSERT_EQUAL(HAL_IO,health_supervisor_init());
}
int main(void)
{
    UNITY_BEGIN();RUN_TEST(test_internal_pressure_is_not_hidden_by_free_psram);
    RUN_TEST(test_exact_boundaries_and_fractional_event_rounding);RUN_TEST(test_psram_critical_and_error_log_then_recovery);
    RUN_TEST(test_cpu_pressure_is_diagnostic_and_does_not_restart);RUN_TEST(test_capacity_math_and_poll_period);return UNITY_END();
}
