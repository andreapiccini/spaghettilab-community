/**
 * @file platform_esp32s3.h
 * @brief Functions of the ESP32-S3 platform that are not part of the HAL.
 *        Used only by the bench (platform/esp32s3/bench).
 */
#pragma once

#include <stdint.h>

/** Backlog: HAL-12. Interrupts seen and longest immediate part (µs). */
void esp32s3_irq_stats(uint32_t *events, uint32_t *max_us);
