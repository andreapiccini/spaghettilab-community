#pragma once
#include <stdint.h>
typedef struct
{
    uint32_t enabled;
    uint32_t lastCounter;
    uint32_t clockBefore;
    uint32_t clockAfter;
    uint32_t clockValue;
    uint32_t waitSequence;
    uint32_t liveSequence[4];
    uint32_t liveCycles[4];
    uint32_t capturedSequence[4];
    uint32_t capturedCycles[4];
    uint32_t capturedWaitSequence;
    uint32_t currentPhase;
    uint32_t capturedPhase;
    uint32_t pollBefore;
    uint32_t pollAfter;
    uint32_t capturedPollBefore;
    uint32_t capturedPollAfter;
} HalNativeTimerState;
#define HAL_NATIVE_TIMER_REPORT_WORDS 666
