/** IO-04: five actual firmware contexts plus independent HAL completion engine. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "entry.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "internal_bus.h"
#include "error_codes.h"
#include "pulse_threads_sbp.h"

int main(void)
{
    simReset();
    uint8_t powerRegs[16] = {0};
    powerRegs[4] = 0x0a;
    powerRegs[5] = 0x50;
    powerRegs[8] = 6;
    powerRegs[9] = 0x40;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, powerRegs, sizeof powerRegs);
    uint32_t wave[2] = {0x800003e8u, 2000};
    simSetPulseInput(2, wave, 2);
    simAddBackboneExpanders();
    firmware_start_package(pulse_threads_sbp, sizeof pulse_threads_sbp);
    uint64_t deadline = hal_time_us() + 3000000;
    unsigned mask = 0;
    int failed = 0;
    while (hal_time_us() < deadline && mask != 7 && !failed)
    {
        for (unsigned i = 0; i < 3; ++i)
        {
            uint8_t bytes[8], length;
            uint64_t when;
            Quality quality;
            if (internal_bus_read((uint16_t)(0x300 + i), bytes, &length, &when, &quality) ==
                    ERR_OK &&
                quality == QUALITY_GOOD)
            {
                uint32_t value = 0;
                memcpy(&value, bytes, 4);
                if (length != 4 || value != (i < 2 ? 2u : 0u))
                {
                    failed = 1;
                }
                else
                {
                    mask |= 1u << i;
                }
            }
        }
        struct timespec delay = {0, 1000000};
        nanosleep(&delay, NULL);
    }
    simReset();
    if (failed || mask != 7)
    {
        return 1;
    }
    puts("Threaded pulse send/receive, real row setup and result publication passed");
    return 0;
}
