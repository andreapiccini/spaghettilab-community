/** ROW-02: actual safety/runtime threads, snapshot reads and fault isolation. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <time.h>
#include "entry.h"
#include "row_manager.h"
#include "safety_supervisor.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "internal_bus.h"
#include "system_tables.h"
#include "error_codes.h"
#include "row_services_sbp.h"

static int waitState(RowState state)
{
    uint64_t deadline = hal_time_us() + 2000000;

    while (hal_time_us() < deadline)
    {
        RowStatus row;
        if (row_manager_row_state(2, &row) == ERR_OK && row.state == state &&
            (state != ROW_STATE_LOCKED ||
             (row_manager_detach_status() == ERR_OK && simGetGates(2) == GATES_HIZ)))
        {
            return 1;
        }
        struct timespec delay = {0, 1000000};
        nanosleep(&delay, NULL);
    }
    return 0;
}

int main(void)
{
    simReset();
    uint8_t regs[16] = {0};
    regs[4] = 0x0a;
    regs[5] = 0x50;
    regs[8] = 6;
    regs[9] = 0x40;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, regs, sizeof regs);
    simSetRowMv(2, 3300);
    simAddBackboneExpanders();
    firmware_start_package(row_services_sbp, sizeof row_services_sbp);
    if (!waitState(ROW_STATE_CONNECTED) || simGetGates(2) != GATES_VCC)
    {
        simReset();
        return 1;
    }
    if (safety_supervisor_vport(1) != ERR_OK)
    {
        simReset();
        return 1;
    }
    simTriggerAlert();
    if (simGetSignal(SIGNAL_VPORT_EN) != 0 || !waitState(ROW_STATE_LOCKED))
    {
        simReset();
        return 1;
    }
    Intervention history;
    uint8_t count;
    if (safety_supervisor_history(&history, 1, &count) != ERR_OK || count != 1 ||
        history.code != SAF_SHORT_CIRCUIT)
    {
        simReset();
        return 1;
    }
    simReset();
    puts("Threaded row configuration and hardware-alert fault isolation passed");
    return 0;
}
