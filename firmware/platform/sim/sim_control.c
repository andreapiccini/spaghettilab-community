/**
 * @file sim_control.c
 * @brief sim_reset / sim_restart. Backlog: HAL-02.
 */
#include "sim_control.h"
#include "sim_private.h"

static void resetAll(int power_on)
{
    simServicesReset(power_on);
    simPinReset();
    simRowsReset();
    simBusReset();
    simCommReset();
    simMiscReset();
    simRadioReset();
    simRadioSecretReset(power_on);
    simStorageReset(power_on);
    simSystemReset(power_on);
}

void simReset(void)
{
    resetAll(1);
}

void simRestart(void)
{
    resetAll(0);
}
