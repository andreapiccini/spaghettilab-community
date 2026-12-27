/** MEAS-01: input-only single measurements, exclusive hardware and 8 samples.
 * All entry points belong to Runtime. Safety's INA226 uses separate I2C.
 */
#include "row_adc.h"
#include "meter.h"
#include "row_manager.h"
#include "hal_pin.h"
#include "hal_analog.h"
#include "error_codes.h"
#include "meter_private.h"
static uint8_t holders[METER_RESOURCE_COUNT];

ErrorCode meter_init(HalQueue *runtime_queue)
{
    meter_samples_init();
    meter_async_init(runtime_queue);

    for (unsigned i = 0; i < METER_RESOURCE_COUNT; ++i)
    {
        holders[i] = 0xff;
    }
    ErrorCode err = meter_capture_init(runtime_queue);
    if (err == ERR_OK)
    {
        err = meter_recorder_init(runtime_queue);
    }
    return err;
}

ErrorCode meter_reserve(uint8_t pt, MeterResource resource)
{
    if ((pt >= 32 && pt != METER_FLOW_HOLDER) || (unsigned)resource >= METER_RESOURCE_COUNT)
    {
        return SYS_INVALID_VALUE;
    }
    if (holders[resource] != 0xff)
    {
        return MEAS_BUSY;
    }
    holders[resource] = pt;
    return ERR_OK;
}

ErrorCode meter_release(uint8_t pt, MeterResource resource)
{
    if ((pt >= 32 && pt != METER_FLOW_HOLDER) || (unsigned)resource >= METER_RESOURCE_COUNT ||
        holders[resource] != pt)
    {
        return SYS_INVALID_VALUE;
    }
    holders[resource] = 0xff;
    return ERR_OK;
}

void meter_cancel_pt(uint8_t pt)
{
    meter_async_cancel_pt(pt);

    for (unsigned i = 0; i < METER_RESOURCE_COUNT; ++i)
    {
        if (holders[i] == pt && !(i == METER_DIGITAL && meter_frequency_pending(pt)))
        {
            holders[i] = 0xff;
        }
    }
}

static ErrorCode ready(RowId row)
{
    RowStatus status;
    if (row_manager_row_state(row, &status) != ERR_OK || status.mode != ROW_MODE_INPUT ||
        status.state != ROW_STATE_CONNECTED)
    {
        return MEAS_ROW_NOT_READY;
    }
    return ERR_OK;
}

ErrorCode meter_sample_level(RowId row, uint8_t *level)
{
    if (!level)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = ready(row);
    if (err != ERR_OK)
    {
        return err;
    }
    uint8_t value = 0;
    err = hal_pin_read(row, &value);
    if (err == ERR_OK)
    {
        err = ready(row);
    }
    if (err == ERR_OK)
    {
        *level = value;
    }
    return err;
}

ErrorCode meter_sample_voltage(RowId row, float *volts)
{
    if (!volts)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = ready(row);
    if (err != ERR_OK)
    {
        return err;
    }
    float gain;
    err = row_adc_snapshot(&gain);
    uint32_t sum = 0;

    for (unsigned i = 0; i < 8 && err == ERR_OK; ++i)
    {
        uint16_t mv;
        err = hal_analog_read(row, &mv);
        if (err == ERR_OK)
        {
            if (mv > HAL_ANALOG_MAX_MV)
            {
                err = MEAS_OUT_OF_RANGE;
            }
            else
            {
                sum += mv;
            }
        }
    }
    if (err == ERR_OK)
    {
        err = ready(row);
    }
    float corrected;
    if (err == ERR_OK)
    {
        err = row_adc_apply((float)sum / 8.0f, gain, HAL_ANALOG_MAX_MV, &corrected);
    }
    if (err == ERR_OK)
    {
        *volts = corrected / 1000.0f;
        row_manager_note_voltage(row, *volts);
    }
    return err;
}

ErrorCode meter_measure_level(uint8_t pt, RowId row, uint8_t *level)
{
    if (!level)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = ready(row);
    if (err != ERR_OK)
    {
        return err;
    }
    err = meter_reserve(pt, METER_DIGITAL);
    if (err != ERR_OK)
    {
        return err;
    }
    err = meter_sample_level(row, level);
    (void)meter_release(pt, METER_DIGITAL);
    return err;
}

ErrorCode meter_measure_voltage(uint8_t pt, RowId row, float *volts)
{
    if (!volts)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = ready(row);
    if (err != ERR_OK)
    {
        return err;
    }
    err = meter_reserve(pt, METER_ADC);
    if (err != ERR_OK)
    {
        return err;
    }
    err = meter_sample_voltage(row, volts);
    (void)meter_release(pt, METER_ADC);
    return err;
}

uint8_t meter_runtime_idle(void)
{
    for (unsigned i = 0; i < METER_RESOURCE_COUNT; ++i)
    {
        if (holders[i] != 0xff)
        {
            return 0;
        }
    }
    return meter_quiescent() == ERR_OK && meter_capture_runtime_idle() &&
           meter_recorder_runtime_idle() && meter_samples_runtime_idle();
}
