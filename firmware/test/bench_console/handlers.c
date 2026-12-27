/** HAL command seam for actual production table/loop tests. */
#include "bench.h"
ErrorCode fixture_command(const char *name, int argc, char **argv);
#define STUB(name)                                                                                 \
    ErrorCode name(int argc, char **argv)                                                          \
    {                                                                                              \
        return fixture_command(#name, argc, argv);                                                 \
    }
STUB(benchBootInfo)
STUB(benchBusReturnTime)
STUB(benchCanCount)
STUB(benchCanSend)
STUB(benchCanState)
STUB(benchCapture)
STUB(benchGates)
STUB(benchGatesRead)
STUB(bench_i2c)
STUB(bench_irq)
STUB(benchIrqStats)
STUB(benchKvGet)
STUB(benchKvSet)
STUB(benchLeds)
STUB(benchLedsRainbow)
STUB(benchMv)
STUB(benchOnewireReset)
STUB(benchPartRead)
STUB(benchPartWrite)
STUB(benchPinRead)
STUB(benchPinWrite)
STUB(benchPulseSquare)
STUB(bench_pwm)
STUB(benchPwmStop)
STUB(benchReason)
STUB(benchRef)
STUB(benchRestart)
STUB(benchRetainedRead)
STUB(benchRetainedWrite)
STUB(benchSample)
STUB(benchStream)
STUB(benchTime)
STUB(benchTimer)
STUB(benchWdtStarve)
