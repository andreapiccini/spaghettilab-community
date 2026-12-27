/** Full cooperative firmware + SIM BLE HAL byte stream. Test-only process;
 * pairing is provisioned through physical USB Flow, not a second dispatcher.
 * Ticks follow boundary requests; no physical SMP/GATT/timing claim.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <poll.h>
#include <unistd.h>
#include "entry.h"
#include "hal_storage.h"
#include "flow_channel.h"
#include "message_codec.h"
#include "sim_control.h"

#include "error_codes.h"
static sbb_Frame tx;
static sbb_Frame rx;
static uint8_t input[8192];
static unsigned size;
static unsigned at;
static uint32_t generation;

static void tick(void)
{
    simAdvanceUs(1000);

    for (unsigned n = 0; n < 4; n++)
    {
        simStep(CONTEXT_SAFETY);
        simStep(CONTEXT_RUNTIME);
    }
    simStep(CONTEXT_CAN);
    simStep(CONTEXT_COMM);
    simStep(CONTEXT_SYSTEM);
}

static int usb(void)
{
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t n;
    uint16_t m;
    if (message_codec_encode(&tx, raw, sizeof raw, &n) != ERR_OK ||
        message_codec_frame(raw, n, wire, sizeof wire, &m) != ERR_OK)
    {
        return 0;
    }
    simUsbInject(wire, m);

    for (unsigned i = 0; i < 32; i++)
    {
        simStep(CONTEXT_COMM);
        size += simUsbTake(input + size, (uint16_t)(sizeof input - size));

        while (at < size)
        {
            unsigned end = at;

            while (end < size && input[end])
            {
                end++;
            }
            if (end == size)
            {
                break;
            }
            if (end > at &&
                message_codec_unframe(input + at, (uint16_t)(end - at), raw, sizeof raw, &n) ==
                    ERR_OK &&
                message_codec_decode(raw, n, &rx) == ERR_OK)
            {
                at = end + 1;
                if (rx.request_id == tx.request_id)
                {
                    return 1;
                }
            }
            else
            {
                at = end + 1;
            }
        }
    }
    return 0;
}

int main(void)
{
    simReset();
    simSetUniqueId(0x12345678);
    uint8_t regs[16] = {0};
    regs[4] = 0x0a;
    regs[5] = 0x50;
    regs[8] = 6;
    regs[9] = 0x40;
    if (simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, regs, sizeof regs) != ERR_OK)
    {
        return 1;
    }
    simAddBackboneExpanders();
    firmware_start();

    for (unsigned i = 0; i < 100; i++)
    {
        tick();
    }
    tx.request_id = 1;
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    if (!usb() || rx.which_body != sbb_Frame_info_tag)
    {
        return 2;
    }
    uint64_t uid = rx.body.info.unique_id;
    memset(&tx, 0, sizeof tx);
    tx.request_id = 2;
    tx.which_body = sbb_Frame_radio_control_tag;
    tx.body.radio_control.action = sbb_RadioControl_Action_BLE_START;
    if (!usb() || rx.which_body != sbb_Frame_radio_control_tag || rx.body.radio_control.error)
    {
        return 3;
    }
    memset(&tx.body.radio_control, 0, sizeof tx.body.radio_control);
    tx.request_id = 3;
    tx.body.radio_control.action = sbb_RadioControl_Action_PAIR;
    if (!usb() || rx.which_body != sbb_Frame_radio_control_tag || rx.body.radio_control.error ||
        rx.body.radio_control.pairing_code.size != 16)
    {
        return 4;
    }
    uint8_t code[16];
    memcpy(code, rx.body.radio_control.pairing_code.bytes, sizeof code);
    memset(&tx, 0, sizeof tx);
    tx.request_id = 4;
    tx.which_body = sbb_Frame_status_tag;
    if (!usb() || rx.which_body != sbb_Frame_status_tag)
    {
        return 5;
    }
    uint8_t statusBytes[600];
    uint16_t statusSize = 0;
    if (message_codec_encode(&rx, statusBytes, sizeof statusBytes, &statusSize) != ERR_OK)
    {
        return 6;
    }
    printf("USB_STATUS ");

    for (unsigned i = 0; i < statusSize; i++)
    {
        printf("%02x", statusBytes[i]);
    }
    putchar('\n');
    simUsbConnect(0);
    simStep(CONTEXT_COMM);
    printf("READY %016llx ", (unsigned long long)uid);

    for (unsigned i = 0; i < sizeof code; i++)
    {
        printf("%02x", code[i]);
    }
    putchar('\n');
    fflush(stdout);
    char line[1024];

    while (fgets(line, sizeof line, stdin))
    {
        ErrorCode err = ERR_OK;
        if (!strcmp(line, "QUIT\n"))
        {
            break;
        }
        if (!strcmp(line, "ATTACH\n"))
        {
            err = simRadioPeer(RADIO_BLE, 1, &generation);
        }
        else if (!strcmp(line, "DETACH\n"))
        {
            err = simRadioPeer(RADIO_BLE, 0, &generation);
        }
        else if (!strncmp(line, "WRITE ", 6))
        {
            size_t len = strcspn(line + 6, "\r\n");
            uint8_t data[244];
            if (!len || (len & 1) || len > sizeof data * 2)
            {
                err = HAL_INVALID_PARAM;
            }
            else
            {
                for (size_t i = 0; i < len / 2; i++)
                {
                    unsigned byte;
                    if (sscanf(line + 6 + 2 * i, "%2x", &byte) != 1)
                    {
                        err = HAL_INVALID_PARAM;
                        break;
                    }
                    data[i] = (uint8_t)byte;
                }
                if (err == ERR_OK)
                {
                    err = simRadioInject(RADIO_BLE, generation, data, (uint16_t)(len / 2));
                }
            }
        }
        else if (strcmp(line, "POLL\n"))
        {
            err = HAL_INVALID_PARAM;
        }
        tick();
        uint8_t bytes[244];
        uint16_t n;

        while ((n = simRadioTake(RADIO_BLE, generation, bytes, sizeof bytes)))
        {
            printf("DATA ");

            for (unsigned i = 0; i < n; i++)
            {
                printf("%02x", bytes[i]);
            }
            putchar('\n');
        }
        RadioStatus status;
        hal_radio_link_status(RADIO_BLE, &status);
        printf("RESULT %u %u\n", err, status.connected);
        fflush(stdout);
    }
    simReset();
    return 0;
}
