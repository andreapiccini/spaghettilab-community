/**
 * @file entry.h
 * @brief Firmware entry point, called by platform/sim main() and by
 *        platform/esp32s3 app_main().
 *
 * Backlog: FND-01.
 */
#pragma once

/** Start the firmware. Backlog: FND-01 (empty), FND-05 (prints version). */
void firmware_start(void);

#include <stdint.h>
/** VM-07: startup with a local test package, before contexts run. */
void firmware_start_package(const uint8_t *package, uint32_t size);

#include "device_registry.h"
/** Local test/demo defaults and optional package; a committed saved topology
 * takes precedence. Metadata is resolved before tasks. */
void firmware_start_fixture(const uint8_t *package, uint32_t size, const DeviceDescription *devices,
                            uint8_t count, uint64_t board);
