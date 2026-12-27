#include "sampler_profile_esp32s3.h"
#include "runtime_event_esp32s3.h"
/** MEAS-03: one worker owns DMA sources and retains the terminal notice.
 * Runtime reads a bounded HAL-owned FIFO; stop never frees borrowed buffers.
 */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "board.h"
#include "esp_memory_utils.h"
#include "decisions.h"
#include "error_codes.h"
#include "hal_sampler.h"
#include "hal_platform_services.h"
#include "sampler_backend.h"
#define FIFO_SAMPLES 8192u
#define BLOCK_SAMPLES 512u
#if defined(SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM) && SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM
#define FIFO_PSRAM 1
#else
#define FIFO_PSRAM 0
#endif
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
#include "esp_timer.h"

static struct
{
    uint64_t producerLastUs;
    uint64_t consumerLastUs;
    uint32_t producerGapUs;
    uint32_t consumerGapUs;
    uint32_t fifoHighWater;
    uint32_t fullTurns;
    uint32_t produced;
    uint32_t consumed;
    uint32_t error_count;
    uint32_t error_status;
    uint32_t fifoAtError;
    uint32_t sourceErrors;
    uint32_t consumerEmpty;
    uint32_t producerWorkMaxUs;
} samplerPipelineDiag;

_Static_assert(sizeof samplerPipelineDiag == 64, "Bounded sampler bench metadata");
#endif
typedef enum
{
    IDLE,
    QUEUED,
    RUNNING,
    STOPPING,
    NOTICE
} State;

static struct
{
    State state;
    uint8_t cancel;
    uint8_t sourceOpen;
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    HalSamplerWorkspace workspace;
#endif
    HalSamplerConfig config;
    Completion done;
    ErrorCode status;
    uint16_t head;
    uint16_t count;
#if FIFO_PSRAM
    uint8_t consumerBusy;
#else
    uint16_t fifo[FIFO_SAMPLES];
#endif
} sampler;
#if FIFO_PSRAM
static void *sampler_fifo_storage;

ErrorCode hal_sampler_storage_init(void)
{
    return hal_big_static_alloc(FIFO_SAMPLES * sizeof(uint16_t), &sampler_fifo_storage);
}
#endif
static TaskHandle_t worker;
static portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;

static RowId analogRow(void)
{
    for (unsigned row = 0; row < BOARD_ROW_COUNT; ++row)
    {
        if (sampler.config.rows & (1u << row))
        {
            return (RowId)row;
        }
    }
    return 0;
}

static void run(void *argument)
{
    (void)argument;
    uint16_t samples[BLOCK_SAMPLES];

    for (;;)
    {
        portENTER_CRITICAL(&guard);
        State state = sampler.state;
        portEXIT_CRITICAL(&guard);
        uint32_t selectedWaitTicks;
        if (state == IDLE)
        {
            selectedWaitTicks = portMAX_DELAY;
        }
        else
        {
            selectedWaitTicks = 1;
        }
        (void)ulTaskNotifyTake(pdTRUE, selectedWaitTicks);
        portENTER_CRITICAL(&guard);
        state = sampler.state;
        uint8_t cancel = sampler.cancel;
        portEXIT_CRITICAL(&guard);
        if (state == QUEUED)
        {
            ErrorCode err;
            if (cancel)
            {
                err = ERR_OK;
            }
            else if (sampler.config.analog)
            {
                err = sampler_analog_start(analogRow(), sampler.config.rate_hz);
            }
            else
            {
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
                err = sampler_digital_start_with_workspace(
                    sampler.config.rows, sampler.config.rate_hz, &sampler.workspace);
#else
                err = samplerDigitalStart(sampler.config.rows, sampler.config.rate_hz);
#endif
            }
            portENTER_CRITICAL(&guard);
            sampler.sourceOpen = !cancel && err == ERR_OK;
            sampler.status = err;
            if (err == ERR_OK && !sampler.cancel)
            {
                sampler.state = RUNNING;
            }
            else
            {
                sampler.state = STOPPING;
            }
            state = sampler.state;
            portEXIT_CRITICAL(&guard);
        }
        if (state == RUNNING)
        {
#if defined(SBB_EXPERIMENT_SAMPLER_DATA_WAKE) && SBB_EXPERIMENT_SAMPLER_DATA_WAKE
            uint8_t published = 0;
#endif
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
            if (!samplerStageProfile.operationStartUs)
            {
                TaskStatus_t status;
                vTaskGetInfo(NULL, &status, pdFALSE, eRunning);
                samplerStageProfile.runtimeStart = (uint32_t)status.ulRunTimeCounter;
                samplerStageProfile.operationStartUs = (uint32_t)esp_timer_get_time();
            }
#endif
            uint64_t now = (uint64_t)esp_timer_get_time();
            if (samplerPipelineDiag.producerLastUs)
            {
                uint64_t gap = now - samplerPipelineDiag.producerLastUs;
                if (gap > samplerPipelineDiag.producerGapUs)
                {
                    if (gap > UINT32_MAX)
                    {
                        samplerPipelineDiag.producerGapUs = UINT32_MAX;
                    }
                    else
                    {
                        samplerPipelineDiag.producerGapUs = (uint32_t)gap;
                    }
                }
            }
            samplerPipelineDiag.producerLastUs = now;
#endif
            for (unsigned budget = 0; budget < 16; ++budget)
            {
                portENTER_CRITICAL(&guard);
                cancel = sampler.cancel;
                uint16_t available = (uint16_t)(FIFO_SAMPLES - sampler.count);
                portEXIT_CRITICAL(&guard);
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
                if (!cancel && available < BLOCK_SAMPLES)
                {
                    ++samplerPipelineDiag.fullTurns;
                }
#endif
                if (cancel || available < BLOCK_SAMPLES)
                {
                    break;
                }
                uint16_t count = 0;
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
                uint64_t readAt = (uint64_t)esp_timer_get_time();
#endif
                ErrorCode err;
                if (sampler.config.analog)
                {
                    err = sampler_analog_read(samples, BLOCK_SAMPLES, &count);
                }
                else
                {
                    err = sampler_digital_read(samples, BLOCK_SAMPLES, &count);
                }
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
                samplerStageNote(0, readAt);
#endif
                if (err == HAL_BUSY)
                {
                    break;
                }
                portENTER_CRITICAL(&guard);
                if (err != ERR_OK)
                {
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
                    ++samplerPipelineDiag.sourceErrors;
                    if (!samplerPipelineDiag.error_count++)
                    {
                        samplerPipelineDiag.error_status = err;
                        samplerPipelineDiag.fifoAtError = sampler.count;
                    }
#endif
                    sampler.status = err;
                    sampler.state = STOPPING;
                }
                else if (count > BLOCK_SAMPLES || !count)
                {
                    sampler.status = HAL_IO;
                    sampler.state = STOPPING;
                }
#if FIFO_PSRAM
                /* Publish only after copying to the currently free tail. A
                 * concurrent reader keeps head/count reserved until its copy ends. */
                uint8_t copy = err == ERR_OK && count && count <= BLOCK_SAMPLES && !sampler.cancel;
                uint16_t tail = (uint16_t)((sampler.head + sampler.count) % FIFO_SAMPLES);
                state = sampler.state;
                portEXIT_CRITICAL(&guard);
                if (copy)
                {
                    uint16_t first = (uint16_t)(FIFO_SAMPLES - tail);
                    if (first > count)
                    {
                        first = count;
                    }
                    uint16_t *fifo = sampler_fifo_storage;
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
                    uint64_t copyAt = (uint64_t)esp_timer_get_time();
#endif
                    memcpy(fifo + tail, samples, first * sizeof *fifo);
                    if (first < count)
                    {
                        memcpy(fifo, samples + first, (count - first) * sizeof *fifo);
                    }
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
                    samplerStageNote(3, copyAt);
#endif
                    portENTER_CRITICAL(&guard);
                    if (!sampler.cancel && sampler.state == RUNNING)
                    {
                        sampler.count += count;
#if defined(SBB_EXPERIMENT_SAMPLER_DATA_WAKE) && SBB_EXPERIMENT_SAMPLER_DATA_WAKE
                        published = 1;
#endif
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
                        samplerPipelineDiag.produced += count;
                        if (sampler.count > samplerPipelineDiag.fifoHighWater)
                        {
                            samplerPipelineDiag.fifoHighWater = sampler.count;
                        }
#endif
                    }
                    state = sampler.state;
                    portEXIT_CRITICAL(&guard);
                }
#else
                else if (!sampler.cancel)
                {
                    for (unsigned i = 0; i < count; ++i)
                    {
#if defined(SBB_EXPERIMENT_SAMPLER_DATA_WAKE) && SBB_EXPERIMENT_SAMPLER_DATA_WAKE
                        published = 1;
#endif
                        sampler.fifo[(sampler.head + sampler.count) % FIFO_SAMPLES] = samples[i];
                        ++sampler.count;
                    }
                }
                state = sampler.state;
                portEXIT_CRITICAL(&guard);
#endif
                if (state != RUNNING)
                {
                    break;
                }
            }
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
            uint64_t work = (uint64_t)esp_timer_get_time() - now;
            if (work > samplerPipelineDiag.producerWorkMaxUs)
            {
                if (work > UINT32_MAX)
                {
                    samplerPipelineDiag.producerWorkMaxUs = UINT32_MAX;
                }
                else
                {
                    samplerPipelineDiag.producerWorkMaxUs = (uint32_t)work;
                }
            }
#endif
#if defined(SBB_EXPERIMENT_SAMPLER_DATA_WAKE) && SBB_EXPERIMENT_SAMPLER_DATA_WAKE
            if (published)
            {
                platformRuntimeDataReady(sampler.done.queue);
            }
#endif
            portENTER_CRITICAL(&guard);
            if (sampler.cancel)
            {
                sampler.state = STOPPING;
            }
            state = sampler.state;
            portEXIT_CRITICAL(&guard);
        }
        if (state == STOPPING)
        {
#if FIFO_PSRAM
            portENTER_CRITICAL(&guard);
            uint8_t borrowed = sampler.consumerBusy;
            portEXIT_CRITICAL(&guard);
            /* Reader completion notifies this worker; no reset/reuse/notice
             * while a read reservation still protects old samples. */
            if (borrowed)
            {
                continue;
            }
#endif
            ErrorCode err;
            if (!sampler.sourceOpen)
            {
                err = ERR_OK;
            }
            else
            {
                if (sampler.config.analog)
                {
                    err = sampler_analog_stop();
                }
                else
                {
                    err = sampler_digital_stop();
                }
            }
            if (err == ERR_OK)
            {
                portENTER_CRITICAL(&guard);
                sampler.sourceOpen = 0;
                sampler.count = 0;
                sampler.state = NOTICE;
                state = NOTICE;
                portEXIT_CRITICAL(&guard);
            }
            else
            {
                if (err != HAL_BUSY)
                {
                    portENTER_CRITICAL(&guard);
                    sampler.status = err;
                    portEXIT_CRITICAL(&guard);
                }
                vTaskDelay(1);
            }
        }
        if (state == NOTICE)
        {
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
            if (!samplerStageProfile.operationEndUs && samplerStageProfile.operationStartUs)
            {
                TaskStatus_t status;
                vTaskGetInfo(NULL, &status, pdFALSE, eRunning);
                samplerStageProfile.runtimeUs =
                    (uint32_t)status.ulRunTimeCounter - samplerStageProfile.runtimeStart;
                samplerStageProfile.operationEndUs = (uint32_t)esp_timer_get_time();
            }
#endif
            HalCompletion notice = {sampler.done.operation_id, sampler.status, 0};
            if (!sampler.done.queue || hal_queue_send(sampler.done.queue, &notice) == ERR_OK)
            {
                portENTER_CRITICAL(&guard);
                sampler.state = IDLE;
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
                sampler.workspace = (HalSamplerWorkspace){0};
#endif
                portEXIT_CRITICAL(&guard);
            }
        }
    }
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
        for (unsigned row = 0; row < BOARD_ROW_COUNT; ++row)
        {
            if ((config->rows & (1u << row)) && board_rows[row].adc_unit != 1)
            {
                return HAL_NOT_SUPPORTED;
            }
        }
    }
#if FIFO_PSRAM
    if (!sampler_fifo_storage)
    {
        return SYS_OUT_OF_MEMORY;
    }
#endif
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    HalSamplerWorkspace loan;
    if (workspace)
    {
        loan = *workspace;
    }
    else
    {
        loan = (HalSamplerWorkspace){0};
    }
    if (loan.data || loan.bytes)
    {
        uintptr_t begin = (uintptr_t)loan.data;
        if (config->analog || !begin || loan.bytes < HAL_SAMPLER_DIGITAL_WORKSPACE_BYTES ||
            loan.bytes > UINTPTR_MAX - begin || !esp_ptr_external_ram(loan.data) ||
            !esp_ptr_external_ram((const void *)(begin + loan.bytes - 1)))
        {
            return HAL_INVALID_PARAM;
        }
    }
#endif
    HalSamplerConfig options = *config;
    if (!esp_ptr_internal(&options))
    {
        return HAL_INVALID_PARAM;
    }
    portENTER_CRITICAL(&guard);
    if (sampler.state != IDLE)
    {
        portEXIT_CRITICAL(&guard);
        return HAL_BUSY;
    }
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
    memset(&samplerPipelineDiag, 0, sizeof samplerPipelineDiag);
#endif
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
    memset(&samplerStageProfile, 0, sizeof samplerStageProfile);
#endif
    sampler.config = options;
    sampler.done = done;
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    sampler.workspace = loan;
#endif
    sampler.head = sampler.count = 0;
    sampler.cancel = sampler.sourceOpen = 0;
    sampler.status = ERR_OK;
    sampler.state = QUEUED;
    portEXIT_CRITICAL(&guard);
    if (!worker && xTaskCreatePinnedToCore(run, "sampler", 4096, NULL, 4, &worker, 0) != pdPASS)
    {
        portENTER_CRITICAL(&guard);
        sampler.state = IDLE;
        portEXIT_CRITICAL(&guard);
        return SYS_OUT_OF_MEMORY;
    }
    xTaskNotifyGive(worker);
    return ERR_OK;
}

ErrorCode hal_sampler_read(uint16_t *samples, uint16_t max, uint16_t *count)
{
    if (!samples || !max || !count)
    {
        return HAL_INVALID_PARAM;
    }
    /* Only internal task-stack scratch is touched while holding the cross-core
     * critical section. Caller buffers may be in PSRAM/cache-backed memory. */
    uint16_t n = 0;
    *count = 0;
#if FIFO_PSRAM && defined(SBB_EXPERIMENT_SAMPLER_DIRECT_COPY) && SBB_EXPERIMENT_SAMPLER_DIRECT_COPY
    unsigned marker;
    if (!esp_ptr_internal(&marker))
    {
        return HAL_INVALID_PARAM;
    }
    uint16_t *destination = samples;
#else
    uint16_t temporary[BLOCK_SAMPLES];
    if (!esp_ptr_internal(temporary))
    {
        return HAL_INVALID_PARAM;
    }
#if FIFO_PSRAM
    uint16_t *destination = temporary;
#endif
#endif
    portENTER_CRITICAL(&guard);
    ErrorCode err = sampler.status;
    if (err == ERR_OK && (sampler.cancel || sampler.state == IDLE || sampler.state == STOPPING ||
                          sampler.state == NOTICE))
    {
        err = HAL_TIMEOUT;
    }
    if (err == ERR_OK && !sampler.count)
    {
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
        ++samplerPipelineDiag.consumerEmpty;
#endif
        err = HAL_BUSY;
    }
#if FIFO_PSRAM
    if (err == ERR_OK && sampler.consumerBusy)
    {
        err = HAL_BUSY;
    }
    uint16_t head = sampler.head;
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
        if (n > BLOCK_SAMPLES)
        {
            n = BLOCK_SAMPLES;
        }
        sampler.consumerBusy = 1;
    }
    portEXIT_CRITICAL(&guard);
    if (err == ERR_OK)
    {
        uint16_t first = (uint16_t)(FIFO_SAMPLES - head);
        if (first > n)
        {
            first = n;
        }
        const uint16_t *fifo = sampler_fifo_storage;
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
        uint64_t copyAt = (uint64_t)esp_timer_get_time();
#endif
        memcpy(destination, fifo + head, first * sizeof *fifo);
        if (first < n)
        {
            memcpy(destination + first, fifo, (n - first) * sizeof *fifo);
        }
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
        samplerStageNote(4, copyAt);
#endif
        portENTER_CRITICAL(&guard);
        sampler.head = (uint16_t)((sampler.head + n) % FIFO_SAMPLES);
        sampler.count -= n;
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
        uint64_t now = (uint64_t)esp_timer_get_time();
        if (samplerPipelineDiag.consumerLastUs)
        {
            uint64_t gap = now - samplerPipelineDiag.consumerLastUs;
            if (gap > samplerPipelineDiag.consumerGapUs)
            {
                if (gap > UINT32_MAX)
                {
                    samplerPipelineDiag.consumerGapUs = UINT32_MAX;
                }
                else
                {
                    samplerPipelineDiag.consumerGapUs = (uint32_t)gap;
                }
            }
        }
        samplerPipelineDiag.consumerLastUs = now;
        samplerPipelineDiag.consumed += n;
#endif
        sampler.consumerBusy = 0;
        uint8_t stopping = sampler.cancel || sampler.state == STOPPING;
        portEXIT_CRITICAL(&guard);
        if (stopping && worker)
        {
            xTaskNotifyGive(worker);
        }
#if !defined(SBB_EXPERIMENT_SAMPLER_DIRECT_COPY) || !SBB_EXPERIMENT_SAMPLER_DIRECT_COPY
        memcpy(samples, temporary, n * sizeof *temporary);
#endif
        *count = n;
    }
#else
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
        if (n > BLOCK_SAMPLES)
        {
            n = BLOCK_SAMPLES;
        }

        for (unsigned i = 0; i < n; ++i)
        {
            temporary[i] = sampler.fifo[(sampler.head + i) % FIFO_SAMPLES];
        }
        sampler.head = (uint16_t)((sampler.head + n) % FIFO_SAMPLES);
        sampler.count -= n;
    }
    portEXIT_CRITICAL(&guard);
    if (err == ERR_OK)
    {
        memcpy(samples, temporary, n * 2u);
        *count = n;
    }
#endif
    return err;
}

ErrorCode hal_sampler_stop(void)
{
    unsigned marker;
    if (!esp_ptr_internal(&marker))
    {
        return HAL_INVALID_PARAM;
    }
    portENTER_CRITICAL(&guard);
    if (sampler.state != IDLE)
    {
        sampler.cancel = 1;
    }
    portEXIT_CRITICAL(&guard);
    if (worker)
    {
        xTaskNotifyGive(worker);
    }
    return ERR_OK;
}

ErrorCode hal_sampler_quiescent(void)
{
    unsigned marker;
    if (!esp_ptr_internal(&marker))
    {
        return HAL_INVALID_PARAM;
    }
    portENTER_CRITICAL(&guard);
    ErrorCode err;
    if (sampler.state == IDLE)
    {
        err = ERR_OK;
    }
    else
    {
        err = HAL_BUSY;
    }
    portEXIT_CRITICAL(&guard);
    return err;
}
