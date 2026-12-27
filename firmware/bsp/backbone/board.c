/**
 * @file board.c
 * @brief Backbone board tables (const data only). Backlog: HAL-11.
 *
 * Values: manual 10 "mappa_hardware_backbone". Gate bits: expander port 0
 * = bits 0-7, port 1 = bits 8-15; even pin = P gate, odd pin = N gate.
 * ADC on ESP32-S3: GPIO1-10 = ADC1 ch0-9, GPIO11-20 = ADC2 ch0-9.
 */
#include "board.h"

#include "decisions.h"

const RowPin board_rows[BOARD_ROW_COUNT] = {
    {"PORT_A0", 0x20, 0, 1, 7, 1, 6},
    {"PORT_A1", 0x20, 2, 3, 8, 1, 7},
    {"PORT_A2", 0x20, 4, 5, 10, 1, 9},
    {"PORT_A3", 0x20, 6, 7, 9, 1, 8},
    {"PORT_A4", 0x20, 8, 9, 1, 1, 0},
    {"PORT_A5", 0x20, 10, 11, 2, 1, 1},
    {"PORT_A6", 0x20, 12, 13, 3, 1, 2},
    {"PORT_A7", 0x20, 14, 15, 4, 1, 3},
    {"UP1", 0x22, 0, 1, 5, 1, 4},
    {"UP2", 0x22, 2, 3, 6, 1, 5},
    {"UP3", 0x22, 4, 5, 17, 2, 6},
    {"UP4", 0x22, 6, 7, 18, 2, 7},
    {"UP5", 0x22, 8, 9, 15, 2, 4},
    {"UP6", 0x22, 10, 11, 16, 2, 5},
    {"UP7", 0x22, 12, 13, 14, 2, 3},
    {"UP8", 0x22, 14, 15, 13, 2, 2},
};

const SignalPin board_signals[BOARD_SIGNAL_COUNT] = {
    {SIGNAL_VPORT_SEL, 12, 1},     /* 1 = 5 V (TPS2116), to be checked */
    {SIGNAL_VPORT_EN, 34, 1},      /* SY6280 EN, pull-up 100 k */
    {SIGNAL_GEN_PWM, 40, 1},       /* RC filter -> LMV321 -> matrix Y7 */
    {SIGNAL_LED_DATA, 48, 1},      /* WS2812 chain via AHCT125 */
    {SIGNAL_CURRENT_ALERT, 36, 0}, /* INA226 Alert, open drain, pull-up */
};

const BusPins board_buses[BOARD_BUS_COUNT] = {
    {BUS_I2C_INTERNAL, {21, 47, 0xFF, 0xFF}, 400000},
    {BUS_I2C_USER, {37, 35, 0xFF, 0xFF}, D39_I2C_DEFAULT_HZ},
    {BUS_SPI_EXP, {42, 43, 44, 33}, D39_SPI_DEFAULT_HZ},
    /* UART pins are not in the map: TXD0/RXD0 (shared with SPI MOSI/MISO)
     * assumed, see IMPLEMENTATION_STATUS.md Q-UART. */
    {BUS_UART_EXP, {43, 44, 0xFF, 0xFF}, D39_UART_DEFAULT_BAUD},
};

const CanPins board_can = {39, 38};

const MatrixPins board_matrix = {0x21};

const BoardLimits board_limits = {1700, 2048, 40, 15, 50};
