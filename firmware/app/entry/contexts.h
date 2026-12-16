/**
 * @file contexts.h
 * @brief Queues of the execution contexts (private to app/entry).
 *
 * Backlog: CTX-01. Manual 11 "contesti_esecuzione".
 */
#pragma once

#include "error_code.h"
#include "hal_platform_services.h"

extern HalQueue *queue_safety;  /**< 16 x HalCompletion (1 ms timer, I2C) */
extern HalQueue *queue_runtime; /**< 32 x HalCompletion (operations done) */
extern HalQueue *queue_comm;    /**< 16 x UsbEvent */
extern HalQueue *queue_can;     /**< 32 x CanFrame */
extern HalQueue *queue_system;  /**< 8 x HalCompletion (10 ms timer) */

/** Create the queues, start the timers and the five contexts. */
ErrorCode contexts_start(uint8_t boot_saved_program, ErrorCode (*prepare)(void *), void *argument);
