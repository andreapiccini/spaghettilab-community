/**
 * @file test_support.c
 * @brief Helpers shared by every unit test.
 *
 * Backlog: FND-03, HAL-02 (sim_reset).
 */
#include "test_support.h"

#include "sim_control.h"
#include "settings.h"
#include "health_supervisor.h"

/* Backlog: FND-03. Modules used by a test are re-initialised by its setUp. */
void test_reset_all(void)
{
    sim_reset();
    (void)health_supervisor_init();
    (void)settings_init();
}
