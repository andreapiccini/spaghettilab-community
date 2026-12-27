/** SET-01: actual Comm/Safety/System threads applying and reading settings. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "entry.h"
#include "message_codec.h"
#include "sim_control.h"
#include "error_codes.h"
static sbb_Frame tx;
static sbb_Frame rx;
static uint8_t bytes[8192];
static unsigned size;
static uint32_t ids;
static uint32_t wanted;

static void delay_us(unsigned us)
{
    struct timespec t = {0, (long)us * 1000};
    nanosleep(&t, NULL);
}

static int exchange(unsigned tag)
{
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t len;
    uint16_t n;
    tx.request_id = wanted = ++ids;
    if (message_codec_encode(&tx, raw, sizeof raw, &len) ||
        message_codec_frame(raw, len, wire, sizeof wire, &n))
    {
        return 0;
    }
    simUsbInject(wire, n);
    uint64_t deadline = hal_time_us() + 2000000;

    while (hal_time_us() < deadline)
    {
        size += simUsbTake(bytes + size, sizeof bytes - size);
        unsigned at = 0;

        while (at < size)
        {
            unsigned end = at;

            while (end < size && bytes[end])
            {
                ++end;
            }
            if (end == size)
            {
                break;
            }
            if (message_codec_unframe(bytes + at, (uint16_t)(end - at), raw, sizeof raw, &len) ||
                message_codec_decode(raw, len, &rx))
            {
                return 0;
            }
            at = end + 1;
            if (rx.request_id == wanted)
            {
                memmove(bytes, bytes + at, size - at);
                size -= at;
                return rx.which_body == tag && (tag != sbb_Frame_result_tag ||
                                                (rx.body.result.ok && !rx.body.result.error));
            }
        }
        memmove(bytes, bytes + at, size - at);
        size -= at;
        delay_us(100);
    }
    return 0;
}

static int write(unsigned key, const uint8_t *value, unsigned n)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_write_setting_tag;
    tx.body.write_setting.key = key;
    tx.body.write_setting.value.size = n;
    memcpy(tx.body.write_setting.value.bytes, value, n);
    return exchange(sbb_Frame_result_tag);
}

static int fail(int stage)
{
    int selectedValue;
    if (rx.which_body == sbb_Frame_result_tag)
    {
        selectedValue = rx.body.result.error;
    }
    else
    {
        selectedValue = 0;
    }
    fprintf(stderr,
            "settings stage %d: wanted=%u tag=%u code=%u\n",
            stage,
            wanted,
            rx.which_body,
            selectedValue);
    simReset();
    return stage;
}

int main(void)
{
    simReset();
    uint8_t power[16] = {0};
    power[4] = 0x0a;
    power[5] = 0x50;
    power[8] = 6;
    power[9] = 0x40;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, power, sizeof power);
    simAddBackboneExpanders();
    firmware_start();
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    if (!exchange(sbb_Frame_info_tag))
    {
        return fail(1);
    }
    delay_us(100000);

    for (unsigned i = 0; i < 8; ++i)
    {
        uint8_t brightness = (uint8_t)(i + 1);
        uint8_t selectedElement;
        if (i & 1)
        {
            selectedElement = (uint8_t)(200);
        }
        else
        {
            selectedElement = (uint8_t)(250);
        }
        uint8_t limit[2] = {
            selectedElement,
            0,
        };
        if (!write(0x20, &brightness, 1))
        {
            return fail(2);
        }
        if (!write(0x11, limit, 2))
        {
            return fail(3);
        }
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_read_setting_tag;
        tx.body.read_setting.key = 0x20;
        if (!exchange(sbb_Frame_read_setting_tag) || rx.body.read_setting.key != 0x20 ||
            rx.body.read_setting.value.size != 1 ||
            rx.body.read_setting.value.bytes[0] != brightness)
        {
            return fail(4);
        }
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_read_setting_tag;
        tx.body.read_setting.key = 0x11;
        if (!exchange(sbb_Frame_read_setting_tag) || rx.body.read_setting.key != 0x11 ||
            rx.body.read_setting.value.size != 2 ||
            memcmp(rx.body.read_setting.value.bytes, limit, 2))
        {
            return fail(5);
        }
    }
    simReset();
    puts("Threaded setting commits, hardware limit apply and cached readback passed");
    return 0;
}
