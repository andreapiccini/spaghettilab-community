/**
 * @file sim_control.h
 * @brief Controls of the simulated platform, called only by tests (and by
 *        the digital twin).
 *
 * Backlog: HAL-02. Later tickets add their own controls here (LED-01
 * sim_get_leds, SAF-02 sim_trigger_alert, HLT-02 sim_set_memory_free,
 * TOP-02 sim_set_unique_id).
 */
#pragma once

#include <stdint.h>

#include "hal_comm.h"
#include "hal_platform_services.h"
#include "hal_rows.h"
#include "hal_system.h"

/** Everything back to power-on: time 0, pins, devices, queues, memory empty. */
void sim_reset(void);
/** Like a restart: persistent memory, hal_retained and physical board identity survive. */
void sim_restart(void);
#ifdef SBB_SIM_THREADS
/** Wall-clock test startup only, immediately after sim_reset and before any
 * firmware allocation/context: 1..16 host microseconds per simulated us.
 * Scales timestamps, timed queue waits and explicit delays together. Timer,
 * device and safety deadlines remain expressed in firmware microseconds.
 * Reset restores 1. This is concurrency testing, not MCU timing evidence. */
ErrorCode sim_set_clock_divisor(uint8_t divisor);
/** Largest elapsed firmware-us around a 100 host-us HAL-engine sleep.
 * Excludes device callback work; shows host scheduling/timer oversleep. */
uint64_t sim_max_engine_sleep_us(void);
#endif
/** TOP-02: nonzero identity; set before middleware/context initialization.
 * Survives sim_restart; sim_reset restores the default physical board. */
ErrorCode sim_set_unique_id(uint64_t id);
/** Move time forward, deliver timer ticks and finish due operations. */
void sim_advance_us(uint64_t us);
#ifndef SBB_SIM_THREADS
/** Test-only deterministic contention: next valid, otherwise-free try attempts
 * return HAL_BUSY without taking a lock. Reset clears the schedule. */
void sim_try_lock_busy(uint32_t attempts);
#endif
/** Run exactly one round of a context created with hal_context_create. */
void sim_step(ContextId id);

void sim_set_row_level(RowId row, uint8_t level);
uint8_t sim_get_row_level(RowId row);
void sim_set_row_mv(RowId row, uint16_t mv);
GateState sim_get_gates(RowId row);
/** 1 if row is connected to the matrix column. */
uint8_t sim_get_matrix(RowId row, uint8_t column);

/** Fake I2C/SPI/UART device: an array of registers (not copied). */
ErrorCode sim_add_i2c_device(BusId bus, uint16_t address, uint8_t *registers,
                             uint16_t size);

void sim_usb_connect(uint8_t connected);
void sim_usb_inject(const uint8_t *data, uint16_t len);
/** Take bytes sent by the firmware with hal_usb_send. */
uint16_t sim_usb_take(uint8_t *data, uint16_t max);
void sim_can_inject(const CanFrame *frame);
/** Take one frame sent by the firmware; 1 if a frame was taken. */
int sim_can_take(CanFrame *frame);
/** Bus-off fails and discards queued model frames; recovery does not replay. */
void sim_can_set_state(CanState state);

/** Set the row level and, if registered, raise the interrupt. */
void sim_trigger_edge(RowId row, uint8_t level);
void sim_set_reset_reason(ResetReason reason);

/* --- extra controls (HAL-02, not in the ticket list) --- */
/** 1 if hal_restart() was called since the last reset/restart. */
uint8_t sim_restart_requested(void);
/** 1 if the watchdog expired (not fed within its timeout). */
uint8_t sim_watchdog_fired(void);
/** Last colours written to the LED chain (LED-01). */
void sim_get_leds(uint8_t colors[16][3]);
/** Values returned by hal_memory_free and hal_cpu_load (HLT-02). */
void sim_set_memory_free(uint32_t internal_bytes, uint32_t psram_bytes);
void sim_set_cpu_load(uint8_t percent);
/** Last level written to a board signal. */
uint8_t sim_get_signal(SignalId signal);

/** COM-03: maximum accepted bytes per hal_usb_send, zero blocks TX. */
void sim_usb_set_send_limit(uint16_t bytes_per_call);

/** PRG-01/03: one-shot failures before mutating storage. */
void sim_storage_fail_next(uint8_t write,uint8_t erase,uint8_t kv_write);
/** Test-only: fail one otherwise-valid KV set after this many successful sets.
 * Invalid/protected writes do not consume it; no data changes on failure.
 * Cleared by sim_reset/sim_restart. UINT32_MAX is invalid and preserves schedule. */
ErrorCode sim_storage_fail_kv_after(uint32_t successful_writes);

/** PWR-01: big-endian word-register device; size is in bytes. */
ErrorCode sim_add_i2c_word_device(BusId bus, uint16_t address, uint8_t *registers,
                                 uint16_t size);

/** PWR-01: remove a device between transfers. */
ErrorCode sim_remove_i2c_device(BusId bus, uint16_t address);
/** Quiescent test setup: terminal result for one I2C address; ERR_OK clears it.
 * Does not alter device presence or apply to SPI/UART. Reset clears all faults.
 */
ErrorCode sim_i2c_result(BusId bus,uint16_t address,ErrorCode result);

/** ROW-01: physical latch values, P even/active-low, N odd/active-high. */
typedef struct { uint64_t timestamp_us; uint8_t bank; uint16_t latch; } SimGateWrite;
uint16_t sim_gate_writes(SimGateWrite *out, uint16_t capacity);

/** ROW-02: stuck readback injection, no change to physical simulated gates. */
void sim_override_gate_readback(RowId row, GateState state, uint8_t enabled);
uint8_t sim_get_row_pin_mode(RowId row);

/** ROW-03: RST/DAT/CK/STB writes from the shared CH446 serial sequence. */
typedef struct { uint64_t timestamp_us; uint8_t level; } SimMatrixWrite;
uint16_t sim_matrix_writes(SimMatrixWrite *out,uint16_t capacity);

uint32_t sim_led_write_count(void);

/** SAF-02: assert/release alert input; release does not clear the inhibit. */
void sim_trigger_alert(void);
void sim_clear_alert(void);

uint16_t sim_get_reference_mv(void);

/** IO-04: next receiver snapshots this row waveform; NULL/0 clears it. */
ErrorCode sim_set_pulse_input(RowId row,const uint32_t *items,uint16_t count);

/** PWM configuration snapshot; SIM does not synthesize electrical edges. */
/** Persistent selected-pin stop failure, cleared by sim_reset/restart. */
void sim_pwm_stop_error(PinRef pin,ErrorCode error);
ErrorCode sim_get_pwm(PinRef pin,uint32_t *hz,uint16_t *duty);

/** Explicit healthy-board presence fixtures, called before firmware startup. */
ErrorCode sim_add_backbone_expanders(void);

/** Test snapshot after startup, not during context creation/reset. */
uint8_t sim_context_created(ContextId id);

/** Fault fixture: transfer completion latency; zero restores the default. */
ErrorCode sim_set_bus_latency(BusId bus,uint32_t microseconds);

/** Fault fixture: next valid LED transfer fails before writing the strip. */
void sim_led_fail_next(void);

/** Fault fixture: skip future rounds, without holding any module lock. */
void sim_context_pause(ContextId id,uint8_t paused);

/** Resource-monitor fixture; set capacities before health initialization. */
void sim_set_memory_total(uint32_t internal_bytes,uint32_t psram_bytes);

/** PRG-02: opt-in PSRAM allocation cap; zero disables it. Reset clears cap
 * and counters. Report actual live/peak hal_big_alloc bytes in either SIM. */
void sim_set_big_memory_limit(uint32_t bytes);
void sim_big_memory_usage(uint32_t *used,uint32_t *peak);

/** TOP-02: after the next successful topology write, fail N mappings.
 * Zero clears/disarms the injection; reboot clears it. Persistent data is
 * actually programmed, unlike sim_storage_fail_next(write,...). */
void sim_topology_fail_after_write(uint32_t map_failures);

/** RAD-02/03 radio hardware peer controls. No Flow dispatch or authentication. */
#include "hal_radio.h"
ErrorCode sim_radio_peer(RadioTransport transport,uint8_t connected,uint32_t *generation);
ErrorCode sim_radio_inject(RadioTransport transport,uint32_t generation,const uint8_t *bytes,uint16_t size);
uint16_t sim_radio_take(RadioTransport transport,uint32_t generation,uint8_t *bytes,uint16_t capacity);

/** RAD-04 test model: absent partition/unprotected root fail closed. */
void sim_radio_secure_available(uint8_t partition,uint8_t protected_root);
/** write2 models a write committed despite an error result; write3 also
 * fails the immediately following revoke, exercising the blocked latch; write4
 * acknowledges a corrupt write so callers must verify before publishing code. */
void sim_radio_secret_fail_next(uint8_t read,uint8_t write,uint8_t erase);

/** Test fixture, Comm-only: platform token for the actual shared TCP pump. */
uint32_t sim_radio_operation(RadioTransport transport);

/** OTA finalization model: no host sleep and no target scheduling assertion. */
void sim_boot_finalize_delay(uint32_t delay_us);
void sim_boot_finalize_fail_create(ErrorCode error);
