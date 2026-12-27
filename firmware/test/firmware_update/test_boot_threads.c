/** FW-02: native independent boot timer and actual concurrent startup. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "entry.h"
#include "hal_storage.h"
#include "hal_system.h"
#include "hal_platform_services.h"
#include "mode_manager.h"
#include "sim_control.h"
#include "error_codes.h"

static void delay_us(unsigned us)
{
    struct timespec t = {us / 1000000u, (long)(us % 1000000u) * 1000};
    nanosleep(&t, NULL);
}

static int failed(int stage)
{
    fprintf(stderr, "Native firmware boot failed at stage %d\n", stage);
    simReset();
    return stage;
}

int main(void)
{
    simReset();
    if (hal_boot_slot(1, 0) != ERR_OK)
    {
        return failed(1);
    }
    simRestart();
    uint8_t slot;
    uint8_t trial;
    uint8_t priorFailed;
    if (hal_boot_info(&slot, &trial, &priorFailed) != ERR_OK || slot != 1 || !trial || priorFailed)
    {
        return failed(13);
    }
    /* No queue/context/firmware initialization may be needed for expiry. */
    if (hal_boot_guard_start(100) != ERR_OK)
    {
        return failed(2);
    }
    delay_us(60000);
    if (simRestartRequested())
    {
        return failed(3);
    }
    if (hal_boot_guard_start(100) != ERR_OK)
    {
        return failed(4);
    }
    uint64_t deadline = hal_time_us() + 1000000;

    while (!simRestartRequested() && hal_time_us() < deadline)
    {
        delay_us(1000);
    }
    if (!simRestartRequested())
    {
        return failed(5);
    }
    simRestart();
    if (hal_boot_info(&slot, &trial, &priorFailed) != ERR_OK || slot || trial || !priorFailed)
    {
        return failed(6);
    }
    simReset();
    if (hal_boot_slot(1, 1) != ERR_OK)
    {
        return failed(7);
    }
    simRestart();
    static uint8_t power[16];
    power[4] = 0x0a;
    power[5] = 0x50;
    power[8] = 6;
    power[9] = 0x40;
    if (simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, power, sizeof power) != ERR_OK)
    {
        return failed(8);
    }
    simAddBackboneExpanders();
    firmware_start();
    deadline = hal_time_us() + 2000000;

    do
    {
        if (hal_boot_info(&slot, &trial, &priorFailed) != ERR_OK)
        {
            return failed(9);
        }
        if (!trial)
        {
            break;
        }
        delay_us(1000);
    } while (hal_time_us() < deadline);
    BoardMode mode;
    if (slot != 1 || trial || priorFailed || mode_manager_current(&mode) != ERR_OK ||
        mode != BOARD_MODE_IDLE)
    {
        return failed(10);
    }

    for (unsigned id = 0; id < CONTEXT_COUNT; id++)
    {
        if (!simContextCreated((ContextId)id))
        {
            return failed(11);
        }
    }
    delay_us(100000);
    if (simRestartRequested() || simWatchdogFired())
    {
        return failed(12);
    }
    simReset();
    puts(
        "Native trial timer expires without firmware contexts; complete concurrent startup confirms without USB.");
    return 0;
}
