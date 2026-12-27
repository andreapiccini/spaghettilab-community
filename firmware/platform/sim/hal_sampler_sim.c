/** MEAS-03: temporal uniform sampling, not an end-of-window value copy.
 * Input injection flushes all due samples before changing the source value.
 */
#include <stdatomic.h>
#include <string.h>
#include "hal_sampler.h"
#include "hal_platform_services.h"
#include "sim_private.h"
#include "error_codes.h"
#include "decisions.h"
#include "board.h"
#define FIFO_SAMPLES 8192u

static struct
{
    uint8_t state;
    uint8_t analogClaimed;
    HalSamplerConfig config;
    Completion done;
    ErrorCode status;
    uint64_t start;
    uint64_t produced;
    uint16_t head;
    uint16_t count;
    uint16_t fifo[FIFO_SAMPLES];
} sampler;

static uint16_t sourceLevels;
static uint16_t sourceMv[16];
static atomic_flag guard = ATOMIC_FLAG_INIT;

static void enter(void)
{
    while (atomic_flag_test_and_set_explicit(&guard, memory_order_acquire))
    {
    }
}

static void leave(void)
{
    atomic_flag_clear_explicit(&guard, memory_order_release);
}

void simSamplerReset(void)
{
    memset(&sampler, 0, sizeof sampler);
    sourceLevels = 0;
    memset(sourceMv, 0, sizeof sourceMv);
    atomic_flag_clear(&guard);
}

static void tickLocked(uint64_t now)
{
    if (sampler.state == 1 && now >= sampler.start)
    {
        uint64_t elapsed = now - sampler.start;
        uint64_t due = (elapsed / 1000000u) * sampler.config.rate_hz +
                       (elapsed % 1000000u) * sampler.config.rate_hz / 1000000u;
        uint64_t added;
        if (due > sampler.produced)
        {
            added = due - sampler.produced;
        }
        else
        {
            added = 0;
        }
        if (added > FIFO_SAMPLES - sampler.count)
        {
            sampler.status = HAL_IO;
            sampler.state = 2;
        }
        else if (added)
        {
            uint16_t value = 0;
            if (sampler.config.analog)
            {
                for (unsigned row = 0; row < 16; ++row)
                {
                    if (sampler.config.rows & (1u << row))
                    {
                        value = sourceMv[row];
                    }
                }
            }
            else
            {
                value = sourceLevels & sampler.config.rows;
            }

            while (added--)
            {
                sampler.fifo[(sampler.head + sampler.count) % FIFO_SAMPLES] = value;
                ++sampler.count;
            }
            sampler.produced = due;
        }
    }
    if (sampler.state == 2)
    {
        if (sampler.analogClaimed)
        {
            simAnalogRelease();
            sampler.analogClaimed = 0;
        }
        HalCompletion notice = {sampler.done.operation_id, sampler.status, 0};
        if (!sampler.done.queue || hal_queue_send(sampler.done.queue, &notice) == ERR_OK)
        {
            sampler.state = 0;
        }
    }
}

void simSamplerTick(uint64_t now)
{
    enter();
    tickLocked(now);
    leave();
}

void simSamplerInput(RowId row, uint8_t level)
{
    enter();
    tickLocked(hal_time_us());
    if (row < 16)
    {
        if (level)
        {
            sourceLevels |= (uint16_t)(1u << row);
        }
        else
        {
            sourceLevels &= (uint16_t)~(1u << row);
        }
    }
    leave();
}

void simSamplerVoltage(RowId row, uint16_t mv)
{
    enter();
    tickLocked(hal_time_us());
    if (row < 16)
    {
        sourceMv[row] = mv;
    }
    leave();
}
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
ErrorCode hal_sampler_workspace_requirements(uint32_t *bytes, uint32_t *alignment)
{
    if (!bytes || !alignment)
    {
        return HAL_INVALID_PARAM;
    }
    *bytes = HAL_SAMPLER_DIGITAL_WORKSPACE_BYTES;
    *alignment = HAL_SAMPLER_DIGITAL_WORKSPACE_ALIGN;
    return ERR_OK;
}

ErrorCode hal_sampler_start(const HalSamplerConfig *config, Completion done)
{
    return hal_sampler_start_with_workspace(config, done, NULL);
}
ErrorCode hal_sampler_start_with_workspace(const HalSamplerConfig *config, Completion done,
                                           const HalSamplerWorkspace *workspace)
#else
ErrorCode hal_sampler_start(const HalSamplerConfig *config, Completion done)
#endif
{
    int conditionMatches;
    conditionMatches = (!config) != 0;
    if (!conditionMatches)
    {
        conditionMatches = (!config->rows) != 0;
    }
    if (!conditionMatches)
    {
        conditionMatches = (config->analog > 1) != 0;
    }
    if (!conditionMatches)
    {
        conditionMatches = (!config->rate_hz) != 0;
    }
    if (!conditionMatches)
    {
        if (config->analog)
        {
            conditionMatches = (config->rate_hz > (D9_ANALOG_RATE_HZ)) != 0;
        }
        else
        {
            conditionMatches = (config->rate_hz > (D9_DIGITAL_RATE_HZ)) != 0;
        }
    }
    if (!conditionMatches)
    {
        conditionMatches = (config->analog) != 0;
        if (conditionMatches)
        {
            conditionMatches = ((config->rows & (config->rows - 1u))) != 0;
        }
    }
    if (conditionMatches)
    {
        return HAL_INVALID_PARAM;
    }
    if (config->analog)
    {
        for (unsigned row = 0; row < 16; ++row)
        {
            if ((config->rows & (1u << row)) && board_rows[row].adc_unit != 1)
            {
                return HAL_NOT_SUPPORTED;
            }
        }
    }
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    if (workspace && (workspace->data || workspace->bytes))
    {
        uintptr_t begin = (uintptr_t)workspace->data;
        if (config->analog || !begin || workspace->bytes < HAL_SAMPLER_DIGITAL_WORKSPACE_BYTES ||
            workspace->bytes > UINTPTR_MAX - begin)
        {
            return HAL_INVALID_PARAM;
        }
    }
#endif
    enter();
    if (sampler.state)
    {
        leave();
        return HAL_BUSY;
    }
    if (config->analog && !simAnalogClaim())
    {
        leave();
        return HAL_BUSY;
    }
    sampler.analogClaimed = config->analog;
    sampler.config = *config;
    sampler.done = done;
    sampler.status = ERR_OK;
    sampler.head = sampler.count = 0;
    sampler.start = hal_time_us();
    sampler.produced = 0;
    sampler.state = 1;
    leave();
    /* Ensure the real-clock simulator's engine is running. */
    ErrorCode err = simOpSchedule((Completion){0}, 1, ERR_OK, 0, NULL, NULL);
    if (err != ERR_OK)
    {
        enter();
        sampler.state = 0;
        if (sampler.analogClaimed)
        {
            simAnalogRelease();
            sampler.analogClaimed = 0;
        }
        leave();
    }
    return err;
}

ErrorCode hal_sampler_read(uint16_t *samples, uint16_t max, uint16_t *count)
{
    if (!samples || !max || !count)
    {
        return HAL_INVALID_PARAM;
    }
    uint16_t temporary[512];
    uint16_t n = 0;
    *count = 0;
    simSamplerTick(hal_time_us());
    enter();
    ErrorCode err = sampler.status;
    if (err == ERR_OK && sampler.state != 1)
    {
        err = HAL_TIMEOUT;
    }
    if (err == ERR_OK && !sampler.count)
    {
        err = HAL_BUSY;
    }
    if (err == ERR_OK)
    {
        if (sampler.count < max)
        {
            n = sampler.count;
        }
        else
        {
            n = max;
        }
        if (n > 512)
        {
            n = 512;
        }

        for (unsigned i = 0; i < n; ++i)
        {
            temporary[i] = sampler.fifo[(sampler.head + i) % FIFO_SAMPLES];
        }
        sampler.head = (uint16_t)((sampler.head + n) % FIFO_SAMPLES);
        sampler.count -= n;
    }
    leave();
    if (err == ERR_OK)
    {
        memcpy(samples, temporary, n * 2u);
        *count = n;
    }
    return err;
}

ErrorCode hal_sampler_stop(void)
{
    enter();
    if (sampler.state == 1)
    {
        sampler.state = 2;
        sampler.status = ERR_OK;
    }
    leave();
    simSamplerTick(hal_time_us());
    return ERR_OK;
}

ErrorCode hal_sampler_quiescent(void)
{
    simSamplerTick(hal_time_us());
    enter();
    ErrorCode err;
    if (sampler.state)
    {
        err = HAL_BUSY;
    }
    else
    {
        err = ERR_OK;
    }
    leave();
    return err;
}

#if defined(SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM) && SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM
ErrorCode hal_sampler_storage_init(void)
{
    return ERR_OK;
}
#endif
