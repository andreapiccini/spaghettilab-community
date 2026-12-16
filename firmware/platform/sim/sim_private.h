/**
 * @file sim_private.h
 * @brief Internal helpers shared by the simulated HAL files. Backlog: HAL-02.
 */
#pragma once

#include <stdint.h>

#include "hal_types.h"

/** Called when a long operation ends, before the completion is sent. */
typedef void (*SimFinish)(void *arg);

/**
 * Register a long operation: after duration_us of simulated time, finish(arg)
 * is called (if not NULL) and a HalCompletion {done.operation_id, status,
 * length} is sent to done.queue (if not NULL).
 */
ErrorCode sim_op_schedule(Completion done, uint64_t duration_us,
                          ErrorCode status, uint16_t length, SimFinish finish,
                          void *arg);

/** Reset hooks of each simulated family (called by sim_reset/sim_restart). */
void sim_services_reset(int power_on);
void sim_pin_reset(void);
void sim_rows_reset(void);
void sim_bus_reset(void);
void sim_comm_reset(void);
void sim_storage_reset(int power_on);
void sim_system_reset(int power_on);
void sim_misc_reset(void);
void sim_radio_reset(void);
void sim_radio_secret_reset(int power_on);
/** FW-02: activate the independent native clock before any context exists. */
ErrorCode sim_system_start_clock(void);
/** Watchdog check, called while time moves. */
void sim_system_tick(uint64_t now_us);
/** Current level of a row (output level or injected input level). */
uint8_t sim_pin_level(RowId row);
void sim_pin_set_input(RowId row, uint8_t level);

void sim_capture_edge(RowId row,uint8_t level);
void sim_capture_tick(uint64_t now);
void sim_sampler_tick(uint64_t now);
void sim_sampler_reset(void);
void sim_sampler_input(RowId row,uint8_t level);
void sim_sampler_voltage(RowId row,uint16_t mv);
uint8_t sim_analog_claim(void);
void sim_analog_release(void);
void sim_analog_finite_reset(void);
void sim_analog_finite_tick(uint64_t now);
void sim_analog_finite_voltage(RowId row,uint16_t mv);

uint32_t sim_big_memory_available(void);
