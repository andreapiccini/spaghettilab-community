/** GEN-01: shared Y7 DC output, nonblocking settling and fail-closed readback.
 * All public calls run in Runtime. Safety can independently inhibit the HAL.
 */
#include "row_adc.h"
#include <math.h>
#include <string.h>
#include "generator.h"
#include "row_manager.h"
#include "meter.h"
#include "hal_analog.h"
#include "hal_pwm_capture.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "hal_rows.h"
#include "system_tables.h"
#include "error_codes.h"
#include "diagnostics.h"
#include "health_supervisor.h"
#define STOP_TIMEOUT_US UINT64_C(500000)
static HalQueue *runtime;

static struct
{
    uint8_t active;
    uint8_t stopping;
    uint8_t ready;
    uint8_t sent;
    uint8_t owner;
    uint8_t square;
    uint8_t stopFaulted;
    RowId row;
    uint16_t mv;
    uint16_t operation;
    uint64_t due;
    float measured;
    ErrorCode result;
} g;

ErrorCode generator_init(void)
{
    memset(&g, 0, sizeof g);
    runtime = NULL;
    return ERR_OK;
}

ErrorCode generator_bind_queue(HalQueue *queue)
{
    if (!queue)
    {
        return SYS_INVALID_VALUE;
    }
    runtime = queue;
    return ERR_OK;
}

static ErrorCode readyMode(RowId row, RowMode mode)
{
    RowStatus s;
    if (row_manager_row_state(row, &s) != ERR_OK || s.state != ROW_STATE_CONNECTED ||
        s.mode != mode || (mode == ROW_MODE_NET && !s.net))
    {
        return MEAS_ROW_NOT_READY;
    }
    return ERR_OK;
}

static ErrorCode shutdown(ErrorCode reason)
{
    if (g.stopFaulted)
    {
        return HAL_TIMEOUT;
    }
    if (g.stopping && hal_time_us() - g.due >= STOP_TIMEOUT_US)
    {
        /* Runtime still makes progress, so its heartbeat cannot detect this
         * failed output cleanup. Never extend the first-failure deadline. */
        g.stopFaulted = 1;
        (void)health_supervisor_force_restart(HAL_TIMEOUT, PART_RUNTIME);
        return HAL_TIMEOUT;
    }
    if (!g.stopping)
    {
        g.due = hal_time_us(); /* Load sampling no longer uses due. */
    }
    if (reason != ERR_OK && reason != IO_TIMEOUT && !g.stopping)
    {
        diagnostics_log(LOG_ERROR, LOG_SOURCE_GENERATOR, reason, g.row, g.mv);
    }
    g.stopping = 1;
    if (reason != ERR_OK)
    {
        g.result = reason;
    }
    ErrorCode err;
    if (g.square)
    {
        err = hal_pwm_stop((PinRef){0, g.row});
    }
    else
    {
        err = hal_analog_write(SIGNAL_GEN_PWM, 0);
    }
    if (err == ERR_OK)
    {
        g.active = 0;
        g.stopping = 0;
        if (g.operation)
        {
            g.ready = 1;
        }
    }
    return err;
}

ErrorCode generator_reference_begin(uint8_t pt, RowId row, float volts, uint16_t operation)
{
    if (pt >= 32 || row >= 16 || !operation || operation >= 0x8000 || !runtime)
    {
        return SYS_INVALID_VALUE;
    }
    if (!isfinite(volts) || volts < 0 || volts > 3.3f)
    {
        return MEAS_OUT_OF_RANGE;
    }
    MatrixPresence presence;
    ErrorCode available = hal_matrix_presence(&presence);
    if (available != ERR_OK)
    {
        return available;
    }
    if (presence != MATRIX_PRESENT)
    {
        return HAL_NOT_SUPPORTED;
    }
    if (g.stopFaulted)
    {
        return HAL_TIMEOUT;
    }
    if (g.active || g.stopping || g.operation)
    {
        return MEAS_BUSY;
    }
    ErrorCode err = readyMode(row, ROW_MODE_NET);
    if (err != ERR_OK)
    {
        return err;
    }
    uint16_t fixed;
    uint16_t limit;
    err = hal_board_limits(&fixed, &limit);
    if (err != ERR_OK || !limit)
    {
        if (err == ERR_OK)
        {
            return SYS_INVALID_VALUE;
        }
        else
        {
            return err;
        }
    }
    memset(&g, 0, sizeof g);
    g.owner = pt;
    g.row = row;
    g.mv = (uint16_t)lroundf(volts * 1000.0f);
    /* Own even a failed write: an I/O failure may have changed the hardware. */
    g.active = 1;
    err = hal_analog_write(SIGNAL_GEN_PWM, g.mv);
    if (err != ERR_OK)
    {
        (void)shutdown(err);
        return err;
    }
    g.operation = operation;
    g.due = hal_time_us() + 5000;
    return ERR_OK;
}

static ErrorCode checkLoad(void)
{
    RowMode selectedMode;
    if (g.square)
    {
        selectedMode = ROW_MODE_OUTPUT;
    }
    else
    {
        selectedMode = ROW_MODE_NET;
    }
    ErrorCode err = readyMode(g.row, selectedMode);
    if (err != ERR_OK)
    {
        return err;
    }
    uint8_t inhibited = 0;
    err = hal_safety_output_state(&inhibited);
    if (err != ERR_OK)
    {
        return err;
    }
    if (inhibited)
    {
        return SAF_OVERCURRENT;
    }
    err = meter_reserve(g.owner, METER_ADC);
    if (err != ERR_OK)
    {
        return err;
    }
    float gain;
    err = row_adc_snapshot(&gain);
    uint16_t fixed;
    uint16_t limit;
    if (err == ERR_OK)
    {
        err = hal_board_limits(&fixed, &limit);
    }
    if (err == ERR_OK && !limit)
    {
        err = SYS_INVALID_VALUE;
    }

    /* All NET rows share Y7; validate every connected switch, not just target.
     * Magnitude also detects an externally driven row backfeeding the buffer. */
    for (RowId row = 0; row < 16 && err == ERR_OK; ++row)
    {
        RowStatus s;
        err = row_manager_row_state(row, &s);
        if (err != ERR_OK)
        {
            break;
        }
        if (!s.net)
        {
            continue;
        }
        if (s.state != ROW_STATE_CONNECTED || s.mode != ROW_MODE_NET)
        {
            err = MEAS_ROW_NOT_READY;
            break;
        }
        uint32_t sum = 0;

        for (unsigned n = 0; n < 8 && err == ERR_OK; ++n)
        {
            uint16_t mv;
            err = hal_analog_read(row, &mv);
            if (err == ERR_OK && mv > HAL_ANALOG_MAX_MV)
            {
                err = MEAS_OUT_OF_RANGE;
            }
            if (err == ERR_OK)
            {
                sum += mv;
            }
        }
        if (err != ERR_OK)
        {
            break;
        }
        float mv;
        err = row_adc_apply((float)sum / 8, gain, HAL_ANALOG_MAX_MV, &mv);
        if (err != ERR_OK)
        {
            break;
        }
        if (fabsf((float)g.mv - mv) > 83.0f * limit)
        {
            err = MEAS_CURRENT_LIMIT;
            break;
        }
        if (row == g.row)
        {
            g.measured = mv / 1000;
        }
    }
    (void)meter_release(g.owner, METER_ADC);
    return err;
}

ErrorCode generator_round(void)
{
    if (g.stopping)
    {
        (void)shutdown(g.result);
    }
    if (g.stopFaulted)
    {
        return HAL_TIMEOUT;
    }
    if (g.active && !g.stopping)
    {
        RowMode selectedMode2;
        if (g.square)
        {
            selectedMode2 = ROW_MODE_OUTPUT;
        }
        else
        {
            selectedMode2 = ROW_MODE_NET;
        }
        ErrorCode err = readyMode(g.row, selectedMode2);
        uint64_t now = hal_time_us();
        if (err == ERR_OK && g.square)
        {
            uint8_t inhibited;
            err = hal_safety_output_state(&inhibited);
            if (err == ERR_OK && inhibited)
            {
                err = SAF_OVERCURRENT;
            }
        }
        if (err == ERR_OK && !g.square && now >= g.due)
        {
            err = checkLoad();
            g.due = now + 10000;
            if (err == ERR_OK && g.operation && !g.ready)
            {
                g.result = ERR_OK;
                g.ready = 1;
            }
        }
        if (err != ERR_OK)
        {
            (void)shutdown(err);
        }
    }
    if (g.ready && !g.sent && runtime)
    {
        HalCompletion c = {g.operation, g.result, 0};
        if (hal_queue_send(runtime, &c) == ERR_OK)
        {
            g.sent = 1;
        }
    }
    return g.result;
}

uint8_t generator_take_result(uint16_t operation, uint32_t values[2])
{
    if (g.stopFaulted || !operation || operation != g.operation || !g.ready || !g.sent)
    {
        return 0;
    }
    values[0] = 0;
    if (g.result == ERR_OK)
    {
        memcpy(values, &g.measured, 4);
    }
    values[1] = g.result;
    g.operation = 0;
    g.ready = g.sent = 0;
    return 1;
}

uint8_t generator_cancel_operation(uint16_t operation)
{
    if (!operation || g.operation != operation)
    {
        return 0;
    }
    (void)shutdown(IO_TIMEOUT);
    return 1;
}

ErrorCode generator_stop_for(uint8_t pt, RowId row)
{
    if (row >= 16)
    {
        return SYS_INVALID_VALUE;
    }
    if ((g.active || g.stopping || g.operation) && g.row == row)
    {
        if (pt != 0xff && pt != g.owner)
        {
            return IO_NOT_DECLARED;
        }
        return shutdown(IO_TIMEOUT);
    }
    return ERR_OK;
}

ErrorCode generator_stop(RowId row)
{
    return generator_stop_for(0xff, row);
}

void generator_cancel_pt(uint8_t pt)
{
    if (g.owner == pt && (g.active || g.stopping || g.operation))
    {
        (void)shutdown(IO_TIMEOUT);
    }
}

ErrorCode generator_quiescent(void)
{
    if (g.active || g.stopping || g.operation)
    {
        return HAL_BUSY;
    }
    else
    {
        return ERR_OK;
    }
}

ErrorCode generator_square_wave(uint8_t pt, RowId row, float hz, uint8_t duty_percent,
                                float *real_hz)
{
    if (pt >= 32 || row >= 16 || !real_hz)
    {
        return SYS_INVALID_VALUE;
    }
    if (!isfinite(hz) || hz < 1 || hz > 1000000 || duty_percent > 100)
    {
        return MEAS_OUT_OF_RANGE;
    }
    if (g.stopFaulted)
    {
        return HAL_TIMEOUT;
    }
    if (g.active || g.stopping || g.operation)
    {
        return MEAS_BUSY;
    }
    ErrorCode err = readyMode(row, ROW_MODE_OUTPUT);
    if (err != ERR_OK)
    {
        return err;
    }
    uint8_t inhibited = 0;
    err = hal_safety_output_state(&inhibited);
    if (err != ERR_OK || inhibited)
    {
        if (err == ERR_OK)
        {
            return SAF_OVERCURRENT;
        }
        else
        {
            return err;
        }
    }
    memset(&g, 0, sizeof g);
    g.owner = pt;
    g.row = row;
    g.square = g.active = 1;
    uint32_t actual = 0;
    err = hal_pwm_start(
        (PinRef){0, row}, (uint32_t)lroundf(hz), (uint16_t)duty_percent * 10, &actual);
    if (err == ERR_OK && (!actual || actual > 1000000))
    {
        err = MEAS_OUT_OF_RANGE;
    }
    if (err == ERR_OK)
    {
        err = hal_safety_output_state(&inhibited);
        if (err == ERR_OK && inhibited)
        {
            err = SAF_OVERCURRENT;
        }
    }
    if (err != ERR_OK)
    {
        (void)shutdown(err);
        return err;
    }
    *real_hz = (float)actual;
    return ERR_OK;
}
