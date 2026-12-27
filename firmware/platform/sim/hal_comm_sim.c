/**
 * @file hal_comm_sim.c
 * @brief Simulated HAL "comm": USB and CAN as buffers the test reads and
 *        writes. Backlog: HAL-02.
 */
#include <string.h>
#ifdef SBB_SIM_THREADS
#include <pthread.h>
static pthread_mutex_t usb_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t can_mutex = PTHREAD_MUTEX_INITIALIZER;
#define CAN_LOCK() pthread_mutex_lock(&can_mutex)
#define CAN_UNLOCK() pthread_mutex_unlock(&can_mutex)
#define USB_LOCK() pthread_mutex_lock(&usb_mutex)
#define USB_UNLOCK() pthread_mutex_unlock(&usb_mutex)
#else
#define CAN_LOCK() ((void)0)
#define CAN_UNLOCK() ((void)0)
#define USB_LOCK() ((void)0)
#define USB_UNLOCK() ((void)0)
#endif

#include "error_codes.h"
#include "hal_comm.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "sim_private.h"

#define USB_TX_BYTES 8192
#define CAN_TX_FRAMES 64

static uint16_t usbSendLimit;
static HalQueue *usb_queue;
static HalQueue *can_queue;
static uint8_t usbTx[USB_TX_BYTES];
static uint16_t usbTxHead;
static uint16_t usbTxCount;
static CanFrame canTx[CAN_TX_FRAMES];

static struct
{
    uint64_t deadline;
    uint32_t token;
} canMeta[CAN_TX_FRAMES];

#define CAN_TRACKED 16

static struct
{
    uint64_t at;
    uint32_t token;
    ErrorCode result;
    uint8_t done;
} tracked[CAN_TRACKED];

static void finishTx(uint32_t token, ErrorCode result, uint64_t at)
{
    if (!token)
    {
        return;
    }

    for (unsigned i = 0; i < CAN_TRACKED; i++)
    {
        if (tracked[i].token == token)
        {
            tracked[i].result = result;
            if (result == ERR_OK)
            {
                tracked[i].at = at;
            }
            else
            {
                tracked[i].at = 0;
            }
            tracked[i].done = 1;
            return;
        }
    }
}

static uint16_t canTxHead;
static uint16_t canTxCount;
static CanState can_state;

void simCommReset(void)
{
    usbSendLimit = UINT16_MAX;
    usb_queue = NULL;
    can_queue = NULL;
    usbTxHead = usbTxCount = 0;
    canTxHead = canTxCount = 0;
    memset(canMeta, 0, sizeof canMeta);
    memset(tracked, 0, sizeof tracked);
    can_state = CAN_ACTIVE;
}

/* Backlog: HAL-02. Accepts what fits in the 8 KB transmit buffer. */
ErrorCode hal_usb_send(const uint8_t *data, uint16_t len, uint16_t *accepted)
{
    if (data == NULL && len > 0)
    {
        return HAL_INVALID_PARAM;
    }
    USB_LOCK();
    uint16_t n = 0;

    while (n < len && n < usbSendLimit && usbTxCount < USB_TX_BYTES)
    {
        usbTx[(usbTxHead + usbTxCount) % USB_TX_BYTES] = data[n++];
        usbTxCount++;
    }
    if (accepted != NULL)
    {
        *accepted = n;
    }
    USB_UNLOCK();
    return ERR_OK;
}

ErrorCode hal_usb_set_receiver(HalQueue *queue)
{
    usb_queue = queue;
    return ERR_OK;
}

uint16_t simUsbTake(uint8_t *data, uint16_t max)
{
    USB_LOCK();
    uint16_t n = 0;

    while (n < max && usbTxCount > 0)
    {
        data[n++] = usbTx[usbTxHead];
        usbTxHead = (uint16_t)((usbTxHead + 1) % USB_TX_BYTES);
        usbTxCount--;
    }
    USB_UNLOCK();
    return n;
}

void simUsbConnect(uint8_t connected)
{
    if (usb_queue != NULL)
    {
        uint8_t selectedKind;
        if (connected)
        {
            selectedKind = USB_CONNECTED;
        }
        else
        {
            selectedKind = USB_DISCONNECTED;
        }
        UsbEvent ev = {selectedKind, 0, {0}};
        (void)hal_queue_send(usb_queue, &ev);
    }
}

/* Backlog: HAL-02. Split into UsbEvent items of at most 64 bytes. */
void simUsbInject(const uint8_t *data, uint16_t len)
{
    while (usb_queue != NULL && len > 0)
    {
        UsbEvent ev = {USB_DATA, 0, {0}};
        if (len > sizeof ev.data)
        {
            ev.len = (uint8_t)(sizeof ev.data);
        }
        else
        {
            ev.len = (uint8_t)(len);
        }
        memcpy(ev.data, data, ev.len);
        (void)hal_queue_send(usb_queue, &ev);
        data += ev.len;
        len = (uint16_t)(len - ev.len);
    }
}

ErrorCode hal_can_send(uint32_t id, const uint8_t *data, uint8_t len)
{
    return hal_can_send_until(id, data, len, UINT64_MAX, 0);
}

ErrorCode hal_can_send_until(uint32_t id, const uint8_t *data, uint8_t len, uint64_t deadline,
                             uint32_t token)
{
    if (len > 8 || (data == NULL && len > 0) || id > 0x1fffffffu)
    {
        return HAL_INVALID_PARAM;
    }
    uint64_t now = hal_time_us();
    if (deadline <= now)
    {
        return IO_TIMEOUT;
    }
    CAN_LOCK();
    int resultSlot = -1;
    if (token)
    {
        for (unsigned i = 0; i < CAN_TRACKED; i++)
        {
            if (tracked[i].token == token)
            {
                CAN_UNLOCK();
                return HAL_BUSY;
            }
            if (!tracked[i].token && resultSlot < 0)
            {
                resultSlot = (int)i;
            }
        }
    }
    if (token && resultSlot < 0)
    {
        CAN_UNLOCK();
        return HAL_QUEUE_FULL;
    }
    if (can_state == CAN_BUS_OFF)
    {
        CAN_UNLOCK();
        return HAL_IO;
    }
    if (canTxCount >= CAN_TX_FRAMES)
    {
        CAN_UNLOCK();
        return HAL_QUEUE_FULL;
    }
    unsigned position = (canTxHead + canTxCount) % CAN_TX_FRAMES;
    canMeta[position].deadline = deadline;
    canMeta[position].token = token;
    if (token)
    {
        memset(&tracked[resultSlot], 0, sizeof tracked[resultSlot]);
        tracked[resultSlot].token = token;
    }
    CanFrame *f = &canTx[position];
    memset(f, 0, sizeof *f);
    f->id = id;
    f->len = len;
    if (len > 0)
    {
        memcpy(f->data, data, len);
    }
    f->timestamp_us = hal_time_us();
    canTxCount++;
    CAN_UNLOCK();
    return ERR_OK;
}

ErrorCode hal_can_set_receiver(HalQueue *queue)
{
    CAN_LOCK();
    can_queue = queue;
    CAN_UNLOCK();
    return ERR_OK;
}

ErrorCode hal_can_state(CanState *state)
{
    if (state == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    CAN_LOCK();
    *state = can_state;
    CAN_UNLOCK();
    return ERR_OK;
}

void simCanInject(const CanFrame *frame)
{
    CAN_LOCK();
    HalQueue *target = can_queue;
    CAN_UNLOCK();
    if (target != NULL && frame != NULL)
    {
        (void)hal_queue_send(target, frame);
    }
}

int simCanTake(CanFrame *frame)
{
    if (!frame)
    {
        return 0;
    }
    CAN_LOCK();

    while (canTxCount)
    {
        unsigned position = canTxHead;
        uint64_t now = hal_time_us();
        canTxHead = (uint16_t)((canTxHead + 1) % CAN_TX_FRAMES);
        canTxCount--;
        if (can_state == CAN_BUS_OFF || now >= canMeta[position].deadline)
        {
            ErrorCode selectedResult;
            if (can_state == CAN_BUS_OFF)
            {
                selectedResult = HAL_IO;
            }
            else
            {
                selectedResult = IO_TIMEOUT;
            }
            finishTx(canMeta[position].token, selectedResult, 0);
            continue;
        }
        *frame = canTx[position];
        /* Legacy take is the model's completed-TX boundary, not admission.
         * Bus arbitration/ACK timing remain the test harness's responsibility. */
        frame->timestamp_us = now;
        finishTx(canMeta[position].token, ERR_OK, now);
        CAN_UNLOCK();
        return 1;
    }
    CAN_UNLOCK();
    return 0;
}

ErrorCode hal_can_tx_result(uint32_t token, uint64_t *at, ErrorCode *result)
{
    if (!token || !at || !result)
    {
        return HAL_INVALID_PARAM;
    }
    CAN_LOCK();

    for (unsigned i = 0; i < CAN_TRACKED; i++)
    {
        if (tracked[i].token == token)
        {
            if (!tracked[i].done)
            {
                CAN_UNLOCK();
                return HAL_BUSY;
            }
            *at = tracked[i].at;
            *result = tracked[i].result;
            memset(&tracked[i], 0, sizeof tracked[i]);
            CAN_UNLOCK();
            return ERR_OK;
        }
    }
    CAN_UNLOCK();
    return HAL_UNKNOWN_ID;
}

void simCanSetState(CanState state)
{
    CAN_LOCK();
    can_state = state;
    if (state == CAN_BUS_OFF)
    {
        /* No model frame is in flight between calls to sim_can_take. */
        while (canTxCount)
        {
            finishTx(canMeta[canTxHead].token, HAL_IO, 0);
            canTxHead = (uint16_t)((canTxHead + 1) % CAN_TX_FRAMES);
            canTxCount--;
        }
    }
    CAN_UNLOCK();
}

/* COM-03: emulate a blocked/short-writing USB endpoint deterministically. */
void simUsbSetSendLimit(uint16_t bytesPerCall)
{
    USB_LOCK();
    usbSendLimit = bytesPerCall;
    USB_UNLOCK();
}

ErrorCode hal_can_diagnostic_read(HalCanDiagnostic *snapshot)
{
    if (snapshot)
    {
        return HAL_NOT_SUPPORTED;
    }
    else
    {
        return HAL_INVALID_PARAM;
    }
}
