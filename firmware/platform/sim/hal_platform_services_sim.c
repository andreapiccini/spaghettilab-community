#ifndef SBB_SIM_THREADS
/**
 * @file hal_platform_services_sim.c
 * @brief Simulated platform services: time, queues, locks, timers, contexts
 *        and the list of long operations. Backlog: HAL-02.
 *
 * Time is a uint64_t counter that only moves with sim_advance_us. Contexts
 * are only stored: simStep(id) runs one round. Queues are rings in memory;
 * hal_queue_receive never waits on the PC.
 * TODO(VM-07): SBB_SIM_THREADS=ON (one POSIX thread per context, PC clock).
 */
#include <stdlib.h>
#include <string.h>

#include "error_codes.h"
#include "hal_platform_services.h"
#include "../big_static_storage.inc"
#include "sim_control.h"
#include "sim_private.h"

#define SIM_MAX_QUEUES 64
#define SIM_MAX_TIMERS 8
#define SIM_MAX_OPS 64

struct HalQueue
{
    uint16_t slots;
    uint16_t item_size;
    uint16_t head;
    uint16_t count;
    uint8_t *items;
};

struct HalLock
{
    uint8_t taken;
};

typedef struct
{
    uint32_t period_us;
    uint64_t nextUs;
    HalQueue *queue;
} SimTimer;

typedef struct
{
    uint8_t used;
    uint64_t dueUs;
    uint32_t seq; /* keeps operations with the same due time in order */
    Completion done;
    ErrorCode status;
    uint16_t length;
    SimFinish finish;
    void *arg;
} SimOp;

static uint64_t nowUs;
static HalQueue *queues[SIM_MAX_QUEUES];
static unsigned queueCount;
static HalLock *locks[SIM_MAX_QUEUES];
static unsigned lockCount;
static uint32_t tryBusyRemaining;

void simTryLockBusy(uint32_t attempts)
{
    tryBusyRemaining = attempts;
}

static SimTimer timers[SIM_MAX_TIMERS];
static unsigned timerCount;
static SimOp ops[SIM_MAX_OPS];
static uint32_t opSeq;
static ContextRound rounds[CONTEXT_COUNT];
static uint8_t pausedContexts[CONTEXT_COUNT];
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) ||                 \
    (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
static int publishTraceContext = -1;
static uint8_t publishTraceBound;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
uint32_t hal_row_lock_trace_context(void)
{
    int id = publishTraceContext;
    if (id < 0 && publishTraceBound)
    {
        id = CONTEXT_RUNTIME;
    }
    uint32_t selectedFlags = 0;
    if (id == CONTEXT_RUNTIME)
    {
        selectedFlags |= 0x100u;
    }
    if (id >= 0)
    {
        selectedFlags |= (uint32_t)id + 1u;
    }
    return selectedFlags;
}
#endif
uint8_t hal_runtime_trace_owner(void)
{
    return publishTraceBound && (publishTraceContext < 0 || publishTraceContext == CONTEXT_RUNTIME);
}
#endif
static void *bigBlocks[512];
static uint32_t bigSizes[512];
static uint32_t bigUsed;
static uint32_t bigPeak;
static uint32_t bigLimit;
static unsigned bigCount;

/* Backlog: HAL-02. power_on is 1 for sim_reset, 0 for sim_restart; both
 * clear volatile state (time restarts at 0 after a restart too). */
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
extern void simDeadlineReset(void);
extern uint64_t simDeadlineNext(void);
extern void simDeadlineTick(void);
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
static void runtimeBindingReset(void);
#endif
void simServicesReset(int power_on)
{
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    simDeadlineReset();
#endif
    (void)power_on;
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    runtimeBindingReset();
#endif
    for (unsigned i = 0; i < queueCount; i++)
    {
        free(queues[i]->items);
        free(queues[i]);
    }

    for (unsigned i = 0; i < lockCount; i++)
    {
        free(locks[i]);
    }
    bigStaticReset();

    for (unsigned i = 0; i < bigCount; i++)
    {
        free(bigBlocks[i]);
    }
    bigUsed = bigPeak = bigLimit = 0;
    queueCount = lockCount = bigCount = timerCount = 0;
    tryBusyRemaining = 0;
    memset(ops, 0, sizeof ops);
    memset(rounds, 0, sizeof rounds);
    memset(pausedContexts, 0, sizeof pausedContexts);
    opSeq = 0;
    nowUs = 0;
}

#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
static HalQueue *runtime_events;
static uint8_t runtimeSignaled;

static void runtimeBindingReset(void)
{
    runtime_events = NULL;
    runtimeSignaled = 0;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    extern void simRowLockTraceReset(void);
    simRowLockTraceReset();
#endif
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) ||                 \
    (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
    publishTraceBound = 0;
    publishTraceContext = -1;
#endif
}

ErrorCode hal_runtime_bind(HalQueue *q)
{
    if (!q)
    {
        return HAL_INVALID_PARAM;
    }
    if (runtime_events && runtime_events != q)
    {
        return HAL_BUSY;
    }
    runtime_events = q;
    runtimeSignaled = 0;
    return ERR_OK;
}

uint8_t hal_runtime_deadline_signal(void)
{
    runtimeSignaled = 1;
    return 0;
}

ErrorCode hal_runtime_receive(HalQueue *q, void *item, uint32_t us)
{
    if (!q || q != runtime_events || !item)
    {
        return HAL_INVALID_PARAM;
    }
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) ||                 \
    (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
    if (publishTraceContext < 0 || publishTraceContext == CONTEXT_RUNTIME)
    {
        publishTraceBound = 1;
    }
#endif
    ErrorCode err = hal_queue_receive(q, item, us);
    if (err == HAL_TIMEOUT && runtimeSignaled)
    {
        runtimeSignaled = 0;
        return HAL_EMPTY;
    }
    return err;
}
#endif

/* Backlog: HAL-02. */
ErrorCode hal_context_create(ContextRound round, ContextId id, ContextGroup group, uint8_t priority,
                             uint32_t stack_bytes)
{
    (void)group;
    (void)priority;
    (void)stack_bytes;
    if ((unsigned)id >= CONTEXT_COUNT || round == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    rounds[id] = round;
    return ERR_OK;
}

/* Backlog: HAL-02. */
void simStep(ContextId id)
{
    if ((unsigned)id < CONTEXT_COUNT && rounds[id] != NULL && !pausedContexts[id])
    {
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) ||                 \
    (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
        int previous = publishTraceContext;
        publishTraceContext = (int)id;
#endif
        rounds[id]();
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) ||                 \
    (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
        publishTraceContext = previous;
#endif
    }
}

/* Backlog: HAL-02. */
ErrorCode hal_queue_create(uint16_t slots, uint16_t item_size, HalQueue **queue)
{
    if (slots == 0 || item_size == 0 || queue == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    if (queueCount >= SIM_MAX_QUEUES)
    {
        return SYS_OUT_OF_MEMORY;
    }
    HalQueue *q = calloc(1, sizeof *q);
    if (q == NULL)
    {
        return SYS_OUT_OF_MEMORY;
    }
    q->items = calloc(slots, item_size);
    if (q->items == NULL)
    {
        free(q);
        return SYS_OUT_OF_MEMORY;
    }
    q->slots = slots;
    q->item_size = item_size;
    queues[queueCount++] = q;
    *queue = q;
    return ERR_OK;
}

/* Backlog: HAL-02. */
ErrorCode hal_queue_send(HalQueue *queue, const void *item)
{
    if (queue == NULL || item == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    if (queue->count >= queue->slots)
    {
        return HAL_QUEUE_FULL;
    }
    uint16_t tail = (uint16_t)((queue->head + queue->count) % queue->slots);
    memcpy(queue->items + (size_t)tail * queue->item_size, item, queue->item_size);
    queue->count++;
    return ERR_OK;
}

/* Backlog: HAL-02. Never waits on the PC: empty -> HAL_TIMEOUT. */
ErrorCode hal_queue_receive(HalQueue *queue, void *item, uint32_t timeout_us)
{
    (void)timeout_us;
    if (queue == NULL || item == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    if (queue->count == 0)
    {
        return HAL_TIMEOUT;
    }
    memcpy(item, queue->items + (size_t)queue->head * queue->item_size, queue->item_size);
    queue->head = (uint16_t)((queue->head + 1) % queue->slots);
    queue->count--;
    return ERR_OK;
}

/* Backlog: HAL-02. Locks do nothing without threads. */
ErrorCode hal_lock_create(HalLock **lock)
{
    if (lock == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    if (lockCount >= SIM_MAX_QUEUES)
    {
        return SYS_OUT_OF_MEMORY;
    }
    *lock = calloc(1, sizeof **lock);
    if (*lock == NULL)
    {
        return SYS_OUT_OF_MEMORY;
    }
    locks[lockCount++] = *lock;
    return ERR_OK;
}

ErrorCode hal_lock(HalLock *lock)
{
    if (lock == NULL)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_take_begin(lock, (uint32_t)(uintptr_t)__builtin_return_address(0));
#endif
    lock->taken = 1;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_take_end(lock, (uint32_t)(uintptr_t)__builtin_return_address(0), 1);
#endif
    return ERR_OK;
}

ErrorCode hal_try_lock(HalLock *lock)
{
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
    if (lock->taken)
    {
        return HAL_BUSY;
    }
    if (tryBusyRemaining)
    {
        --tryBusyRemaining;
        return HAL_BUSY;
    }
    return hal_lock(lock);
}

ErrorCode hal_unlock(HalLock *lock)
{
    if (lock == NULL)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_unlock(lock);
#endif
    lock->taken = 0;
    return ERR_OK;
}

/* Backlog: HAL-02. hal_big_alloc = malloc (freed by sim_reset). */
ErrorCode hal_big_alloc(uint32_t size, void **ptr)
{
    if (ptr == NULL || size == 0)
    {
        return HAL_INVALID_PARAM;
    }
    if (bigCount >= sizeof bigBlocks / sizeof bigBlocks[0] ||
        (bigLimit && (size > bigLimit || bigUsed > bigLimit - size)))
    {
        return SYS_OUT_OF_MEMORY;
    }
    *ptr = calloc(1, size);
    if (*ptr == NULL)
    {
        return SYS_OUT_OF_MEMORY;
    }
    bigBlocks[bigCount] = *ptr;
    bigSizes[bigCount++] = size;
    bigUsed += size;
    if (bigUsed > bigPeak)
    {
        bigPeak = bigUsed;
    }
    return ERR_OK;
}

/* Backlog: HAL-02. */
uint64_t hal_time_us(void)
{
    return nowUs;
}

/* Backlog: HAL-02. */
ErrorCode hal_timer_start(uint32_t period_us, HalQueue *queue)
{
    if (period_us == 0 || queue == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    if (timerCount >= SIM_MAX_TIMERS)
    {
        return HAL_BUSY;
    }
    timers[timerCount].period_us = period_us;
    timers[timerCount].nextUs = nowUs + period_us;
    timers[timerCount].queue = queue;
    timerCount++;
    return ERR_OK;
}

/* Backlog: HAL-02. */
ErrorCode simOpSchedule(Completion done, uint64_t duration_us, ErrorCode status, uint16_t length,
                        SimFinish finish, void *arg)
{
    for (unsigned i = 0; i < SIM_MAX_OPS; i++)
    {
        if (!ops[i].used)
        {
            ops[i] = (SimOp){1, nowUs + duration_us, opSeq++, done, status, length, finish, arg};
            return ERR_OK;
        }
    }
    return HAL_BUSY;
}

/* Earliest due operation index, or -1. */
static int nextOp(void)
{
    int best = -1;

    for (unsigned i = 0; i < SIM_MAX_OPS; i++)
    {
        if (!ops[i].used)
        {
            continue;
        }
        if (best < 0 || ops[i].dueUs < ops[best].dueUs ||
            (ops[i].dueUs == ops[best].dueUs && ops[i].seq < ops[best].seq))
        {
            best = (int)i;
        }
    }
    return best;
}

/* Backlog: HAL-02. Events are delivered in time order up to the target. */
void simAdvanceUs(uint64_t us)
{
    const uint64_t target = nowUs + us;

    for (;;)
    {
        uint64_t next = target;
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
        if (simDeadlineNext() < next)
        {
            next = simDeadlineNext();
        }
#endif
        int op = nextOp();
        if (op >= 0 && ops[op].dueUs < next)
        {
            next = ops[op].dueUs;
        }

        for (unsigned t = 0; t < timerCount; t++)
        {
            if (timers[t].nextUs < next)
            {
                next = timers[t].nextUs;
            }
        }
        nowUs = next;
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
        simDeadlineTick();
#endif
        simCaptureTick(nowUs);
        simSamplerTick(nowUs);
        simAnalogFiniteTick(nowUs);
        simSystemTick(nowUs);
        int fired = 0;

        for (unsigned t = 0; t < timerCount; t++)
        {
            if (timers[t].nextUs <= nowUs)
            {
                HalCompletion tick = {HAL_OPERATION_TIMER, ERR_OK, 0};
                (void)hal_queue_send(timers[t].queue, &tick); /* full: lost */
                timers[t].nextUs += timers[t].period_us;
                fired = 1;
            }
        }

        while ((op = nextOp()) >= 0 && ops[op].dueUs <= nowUs)
        {
            SimOp done = ops[op];
            ops[op].finish = NULL; /* Keep descriptor reserved through delivery. */
            if (done.finish != NULL)
            {
                done.finish(done.arg);
            }
            if (done.done.queue != NULL)
            {
                HalCompletion c = {done.done.operation_id, done.status, done.length};
                if (hal_queue_send(done.done.queue, &c) != ERR_OK)
                {
                    ops[op].dueUs = nowUs + 1;
                    fired = 1;
                    continue;
                }
            }
            ops[op].used = 0;
            fired = 1;
        }
        if (nowUs >= target && !fired)
        {
            break;
        }
    }
}

/* PRG-02: remove scratch from the reset registry, preventing double free. */
ErrorCode hal_big_free(void *ptr)
{
    if (bigStaticReserved(ptr))
    {
        return HAL_INVALID_PARAM;
    }

    for (unsigned i = 0; i < bigCount; i++)
    {
        if (bigBlocks[i] == ptr)
        {
            free(ptr);
            bigUsed -= bigSizes[i];
            --bigCount;
            bigBlocks[i] = bigBlocks[bigCount];
            bigSizes[i] = bigSizes[bigCount];
            return ERR_OK;
        }
    }
    return HAL_INVALID_PARAM;
}

ErrorCode hal_queue_wait_startup(HalQueue *queue, void *item, uint32_t timeout_us)
{
    uint64_t deadline = nowUs + timeout_us;

    for (;;)
    {
        ErrorCode err = hal_queue_receive(queue, item, 0);
        if (err != HAL_TIMEOUT || nowUs >= deadline)
        {
            return err;
        }
        uint64_t next = deadline;

        for (unsigned i = 0; i < SIM_MAX_OPS; ++i)
        {
            if (ops[i].used && ops[i].dueUs < next)
            {
                next = ops[i].dueUs;
            }
        }
        if (next <= nowUs)
        {
            next = nowUs + 1;
        }
        if (next > deadline)
        {
            next = deadline;
        }
        simAdvanceUs(next - nowUs);
    }
}

uint8_t simContextCreated(ContextId id)
{
    return (unsigned)id < CONTEXT_COUNT && rounds[id] != NULL;
}

void simContextPause(ContextId id, uint8_t paused)
{
    if ((unsigned)id < CONTEXT_COUNT)
    {
        pausedContexts[id] = paused != 0;
    }
}

/* PRG-02/HLT-02: opt-in real PSRAM capacity for integration tests. Heap
 * fragmentation/allocator overhead remain hardware measurements. */
void simSetBigMemoryLimit(uint32_t bytes)
{
    bigLimit = bytes;
}

void simBigMemoryUsage(uint32_t *used, uint32_t *peak)
{
    if (used)
    {
        *used = bigUsed;
    }
    if (peak)
    {
        *peak = bigPeak;
    }
}

uint32_t simBigMemoryAvailable(void)
{
    uint32_t free;
    if (bigLimit)
    {
        if (bigUsed < bigLimit)
        {
            free = bigLimit - bigUsed;
        }
        else
        {
            free = 0;
        }
    }
    else
    {
        free = UINT32_MAX;
    }
    return free;
}

void hal_context_cooperate(void)
{
}

ErrorCode simSystemStartClock(void)
{
    return ERR_OK;
}
#endif
