/**
 * @file hal_analog.h
 * @brief HAL family "analog": row voltages and analog outputs.
 *
 * Backlog: HAL-01 (interface), HAL-02 (sim), HAL-04 (micro).
 */
#pragma once

#include "error_code.h"
#include "hal_types.h"

/* ESP32-S3 attenuation 12 dB: conservative usable full scale in mV.
 * Calibrated accuracy and overrange clipping require bench validation. */
#define HAL_ANALOG_MAX_MV 3100u

/** Requires an idle input-capable row. Driven/peripheral-owned pins and ADC
 * contention return HAL_BUSY; GPIO input mode/pulls are restored before success.
 * Mode changes during acquisition cancel the read; output is unchanged on error. */
ErrorCode hal_analog_read(RowId row, uint16_t *mv);
ErrorCode hal_analog_stream(RowId row, uint32_t rate_hz, uint16_t *buffer,
                            uint32_t count, Completion done);
ErrorCode hal_analog_write(SignalId signal, uint16_t mv);
