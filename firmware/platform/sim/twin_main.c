/** VM-07: run a local .sbp on the same entry/runtime as the board. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "entry.h"
#include "sim_control.h"
#include "row_manager.h"
#include "error_codes.h"
#define RUN_US 10000000u

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "usage: backbone_twin package.sbp\n");
        return 2;
    }
    FILE *f = fopen(argv[1], "rb");
    if (!f)
    {
        return 2;
    }
    if (fseek(f, 0, SEEK_END) != 0)
    {
        fclose(f);
        return 2;
    }
    long size = ftell(f);
    if (size <= 0 || size > 131072)
    {
        fclose(f);
        return 2;
    }
    rewind(f);
    uint8_t *data = malloc((size_t)size);
    if (!data)
    {
        fclose(f);
        return 2;
    }
    if (fread(data, 1, (size_t)size, f) != (size_t)size)
    {
        fclose(f);
        free(data);
        return 2;
    }
    fclose(f);
    simReset();
    uint8_t power[16] = {0};
    power[4] = 0x0a;
    power[5] = 0x50;
    power[8] = 6;
    power[9] = 0x40;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, power, sizeof power);
    simAddBackboneExpanders();
    firmware_start_package(data, (uint32_t)size);
    uint64_t startup = hal_time_us();

    while (row_manager_detach_status() == HAL_BUSY && hal_time_us() - startup < 2000000)
    {
#ifdef SBB_SIM_THREADS
        struct timespec delay = {0, 1000000};
        nanosleep(&delay, NULL);
#else
        for (unsigned n = 0; n < 4; ++n)
        {
            for (unsigned id = 0; id < CONTEXT_COUNT; ++id)
            {
                simStep((ContextId)id);
            }
        }
        simAdvanceUs(1000);
#endif
    }
    if (row_manager_detach_status() != ERR_OK)
    {
        simReset();
        free(data);
        return 1;
    }
    uint64_t start = hal_time_us();

    while (hal_time_us() - start < RUN_US)
    {
#ifdef SBB_SIM_THREADS
        struct timespec delay = {0, 1000000};
        nanosleep(&delay, NULL);
#else
        for (unsigned n = 0; n < 4; ++n)
        {
            for (unsigned id = 0; id < CONTEXT_COUNT; id++)
            {
                simStep((ContextId)id);
            }
        }
        simAdvanceUs(1000);
#endif
    }
    /* Joins every context before releasing the package memory. */
    simReset();
    free(data);
    return 0;
}
