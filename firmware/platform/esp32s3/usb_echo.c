/** HAL-08 diagnostic: actual USB HAL, bounded stop-and-wait echo, no console bytes. */
#include <string.h>
#include "usb_echo.h"
#include "hal_comm.h"
#include "hal_platform_services.h"
#include "error_codes.h"
#ifdef SBB_USB_ECHO
#include "sdkconfig.h"
#if (defined(CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG) && CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG) ||         \
    (defined(CONFIG_ESP_CONSOLE_SECONDARY_USB_SERIAL_JTAG) &&                                      \
     CONFIG_ESP_CONSOLE_SECONDARY_USB_SERIAL_JTAG)
#error "USB echo requires the console on UART, never on the binary USB channel"
#endif
#endif
#define ECHO_CAPACITY 256
#define ECHO_EVENTS 16
#define ECHO_STALL_US 2000000u
static HalQueue *queue;
static uint8_t bytes[ECHO_CAPACITY];
static uint8_t started;
static uint16_t used;
static uint64_t progressed;
static ErrorCode failure;

static ErrorCode retire(ErrorCode err)
{
    used = 0;
    started = 0;
    failure = err;
    (void)hal_usb_set_receiver(NULL);
    return err;
}

ErrorCode usbEchoStart(void)
{
    if (started)
    {
        return HAL_BUSY;
    }
    used = 0;
    failure = ERR_OK;
    if (!queue)
    {
        ErrorCode err = hal_queue_create(ECHO_EVENTS, sizeof(UsbEvent), &queue);
        if (err != ERR_OK)
        {
            failure = err;
            return err;
        }
    }
    ErrorCode err = hal_usb_set_receiver(queue);
    if (err != ERR_OK)
    {
        return retire(err);
    }
    progressed = hal_time_us();
    started = 1;
    return ERR_OK;
}

ErrorCode usbEchoRound(void)
{
    if (!started)
    {
        if (failure)
        {
            return failure;
        }
        else
        {
            return HAL_INVALID_PARAM;
        }
    }

    /* Drain link changes before submitting more bytes. This cannot retract
     * bytes already accepted by the driver; physical link tests remain needed. */
    for (unsigned n = 0; n < ECHO_EVENTS; ++n)
    {
        UsbEvent ev;
        ErrorCode err = hal_queue_receive(queue, &ev, 0);
        if (err == HAL_TIMEOUT)
        {
            break;
        }
        if (err != ERR_OK)
        {
            return retire(err);
        }
        if (ev.kind == USB_DISCONNECTED)
        {
            return retire(HAL_IO);
        }
        if (ev.kind == USB_CONNECTED)
        {
            continue;
        }
        if (ev.kind != USB_DATA || ev.len > sizeof ev.data)
        {
            return retire(HAL_IO);
        }
        if (ev.len > ECHO_CAPACITY - used)
        {
            return retire(HAL_QUEUE_FULL);
        }
        if (!used && ev.len)
        {
            progressed = hal_time_us();
        }
        memcpy(bytes + used, ev.data, ev.len);
        used += ev.len;
    }
    if (used)
    {
        uint16_t accepted = 0;
        ErrorCode err = hal_usb_send(bytes, used, &accepted);
        if (err != ERR_OK)
        {
            return retire(err);
        }
        if (accepted > used)
        {
            return retire(HAL_IO);
        }
        if (accepted)
        {
            used -= accepted;
            memmove(bytes, bytes + accepted, used);
            progressed = hal_time_us();
        }
        else if (hal_time_us() - progressed >= ECHO_STALL_US)
        {
            return retire(HAL_TIMEOUT);
        }
    }
    return ERR_OK;
}
