#include <assert.h>
#include <stdint.h>
#include OBSERVER_SOURCE
int main(void)
{
    hal_native_timer_reset();
    for (uint32_t i = 1; i <= 4096; i++)
    {
        uint32_t cycles = i * 240000u;
        uint32_t extra = i % 40u + 1u;
        sbb_native_timer_state.clockBefore = cycles;
        sbb_native_timer_state.clockAfter = cycles + 240u;
        sbb_native_timer_state.clockValue = i * 1000u + extra;
        sbb_native_timer_state.capturedWaitSequence = i;
        for (unsigned k = 0; k < 4; k++)
        {
            sbb_native_timer_state.capturedCycles[k] = cycles - (4u - k) * 240u;
            sbb_native_timer_state.capturedSequence[k] = i;
        }
        hal_native_timer_sample(i, i * 1000u + extra, (int32_t)extra, 0);
    }
    hal_native_timer_stop();
    uint32_t word;
    assert(hal_native_timer_report_word(2, &word) && word == 4096);
    assert(hal_native_timer_report_word(665, &word));
    assert(!hal_native_timer_report_word(666, &word));
    return 0;
}
