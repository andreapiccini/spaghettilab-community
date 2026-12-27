#pragma once
#include "io_access.h"
HalQueue *io_runtime_queue(void);
void io_bus_boot_reset(void);
void io_bus_detach_all(void);
void io_bus_detach_pt(uint8_t pt);

uint8_t io_bus_on_completion(HalCompletion *c);
uint8_t io_bus_cancel_operation(uint16_t id);
ErrorCode io_bus_set_deadline(uint16_t id, uint64_t deadline);
ErrorCode io_bus_quiescent(void);
void io_pulse_boot_reset(void);
void io_pulse_detach_all(void);
void io_pulse_detach_pt(uint8_t pt);
void io_pulse_round(void);
uint8_t io_pulse_owns(uint8_t row, uint8_t pt);
uint8_t io_pulse_on_completion(HalCompletion *c);
uint8_t io_pulse_cancel_operation(uint16_t id);
ErrorCode io_pulse_set_deadline(uint16_t id, uint64_t deadline);
ErrorCode io_pulse_quiescent(void);
