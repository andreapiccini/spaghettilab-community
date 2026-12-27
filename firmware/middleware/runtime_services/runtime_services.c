#include "runtime_services.h"
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
#include <stdatomic.h>
#include <string.h>
#include "error_codes.h"
#include "health_supervisor.h"
#include "hal_system.h"
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
#include "device_registry.h"

enum
{
    REGISTRY_CLOSED = 1u,
    REGISTRY_JOB = 2u
};

static atomic_uint registryControl;
static atomic_uint registryTicket;
#if defined(SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT) && SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT
static atomic_uint registryHandoff;

uint8_t runtime_services_registry_handoff(void)
{
    atomic_store_explicit(&registryHandoff, 1, memory_order_release);
    if (!runtime_services_registry_idle())
    {
        return 1;
    }
    atomic_store_explicit(&registryHandoff, 0, memory_order_release);
    return 0;
}
#endif
volatile uint32_t sbb_runtime_registry_round_count;
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
#include "internal_bus.h"
#endif
/* Descriptor channels retain32jobs; two private telemetry buffers are enough
 * because telemetry is coalescible, not an IO capacity limit. No VM pointers. */
typedef struct
{
    uint32_t epoch;
    uint32_t sequence;
    uint32_t kind;
    uint32_t slot;
} Descriptor;

typedef struct
{
    RuntimeStatusInput input;
    RuntimeStatusOutput output;
} StatusSlot;

volatile uint32_t sbb_runtime_service_queue_heap_bytes;
static StatusSlot status_slot[2];
static RuntimeStatusInput last_status;
static HalQueue *requests;
static HalQueue *completions;
static HalQueue *runtime_queue;
static atomic_uint generation;
static atomic_uint worker_started;
static uint32_t sequence;
static uint32_t last_epoch;
static uint8_t used;
static uint8_t last_valid;
static uint8_t ready;
/* Only the worker accesses this pending reply; a full queue never frees it. */
static Descriptor pending;
static uint8_t pending_valid;
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
#define PUBLICATION_MARK(n) hal_latency_light_span(n)
#else
#define PUBLICATION_MARK(n) ((void)0)
#endif
enum
{
    PUB_STATE = 3u,
    PUB_QUEUED = 1u,
    PUB_RUNNING = 2u,
    PUB_DONE = 3u,
    PUB_RETIRED = 4u,
    PUB_CLOSED = 8u
};

typedef struct
{
    RuntimePublishOutput output;
    uint32_t sequence;
    uint16_t network;
    uint8_t len;
    uint8_t value[8];
} PublicationJob;

static PublicationJob publicationJob;
static atomic_uint publicationControl;
static uint32_t publicationSequence;
static uint8_t publicationHold;
_Static_assert(sizeof(PublicationJob) + sizeof publicationControl + sizeof publicationSequence +
                       sizeof publicationHold <=
                   64,
               "bounded single publication job");

uint8_t runtime_services_publish_active(void)
{
    unsigned state = atomic_load_explicit(&publicationControl, memory_order_acquire) & PUB_STATE;
    return ready && (state == PUB_QUEUED || state == PUB_RUNNING);
}

uint8_t runtime_services_publish_pending(void)
{
    return ready &&
           (atomic_load_explicit(&publicationControl, memory_order_acquire) & PUB_STATE) != 0;
}

ErrorCode runtime_services_publish_submit(uint8_t pt, uint32_t epoch, uint32_t pc, uint16_t network,
                                          const uint8_t *value, uint8_t len, uint8_t args)
{
    PUBLICATION_MARK(800);
    if (!ready)
    {
        return HAL_NOT_SUPPORTED;
    }
    if (pt >= 32 || !value || !len || len > 8 || (args != 2 && args != 3) || pc < 3)
    {
        return SYS_INVALID_VALUE;
    }
    if (!runtime_services_worker_ready() || publicationHold ||
        atomic_load_explicit(&publicationControl, memory_order_acquire))
    {
        return HAL_BUSY;
    }
    uint32_t seq = ++publicationSequence;
    if (!seq)
    {
        seq = ++publicationSequence;
    }
    publicationJob.output =
        (RuntimePublishOutput){.epoch = epoch, .continuation_pc = pc, .pt = pt, .arg_count = args};
    publicationJob.sequence = seq;
    publicationJob.network = network;
    publicationJob.len = len;
    memcpy(publicationJob.value, value, len);
    atomic_store_explicit(&publicationControl, PUB_QUEUED, memory_order_release);
    Descriptor request = {seq, seq, 3, 0};
    PUBLICATION_MARK(801);
    ErrorCode err = hal_queue_send(requests, &request);
    PUBLICATION_MARK(802);
    if (err != ERR_OK)
    {
        atomic_store_explicit(&publicationControl, 0, memory_order_release);
    }
    return err;
}

uint8_t runtime_services_publish_take(RuntimePublishOutput *output)
{
    if (!ready || !output)
    {
        return 0;
    }
    unsigned control = atomic_load_explicit(&publicationControl, memory_order_acquire);
    if ((control & PUB_STATE) != PUB_DONE)
    {
        return 0;
    }
    PUBLICATION_MARK(810);
    *output = publicationJob.output;
    output->retired = (control & PUB_RETIRED) != 0;
    /* Worker touches no job field after publishing DONE. */
    atomic_store_explicit(&publicationControl, control & PUB_CLOSED, memory_order_release);
    publicationHold = 2;
    PUBLICATION_MARK(811);
    return 1;
}

void runtime_services_publish_round_end(void)
{
    if (publicationHold)
    {
        --publicationHold;
    }
}

void runtime_services_publish_retire(uint8_t pt)
{
    if (!ready)
    {
        return;
    }
    unsigned control = atomic_load_explicit(&publicationControl, memory_order_acquire);
    if ((control & PUB_STATE) && (pt == 255 || pt == publicationJob.output.pt))
    {
        atomic_fetch_or_explicit(&publicationControl, PUB_RETIRED, memory_order_acq_rel);
    }
}

ErrorCode runtime_services_publish_close(void)
{
    if (!ready)
    {
        return ERR_OK;
    }
    atomic_fetch_or_explicit(&publicationControl, PUB_CLOSED, memory_order_acq_rel);
    if (runtime_services_publish_pending())
    {
        return HAL_BUSY;
    }
    else
    {
        return ERR_OK;
    }
}

ErrorCode runtime_services_publish_open(void)
{
    if (!ready)
    {
        return ERR_OK;
    }
    if (runtime_services_publish_pending())
    {
        return HAL_BUSY;
    }
    atomic_fetch_and_explicit(&publicationControl, ~(unsigned)PUB_CLOSED, memory_order_release);
    return ERR_OK;
}
#endif
_Static_assert(sizeof(Descriptor) == 16, "bounded descriptor layout");

ErrorCode runtime_services_init(HalQueue *runtime)
{
    if (!runtime)
    {
        return HAL_INVALID_PARAM;
    }
    ready = used = last_valid = pending_valid = 0;
    sequence = last_epoch = 0;
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    atomic_init(&publicationControl, 0);
    publicationSequence = 0;
    publicationHold = 0;
    memset(&publicationJob, 0, sizeof publicationJob);
#endif
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    atomic_init(&registryControl, 0);
    atomic_init(&registryTicket, 0);
    sbb_runtime_registry_round_count = 0;
#if defined(SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT) && SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT
    atomic_init(&registryHandoff, 0);
#endif
#endif
    atomic_init(&generation, 1);
    atomic_init(&worker_started, 0);
    runtime_queue = runtime;
    memset(status_slot, 0, sizeof status_slot);
    memset(&last_status, 0, sizeof last_status);
    uint32_t before = 0;
    uint32_t after = 0;
    uint32_t psram = 0;
    (void)hal_memory_free(&before, &psram);
    ErrorCode err = hal_queue_create(32, sizeof(Descriptor), &requests);
    if (err == ERR_OK)
    {
        err = hal_queue_create(32, sizeof(Descriptor), &completions);
    }
    (void)hal_memory_free(&after, &psram);
    if (before > after)
    {
        sbb_runtime_service_queue_heap_bytes = before - after;
    }
    else
    {
        sbb_runtime_service_queue_heap_bytes = 0;
    }
    ready = err == ERR_OK;
    return err;
}

uint32_t runtime_services_generation(void)
{
    if (ready)
    {
        return atomic_load_explicit(&generation, memory_order_acquire);
    }
    else
    {
        return 0;
    }
}

void runtime_services_invalidate(void)
{
    if (!ready)
    {
        return;
    }
    uint32_t next = atomic_load_explicit(&generation, memory_order_relaxed) + 1u;
    if (!next)
    {
        next = 1;
    }
    atomic_store_explicit(&generation, next, memory_order_release);
    last_valid = 0;
}

ErrorCode runtime_services_status_submit(const RuntimeStatusInput *in)
{
    if (!ready)
    {
        return HAL_NOT_SUPPORTED;
    }
    if (!in || in->count > 32)
    {
        return SYS_INVALID_VALUE;
    }
    uint32_t epoch = atomic_load_explicit(&generation, memory_order_acquire);
    if (last_valid && last_epoch == epoch && in->count == last_status.count &&
        in->alive_mask == last_status.alive_mask &&
        !memcmp(in->turn_max, last_status.turn_max, sizeof in->turn_max))
    {
        return ERR_OK;
    }
    unsigned slot;

    for (slot = 0; slot < 2; ++slot)
    {
        if (!(used & (1u << slot)))
        {
            break;
        }
    }
    if (slot == 2)
    {
        return HAL_BUSY; /* Runtime retries newest telemetry, no user error. */
    }
    Descriptor request = {epoch, sequence + 1u, 1, slot};
    status_slot[slot].input = *in;
    ErrorCode err = hal_queue_send(requests, &request);
    if (err != ERR_OK)
    {
        return err;
    }
    used |= (uint8_t)(1u << slot);
    sequence = request.sequence;
    last_status = *in;
    last_epoch = epoch;
    last_valid = 1;
    return ERR_OK;
}

uint8_t runtime_services_status_take(RuntimeStatusOutput *out)
{
    if (!ready || !out)
    {
        return 0;
    }
#if (defined(SBB_EXPERIMENT_RUNTIME_EMPTY_WORK_GUARDS) &&                                          \
     SBB_EXPERIMENT_RUNTIME_EMPTY_WORK_GUARDS) ||                                                  \
    (defined(SBB_EXPERIMENT_VM_STATUS_REVISION) && SBB_EXPERIMENT_VM_STATUS_REVISION)
    if (!used)
    {
        return 0; /* Runtime retains every accepted slot until its reply is taken. */
    }
#endif
    Descriptor reply;
    uint8_t have = 0;

    for (unsigned n = 0; n < 32 && hal_queue_receive(completions, &reply, 0) == ERR_OK; ++n)
    {
        if (reply.kind != 1 || reply.slot >= 2 || !(used & (1u << reply.slot)))
        {
            continue;
        }
        RuntimeStatusOutput value = status_slot[reply.slot].output;
        used &= (uint8_t)~(1u << reply.slot);
        if (reply.epoch != atomic_load_explicit(&generation, memory_order_acquire))
        {
            continue;
        }
        if (value.epoch != reply.epoch || value.sequence != reply.sequence)
        {
            continue;
        }
        if (!have || (int32_t)(value.sequence - out->sequence) > 0)
        {
            *out = value;
            have = 1;
        }
    }
    return have;
}

uint8_t runtime_services_worker_ready(void)
{
    return ready && atomic_load_explicit(&worker_started, memory_order_acquire) != 0;
}

ErrorCode runtime_services_admission(void)
{
    if (!ready)
    {
        return HAL_NOT_SUPPORTED;
    }
    else
    {
        if (runtime_services_worker_ready())
        {
            return ERR_OK;
        }
        else
        {
            return HAL_BUSY;
        }
    }
}

uint8_t runtime_services_telemetry_idle(void)
{
    return ready && !used
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
           && !runtime_services_publish_pending()
#endif
        ;
}

uint8_t runtime_services_worker_idle(void)
{
    return runtime_services_telemetry_idle()
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
           && runtime_services_registry_idle()
#endif
        ;
}
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
uint8_t runtime_services_registry_idle(void)
{
    return !ready || !(atomic_load_explicit(&registryControl, memory_order_acquire) & REGISTRY_JOB);
}

ErrorCode runtime_services_registry_close(void)
{
    if (!ready)
    {
        return ERR_OK; /* Standalone fixtures have no worker-owned lease. */
    }
    unsigned before =
        atomic_fetch_or_explicit(&registryControl, REGISTRY_CLOSED, memory_order_acq_rel);
    if (before & REGISTRY_JOB)
    {
        return HAL_BUSY;
    }
    else
    {
        return ERR_OK;
    }
}

ErrorCode runtime_services_registry_open(void)
{
    if (!ready)
    {
        return ERR_OK;
    }
    unsigned before = atomic_load_explicit(&registryControl, memory_order_acquire);
    if (before & REGISTRY_JOB)
    {
        return HAL_BUSY;
    }
    atomic_fetch_and_explicit(&registryControl, ~(unsigned)REGISTRY_CLOSED, memory_order_release);
    return ERR_OK;
}

ErrorCode runtime_services_registry_request(void)
{
    if (!ready)
    {
        return HAL_NOT_SUPPORTED;
    }
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_B) && SBB_EXPERIMENT_R2_EVENT_SERVICES_B
    /* A closed/inflight lease is authoritative even when the work hint is empty. */
    if (atomic_load_explicit(&registryControl, memory_order_acquire))
    {
        return HAL_BUSY;
    }
    if (!device_registry_maintenance_needed())
    {
        return ERR_OK;
    }
#endif
    unsigned expected = 0;
    if (!atomic_compare_exchange_strong_explicit(
            &registryControl, &expected, REGISTRY_JOB, memory_order_acq_rel, memory_order_acquire))
    {
        return HAL_BUSY;
    }
    uint32_t ticket = atomic_load_explicit(&registryTicket, memory_order_relaxed) + 1u;
    if (!ticket)
    {
        ticket = 1;
    }
    atomic_store_explicit(&registryTicket, ticket, memory_order_release);
    Descriptor job = {ticket, ticket, 2, 0};
    ErrorCode err = hal_queue_send(requests, &job);
    if (err != ERR_OK)
    {
        atomic_fetch_and_explicit(&registryControl, ~(unsigned)REGISTRY_JOB, memory_order_release);
    }
    return err;
}
#endif
/* Deferred bookkeeping exchanges bounded snapshots and events with Runtime.
 * VM state stays with its owner; this worker must not advance a user context. */
void runtime_services_round(void)
{
    health_supervisor_service_heartbeat();
    if (ready && !atomic_load_explicit(&worker_started, memory_order_relaxed))
    {
        atomic_store_explicit(&worker_started, 1, memory_order_release);
        const HalCompletion started = {HAL_OPERATION_WAKE, ERR_OK, 0};
        (void)hal_queue_send(runtime_queue, &started);
    }
    if (!ready)
    {
        hal_context_cooperate();
        return;
    }
    if (!pending_valid)
    {
        if (hal_queue_receive(requests, &pending, 20000) != ERR_OK)
        {
            return;
        }
        pending_valid = 1;
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
        if (pending.kind == 2)
        {
            unsigned state = atomic_load_explicit(&registryControl, memory_order_acquire);
            if ((state & REGISTRY_JOB) &&
                pending.sequence == atomic_load_explicit(&registryTicket, memory_order_acquire) &&
                pending.epoch == pending.sequence)
            {
                /* The lease spans remote resolvers and Bus publications OUTSIDE
                 * Registry.lock as well. Never acknowledge retirement early. */
                (void)device_registry_round();
                ++sbb_runtime_registry_round_count;
                state = atomic_fetch_and_explicit(
                    &registryControl, ~(unsigned)REGISTRY_JOB, memory_order_acq_rel);
                if ((state & REGISTRY_CLOSED)
#if defined(SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT) && SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT
                    || atomic_exchange_explicit(&registryHandoff, 0, memory_order_acq_rel)
#endif
                )
                {
                    const HalCompletion wake = {HAL_OPERATION_WAKE, ERR_OK, 0};
                    (void)hal_queue_send(runtime_queue, &wake);
                }
            }
            pending_valid = 0;
            return; /* No empty-job feedback loop to Runtime. */
        }
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
        if (pending.kind == 3)
        {
            unsigned control = atomic_load_explicit(&publicationControl, memory_order_acquire);
            if ((control & PUB_STATE) == PUB_QUEUED &&
                publicationJob.sequence == pending.sequence && pending.epoch == pending.sequence)
            {
                while (!atomic_compare_exchange_weak_explicit(&publicationControl,
                                                              &control,
                                                              (control & ~(unsigned)PUB_STATE) |
                                                                  PUB_RUNNING,
                                                              memory_order_acq_rel,
                                                              memory_order_acquire))
                {
                }
                ErrorCode result;
                if ((control & PUB_RETIRED))
                {
                    result = PRG_STATE_NOT_ALLOWED;
                }
                else
                {
                    result = internal_bus_try_publish(publicationJob.network,
                                                      OWNER_PROTOTHREAD(publicationJob.output.pt),
                                                      publicationJob.value,
                                                      publicationJob.len);
                }
                publicationJob.output.result = result;
                control = atomic_load_explicit(&publicationControl, memory_order_acquire);

                while (!atomic_compare_exchange_weak_explicit(&publicationControl,
                                                              &control,
                                                              (control & ~(unsigned)PUB_STATE) |
                                                                  PUB_DONE,
                                                              memory_order_acq_rel,
                                                              memory_order_acquire))
                {
                }
                const HalCompletion wake = {HAL_OPERATION_WAKE, ERR_OK, 0};
                (void)hal_queue_send(runtime_queue, &wake);
            }
            pending_valid = 0;
            return;
        }
#endif
        if (pending.kind == 1 && pending.slot < 2)
        {
            StatusSlot *slot = &status_slot[pending.slot];
            RuntimeStatusOutput value = {.epoch = pending.epoch,
                                         .sequence = pending.sequence,
                                         .alive_mask = slot->input.alive_mask};
            if (pending.epoch == atomic_load_explicit(&generation, memory_order_acquire))
            {
                for (unsigned pt = 0; pt < slot->input.count; ++pt)
                {
                    if ((value.alive_mask & (UINT32_C(1) << pt)) && value.count < 16)
                    {
                        value.running[value.count++] = (uint8_t)pt;
                    }
                    if (slot->input.turn_max[pt] > value.slowest)
                    {
                        value.slowest = slot->input.turn_max[pt];
                    }
                }
            }
            slot->output = value;
        }
    }
    if (hal_queue_send(completions, &pending) == ERR_OK)
    {
        pending_valid = 0;
        const HalCompletion wake = {HAL_OPERATION_WAKE, ERR_OK, 0};
        (void)hal_queue_send(runtime_queue, &wake); /* Full already wakes Runtime. */
    }
    else
    {
        hal_context_cooperate();
    }
}
#endif
