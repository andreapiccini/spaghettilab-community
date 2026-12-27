/** SYS-02: native startup workers, no Runtime, real Comm/Safety/System threads. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "entry.h"
#include "mode_manager.h"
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
    uint64_t deadline = hal_time_us() + 1000000;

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
                return rx.which_body == tag;
            }
        }
        memmove(bytes, bytes + at, size - at);
        size -= at;
        delay_us(100);
    }
    return 0;
}

static int fail(int stage)
{
    unsigned int selectedValue;
    if (rx.which_body == sbb_Frame_result_tag)
    {
        selectedValue = (unsigned)rx.body.result.error;
    }
    else
    {
        selectedValue = 0u;
    }
    fprintf(stderr,
            "startup recovery stage %d: wanted=%u tag=%u error=0x%04x\n",
            stage,
            wanted,
            rx.which_body,
            selectedValue);
    simReset();
    return stage;
}

int main(int argc, char **argv)
{
    uint8_t noMatrix = argc == 2 && !strcmp(argv[1], "no-matrix");
    simReset();
    uint8_t power[16] = {0};
    uint8_t expanders[2][8] = {{0}};
    if (noMatrix && simSetClockDivisor(4) != ERR_OK)
    {
        return fail(20);
    }
    power[4] = 0x0a;
    power[5] = 0x50;
    power[8] = 6;
    power[9] = 0x40;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, power, sizeof power);
    simAddI2cDevice(BUS_I2C_INTERNAL, 0x20, expanders[0], 8);
    uint16_t selectedAddress;
    if (noMatrix)
    {
        selectedAddress = 0x22;
    }
    else
    {
        selectedAddress = 0x21;
    }
    simAddI2cDevice(BUS_I2C_INTERNAL, selectedAddress, expanders[1], 8);
    /* 0x22 is intentionally absent. */
    firmware_start();
    BoardMode mode;
    if (noMatrix)
    {
        if (mode_manager_current(&mode) != ERR_OK || mode != BOARD_MODE_IDLE)
        {
            return fail(21);
        }

        for (unsigned id = 0; id < CONTEXT_COUNT; ++id)
        {
            if (!simContextCreated((ContextId)id))
            {
                return fail(22);
            }
        }
        tx.which_body = sbb_Frame_hello_tag;
        tx.body.hello.protocol_version = 1;
        if (!exchange(sbb_Frame_info_tag) || !rx.body.info.optional_hardware_known ||
            rx.body.info.matrix_available || rx.body.info.buffered_reference_available)
        {
            return fail(23);
        }
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_set_rows_tag;
        tx.body.set_rows.rows_count = 1;
        tx.body.set_rows.rows[0].row = 0;
        tx.body.set_rows.rows[0].mode = 5;
        if (!exchange(sbb_Frame_result_tag) || rx.body.result.error != HAL_NOT_SUPPORTED)
        {
            return fail(24);
        }
        if (simMatrixWrites(NULL, 0xffff))
        {
            return fail(25);
        }
        simReset();
        puts(
            "Threaded no-matrix startup runs all contexts, hides optional features and refuses NET");
        return 0;
    }
    if (mode_manager_current(&mode) != ERR_OK || mode != BOARD_MODE_RECOVERY)
    {
        return fail(1);
    }
    if (simContextCreated(CONTEXT_RUNTIME) || simContextCreated(CONTEXT_CAN) ||
        !simContextCreated(CONTEXT_SAFETY) || !simContextCreated(CONTEXT_COMM) ||
        !simContextCreated(CONTEXT_SYSTEM))
    {
        return fail(2);
    }
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    if (!exchange(sbb_Frame_info_tag))
    {
        return fail(3);
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_status_tag;
    if (!exchange(sbb_Frame_status_tag) || rx.body.status.board_mode != BOARD_MODE_RECOVERY)
    {
        return fail(4);
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_capture_tag;
    if (!exchange(sbb_Frame_result_tag) || rx.body.result.error != PRG_STATE_NOT_ALLOWED)
    {
        return fail(5);
    }
    delay_us(100000);
    uint8_t colors[16][3];
    simGetLeds(colors);

    for (unsigned row = 0; row < 16; ++row)
    {
        if (!colors[row][0] || colors[row][1] || colors[row][2])
        {
            return fail(6);
        }
    }
    if (simGetSignal(SIGNAL_VPORT_EN))
    {
        return fail(7);
    }
    simReset();
    puts("Threaded recovery keeps USB/Safety/LEDs active with no Runtime/CAN");
    return 0;
}
