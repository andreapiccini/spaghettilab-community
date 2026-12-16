/**
 * @file hal_led_strip.h
 * @brief HAL family "led_strip": the chain of 16 RGB LEDs (one per row).
 *
 * Backlog: HAL-01 (interface), HAL-02 (sim), HAL-13 (micro).
 */
#pragma once

#include "error_code.h"
#include "hal_types.h"

/** Copies all16 RGB triplets during admission. ERR_OK accepts asynchronous work;
 * terminal SDK status arrives exactly once via done. Accepted work retains
 * its completion under queue pressure. Admission errors create no notice. */
ErrorCode hal_led_strip_write(const uint8_t colors[16][3], Completion done);
