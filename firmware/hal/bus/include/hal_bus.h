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
ErrorCode hal_bus_transfer(BusId bus, uint16_t address, const uint8_t *tx, uint16_t tx_len,
                           uint8_t *rx, uint16_t rx_len, Completion done);
/** Address-only I2C presence check on the existing bus worker/queue.
 * No caller buffer is borrowed. Accepted requests deliver one zero-length
 * completion: ERR_OK=ACK, HAL_NO_ACK=explicit probe NACK, other failures remain
 * errors. Not a generic transfer/error classifier or proof of chip identity.
 */
ErrorCode hal_bus_probe(BusId bus, uint16_t address, Completion done);

/** Two consecutive I2C register-addressed 16-bit reads, one queued job.
 * Caller owns this entire descriptor until the single terminal completion.
 * Worker timestamps bracket both reads, including intervening preemption.
 * ERR_OK/length4 only if both reads succeed within max_span_us. Partial data
 * and timestamps are not usable on error. No other bus job runs between reads.
 * Admission never guarantees execution within the span; late data is refused.
 */
typedef struct
{
    uint8_t registers[2];
    uint8_t data[4];
    uint32_t max_span_us;
    uint64_t started_us;
    uint64_t completed_us;
} HalBusRegisterPair;

ErrorCode hal_bus_read_register_pair(BusId bus, uint16_t address, HalBusRegisterPair *pair,
                                     Completion done);
