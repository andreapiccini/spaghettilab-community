/**
 * @file hal_types.h
 * @brief Types shared by every HAL family.
 *
 * Backlog: HAL-01. Manual 11 "interfacce_blocchi" section "HAL (famiglie)",
 * D93 (rows and signals instead of pins, completion notice in a queue).
 * No microcontroller detail may appear here.
 */
#pragma once

#include <stdint.h>

#include "error_code.h"

/** A row of the breadboard, 0-15. */
typedef uint8_t RowId;

/** Board signals that are not rows (BSP maps them to pins). */
typedef enum {
    SIGNAL_VPORT_SEL,
    SIGNAL_VPORT_EN,
    SIGNAL_GEN_PWM,
    SIGNAL_LED_DATA,
    SIGNAL_CURRENT_ALERT
} SignalId;

/** A row or a signal. */
typedef struct {
    uint8_t is_signal; /**< 0 = id is a RowId, 1 = id is a SignalId */
    uint8_t id;
} PinRef;

/** Buses known to the HAL. */
typedef enum {
    BUS_I2C_INTERNAL, /**< on-board chips, owned by the safety context (D84) */
    BUS_I2C_USER,     /**< Qwiic connector */
    BUS_SPI_EXP,
    BUS_UART_EXP
} BusId;

/** Persistent memory partitions (manual 11 "scelte_implementazione"). */
typedef enum {
    PARTITION_PKG_0,
    PARTITION_PKG_1,
    PARTITION_TOPOLOGY,
    PARTITION_BLACKBOX,
    PARTITION_FW_0,
    PARTITION_FW_1
} PartitionId;

/** Opaque queue, used only through pointers. */
typedef struct HalQueue HalQueue;
/** Opaque lock, used only through pointers. */
typedef struct HalLock HalLock;

/** operation_id meaning "just wake up". */
#define HAL_OPERATION_WAKE ((uint16_t)0x0000)
/** operation_id of a timer tick (hal_timer_start). */
#define HAL_OPERATION_TIMER ((uint16_t)0xFFFF)

/** Where to send the completion notice of a long operation (D66). */
typedef struct {
    HalQueue *queue;
    uint16_t operation_id;
} Completion;

/** Completion notice put in the queue when a long operation ends. */
typedef struct {
    uint16_t operation_id;
    ErrorCode status;
    uint16_t length; /**< bytes / items received, when meaningful */
} HalCompletion;
