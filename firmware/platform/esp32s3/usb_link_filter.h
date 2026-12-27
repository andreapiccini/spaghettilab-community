/* Private sampled connection filter. DEC-USB-LINK-20261216. */
#pragma once
#include <stdint.h>
#define USB_LINK_ABSENCE_US UINT64_C(30000)

typedef struct
{
    uint64_t absentSince;
    uint8_t connected;
    uint8_t pending;
} UsbLinkFilter;

/* -1: no transition, 0: confirmed disconnect, 1: connect.
 * Only a positive SDK observation cancels absence; buffered data is not proof
 * of connectivity. Unsigned subtraction also handles counter wrap. */
static inline int usbLinkFilterUpdate(UsbLinkFilter *s, int present, uint64_t now)
{
    if (present)
    {
        s->pending = 0;
        if (s->connected)
        {
            return -1;
        }
        s->connected = 1;
        return 1;
    }
    if (!s->connected)
    {
        return -1;
    }
    if (!s->pending)
    {
        s->pending = 1;
        s->absentSince = now;
        return -1;
    }
    if (now - s->absentSince < USB_LINK_ABSENCE_US)
    {
        return -1;
    }
    s->pending = 0;
    s->connected = 0;
    return 0;
}
