#ifndef SBB_NATIVE_CLOCK_PROBE_H
#define SBB_NATIVE_CLOCK_PROBE_H
#include "hal_platform_services.h"
#include "esp_cpu.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

typedef struct
{
    uint32_t begin;
    uint32_t end;
    uint32_t low;
    uint32_t high;
    uint32_t polls;
    uint32_t retries;
    uint32_t sequence;
    uint32_t scope;
    uint32_t callerBegin;
    uint32_t callerEnd;
    uint32_t callerPc;
} NativeClockRead;

int64_t hal_native_timer_clock_read(void);

extern NativeClockRead sbb_native_clock_ring[32];
extern uint32_t sbb_native_clock_cursor;
extern TaskHandle_t sbb_native_clock_task;
extern TaskHandle_t volatile pxCurrentTCBs[configNUM_CORES];
extern unsigned port_interruptNesting[portNUM_PROCESSORS];

static inline __attribute__((always_inline)) int nativeClockProbeOwner(void)
{
    return sbb_native_timer_state.enabled && esp_cpu_get_core_id() == 1 &&
           pxCurrentTCBs[1] == sbb_native_clock_task && !port_interruptNesting[1];
}
#endif
