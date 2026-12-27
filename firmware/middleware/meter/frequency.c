/** MEAS-02: borrowed static capture storage lives through cancellation notice. */
#include <string.h>
#include "meter_private.h"
#include "row_manager.h"
#include "hal_pwm_capture.h"
#include "internal_bus.h"
#include "error_codes.h"
#define EDGE_COUNT 512u
static Edge edges[EDGE_COUNT];
static HalQueue *runtime;
static uint8_t active;
static uint8_t canceled;
static uint8_t owner;
static RowId capture_row;
static ErrorCode cancel_reason;
static uint16_t operation;

void meter_frequency_init(HalQueue *queue)
{
    runtime = queue;
    active = canceled = 0;
    operation = 0;
}

ErrorCode meter_measure_frequency(uint8_t pt, RowId row, uint32_t window_ms, uint16_t id)
{
    if (pt >= 32 || row >= 16 || !window_ms || window_ms > 1000 || !id || id >= 0x8000 || !runtime)
    {
        return SYS_INVALID_VALUE;
    }
    if (active)
    {
        return MEAS_BUSY;
    }
    RowStatus status;
    if (row_manager_row_state(row, &status) != ERR_OK || status.mode != ROW_MODE_INPUT ||
        status.state != ROW_STATE_CONNECTED)
    {
        return MEAS_ROW_NOT_READY;
    }
    ErrorCode err = meter_reserve(pt, METER_DIGITAL);
    if (err != ERR_OK)
    {
        return err;
    }
    err = hal_capture_edges(row, window_ms * 1000u, edges, EDGE_COUNT, (Completion){runtime, id});
    if (err != ERR_OK)
    {
        meter_release(pt, METER_DIGITAL);
        return err;
    }
    active = 1;
    canceled = 0;
    owner = pt;
    operation = id;
    capture_row = row;
    cancel_reason = IO_TIMEOUT;
    return ERR_OK;
}

uint8_t meter_take_result(uint16_t id, ErrorCode status, uint16_t length, uint32_t values[2])
{
    if (!active || operation != id)
    {
        return 0;
    }
    values[0] = 0;
    if (canceled)
    {
        values[1] = cancel_reason;
    }
    else
    {
        values[1] = status;
    }
    RowStatus current;
    if (values[1] == ERR_OK &&
        (row_manager_row_state(capture_row, &current) != ERR_OK || current.mode != ROW_MODE_INPUT ||
         current.state != ROW_STATE_CONNECTED))
    {
        values[1] = MEAS_ROW_NOT_READY;
    }
    if (values[1] == ERR_OK)
    {
        uint32_t first = 0;
        uint32_t last = 0;
        unsigned rising = 0;
        if (length > EDGE_COUNT)
        {
            values[1] = HAL_IO;
        }
        else
        {
            for (unsigned i = 0; i < length; ++i)
            {
                if (edges[i].level)
                {
                    if (!rising)
                    {
                        first = edges[i].time_us;
                    }
                    last = edges[i].time_us;
                    ++rising;
                }
            }
        }
        if (values[1] == ERR_OK)
        {
            uint32_t elapsed = last - first;
            if (rising < 2 || !elapsed)
            {
                values[1] = MEAS_OUT_OF_RANGE;
            }
            else
            {
                float hz = (float)(rising - 1) * 1000000.0f / (float)elapsed;
                memcpy(&values[0], &hz, 4);
            }
        }
    }
    (void)meter_release(owner, METER_DIGITAL);
    active = 0;
    operation = 0;
    return 1;
}

uint8_t meter_cancel_operation(uint16_t id)
{
    if (!active || operation != id)
    {
        return 0;
    }
    canceled = 1;
    (void)hal_capture_cancel();
    return 1;
}

void meter_frequency_cancel_pt(uint8_t pt)
{
    if (active && owner == pt)
    {
        (void)meter_cancel_operation(operation);
    }
}

ErrorCode meter_quiescent(void)
{
    if (active)
    {
        return HAL_BUSY;
    }
    else
    {
        return meter_capture_quiescent();
    }
}

void meter_frequency_round(void)
{
    if (!active || canceled)
    {
        return;
    }
    RowStatus status;
    if (row_manager_row_state(capture_row, &status) != ERR_OK || status.mode != ROW_MODE_INPUT ||
        status.state != ROW_STATE_CONNECTED)
    {
        cancel_reason = MEAS_ROW_NOT_READY;
        (void)meter_cancel_operation(operation);
    }
}

ErrorCode meter_frequency_stop(uint8_t pt, RowId row)
{
    if (active && capture_row == row)
    {
        if (pt != 0xff && owner != pt)
        {
            return IO_NOT_DECLARED;
        }
        (void)meter_cancel_operation(operation);
    }
    return ERR_OK;
}

uint8_t meter_frequency_pending(uint8_t pt)
{
    return active && owner == pt;
}
