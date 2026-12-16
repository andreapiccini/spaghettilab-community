/**
 * @file sim_control.c
 * @brief sim_reset / sim_restart. Backlog: HAL-02.
 */
#include "sim_control.h"
#include "sim_private.h"

static void reset_all(int power_on)
{
    sim_services_reset(power_on);
    sim_pin_reset();
    sim_rows_reset();
    sim_bus_reset();
    sim_comm_reset();
    sim_misc_reset();
    sim_radio_reset();
    sim_radio_secret_reset(power_on);
    sim_storage_reset(power_on);
    sim_system_reset(power_on);
}

void sim_reset(void)
{
    reset_all(1);
}

void sim_restart(void)
{
    reset_all(0);
}
