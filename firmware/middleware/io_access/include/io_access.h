/** Runtime-owned I/O permissions and FIFO resource arbitration. IO-01/02. */
#pragma once
#include "error_code.h"
#include "hal_types.h"
#include "sbb_types.h"

typedef enum
{
    RES_ROW = 1,
    RES_BUS = 2,
    RES_SUBSCRIBE = 3,
    RES_PULSE = 4
} ResourceKind;

/** Once at boot, before transfers/contexts start; preserves demo declarations. */
ErrorCode io_access_init(HalQueue *runtime_queue);
/** Borrow the verified package section until next load/unload. */
ErrorCode io_access_load(const uint8_t *resources, uint16_t count);
ErrorCode io_access_check_row(uint8_t pt, uint16_t chapter, RowId row, RowMode needed);
ErrorCode io_access_acquire(uint8_t pt, uint16_t chapter, ResourceKind kind, uint8_t a, uint16_t b,
                            uint16_t wake_operation_id);
ErrorCode io_access_release(uint8_t pt, ResourceKind kind, uint8_t a, uint16_t b);
/** Retry notices under queue backpressure; never blocks Runtime. */
ErrorCode io_access_round(void);
/** Remove a waiter/unconsumed grant: 0 absent, 1 no notice queued,
 * 2 notice already queued (retain its operation id until it is consumed). */
uint8_t io_access_cancel_wait(uint16_t operation_id);
ErrorCode io_access_pin_write(uint8_t pt, uint16_t chapter, RowId row, uint8_t level);
ErrorCode io_access_pin_read(uint8_t pt, uint16_t chapter, RowId row, uint8_t *level);
ErrorCode io_access_pin_voltage(uint8_t pt, uint16_t chapter, RowId row, float *volts);

/** IO-03: bytes are staged until completion so timeout/unload can detach
 * the program safely. Success copies RX in Runtime before waking the VM. */
ErrorCode io_access_bus_transfer(uint8_t pt, uint16_t chapter, BusId bus, uint16_t address,
                                 const uint8_t *tx, uint16_t tx_len, uint8_t *rx, uint16_t rx_len,
                                 uint16_t operation_id);
ErrorCode io_access_set_deadline(uint16_t operation_id, uint64_t deadline_us);
/** Transform an owned completion, copy valid RX, release resource/storage.
 * Returns 1 for bus, 2 for pulse send, 3 for pulse receive, 0 otherwise.
 * Called before scheduler wake-up; receive result order is length,status. */
uint8_t io_access_on_completion(HalCompletion *completion);
/** Detach a timed-out transfer. Storage/id live until its real completion. */
uint8_t io_access_cancel_operation(uint16_t operation_id);
/** Stop a context, including a grant delivered before its retry could run. */
void io_access_cancel_pt(uint8_t pt);

/** Program swap/restart barrier: HAL_BUSY until Runtime consumes every
 * terminal notice after hardware cleanup. Staging remains owned until then. */
ErrorCode io_access_quiescent(void);

/** Byte-addressable program buffers may be unaligned; count/max are32-bit
 * items. Middleware alone supplies aligned staging to the HAL. */
ErrorCode io_access_pulse_send(uint8_t pt, uint16_t chapter, RowId row, const void *items,
                               uint16_t count, uint16_t operation_id);
ErrorCode io_access_pulse_receive(uint8_t pt, uint16_t chapter, RowId row, void *buffer,
                                  uint16_t max, uint32_t idle_us, uint32_t timeout_us,
                                  uint16_t operation_id);

/** Runtime only: conservative scheduling hint, no admission or release.
 * False includes initialization/pending work. Producers must publish then wake. */
uint8_t io_access_runtime_idle(void);
