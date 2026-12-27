/**
 * @file main_sim.c
 * @brief PC entry point of the firmware (simulated platform).
 *
 * Backlog: FND-04.
 */
#include "entry.h"
#include "sim_control.h"
#include "mode_manager.h"
#include "error_codes.h"

int main(void)
{
    simReset(); /* establish modeled reset state before the common entry */
    firmware_start();
    BoardMode mode;
    int failed = mode_manager_current(&mode) != ERR_OK;
    if (!failed)
    {
        for (unsigned id = 0; id < CONTEXT_COUNT; ++id)
        {
            /* An empty model has no gate expanders: Recovery deliberately
             * starts only Safety, Comm and System, just like the board. */
            int expected =
                mode != BOARD_MODE_RECOVERY || (id != CONTEXT_CAN && id != CONTEXT_RUNTIME);
            if (simContextCreated((ContextId)id) != expected)
            {
                failed = 1;
            }
        }
    }
    simReset(); /* join native contexts before releasing their modeled memory */
    return failed;
}
