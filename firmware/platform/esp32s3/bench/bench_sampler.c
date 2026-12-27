/** MEAS-03 final-bench entry point. Built/linked now, never auto-executed. */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include "bench.h"
#include "error_codes.h"
#include "decisions.h"
#include "hal_sampler.h"
#include "hal_pin.h"
#include "hal_rows.h"
#include "hal_platform_services.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
static HalQueue *queue;
static GateState gates;
static uint8_t gatePending;

static ErrorCode number(const char *text, uint32_t *value)
{
    char *end;
    errno = 0;
    unsigned long parsed = strtoul(text, &end, 0);
    if (errno || !*text || *end || *text == '-' || parsed > UINT32_MAX)
    {
        return HAL_INVALID_PARAM;
    }
    *value = (uint32_t)parsed;
    return ERR_OK;
}

ErrorCode benchSample(int argc, char **argv)
{
    if (argc != 5)
    {
        return HAL_INVALID_PARAM;
    }
    uint32_t mask;
    uint32_t analog;
    uint32_t rate;
    uint32_t total;
    if (number(argv[1], &mask) || number(argv[2], &analog) || number(argv[3], &rate) ||
        number(argv[4], &total) || !mask || mask > 0xffff || analog > 1 || !rate || !total ||
        total > D53_CAPTURE_BUFFER_BYTES / 2)
    {
        return HAL_INVALID_PARAM;
    }
    if (hal_sampler_quiescent() != ERR_OK)
    {
        return HAL_BUSY;
    }
    if (!queue && hal_queue_create(2, sizeof(HalCompletion), &queue) != ERR_OK)
    {
        return SYS_OUT_OF_MEMORY;
    }
    HalCompletion notice;
    if (gatePending)
    {
        if (hal_queue_receive(queue, &notice, 0) != ERR_OK)
        {
            return HAL_BUSY;
        }
        gatePending = 0;
    }

    while (hal_queue_receive(queue, &notice, 0) == ERR_OK)
    {
    }

    for (unsigned row = 0; row < 16; ++row)
    {
        if (mask & (1u << row))
        {
            ErrorCode err = hal_row_read_gates((RowId)row, &gates, (Completion){queue, 1});
            if (err != ERR_OK)
            {
                return err;
            }
            gatePending = 1;
            if (hal_queue_receive(queue, &notice, 1000000) != ERR_OK)
            {
                return HAL_TIMEOUT;
            }
            gatePending = 0;
            if (notice.status != ERR_OK)
            {
                return notice.status;
            }
            if (gates != GATES_HIZ)
            {
                return MEAS_ROW_NOT_READY;
            }
            err = hal_pin_mode((RowId)row, PIN_INPUT);
            if (err != ERR_OK)
            {
                return err;
            }
        }
    }
    HalSamplerConfig config = {(uint16_t)mask, (uint8_t)analog, rate};
    ErrorCode err = hal_sampler_start(&config, (Completion){queue, 2});
    if (err != ERR_OK)
    {
        return err;
    }
    uint64_t deadline = hal_time_us() + (uint64_t)total * 1000000u / rate + 2000000u;
    uint64_t sum = 0;
    uint32_t got = 0;
    uint32_t rising = 0;
    uint32_t first = 0;
    uint32_t last = 0;
    uint16_t min = 0xffff;
    uint16_t max = 0;
    uint16_t previous = 0;
    uint16_t bit = (uint16_t)(mask & (~mask + 1u));
    uint16_t initial[16];
    unsigned saved = 0;

    while (got < total)
    {
        uint16_t values[512];
        uint16_t count = 0;
        uint16_t capacity;
        if (total - got > 512)
        {
            capacity = (uint16_t)(512);
        }
        else
        {
            capacity = (uint16_t)(total - got);
        }
        err = hal_sampler_read(values, capacity, &count);
        if (err == HAL_BUSY)
        {
            if (hal_time_us() >= deadline)
            {
                err = HAL_TIMEOUT;
                break;
            }
            vTaskDelay(1);
            continue;
        }
        if (err != ERR_OK)
        {
            break;
        }

        for (unsigned i = 0; i < count; ++i)
        {
            uint16_t value = values[i];
            if (saved < 16)
            {
                initial[saved++] = value;
            }
            if (value < min)
            {
                min = value;
            }
            if (value > max)
            {
                max = value;
            }
            sum += value;
            if (got && !(previous & bit) && (value & bit))
            {
                if (!rising)
                {
                    first = got;
                }
                last = got;
                ++rising;
            }
            previous = value;
            ++got;
        }
    }
    (void)hal_sampler_stop();
    uint64_t stopDeadline = hal_time_us() + 2000000;

    while (hal_sampler_quiescent() != ERR_OK && hal_time_us() < stopDeadline)
    {
        vTaskDelay(1);
    }
    if (hal_sampler_quiescent() != ERR_OK)
    {
        return HAL_TIMEOUT;
    }
    if (hal_queue_receive(queue, &notice, 1000000) != ERR_OK || notice.operation_id != 2)
    {
        return HAL_TIMEOUT;
    }
    if (err == ERR_OK)
    {
        err = notice.status;
    }
    double selectedMean;
    if (got)
    {
        selectedMean = (double)sum / got;
    }
    else
    {
        selectedMean = 0;
    }
    printf(
        "%lu samples, min=%u max=%u mean=%.3f; first:", (unsigned long)got, min, max, selectedMean);

    for (unsigned i = 0; i < saved; ++i)
    {
        printf(" %04X", initial[i]);
    }
    if (!analog && rising > 1 && last != first)
    {
        printf("; bit=%04X %.6f Hz", bit, (double)(rising - 1) * rate / (last - first));
    }
    printf("\n");
    return err;
}
