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
ErrorCode simOpSchedule(Completion done, uint64_t duration_us, ErrorCode status, uint16_t length,
                        SimFinish finish, void *arg);

/** Reset hooks of each simulated family (called by sim_reset/sim_restart). */
void simServicesReset(int power_on);
void simPinReset(void);
void simRowsReset(void);
void simBusReset(void);
void simCommReset(void);
void simStorageReset(int power_on);
void simSystemReset(int power_on);
void simMiscReset(void);
void simRadioReset(void);
void simRadioSecretReset(int power_on);
/** FW-02: activate the independent native clock before any context exists. */
ErrorCode simSystemStartClock(void);
/** Watchdog check, called while time moves. */
void simSystemTick(uint64_t nowUs);
/** Current level of a row (output level or injected input level). */
uint8_t simPinLevel(RowId row);
void simPinSetInput(RowId row, uint8_t level);

void simCaptureEdge(RowId row, uint8_t level);
void simCaptureTick(uint64_t now);
void simSamplerTick(uint64_t now);
void simSamplerReset(void);
void simSamplerInput(RowId row, uint8_t level);
void simSamplerVoltage(RowId row, uint16_t mv);
uint8_t simAnalogClaim(void);
void simAnalogRelease(void);
void simAnalogFiniteReset(void);
void simAnalogFiniteTick(uint64_t now);
void simAnalogFiniteVoltage(RowId row, uint16_t mv);

uint32_t simBigMemoryAvailable(void);
