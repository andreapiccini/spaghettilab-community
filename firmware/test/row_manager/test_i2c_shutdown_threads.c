/** Native five-context shutdown after actual simulated INA226 disappearance.
 * Do not wait for Runtime cleanup before reset: observe the public fault/cut,
 * then require all context/engine joins to finish. No firmware state setter. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <time.h>
#include "entry.h"
#include "row_manager.h"
#include "safety_supervisor.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "sim_control.h"
#include "error_codes.h"
#include "row_services_sbp.h"

static void pauseMs(void)
{
    struct timespec t = {0, 1000000};
    nanosleep(&t, NULL);
}

int main(void)
{
    simReset();
    uint8_t registers[16] = {0};
    registers[4] = 0x0a;
    registers[5] = 0x50;
    registers[8] = 6;
    registers[9] = 0x40;
    if (simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, registers, sizeof registers) != ERR_OK)
    {
        return 1;
    }
    simSetRowMv(2, 3300);
    simAddBackboneExpanders();
    firmware_start_package(row_services_sbp, sizeof row_services_sbp);
    uint64_t deadline = hal_time_us() + 2000000;
    uint8_t ready = 0;

    while (hal_time_us() < deadline)
    {
        RowStatus row;
        if (row_manager_row_state(2, &row) == ERR_OK && row.state == ROW_STATE_CONNECTED &&
            simGetGates(2) == GATES_VCC)
        {
            ready = 1;
            break;
        }
        pauseMs();
    }
    if (!ready)
    {
        simReset();
        return 2;
    }
    if (safety_supervisor_vport(1) != ERR_OK || simGetSignal(SIGNAL_VPORT_EN) != 1)
    {
        simReset();
        return 3;
    }
    if (simRemoveI2cDevice(BUS_I2C_INTERNAL, 0x40) != ERR_OK)
    {
        simReset();
        return 4;
    }
    deadline = hal_time_us() + 2000000;
    uint8_t observed = 0;

    while (hal_time_us() < deadline)
    {
        uint8_t inhibited = 0;
        uint8_t count = 0;
        Intervention records[16];
        if (hal_safety_output_state(&inhibited) != ERR_OK ||
            safety_supervisor_history(records, 16, &count) != ERR_OK)
        {
            simReset();
            return 5;
        }

        for (unsigned i = 0; i < count; ++i)
        {
            if (records[i].code == PWR_READING_FAILED && (records[i].rows & (1u << 2)) &&
                inhibited && simGetSignal(SIGNAL_VPORT_EN) == 0)
            {
                observed = 1;
            }
        }
        if (observed)
        {
            break;
        }
        pauseMs();
    }
    if (!observed)
    {
        simReset();
        return 6;
    }
    puts(
        "INA226 loss observed: PWR_READING_FAILED, row2 affected, output inhibited and VPORT cut; resetting without a cleanup-complete wait");
    fflush(stdout);
    simReset();

    for (unsigned i = 0; i < CONTEXT_COUNT; ++i)
    {
        if (simContextCreated((ContextId)i))
        {
            return 7;
        }
    }
    puts("I2C-fault reset joined all five contexts and the HAL engine");
    return 0;
}
