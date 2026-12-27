/**
 * @file bench_pin.c
 * @brief Bench commands of HAL-04: pin_read, pin_write, mv, stream.
 */
#include <stdio.h>
#include <stdlib.h>

#include "bench.h"
#include "decisions.h"
#include "error_codes.h"
#include "hal_analog.h"
#include "hal_pin.h"
#include "hal_platform_services.h"

ErrorCode benchPinRead(int argc, char **argv)
{
    if (argc < 2)
    {
        return HAL_INVALID_PARAM;
    }
    RowId row = (RowId)atoi(argv[1]);
    uint8_t level = 0;
    ErrorCode err = hal_pin_mode(row, PIN_INPUT);
    if (err == ERR_OK)
    {
        err = hal_pin_read(row, &level);
    }
    if (err == ERR_OK)
    {
        printf("%u\n", level);
    }
    return err;
}

ErrorCode benchPinWrite(int argc, char **argv)
{
    if (argc < 3)
    {
        return HAL_INVALID_PARAM;
    }
    RowId row = (RowId)atoi(argv[1]);
    ErrorCode err = hal_pin_mode(row, PIN_OUTPUT);
    if (err == ERR_OK)
    {
        err = hal_pin_write(row, (uint8_t)atoi(argv[2]));
    }
    return err;
}

ErrorCode benchMv(int argc, char **argv)
{
    if (argc < 2)
    {
        return HAL_INVALID_PARAM;
    }
    uint16_t mv = 0;
    ErrorCode err = hal_analog_read((RowId)atoi(argv[1]), &mv);
    if (err == ERR_OK)
    {
        printf("%u mV\n", mv);
    }
    return err;
}

/* HAL-04: stream R HZ N -> number of samples and mean. */
ErrorCode benchStream(int argc, char **argv)
{
    if (argc < 4)
    {
        return HAL_INVALID_PARAM;
    }
    uint32_t count = (uint32_t)strtoul(argv[3], NULL, 0);
    if (!count || count > D53_CAPTURE_BUFFER_BYTES / 2u)
    {
        return HAL_INVALID_PARAM;
    }
    static HalQueue *queue;
    if (queue == NULL)
    {
        ErrorCode err = hal_queue_create(1, sizeof(HalCompletion), &queue);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    uint16_t *buffer = NULL;
    ErrorCode err = hal_big_alloc(count * sizeof *buffer, (void **)&buffer);
    if (err != ERR_OK)
    {
        return err;
    }
    err = hal_analog_stream((RowId)atoi(argv[1]),
                            (uint32_t)strtoul(argv[2], NULL, 0),
                            buffer,
                            count,
                            (Completion){queue, 1});
    if (err == ERR_OK)
    {
        HalCompletion c;

        /* Retain the buffer until the asynchronous HAL has relinquished it. */
        while (hal_queue_receive(queue, &c, 100000) != ERR_OK)
        {
        }
        err = c.status;
        if (err == ERR_OK && c.length > count)
        {
            err = HAL_IO;
        }
        if (err == ERR_OK)
        {
            uint64_t sum = 0;

            for (uint32_t i = 0; i < c.length; i++)
            {
                sum += buffer[i];
            }
            unsigned long selectedValue;
            if (c.length)
            {
                selectedValue = (unsigned long)(sum / c.length);
            }
            else
            {
                selectedValue = (unsigned long)(0);
            }
            printf("%u samples, mean %lu mV\n", c.length, selectedValue);
        }
    }
    ErrorCode released = hal_big_free(buffer);
    if (err == ERR_OK)
    {
        return released;
    }
    else
    {
        return err;
    }
}
