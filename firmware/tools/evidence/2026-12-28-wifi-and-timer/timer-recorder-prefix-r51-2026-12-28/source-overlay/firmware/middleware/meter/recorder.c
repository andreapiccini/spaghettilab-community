/** LOG-04: publisher-side scalar trace, Runtime-owned control and downloads. */
#include <stdatomic.h>
#include <string.h>
#include "meter_private.h"
#include "recorder_window.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "decisions.h"
#include "system_tables.h"
#include "error_codes.h"
#define RECORD_BYTES 12u
#define CAPACITY (D58_RECORDER_BYTES / RECORD_BYTES)
#define RING_BYTES (CAPACITY * RECORD_BYTES)
#if defined(SBB_EXPERIMENT_RECORDER_NIBBLE_STORAGE) && SBB_EXPERIMENT_RECORDER_NIBBLE_STORAGE
#define RECORDER_NIBBLES 1
#define STORAGE_RECORD_BYTES 8u
#define INDEXED_VALUE_OFFSET 4u
#define INDEX_ZONE_OFFSET (CAPACITY * STORAGE_RECORD_BYTES)
#define STORAGE_BYTES (INDEX_ZONE_OFFSET + (CAPACITY + 1u) / 2u)
#else
#define RECORDER_NIBBLES 0
#define INDEXED_VALUE_OFFSET 5u
#if defined(SBB_EXPERIMENT_RECORDER_COMPACT_STORAGE) && SBB_EXPERIMENT_RECORDER_COMPACT_STORAGE
/* Wire format/capacity stay 12 B. Omit only the two always-zero reserved
 * bytes in private volatile storage and restore them during download. */
#if defined(SBB_EXPERIMENT_RECORDER_INDEX_STORAGE) && SBB_EXPERIMENT_RECORDER_INDEX_STORAGE
#define STORAGE_RECORD_BYTES 9u
#else
#define STORAGE_RECORD_BYTES 10u
#endif
#define STORAGE_BYTES (CAPACITY * STORAGE_RECORD_BYTES)
#else
#define STORAGE_RECORD_BYTES RECORD_BYTES
#define STORAGE_BYTES D58_RECORDER_BYTES
#endif
#endif
_Static_assert(STORAGE_BYTES <= D58_RECORDER_BYTES, "recorder storage budget");
_Static_assert(CAPACITY > 0 && RING_BYTES <= D58_RECORDER_BYTES, "recorder capacity");

typedef struct
{
    uint16_t network;
    uint8_t local;
} Selection;

typedef struct
{
    sbb_Recorder recorder;
    uint32_t from;
    uint32_t id;
    uint32_t epoch;
    FlowChannel channel;
    uint8_t read;
} Command;

typedef struct
{
    uint32_t id;
    uint32_t epoch;
    FlowChannel channel;
    ErrorCode result;
    uint8_t active;
} Reply;

typedef enum
{
    DOWNLOAD_NONE,
    DOWNLOAD_SEND,
    DOWNLOAD_DRAIN
} DownloadState;

typedef struct
{
    DownloadState state;
    uint32_t id;
    uint32_t epoch;
    uint32_t cancel;
    uint32_t first;
    uint32_t slot;
    uint32_t bytes;
    uint32_t sent;
    uint32_t index;
    FlowChannel channel;
} Download;

typedef struct
{
    HalLock *lock;
    HalQueue *commands;
    HalQueue *runtime;
    uint8_t *storage;
    Selection selected[16];
    uint8_t selectedCount;
    uint8_t subscriber;
    uint8_t subscribed;
    uint8_t usesUser;
    atomic_uchar active;
    atomic_uchar commandClaimed;
    atomic_uint cancel;
    uint32_t topicEpoch;
    uint32_t head;
    uint32_t count;
    uint64_t cut;
    uint64_t written;
    uint64_t started;
    uint64_t deadline;
    Reply reply;
    Download download;
} RecorderState;

static RecorderState recorder;
_Static_assert(sizeof recorder.selected / sizeof recorder.selected[0] <= 16,
               "selection index fits four bits");

static void put(uint8_t *p, uint32_t n, unsigned width)
{
    for (unsigned i = 0; i < width; ++i)
    {
        p[i] = (uint8_t)(n >> (8 * i));
    }
}

static void wake(void)
{
    if (recorder.runtime)
    {
        HalCompletion event = {HAL_OPERATION_WAKE, ERR_OK, 0};
        (void)hal_queue_send(recorder.runtime, &event);
    }
}

static void link_changed(uint8_t linked)
{
    if (!linked)
    {
        atomic_fetch_add(&recorder.cancel, 1);
        wake();
    }
}

/* No bus calls, allocation, logging or I/O while the trace lock is held. */
static void published(uint8_t local, const Event *event, const PublishObservation *observation)
{
    if (!observation || !atomic_load_explicit(&recorder.active, memory_order_acquire) ||
        event->len != 4)
    {
        return;
    }
    hal_lock(recorder.lock);
    uint64_t now = hal_time_us();
    if (recorder.deadline && now >= recorder.deadline)
    {
        atomic_store_explicit(&recorder.active, 0, memory_order_release);
    }
    if (atomic_load_explicit(&recorder.active, memory_order_relaxed) &&
        observation->publication > recorder.cut &&
        (!recorder.usesUser || observation->program_epoch == recorder.topicEpoch) &&
        event->timestamp_us >= recorder.started)
    {
        for (unsigned i = 0; i < recorder.selectedCount; ++i)
        {
            if (recorder.selected[i].local == local)
            {
                uint8_t *p = recorder.storage + recorder.head * STORAGE_RECORD_BYTES;
                put(p, (uint32_t)event->timestamp_us, 4);
#if RECORDER_NIBBLES
                /* Only this slot's nibble changes, under the existing trace lock.
                 * The adjacent live ring record keeps its own selection index. */
                uint8_t *index = recorder.storage + INDEX_ZONE_OFFSET + recorder.head / 2u;
                unsigned shift = (recorder.head & 1u) * 4u;
                *index = (uint8_t)((*index & ~(0x0fu << shift)) | (i << shift));
                memcpy(p + 4, event->data, 4);
#elif defined(SBB_EXPERIMENT_RECORDER_INDEX_STORAGE) && SBB_EXPERIMENT_RECORDER_INDEX_STORAGE
                /* Start freezes this <=16-entry mapping and resets the ring;
                 * failed Start and Stop preserve it, and Start is forbidden during download. */
                p[4] = (uint8_t)i;
                memcpy(p + 5, event->data, 4);
#else
                put(p + 4, recorder.selected[i].network, 2);
#if defined(SBB_EXPERIMENT_RECORDER_COMPACT_STORAGE) && SBB_EXPERIMENT_RECORDER_COMPACT_STORAGE
                memcpy(p + 6, event->data, 4);
#else
                put(p + 6, 0, 2);
                memcpy(p + 8, event->data, 4);
#endif
#endif
                recorder.head = (recorder.head + 1) % CAPACITY;
                if (recorder.count < CAPACITY)
                {
                    ++recorder.count;
                }
                ++recorder.written;
                break;
            }
        }
    }
    hal_unlock(recorder.lock);
}

static ErrorCode submit(FlowChannel channel, const sbb_Frame *frame, uint8_t read)
{
    if ((unsigned)channel >= CHANNEL_COUNT || !frame->request_id || !recorder.commands)
    {
        return COM_INVALID_MESSAGE;
    }
    unsigned char free = 0;
    if (!atomic_compare_exchange_strong(&recorder.commandClaimed, &free, 1))
    {
        return MEAS_BUSY;
    }
    Command command = {
        .id = frame->request_id, .epoch = flow_channel_epoch(), .channel = channel, .read = read};
    if (read)
    {
        command.from = frame->body.read_recorder.from_index;
    }
    else
    {
        command.recorder = frame->body.recorder;
    }
    ErrorCode err = hal_queue_send(recorder.commands, &command);
    if (err != ERR_OK)
    {
        atomic_store(&recorder.commandClaimed, 0);
    }
    else
    {
        wake();
    }
    return err;
}

static void control(FlowChannel channel, const sbb_Frame *frame)
{
    ErrorCode err = submit(channel, frame, 0);
    if (err != ERR_OK)
    {
        (void)flow_channel_reply_result(channel, frame->request_id, err, 0);
    }
}

static void readTrace(FlowChannel channel, const sbb_Frame *frame)
{
    ErrorCode err = submit(channel, frame, 1);
    if (err != ERR_OK)
    {
        (void)flow_channel_reply_result(channel, frame->request_id, err, 0);
    }
}

ErrorCode meter_recorder_init(HalQueue *queue)
{
    if (!queue)
    {
        return SYS_INVALID_VALUE;
    }
    memset(&recorder, 0, sizeof recorder);
    recorder.runtime = queue;
    atomic_init(&recorder.active, 0);
    atomic_init(&recorder.commandClaimed, 0);
    atomic_init(&recorder.cancel, 0);
    ErrorCode err = hal_lock_create(&recorder.lock);
    if (err == ERR_OK)
    {
        err = hal_big_alloc(STORAGE_BYTES, (void **)&recorder.storage);
    }
    if (err == ERR_OK)
    {
        err = hal_queue_create(1, sizeof(Command), &recorder.commands);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_add_observer(LOG_SOURCE_METER, published, &recorder.subscriber);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_recorder_tag, control);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_read_recorder_tag, readTrace);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_on_link(link_changed);
    }
    return err;
}

static void unsubscribe(const Selection *selected, unsigned count)
{
    for (unsigned i = 0; i < count; ++i)
    {
        (void)internal_bus_unsubscribe(selected[i].network, recorder.subscriber);
    }
}

static void stop(void)
{
    hal_lock(recorder.lock);
    atomic_store_explicit(&recorder.active, 0, memory_order_release);
    hal_unlock(recorder.lock);
    if (recorder.subscribed)
    {
        unsubscribe(recorder.selected, recorder.selectedCount);
        recorder.subscribed = 0;
    }
}

static ErrorCode start(const sbb_Recorder *request)
{
    if (atomic_load(&recorder.active) || recorder.download.state != DOWNLOAD_NONE)
    {
        return MEAS_BUSY;
    }
    if (!request->networks_count || request->networks_count > 16)
    {
        return SYS_INVALID_VALUE;
    }
    Selection selected[16];
    uint8_t usesUser = 0;
    uint64_t boundary;
    uint32_t epoch;
    ErrorCode err = internal_bus_observation_cursor(&boundary, &epoch);
    if (err != ERR_OK)
    {
        return err;
    }

    for (unsigned i = 0; i < request->networks_count; ++i)
    {
        if (request->networks[i] > 0xffff)
        {
            return SYS_INVALID_VALUE;
        }

        for (unsigned j = 0; j < i; ++j)
        {
            if (request->networks[j] == request->networks[i])
            {
                return SYS_INVALID_VALUE;
            }
        }
        TopicInfo info;
        err = internal_bus_info((uint16_t)request->networks[i], &info);
        if (err != ERR_OK)
        {
            return err;
        }
        if (info.kind != TOPIC_KIND_VALUE ||
            (info.format != TOPIC_FORMAT_INT && info.format != TOPIC_FORMAT_REAL))
        {
            return SYS_INVALID_VALUE;
        }
        if (request->networks[i] >= 256)
        {
            usesUser = 1;
        }
        selected[i] = (Selection){(uint16_t)request->networks[i], info.local};
    }
    unsigned subscribed = 0;

    for (; subscribed < request->networks_count; ++subscribed)
    {
        err = internal_bus_subscribe(selected[subscribed].network, recorder.subscriber, NULL);
        if (err != ERR_OK)
        {
            break;
        }
    }
    uint32_t current_epoch;
    if (err == ERR_OK)
    {
        err = internal_bus_observation_cursor(&boundary, &current_epoch);
    }
    if (err == ERR_OK && current_epoch != epoch)
    {
        err = BUS_UNKNOWN_TOPIC;
    }
    if (err != ERR_OK)
    {
        unsubscribe(selected, subscribed);
        return err;
    }
    /* Active is still false: publication callbacks never wait for the control
     * path's bus locks. The short commit below makes the new trace visible. */
    hal_lock(recorder.lock);
    memcpy(recorder.selected, selected, request->networks_count * sizeof *selected);
    recorder.selectedCount = (uint8_t)request->networks_count;
    recorder.usesUser = usesUser;
    recorder.written = recorder.head = recorder.count = 0;
    recorder.cut = boundary;
    recorder.topicEpoch = epoch;
    recorder.started = hal_time_us();
    if (request->duration_s)
    {
        recorder.deadline = recorder.started + (uint64_t)request->duration_s * 1000000u;
    }
    else
    {
        recorder.deadline = 0;
    }
    recorder.subscribed = 1;
    atomic_store_explicit(&recorder.active, 1, memory_order_release);
    hal_unlock(recorder.lock);
    return ERR_OK;
}

static ErrorCode beginDownload(const Command *command)
{
    if (recorder.download.state != DOWNLOAD_NONE || atomic_load(&recorder.active))
    {
        return MEAS_BUSY;
    }
    ErrorCode err = meter_samples_claim(METER_SAMPLES_RECORDER);
    if (err != ERR_OK)
    {
        return err;
    }
    hal_lock(recorder.lock);
    RecorderWindow window;
    err = recorder_window(
        recorder.written, recorder.count, recorder.head, CAPACITY, command->from, &window);
    if (err == ERR_OK)
    {
        recorder.download = (Download){.state = DOWNLOAD_SEND,
                                       .id = command->id,
                                       .epoch = command->epoch,
                                       .channel = command->channel,
                                       .cancel = atomic_load(&recorder.cancel),
                                       .first = window.first,
                                       .slot = window.slot,
                                       .bytes = window.records * RECORD_BYTES};
    }
    hal_unlock(recorder.lock);
    if (err != ERR_OK)
    {
        meter_samples_release(METER_SAMPLES_RECORDER);
    }
    return err;
}

static void finishDownload(void)
{
    meter_samples_release(METER_SAMPLES_RECORDER);
    recorder.download.state = DOWNLOAD_NONE;
}

static uint8_t reply(void)
{
    Reply *r = &recorder.reply;
    if (!r->active)
    {
        return 1;
    }
    if (r->epoch == flow_channel_epoch())
    {
        sbb_Frame *tx = flow_channel_frame_acquire();
        if (!tx)
        {
            return 0;
        }
        tx->request_id = r->id;
        tx->which_body = sbb_Frame_result_tag;
        tx->body.result.ok = r->result == ERR_OK;
        tx->body.result.error = r->result;
        if (flow_channel_send_acquired(r->channel, PRIORITY_REPLY, r->epoch, 0) != ERR_OK)
        {
            return 0;
        }
    }
    r->active = 0;
    atomic_store(&recorder.commandClaimed, 0);
    return 1;
}

static inline __attribute__((always_inline)) uint8_t recorderRuntimeIdle(void)
{
    return recorder.lock && !atomic_load(&recorder.active) &&
           !atomic_load(&recorder.commandClaimed) && !recorder.subscribed &&
           !recorder.reply.active && recorder.download.state == DOWNLOAD_NONE;
}

#if defined(SBB_EXPERIMENT_RECORDER_IDLE_PREFIX_IRAM) && SBB_EXPERIMENT_RECORDER_IDLE_PREFIX_IRAM
static void __attribute__((noinline)) runRecorderJob(void);

/* Keep empty admission in RAM and the complete active state machine in Flash. */
void meter_recorder_round(void)
{
    if (recorderRuntimeIdle())
    {
        return;
    }
    runRecorderJob();
}

static void runRecorderJob(void)
#else
void meter_recorder_round(void)
#endif
{
    if (!recorder.lock)
    {
        return;
    }
#if defined(SBB_EXPERIMENT_RECORDER_IDLE_GUARD) && SBB_EXPERIMENT_RECORDER_IDLE_GUARD && \
    (!defined(SBB_EXPERIMENT_RECORDER_IDLE_PREFIX_IRAM) || !SBB_EXPERIMENT_RECORDER_IDLE_PREFIX_IRAM)
    /* Pending commands, replies and cleanup keep the original service path. */
    if (meter_recorder_runtime_idle())
    {
        return;
    }
#endif
    Download *download = &recorder.download;
    if (download->state != DOWNLOAD_NONE && (download->epoch != flow_channel_epoch() ||
                                             download->cancel != atomic_load(&recorder.cancel)))
    {
        finishDownload();
    }
    if (download->state == DOWNLOAD_DRAIN &&
        !meter_samples_pending(METER_SAMPLES_RECORDER, download->epoch))
    {
        finishDownload();
    }
    if (atomic_load(&recorder.active) &&
        ((recorder.deadline && hal_time_us() >= recorder.deadline) ||
         (recorder.usesUser && internal_bus_program_epoch() != recorder.topicEpoch)))
    {
        stop();
    }
    if (!atomic_load(&recorder.active) && recorder.subscribed)
    {
        stop();
    }
    if (!reply())
    {
        return;
    }
    Command command;
    if (hal_queue_receive(recorder.commands, &command, 0) == ERR_OK)
    {
        if (command.epoch != flow_channel_epoch())
        {
            atomic_store(&recorder.commandClaimed, 0);
        }
        else
        {
            ErrorCode err;
            if (command.read)
            {
                err = beginDownload(&command);
            }
            else if (command.recorder.start)
            {
                err = start(&command.recorder);
            }
            else
            {
                stop();
                err = ERR_OK;
            }
            recorder.reply = (Reply){command.id, command.epoch, command.channel, err, 1};
            if (!reply())
            {
                return;
            }
        }
    }
    if (download->state == DOWNLOAD_SEND)
    {
        if (meter_samples_pending(METER_SAMPLES_RECORDER, download->epoch))
        {
            return;
        }
        sbb_Frame *tx = flow_channel_frame_acquire();
        if (!tx)
        {
            return;
        }
        tx->request_id = download->id;
        tx->which_body = sbb_Frame_samples_tag;
        sbb_Samples *out = &tx->body.samples;
        out->capture_id = 0xffff;
        out->index = download->index;
        out->trigger_sample = download->first;
        uint32_t n = download->bytes - download->sent;
        if (n > 512)
        {
            n = 512;
        }
#if defined(SBB_EXPERIMENT_RECORDER_COMPACT_STORAGE) && SBB_EXPERIMENT_RECORDER_COMPACT_STORAGE
        /* Work in wire-byte coordinates: 512-byte chunks can split records.
         * Never read beyond compact fields or expose padding/stale bytes. */
        uint32_t written = 0;
        uint32_t position = download->sent;

        while (written < n)
        {
            uint32_t field = position % RECORD_BYTES;
            uint32_t slot = (download->slot + position / RECORD_BYTES) % CAPACITY;
#if defined(SBB_EXPERIMENT_RECORDER_INDEX_STORAGE) && SBB_EXPERIMENT_RECORDER_INDEX_STORAGE
            const uint8_t *record = recorder.storage + slot * STORAGE_RECORD_BYTES;
            uint32_t end;
            if (field < 4u)
            {
                end = 4u;
            }
            else
            {
                if (field < 6u)
                {
                    end = 6u;
                }
                else
                {
                    if (field < 8u)
                    {
                        end = 8u;
                    }
                    else
                    {
                        end = RECORD_BYTES;
                    }
                }
            }
            uint32_t count = end - field;
            if (count > n - written)
            {
                count = n - written;
            }
            if (field < 4u)
            {
                memcpy(out->data.bytes + written, record + field, count);
            }
            else if (field < 6u)
            {
#if RECORDER_NIBBLES
                unsigned index =
                    (recorder.storage[INDEX_ZONE_OFFSET + slot / 2u] >> ((slot & 1u) * 4u)) & 0x0fu;
#else
                unsigned index = record[4];
#endif
                uint16_t network = recorder.selected[index].network;

                for (unsigned j = 0; j < count; ++j)
                {
                    out->data.bytes[written + j] = (uint8_t)(network >> (8u * (field - 4u + j)));
                }
            }
            else if (field < 8u)
            {
                memset(out->data.bytes + written, 0, count);
            }
            else
            {
                memcpy(
                    out->data.bytes + written, record + INDEXED_VALUE_OFFSET + field - 8u, count);
            }
#else
            uint32_t end;
            if (field < 6u)
            {
                end = 6u;
            }
            else
            {
                if (field < 8u)
                {
                    end = 8u;
                }
                else
                {
                    end = RECORD_BYTES;
                }
            }
            uint32_t count = end - field;
            if (count > n - written)
            {
                count = n - written;
            }
            if (field >= 6u && field < 8u)
            {
                memset(out->data.bytes + written, 0, count);
            }
            else
            {
                uint32_t source;
                if (field < 6u)
                {
                    source = field;
                }
                else
                {
                    source = field - 2u;
                }
                memcpy(out->data.bytes + written,
                       recorder.storage + slot * STORAGE_RECORD_BYTES + source,
                       count);
            }
#endif
            written += count;
            position += count;
        }
#else
        uint32_t offset = (download->slot * RECORD_BYTES + download->sent) % RING_BYTES;
        uint32_t first = RING_BYTES - offset;
        if (first > n)
        {
            first = n;
        }
        memcpy(out->data.bytes, recorder.storage + offset, first);
        if (first < n)
        {
            memcpy(out->data.bytes + first, recorder.storage, n - first);
        }
#endif
        out->data.size = (pb_size_t)n;
        out->last = download->sent + n == download->bytes;
        uint8_t last = out->last;
        if (meter_samples_send_acquired(
                METER_SAMPLES_RECORDER, download->channel, download->epoch) == ERR_OK)
        {
            download->sent += n;
            ++download->index;
            if (last)
            {
                download->state = DOWNLOAD_DRAIN;
            }
        }
    }
    if (download->state == DOWNLOAD_DRAIN &&
        !meter_samples_pending(METER_SAMPLES_RECORDER, download->epoch))
    {
        finishDownload();
    }
}

void meter_recorder_cancel(void)
{
    if (!recorder.lock)
    {
        return;
    }
    stop();
    /* Keep the whole-transfer lease until an already queued packet drains. */
    if (recorder.download.state != DOWNLOAD_NONE)
    {
        recorder.download.state = DOWNLOAD_DRAIN;
    }
    Command command;
    if (hal_queue_receive(recorder.commands, &command, 0) == ERR_OK)
    {
        recorder.reply =
            (Reply){command.id, command.epoch, command.channel, PRG_STATE_NOT_ALLOWED, 1};
    }
}

ErrorCode meter_recorder_quiescent(void)
{
    if (recorder.lock &&
        (atomic_load(&recorder.active) || recorder.download.state != DOWNLOAD_NONE))
    {
        return HAL_BUSY;
    }
    else
    {
        return ERR_OK;
    }
}

uint8_t meter_recorder_runtime_idle(void)
{
    return recorderRuntimeIdle();
}
