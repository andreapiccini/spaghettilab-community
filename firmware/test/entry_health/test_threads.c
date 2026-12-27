/** Native workers: concurrent heartbeat snapshots and failed Runtime cleanup. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <time.h>
#include "entry.h"
#include "health_supervisor.h"
#include "sim_control.h"
#include "error_codes.h"

static void delay(void)
{
    struct timespec t = {0, 1000000};
    nanosleep(&t, NULL);
}

int main(void)
{
    simReset();
    uint8_t power[16] = {0};
    power[8] = 6;
    power[9] = 0x40;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, power, sizeof power);
    simAddBackboneExpanders();
    firmware_start();
    uint64_t deadline = hal_time_us() + 2200000;

    while (hal_time_us() < deadline && !simRestartRequested())
    {
        delay();
    }
    if (simRestartRequested() || simWatchdogFired())
    {
        simReset();
        return 1;
    }
    simContextPause(CONTEXT_RUNTIME, 1);
    deadline = hal_time_us() + 2000000;

    while (hal_time_us() < deadline && !simRestartRequested())
    {
        delay();
    }
    /* Stop all writers before inspecting the retained capsule. */
    if (!simRestartRequested())
    {
        simReset();
        return 2;
    }
    simRestart();
    HealthResetCause cause;
    int failed = health_supervisor_peek_reset(&cause) != ERR_OK || cause.cause != SYS_WATCHDOG ||
                 cause.part != PART_RUNTIME || !cause.isolated || cause.cleanup_error != ERR_OK;
    simReset();
    if (failed)
    {
        return 3;
    }
    puts("Concurrent entry heartbeats and verified Runtime-stall shutdown passed");
    return 0;
}
