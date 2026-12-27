/**
 * @file board.h
 * @brief Backbone board tables: rows, signals, buses, CAN, matrix, limits.
 *
 * Backlog: HAL-11. Source: manual 10 "mappa_hardware_backbone" (PCB of the
 * wire-matrix branch). Data only, no logic (dependency rule 5): if the
 * board changes, only this folder changes.
 */
#pragma once

#include <stdint.h>

#include "hal_types.h"

#define BOARD_ROW_COUNT 16
#define BOARD_SIGNAL_COUNT 5
#define BOARD_BUS_COUNT 4
/** "No ADC" marker for adc_unit. */
#define BOARD_NO_ADC 0xFF

/** One row: name, gate bits on the TCA9555 expander, MCU pin, ADC. */
typedef struct
{
    const char *name;
    uint8_t expander_addr; /**< I2C address of the gate expander */
    uint8_t p_bit;         /**< expander bit 0-15 of the P gate (to VPORT) */
    uint8_t n_bit;         /**< expander bit 0-15 of the N gate (to GND) */
    uint8_t mcu_pin;       /**< GPIO number */
    uint8_t adc_unit;      /**< 1 or 2 (ADC2 may be unavailable with radio) */
    uint8_t adc_channel;
} RowPin;

extern const RowPin board_rows[BOARD_ROW_COUNT];

/** A control signal and its MCU pin. */
typedef struct
{
    SignalId id;
    uint8_t mcu_pin;
    uint8_t active_level;
} SignalPin;

extern const SignalPin board_signals[BOARD_SIGNAL_COUNT];

/** Bus pins. I2C: SDA, SCL; SPI: SCLK, MOSI, MISO, CS; UART: TX, RX. */
typedef struct
{
    BusId id;
    uint8_t pin[4];
    uint32_t hz;
} BusPins;

extern const BusPins board_buses[BOARD_BUS_COUNT];

typedef struct
{
    uint8_t tx;
    uint8_t rx;
} CanPins;

extern const CanPins board_can;

/** CH446Q matrix driven through a TCA9555 (P00 RST, P01 DAT, P02 CS/CK,
 *  P03 STB). */
typedef struct
{
    uint8_t expander_addr;
} MatrixPins;

extern const MatrixPins board_matrix;

/** Limits used by safety and the generator. */
typedef struct
{
    uint16_t fixed_limit_ma; /**< hardware limiter (to be measured) */
    uint16_t full_scale_ma;  /**< INA226 full scale with the shunt */
    uint16_t shunt_mohm;
    uint16_t matrix_switch_ma; /**< CH446Q switch current */
    uint16_t matrix_ron_ohm;   /**< switch on-resistance (to be measured) */
} BoardLimits;

extern const BoardLimits board_limits;

/** I2C address of the V/I monitor on the internal bus. */
#define BOARD_INA226_ADDR 0x40

/* Hardware map: IO41 is free; dedicated internal acquisition clock pad. */
#define BOARD_CAPTURE_CLOCK_GPIO 41
