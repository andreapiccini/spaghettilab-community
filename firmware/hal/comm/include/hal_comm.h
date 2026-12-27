/**
 * @file hal_comm.h
 * @brief HAL family "comm": USB link to Flow and CAN between boards.
 *
 * Backlog: HAL-01 (interface), HAL-02 (sim), HAL-08 (USB), HAL-09 (CAN).
 */
#pragma once

#include "error_code.h"
#include "hal_types.h"

typedef enum
{
    USB_DATA,
    USB_CONNECTED,
    USB_DISCONNECTED
} UsbEventKind;

/** Item of the USB receive queue. */
typedef struct
{
    uint8_t kind; /**< UsbEventKind */
    uint8_t len;
    uint8_t data[64];
} UsbEvent;

/** Item of the CAN receive queue (extended 29-bit id). */
typedef struct
{
    uint32_t id;
    uint8_t len;
    uint8_t data[8];
    uint64_t timestamp_us;
} CanFrame;

typedef enum
{
    CAN_ACTIVE,
    CAN_PASSIVE,
    CAN_BUS_OFF
} CanState;

/** Queue as many bytes as fit; *accepted = how many. */
ErrorCode hal_usb_send(const uint8_t *data, uint16_t len, uint16_t *accepted);
/** Received data and link changes arrive as UsbEvent items. */
ErrorCode hal_usb_set_receiver(HalQueue *queue);
ErrorCode hal_can_send(uint32_t id, const uint8_t *data, uint8_t len);
/** Copy a frame with its original local monotonic deadline. token=0 is
 * untracked; otherwise caller owns a unique nonzero token until result consumed.
 * ERR_OK means admission only. Queued expired frames are discarded. A frame
 * already transmitting cannot be recalled by this interface. */
ErrorCode hal_can_send_until(uint32_t id, const uint8_t *data, uint8_t len, uint64_t deadline_us,
                             uint32_t token);
/** Nonblocking result for one tracked admission. HAL_BUSY while pending,
 * HAL_UNKNOWN_ID if absent; ERR_OK consumes *status and *timestamp_us. A
 * successful timestamp is sampled in the TX completion ISR (software accuracy),
 * never at admission. Failure timestamp is zero. Late actual completion reports
 * IO_TIMEOUT, which does not imply the frame was never visible on the bus. */
ErrorCode hal_can_tx_result(uint32_t token, uint64_t *timestamp_us, ErrorCode *status);
/** Received frames arrive as CanFrame items. */
ErrorCode hal_can_set_receiver(HalQueue *queue);
ErrorCode hal_can_state(CanState *state);

/** Temporary CAN observer. SDK-free, read-only, no controller initialization.
 * OFF/SIM return HAL_NOT_SUPPORTED; not ready returns HAL_BUSY. Errors leave
 * *snapshot unchanged. Software counters wrap modulo2^32; error_flags is
 * sticky until reboot. SDK bus_errors resets on enable AND recovery; do not
 * treat it as a lifetime total. SDK TX/RX errors/state are instantaneous.
 * Samples of software
 * counters and SDK status are adjacent, not one atomic bus-wide instant.
 * rx_valid counts valid extended data frames; rx_dropped includes absent/full
 * receiver. tx_ok/failed count terminal HAL results, including deadline/abort
 * failures, not admission or necessarily actual wire transmissions.
 * error_flags bits0..4: arbitration lost, bit, form, stuff, ACK. Arbitration
 * loss alone is normal contention, not evidence of a faulty physical bus.
 */
typedef struct
{
    uint32_t tx_ok;
    uint32_t tx_failed;
    uint32_t rx_valid;
    uint32_t rx_dropped;
    uint32_t error_flags;
    uint32_t bus_errors;
    uint16_t tx_errors;
    uint16_t rx_errors;
    uint8_t state;
    uint8_t reserved[3];
} HalCanDiagnostic;

ErrorCode hal_can_diagnostic_read(HalCanDiagnostic *snapshot);
