/**
 * @file hal_bus.h
 * @brief HAL family "bus": I2C, SPI and UART transactions without blocking.
 *
 * Backlog: HAL-01 (interface), HAL-02 (sim), HAL-05 (micro).
 * For SPI the address is the chip-select number; for UART it is ignored.
 */
#pragma once

#include "error_code.h"
#include "hal_types.h"

/** On ERR_OK, TX and RX buffers remain borrowed until the matching terminal
 * HalCompletion is delivered. Admission does not guarantee a copy or release. There is
 * no cancellation/quiescence API: abandoning a wait must not free/reuse them.
 * A NULL completion queue supplies no ownership-release notification. */
ErrorCode hal_bus_transfer(BusId bus, uint16_t address, const uint8_t *tx,
                           uint16_t tx_len, uint8_t *rx, uint16_t rx_len,
                           Completion done);
