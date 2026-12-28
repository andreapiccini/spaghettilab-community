/** MEAS-03: comm mailbox -> Runtime ring -> retained, session-scoped Samples. */
#include "row_adc.h"
#include <math.h>
#include <stdatomic.h>
#include <string.h>
#include "meter_private.h"
#include "capture_ring.h"
#include "flow_channel.h"
#include "hal_sampler.h"
#include "hal_analog.h"
#include "hal_platform_services.h"
#include "row_manager.h"
#include "decisions.h"
#include "system_tables.h"
#include "error_codes.h"

typedef struct
{
    sbb_Capture request;
    uint32_t id;
    uint32_t epoch;
    uint32_t cancel;
    uint32_t watch_generation;
    FlowChannel channel;
    uint8_t watchpoint;
} Request;

typedef enum
{
    IDLE,
    ACQUIRE,
    STOPPING,
    SEND,
    DRAIN,
    FAILED
} State;

static struct
{
    State state;
    Request command;
    CaptureRing ring;
    float adcGain;
    uint32_t capture_id;
    uint32_t index;
    uint16_t operation;
    uint16_t acquisitionRows;
    uint8_t reserved;
    uint8_t terminal;
    uint8_t replied;
    uint8_t failedReplied;
    ErrorCode error;
} job;

static HalQueue *commands;
static HalQueue *runtime;
static uint16_t *storage;
static atomic_uint claimed;
static atomic_uint cancel_version;
static atomic_uint forced;
static atomic_uint watch_generation;
static atomic_uchar watch_owner;
static uint32_t next_capture;
static uint8_t next_operation;

static void wake(void)
{
    if (runtime)
    {
        const HalCompletion event = {.operation_id = HAL_OPERATION_WAKE};
        (void)hal_queue_send(runtime, &event);
    }
}

static void link_changed(uint8_t linked)
{
    if (!linked)
    {
        atomic_fetch_add(&cancel_version, 1);
        wake();
    }
}

static ErrorCode submit(FlowChannel channel, const sbb_Capture *request, uint32_t id,
                        uint8_t watchpoint, uint32_t generation, uint32_t session_epoch)
{
    if (!request || (!id && !watchpoint) || (unsigned)channel >= CHANNEL_COUNT || !commands)
    {
        return COM_INVALID_MESSAGE;
    }
    unsigned free = 0;
    if (!atomic_compare_exchange_strong(&claimed, &free, 1))
    {
        return MEAS_BUSY;
    }
    atomic_store(&forced, 0);
    atomic_store(&watch_generation, generation);
    atomic_store(&watch_owner, watchpoint);
    uint32_t selectedEpoch;
    if (session_epoch)
    {
        selectedEpoch = session_epoch;
    }
    else
    {
        selectedEpoch = flow_channel_epoch();
    }
    Request item = {.request = *request,
                    .id = id,
                    .epoch = selectedEpoch,
                    .cancel = atomic_load(&cancel_version),
                    .channel = channel,
                    .watchpoint = watchpoint,
                    .watch_generation = generation};
    ErrorCode err = hal_queue_send(commands, &item);
    if (err != ERR_OK)
    {
        atomic_store(&watch_owner, 0);
        atomic_store(&watch_generation, 0);
        atomic_store(&claimed, 0);
    }
    else
    {
        wake();
    }
    return err;
}

ErrorCode meter_capture(const sbb_Capture *request, uint32_t id)
{
    return submit(CHANNEL_USB, request, id, 0, 0, 0);
}

static void handle(FlowChannel channel, const sbb_Frame *frame)
{
    ErrorCode err = submit(channel, &frame->body.capture, frame->request_id, 0, 0, 0);
    if (err != ERR_OK)
    {
        (void)flow_channel_reply_result(channel, frame->request_id, err, 0);
    }
}

ErrorCode meter_capture_init(HalQueue *queue)
{
    if (!queue)
    {
        return SYS_INVALID_VALUE;
    }
    runtime = queue;
    commands = NULL;
    storage = NULL;
    memset(&job, 0, sizeof job);
    atomic_store(&claimed, 0);
    atomic_store(&cancel_version, 0);
    atomic_store(&forced, 0);
    atomic_store(&watch_owner, 0);
    atomic_store(&watch_generation, 0);
    next_capture = next_operation = 0;
    ErrorCode err = ERR_OK;
#if defined(SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM) && SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM
    err = hal_sampler_storage_init();
#endif
    if (err == ERR_OK)
    {
        err = hal_big_alloc(D53_CAPTURE_BUFFER_BYTES, (void **)&storage);
    }
    if (err == ERR_OK)
    {
        err = hal_queue_create(1, sizeof(Request), &commands);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_capture_tag, handle);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_on_link(link_changed);
    }
    return err;
}

ErrorCode meter_capture_quiescent(void)
{
    if (job.reserved)
    {
        return HAL_BUSY;
    }
    else
    {
        return ERR_OK;
    }
}

void meter_capture_cancel(void)
{
    atomic_fetch_add(&cancel_version, 1);
    wake();
}

void meter_capture_trigger(void)
{
    if (atomic_load(&claimed))
    {
        atomic_store(&forced, 1);
        wake();
    }
}

void meter_capture_on_completion(const HalCompletion *event)
{
    if (job.state != IDLE && event && event->operation_id == job.operation)
    {
        job.terminal = 1;
        if (event->status != ERR_OK && job.error == ERR_OK)
        {
            job.error = event->status;
        }
    }
}

static MeterResource resource(void)
{
    if (job.command.request.analog)
    {
        return METER_ADC;
    }
    else
    {
        return METER_DIGITAL;
    }
}

static ErrorCode ready(uint16_t rows)
{
    for (unsigned row = 0; row < 16; ++row)
    {
        if (rows & (1u << row))
        {
            RowStatus status;
            if (row_manager_row_state((RowId)row, &status) != ERR_OK ||
                status.state != ROW_STATE_CONNECTED || status.mode != ROW_MODE_INPUT)
            {
                return MEAS_ROW_NOT_READY;
            }
        }
    }
    return ERR_OK;
}

ErrorCode meter_capture_validate(const sbb_Capture *request)
{
    if (!request || !request->rows || request->rows > 0xffff || request->trigger_kind > 4 ||
        request->pre_percent > 100 || !request->duration_ms || !request->rate_hz)
    {
        return SYS_INVALID_VALUE;
    }
    int conditionMatches;
    if (request->analog)
    {
        conditionMatches = (request->rate_hz > (D9_ANALOG_RATE_HZ)) != 0;
    }
    else
    {
        conditionMatches = (request->rate_hz > (D9_DIGITAL_RATE_HZ)) != 0;
    }
    if (conditionMatches)
    {
        return MEAS_OUT_OF_RANGE;
    }
    uint64_t count = (uint64_t)request->rate_hz * request->duration_ms / 1000u;
    if (!count || count > D53_CAPTURE_BUFFER_BYTES / 2u)
    {
        return MEAS_OUT_OF_RANGE;
    }
    if (request->analog && (request->rows & (request->rows - 1u)))
    {
        return SYS_INVALID_VALUE;
    }
    if (request->trigger_kind)
    {
        if (request->trigger_row >= 16)
        {
            return SYS_INVALID_VALUE;
        }
        if (request->analog &&
            ((1u << request->trigger_row) != request->rows || !isfinite(request->trigger_level) ||
             request->trigger_level < 0 || request->trigger_level > HAL_ANALOG_MAX_MV / 1000.0f))
        {
            return MEAS_OUT_OF_RANGE;
        }
    }
    return ERR_OK;
}

ErrorCode meter_capture_watch(const sbb_Capture *request, uint8_t watchpoint, uint32_t generation,
                              uint32_t session_epoch)
{
    if (watchpoint < 16 || watchpoint >= 24 || !generation || !session_epoch)
    {
        return SYS_INVALID_VALUE;
    }
    return submit(CHANNEL_USB, request, 0, watchpoint, generation, session_epoch);
}

void meter_capture_cancel_watch(uint8_t watchpoint, uint32_t generation)
{
    if (watchpoint && atomic_load(&watch_owner) == watchpoint &&
        atomic_load(&watch_generation) == generation)
    {
        meter_capture_cancel();
    }
}

static ErrorCode begin(void)
{
    const sbb_Capture *request = &job.command.request;
    ErrorCode validation = meter_capture_validate(request);
    if (validation != ERR_OK)
    {
        return validation;
    }
    uint64_t count = (uint64_t)request->rate_hz * request->duration_ms / 1000u;
    uint16_t mask = 0;
    uint16_t threshold = 0;
    job.acquisitionRows = (uint16_t)request->rows;
    if (request->trigger_kind)
    {
        mask = (uint16_t)(1u << request->trigger_row);
        if (request->analog)
        {
            threshold = (uint16_t)(request->trigger_level * 1000.0f + 0.5f);
        }
        else
        {
            job.acquisitionRows |= mask;
        }
    }
    ErrorCode err = ready(job.acquisitionRows);
    if (err != ERR_OK)
    {
        return err;
    }
    if (request->analog)
    {
        err = row_adc_snapshot(&job.adcGain);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    uint32_t ringCapacity = D53_CAPTURE_BUFFER_BYTES / 2u;
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    HalSamplerWorkspace workspace = {0};
    if (!request->analog)
    {
        uint32_t bytes;
        uint32_t alignment;
        err = hal_sampler_workspace_requirements(&bytes, &alignment);
        if (err != ERR_OK)
        {
            return err;
        }
        if (!bytes || bytes > D53_CAPTURE_BUFFER_BYTES || !alignment ||
            (alignment & (alignment - 1u)))
        {
            return HAL_INVALID_PARAM;
        }
        /* Reserve padding too: the backend aligns only inside this loan.
         * Capacity stays >= requested window or the full legacy path is used. */
        uint32_t prefix = (D53_CAPTURE_BUFFER_BYTES - bytes) & ~1u;
        if (count <= prefix / 2u)
        {
            workspace = (HalSamplerWorkspace){(uint8_t *)storage + prefix,
                                              D53_CAPTURE_BUFFER_BYTES - prefix};
            ringCapacity = prefix / 2u;
        }
    }
#endif
    err = capture_ring_init(&job.ring,
                            storage,
                            ringCapacity,
                            (uint32_t)count,
                            (uint8_t)request->pre_percent,
                            request->analog,
                            (uint8_t)request->trigger_kind,
                            mask,
                            threshold);
    if (err != ERR_OK)
    {
        return err;
    }
    err = meter_reserve(METER_FLOW_HOLDER, resource());
    if (err != ERR_OK)
    {
        return err;
    }
    job.reserved = 1;
    if (++next_operation == 0)
    {
        ++next_operation;
    }
    job.operation = (uint16_t)(0x8000u | ((unsigned)LOG_SOURCE_METER << 8) | next_operation);
    HalSamplerConfig config = {job.acquisitionRows, request->analog, request->rate_hz};
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    err =
        hal_sampler_start_with_workspace(&config, (Completion){runtime, job.operation}, &workspace);
#else
    err = hal_sampler_start(&config, (Completion){runtime, job.operation});
#endif
    if (err != ERR_OK)
    {
        meter_release(METER_FLOW_HOLDER, resource());
        job.reserved = 0;
        return err;
    }
    if (++next_capture == 0 || next_capture == 0xffff)
    {
        ++next_capture;
    }
    job.capture_id = next_capture;
    return ERR_OK;
}

static void finish(void)
{
    meter_samples_release(METER_SAMPLES_CAPTURE);
    job.state = IDLE;
    atomic_store(&watch_owner, 0);
    atomic_store(&watch_generation, 0);
    atomic_store(&claimed, 0);
}

static ErrorCode result(ErrorCode error)
{
    sbb_Frame *tx = flow_channel_frame_acquire();
    if (!tx)
    {
        return HAL_BUSY;
    }
    tx->request_id = job.command.id;
    tx->which_body = sbb_Frame_result_tag;
    tx->body.result.ok = error == ERR_OK;
    tx->body.result.error = error;
    tx->body.result.watchpoint = job.command.watchpoint;
    tx->body.result.watch_generation = job.command.watch_generation;
    return flow_channel_send_acquired(job.command.channel, PRIORITY_REPLY, job.command.epoch, 0);
}

static void stop(ErrorCode error)
{
    if (job.error == ERR_OK)
    {
        job.error = error;
    }
    (void)hal_sampler_stop();
    job.state = STOPPING;
}

#if defined(SBB_EXPERIMENT_CAPTURE_IDLE_PREFIX_IRAM) && SBB_EXPERIMENT_CAPTURE_IDLE_PREFIX_IRAM
static void __attribute__((noinline)) runCaptureJob(void);

/* The active state machine is unchanged; keep only its empty prefix in RAM. */
void meter_capture_round(void)
{
    if (job.state == IDLE && !job.reserved && !atomic_load(&claimed))
    {
        return;
    }
    runCaptureJob();
}

static void runCaptureJob(void)
#else
void meter_capture_round(void)
#endif
{
    if (job.state == IDLE)
    {
#if defined(SBB_EXPERIMENT_CAPTURE_IDLE_GUARD) && SBB_EXPERIMENT_CAPTURE_IDLE_GUARD &&             \
    (!defined(SBB_EXPERIMENT_CAPTURE_IDLE_PREFIX_IRAM) ||                                          \
     !SBB_EXPERIMENT_CAPTURE_IDLE_PREFIX_IRAM)
        /* Submit claims ownership before enqueue; an unclaimed idle queue is empty. */
        if (!job.reserved && !atomic_load(&claimed))
        {
            return;
        }
#endif

        Request command;
        if (!commands || hal_queue_receive(commands, &command, 0) != ERR_OK)
        {
            return;
        }
        memset(&job, 0, sizeof job);
        job.command = command;
        if (command.epoch != flow_channel_epoch())
        {
            finish();
            return;
        }
        if (command.cancel != atomic_load(&cancel_version))
        {
            job.error = IO_TIMEOUT;
            job.state = FAILED;
        }
        else
        {
            job.error = begin();
            if (job.error == ERR_OK)
            {
                job.state = ACQUIRE;
            }
            else
            {
                job.state = FAILED;
            }
        }
    }
    if (job.state == DRAIN && !meter_samples_pending(METER_SAMPLES_CAPTURE, job.command.epoch))
    {
        finish();
        return;
    }
    uint8_t sameSession = job.command.epoch == flow_channel_epoch();
    if (!sameSession || job.command.cancel != atomic_load(&cancel_version))
    {
        if (job.state == ACQUIRE)
        {
            stop(IO_TIMEOUT);
        }
        else if (job.state != STOPPING)
        {
            if (!sameSession)
            {
                finish();
                return;
            }
            job.error = IO_TIMEOUT;
            job.state = FAILED;
        }
    }
    if (job.state == ACQUIRE)
    {
        ErrorCode err = ready(job.acquisitionRows);
        if (err != ERR_OK || job.error != ERR_OK)
        {
            ErrorCode selectedError;
            if (err != ERR_OK)
            {
                selectedError = err;
            }
            else
            {
                selectedError = job.error;
            }
            stop(selectedError);
        }
        else
        {
            if (!job.replied && result(ERR_OK) == ERR_OK)
            {
                job.replied = 1;
            }
            if (atomic_exchange(&forced, 0))
            {
                capture_ring_trigger(&job.ring);
            }

            for (unsigned budget = 0; budget < 32 && !job.ring.complete; ++budget)
            {
                uint16_t samples[512];
                uint16_t count = 0;
                err = hal_sampler_read(samples, 512, &count);
                if (err == HAL_BUSY)
                {
                    break;
                }
                if (err != ERR_OK)
                {
                    stop(err);
                    break;
                }
#if defined(SBB_EXPERIMENT_CAPTURE_RING_BLOCK) && SBB_EXPERIMENT_CAPTURE_RING_BLOCK
                if (!job.command.request.analog)
                {
                    capture_ring_push_block(&job.ring, samples, count);
                    continue;
                }
#endif
                for (unsigned i = 0; i < count && !job.ring.complete; ++i)
                {
                    if (job.command.request.analog)
                    {
                        float corrected;
                        err = row_adc_apply(samples[i], job.adcGain, HAL_ANALOG_MAX_MV, &corrected);
                        if (err != ERR_OK)
                        {
                            stop(err);
                            break;
                        }
                        samples[i] = (uint16_t)lroundf(corrected);
                    }
                    capture_ring_push(&job.ring, samples[i]);
                }
                if (job.state != ACQUIRE)
                {
                    break;
                }
            }
            if (job.state == ACQUIRE && job.ring.complete)
            {
                stop(ERR_OK);
            }
        }
    }
    if (job.state == STOPPING && job.terminal && hal_sampler_quiescent() == ERR_OK)
    {
        if (job.reserved)
        {
            meter_release(METER_FLOW_HOLDER, resource());
            job.reserved = 0;
        }
        if (!sameSession)
        {
            finish();
            return;
        }
        if (job.error == ERR_OK)
        {
            job.state = SEND;
        }
        else
        {
            job.state = FAILED;
        }
    }
    if (job.state == FAILED)
    {
        if (!job.failedReplied && result(job.error) == ERR_OK)
        {
            job.failedReplied = 1;
        }
        if (job.failedReplied && !meter_samples_pending(METER_SAMPLES_CAPTURE, job.command.epoch))
        {
            finish();
        }
        return;
    }
    if (job.state == SEND)
    {
        if (meter_samples_claim(METER_SAMPLES_CAPTURE) != ERR_OK)
        {
            return;
        }
        if (!job.replied)
        {
            if (result(ERR_OK) != ERR_OK)
            {
                return;
            }
            job.replied = 1;
        }
        sbb_Frame *tx = flow_channel_frame_acquire();
        if (!tx)
        {
            return;
        }
        tx->request_id = job.command.id;
        tx->which_body = sbb_Frame_samples_tag;
        sbb_Samples *out = &tx->body.samples;
        out->capture_id = job.capture_id;
        out->index = job.index;
        out->trigger_sample = job.ring.pre;
        out->watchpoint = job.command.watchpoint;
        out->watch_generation = job.command.watch_generation;
        uint32_t start = job.index * 256u;
        uint32_t n = job.ring.window - start;
        if (n > 256)
        {
            n = 256;
        }

        for (unsigned i = 0; i < n; ++i)
        {
            uint16_t sample;
            capture_ring_get(&job.ring, start + i, &sample);
            if (!job.command.request.analog)
            {
                sample &= (uint16_t)job.command.request.rows;
            }
            out->data.bytes[i * 2] = (uint8_t)sample;
            out->data.bytes[i * 2 + 1] = (uint8_t)(sample >> 8);
        }
        out->data.size = (pb_size_t)(n * 2);
        out->last = start + n == job.ring.window;
        uint8_t last = out->last;
        if (meter_samples_send_acquired(
                METER_SAMPLES_CAPTURE, job.command.channel, job.command.epoch) == ERR_OK)
        {
            ++job.index;
            if (last)
            {
                job.state = DRAIN;
            }
        }
    }
    if (job.state == DRAIN && !meter_samples_pending(METER_SAMPLES_CAPTURE, job.command.epoch))
    {
        finish();
    }
}

uint8_t meter_capture_runtime_idle(void)
{
    return commands && job.state == IDLE && !job.reserved && !atomic_load(&claimed);
}
