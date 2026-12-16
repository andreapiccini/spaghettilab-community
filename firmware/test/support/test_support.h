/**
 * @file test_support.h
 * @brief Helpers shared by every unit test.
 *
 * Backlog: FND-03.
 */
#pragma once

/**
 * Bring the simulated platform and the modules back to their initial
 * state. Every setUp() calls it so a test never depends on the previous
 * one. Backlog: FND-03 (sim_reset is added by HAL-02).
 */
void test_reset_all(void);
