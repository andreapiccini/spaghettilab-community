/** Optional wall-clock simulator. Backlog: HAL-02, VM-07.
 * One POSIX thread per firmware context; deterministic mode remains default.
 * Only startup/reset owns the registries. Reset joins threads before freeing.
 */
#ifdef SBB_SIM_THREADS
#define _POSIX_C_SOURCE 200809L
#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#endif
#include <errno.h>
#include <pthread.h>
#ifdef __APPLE__
#include <pthread/qos.h>
#endif
#include <stdatomic.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "error_codes.h"
#include "hal_platform_services.h"
#include "../big_static_storage.inc"
#include "sim_control.h"
#include "sim_private.h"
#define MAX_QUEUES 64
#define MAX_TIMERS 8
#define MAX_OPS 64

struct HalQueue
{
    pthread_mutex_t mutex;
    pthread_cond_t available;
    uint16_t slots;
    uint16_t item_size;
    uint16_t head;
    uint16_t count;
    uint8_t *items;
};

struct HalLock
{
    pthread_mutex_t mutex;
};

typedef struct
{
    uint32_t period;
    uint64_t next;
    HalQueue *queue;
} Timer;

typedef struct
{
    uint8_t used;
    uint64_t due;
    uint32_t sequence;
    Completion done;
    ErrorCode status;
    uint16_t length;
    SimFinish finish;
    void *arg;
} Op;

typedef struct
{
    ContextRound round;
    pthread_t thread;
    uint8_t used;
    uint8_t priority;
    atomic_uchar paused;
} Context;

static HalQueue *queues[MAX_QUEUES];
static HalLock *locks[MAX_QUEUES];
static void *bigBlocks[512];
static uint32_t bigSizes[512];
static uint32_t bigUsed;
static uint32_t bigPeak;
static uint32_t bigLimit;
static unsigned queueCount;
static unsigned lockCount;
static unsigned bigCount;
static unsigned timerCount;
static Context contexts[CONTEXT_COUNT];
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
static _Thread_local uint8_t rowTraceContext = 255;

uint32_t hal_row_lock_trace_context(void)
{
    uint32_t selectedFlags = (0xff00u);
    if (rowTraceContext < CONTEXT_COUNT)
    {
        selectedFlags |= rowTraceContext + 1u;
    }
    else
    {
        if (hal_runtime_trace_owner())
        {
            selectedFlags |= CONTEXT_RUNTIME + 1u;
        }
    }
    return selectedFlags;
}
#endif
static Timer timers[MAX_TIMERS];
static Op ops[MAX_OPS];
static uint32_t sequence;
static pthread_mutex_t engineMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_t engine;
static uint8_t engineStarted;
static atomic_bool running;
static struct timespec origin;
static atomic_uint_fast64_t engineMaxSleepUs;

uint64_t simMaxEngineSleepUs(void)
{
    return atomic_load(&engineMaxSleepUs);
}

static uint8_t clockDivisor = 1; /* Immutable once any simulated resource exists. */

static void sleepUs(uint64_t us)
{
    struct timespec delay = {(time_t)(us / 1000000u), (long)(us % 1000000u) * 1000};

    while (nanosleep(&delay, &delay) != 0 && errno == EINTR)
    {
    }
}

uint64_t hal_time_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    int64_t ns = (int64_t)(t.tv_sec - origin.tv_sec) * 1000000000LL + t.tv_nsec - origin.tv_nsec;
    if (ns > 0)
    {
        return (uint64_t)ns / 1000u / clockDivisor;
    }
    else
    {
        return 0;
    }
}

static void *contextMain(void *arg)
{
    Context *ctx = arg;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    rowTraceContext = (uint8_t)(((Context *)arg) - contexts);
#endif
#ifdef __APPLE__
    /* Preserve the intended Safety/worker ordering on macOS too. Background
     * QoS can coalesce a 1 ms wait past the actual 3 ms power freshness limit.
     * This is a scheduling hint, never a relaxation of firmware deadlines. */
    qos_class_t selectedQosClass;
    if (ctx->priority >= 5)
    {
        selectedQosClass = QOS_CLASS_USER_INTERACTIVE;
    }
    else
    {
        selectedQosClass = QOS_CLASS_USER_INITIATED;
    }
    (void)pthread_set_qos_class_self_np(selectedQosClass, 0);
#endif
    while (atomic_load(&running))
    {
        if (atomic_load(&ctx->paused))
        {
            sleepUs(100);
        }
        else
        {
            ctx->round();
        }
    }
    return NULL;
}

static void *engineMain(void *unused)
{
    (void)unused;
#ifdef __APPLE__
    (void)pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
#endif
    while (atomic_load(&running))
    {
        uint64_t now = hal_time_us();
        pthread_mutex_lock(&engineMutex);

        for (unsigned i = 0; i < timerCount; i++)
        {
            Timer *t = &timers[i];
            if ((int64_t)(now - t->next) >= 0)
            {
                const HalCompletion tick = {HAL_OPERATION_TIMER, ERR_OK, 0};
                (void)hal_queue_send(t->queue, &tick);
                t->next += ((now - t->next) / t->period + 1u) * t->period;
            }
        }

        for (;;)
        {
            int best = -1;

            for (unsigned i = 0; i < MAX_OPS; i++)
            {
                if (!ops[i].used || ops[i].due > now)
                {
                    continue;
                }
                if (best < 0 || ops[i].due < ops[best].due ||
                    (ops[i].due == ops[best].due && ops[i].sequence < ops[best].sequence))
                {
                    best = (int)i;
                }
            }
            if (best < 0)
            {
                break;
            }
            Op op = ops[best];
            ops[best].finish = NULL; /* Reserved until notice is delivered. */
            pthread_mutex_unlock(&engineMutex);
            if (op.finish)
            {
                op.finish(op.arg);
            }
            const HalCompletion notice = {op.done.operation_id, op.status, op.length};
            ErrorCode delivered;
            if (op.done.queue)
            {
                delivered = hal_queue_send(op.done.queue, &notice);
            }
            else
            {
                delivered = ERR_OK;
            }
            pthread_mutex_lock(&engineMutex);
            if (delivered == ERR_OK)
            {
                ops[best].used = 0;
            }
            else
            {
                ops[best].due = hal_time_us() + 100;
            }
        }
        pthread_mutex_unlock(&engineMutex);
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
        extern void simDeadlineTick(void);
        simDeadlineTick();
#endif
        simSystemTick(hal_time_us());
        simCaptureTick(hal_time_us());
        simSamplerTick(hal_time_us());
        simAnalogFiniteTick(hal_time_us());
        uint64_t beforeSleep = hal_time_us();
        sleepUs(100);
        uint64_t elapsed = hal_time_us() - beforeSleep;
        uint64_t previous = atomic_load(&engineMaxSleepUs);

        while (previous < elapsed &&
               !atomic_compare_exchange_weak(&engineMaxSleepUs, &previous, elapsed))
        {
        }
    }
    return NULL;
}

static ErrorCode startEngine(void)
{
    if (!engineStarted)
    {
        if (pthread_create(&engine, NULL, engineMain, NULL) != 0)
        {
            return SYS_OUT_OF_MEMORY;
        }
        engineStarted = 1;
    }
    return ERR_OK;
}

ErrorCode simSystemStartClock(void)
{
    return startEngine();
}

ErrorCode simSetClockDivisor(uint8_t divisor)
{
    if (!divisor || divisor > 16)
    {
        return HAL_INVALID_PARAM;
    }
    if (queueCount || lockCount || bigCount || timerCount || engineStarted)
    {
        return HAL_BUSY;
    }

    for (unsigned i = 0; i < CONTEXT_COUNT; i++)
    {
        if (contexts[i].used)
        {
            return HAL_BUSY;
        }
    }
    clockDivisor = divisor;
    return ERR_OK;
}
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
static void runtimeBindingReset(void);
#endif
void simServicesReset(int power_on)
{
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER &&                     \
    (!defined(SBB_DIAG_R2_ROW_LOCK_TRACE) || !SBB_DIAG_R2_ROW_LOCK_TRACE)
    extern void simDeadlineReset(void);
    simDeadlineReset();
#endif
    (void)power_on;
    atomic_store(&running, 0);

    for (unsigned i = 0; i < queueCount; i++)
    {
        pthread_mutex_lock(&queues[i]->mutex);
        pthread_cond_broadcast(&queues[i]->available);
        pthread_mutex_unlock(&queues[i]->mutex);
    }
    const char *trace = getenv("SBB_SIM_TRACE_RESET");

    for (unsigned i = 0; i < CONTEXT_COUNT; i++)
    {
        if (contexts[i].used)
        {
            if (trace)
            {
                fprintf(stderr, "SIM reset joining context %u\n", i);
            }
            pthread_join(contexts[i].thread, NULL);
            if (trace)
            {
                fprintf(stderr, "SIM reset joined context %u\n", i);
            }
        }
    }
    if (engineStarted)
    {
        if (trace)
        {
            fprintf(stderr, "SIM reset joining engine\n");
        }
        pthread_join(engine, NULL);
        if (trace)
        {
            fprintf(stderr, "SIM reset joined engine\n");
        }
    }
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    extern void simDeadlineReset(void);
    simDeadlineReset();
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    runtimeBindingReset();
#endif
    for (unsigned i = 0; i < queueCount; i++)
    {
        pthread_mutex_destroy(&queues[i]->mutex);
        pthread_cond_destroy(&queues[i]->available);
        free(queues[i]->items);
        free(queues[i]);
    }

    for (unsigned i = 0; i < lockCount; i++)
    {
        pthread_mutex_destroy(&locks[i]->mutex);
        free(locks[i]);
    }
    bigStaticReset();

    for (unsigned i = 0; i < bigCount; i++)
    {
        free(bigBlocks[i]);
    }
    bigUsed = bigPeak = bigLimit = 0;
    queueCount = lockCount = bigCount = timerCount = engineStarted = sequence = 0;
    memset(contexts, 0, sizeof contexts);
    memset(timers, 0, sizeof timers);
    memset(ops, 0, sizeof ops);
    atomic_store(&engineMaxSleepUs, 0);
    clockDivisor = 1;
    clock_gettime(CLOCK_MONOTONIC, &origin);
    atomic_store(&running, 1);
}

ErrorCode hal_context_create(ContextRound round, ContextId id, ContextGroup group, uint8_t priority,
                             uint32_t stack_bytes)
{
    (void)group;
    (void)stack_bytes;
    if ((unsigned)id >= CONTEXT_COUNT || round == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    if (contexts[id].used)
    {
        return HAL_BUSY;
    }
    contexts[id].round = round;
    contexts[id].priority = priority;
    if (pthread_create(&contexts[id].thread, NULL, contextMain, &contexts[id]) != 0)
    {
        return SYS_OUT_OF_MEMORY;
    }
    contexts[id].used = 1;
    return ERR_OK;
}

void simStep(ContextId id)
{
    (void)id; /* Threads own the rounds in this mode. */
}

void simAdvanceUs(uint64_t us)
{
    sleepUs(us * clockDivisor);
}
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
static HalQueue *runtime_events;
static uint8_t runtimeSignaled; /* Protected by runtime_events->mutex. */
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) ||                 \
    (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
static atomic_uintptr_t publishTraceReceiver;

uint8_t hal_runtime_trace_owner(void)
{
    uintptr_t owner = atomic_load_explicit(&publishTraceReceiver, memory_order_acquire);
    return owner && owner == (uintptr_t)pthread_self();
}
#endif
static void runtimeBindingReset(void)
{
    runtime_events = NULL;
    runtimeSignaled = 0;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    rowTraceContext = 255;
    extern void simRowLockTraceReset(void);
    simRowLockTraceReset();
#endif
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) ||                 \
    (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
    atomic_store(&publishTraceReceiver, 0);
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
    HalQueue *q = runtime_events;
    if (!q)
    {
        return 0;
    }
    pthread_mutex_lock(&q->mutex);
    runtimeSignaled = 1;
    pthread_cond_signal(&q->available);
    pthread_mutex_unlock(&q->mutex);
    return 0;
}

ErrorCode hal_runtime_receive(HalQueue *q, void *item, uint32_t timeout_us)
{
    if (!q || q != runtime_events || !item)
    {
        return HAL_INVALID_PARAM;
    }
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) ||                 \
    (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
    uintptr_t empty = 0;
    (void)atomic_compare_exchange_strong(&publishTraceReceiver, &empty, (uintptr_t)pthread_self());
#endif
    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    uint64_t ns = (uint64_t)deadline.tv_nsec + (uint64_t)timeout_us * clockDivisor * 1000u;
    deadline.tv_sec += (time_t)(ns / 1000000000u);
    deadline.tv_nsec = (long)(ns % 1000000000u);
    pthread_mutex_lock(&q->mutex);

    while (!q->count && !runtimeSignaled && timeout_us && atomic_load(&running))
    {
        if (pthread_cond_timedwait(&q->available, &q->mutex, &deadline) != 0)
        {
            break;
        }
    }
    ErrorCode err = HAL_TIMEOUT;
    if (q->count)
    {
        memcpy(item, q->items + q->head * q->item_size, q->item_size);
        q->head = (q->head + 1u) % q->slots;
        --q->count;
        err = ERR_OK;
    }
    else if (runtimeSignaled)
    {
        runtimeSignaled = 0;
        err = HAL_EMPTY;
    }
    pthread_mutex_unlock(&q->mutex);
    return err;
}
#endif

ErrorCode hal_queue_create(uint16_t slots, uint16_t size, HalQueue **queue)
{
    if (slots == 0 || size == 0 || queue == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    if (queueCount >= MAX_QUEUES)
    {
        return SYS_OUT_OF_MEMORY;
    }
    HalQueue *q = calloc(1, sizeof *q);
    if (!q)
    {
        return SYS_OUT_OF_MEMORY;
    }
    q->items = calloc(slots, size);
    if (!q->items)
    {
        free(q);
        return SYS_OUT_OF_MEMORY;
    }
    if (pthread_mutex_init(&q->mutex, NULL) != 0)
    {
        free(q->items);
        free(q);
        return SYS_OUT_OF_MEMORY;
    }
    if (pthread_cond_init(&q->available, NULL) != 0)
    {
        pthread_mutex_destroy(&q->mutex);
        free(q->items);
        free(q);
        return SYS_OUT_OF_MEMORY;
    }
    q->slots = slots;
    q->item_size = size;
    queues[queueCount++] = q;
    *queue = q;
    return ERR_OK;
}

ErrorCode hal_queue_send(HalQueue *q, const void *item)
{
    if (!q || !item)
    {
        return HAL_INVALID_PARAM;
    }
    pthread_mutex_lock(&q->mutex);
    ErrorCode err = HAL_QUEUE_FULL;
    if (q->count < q->slots)
    {
        unsigned tail = (q->head + q->count++) % q->slots;
        memcpy(q->items + tail * q->item_size, item, q->item_size);
        pthread_cond_signal(&q->available);
        err = ERR_OK;
    }
    pthread_mutex_unlock(&q->mutex);
    return err;
}

ErrorCode hal_queue_receive(HalQueue *q, void *item, uint32_t timeout_us)
{
    if (!q || !item)
    {
        return HAL_INVALID_PARAM;
    }
    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    uint64_t hostTimeout = (uint64_t)timeout_us * clockDivisor;
    deadline.tv_sec += (time_t)(hostTimeout / 1000000u);
    deadline.tv_nsec += (long)(hostTimeout % 1000000u) * 1000;
    if (deadline.tv_nsec >= 1000000000L)
    {
        deadline.tv_sec++;
        deadline.tv_nsec -= 1000000000L;
    }
    pthread_mutex_lock(&q->mutex);

    while (q->count == 0 && timeout_us && atomic_load(&running))
    {
        if (pthread_cond_timedwait(&q->available, &q->mutex, &deadline) != 0)
        {
            break;
        }
    }
    ErrorCode err = HAL_TIMEOUT;
    if (q->count)
    {
        memcpy(item, q->items + q->head * q->item_size, q->item_size);
        q->head = (q->head + 1u) % q->slots;
        q->count--;
        err = ERR_OK;
    }
    pthread_mutex_unlock(&q->mutex);
    return err;
}

ErrorCode hal_lock_create(HalLock **lock)
{
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
    if (lockCount >= MAX_QUEUES)
    {
        return SYS_OUT_OF_MEMORY;
    }
    HalLock *l = malloc(sizeof *l);
    if (!l)
    {
        return SYS_OUT_OF_MEMORY;
    }
    if (pthread_mutex_init(&l->mutex, NULL) != 0)
    {
        free(l);
        return SYS_OUT_OF_MEMORY;
    }
    locks[lockCount++] = l;
    *lock = l;
    return ERR_OK;
}

ErrorCode hal_lock(HalLock *lock)
{
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_take_begin(lock, (uint32_t)(uintptr_t)__builtin_return_address(0));
    int taken = pthread_mutex_lock(&lock->mutex);
    hal_row_lock_trace_take_end(lock, (uint32_t)(uintptr_t)__builtin_return_address(0), taken == 0);
    if (taken == 0)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
#else
    if (pthread_mutex_lock(&lock->mutex) == 0)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
#endif
}

ErrorCode hal_try_lock(HalLock *lock)
{
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_take_begin(lock, (uint32_t)(uintptr_t)__builtin_return_address(0));
#endif
    int taken = pthread_mutex_trylock(&lock->mutex);
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_take_end(lock, (uint32_t)(uintptr_t)__builtin_return_address(0), taken == 0);
#endif
    if (taken == 0)
    {
        return ERR_OK;
    }
    else
    {
        if (taken == EBUSY)
        {
            return HAL_BUSY;
        }
        else
        {
            return HAL_IO;
        }
    }
}

ErrorCode hal_unlock(HalLock *lock)
{
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_unlock(lock);
#endif
    if (pthread_mutex_unlock(&lock->mutex) == 0)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}

ErrorCode hal_big_alloc(uint32_t size, void **ptr)
{
    if (!ptr || !size)
    {
        return HAL_INVALID_PARAM;
    }
    pthread_mutex_lock(&engineMutex);
    if (bigCount >= sizeof bigBlocks / sizeof bigBlocks[0] ||
        (bigLimit && (size > bigLimit || bigUsed > bigLimit - size)))
    {
        pthread_mutex_unlock(&engineMutex);
        return SYS_OUT_OF_MEMORY;
    }
    void *p = calloc(1, size);
    if (!p)
    {
        pthread_mutex_unlock(&engineMutex);
        return SYS_OUT_OF_MEMORY;
    }
    bigBlocks[bigCount] = p;
    bigSizes[bigCount++] = size;
    bigUsed += size;
    if (bigUsed > bigPeak)
    {
        bigPeak = bigUsed;
    }
    *ptr = p;
    pthread_mutex_unlock(&engineMutex);
    return ERR_OK;
}

ErrorCode hal_timer_start(uint32_t period, HalQueue *queue)
{
    if (!period || !queue)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = startEngine();
    if (err != ERR_OK)
    {
        return err;
    }
    pthread_mutex_lock(&engineMutex);
    if (timerCount >= MAX_TIMERS)
    {
        err = HAL_BUSY;
    }
    else
    {
        timers[timerCount++] = (Timer){period, hal_time_us() + period, queue};
    }
    pthread_mutex_unlock(&engineMutex);
    return err;
}

ErrorCode simOpSchedule(Completion done, uint64_t duration, ErrorCode status, uint16_t length,
                        SimFinish finish, void *arg)
{
    ErrorCode err = startEngine();
    if (err != ERR_OK)
    {
        return err;
    }
    err = HAL_BUSY;
    pthread_mutex_lock(&engineMutex);

    for (unsigned i = 0; i < MAX_OPS; i++)
    {
        if (!ops[i].used)
        {
            ops[i] =
                (Op){1, hal_time_us() + duration, sequence++, done, status, length, finish, arg};
            err = ERR_OK;
            break;
        }
    }
    pthread_mutex_unlock(&engineMutex);
    return err;
}

/* PRG-02: comm owns verifier allocations; reset occurs after threads join. */
ErrorCode hal_big_free(void *ptr)
{
    if (bigStaticReserved(ptr))
    {
        return HAL_INVALID_PARAM;
    }
    pthread_mutex_lock(&engineMutex);

    for (unsigned i = 0; i < bigCount; i++)
    {
        if (bigBlocks[i] == ptr)
        {
            free(ptr);
            bigUsed -= bigSizes[i];
            --bigCount;
            bigBlocks[i] = bigBlocks[bigCount];
            bigSizes[i] = bigSizes[bigCount];
            pthread_mutex_unlock(&engineMutex);
            return ERR_OK;
        }
    }
    pthread_mutex_unlock(&engineMutex);
    return HAL_INVALID_PARAM;
}

ErrorCode hal_queue_wait_startup(HalQueue *queue, void *item, uint32_t timeout_us)
{
    return hal_queue_receive(queue, item, timeout_us);
}

uint8_t simContextCreated(ContextId id)
{
    return (unsigned)id < CONTEXT_COUNT && contexts[id].used;
}

void simContextPause(ContextId id, uint8_t paused)
{
    if ((unsigned)id < CONTEXT_COUNT)
    {
        atomic_store(&contexts[id].paused, paused != 0);
    }
}

/* PRG-02/HLT-02: opt-in real PSRAM capacity for integration tests. Heap
 * fragmentation/allocator overhead remain hardware measurements. */
void simSetBigMemoryLimit(uint32_t bytes)
{
    pthread_mutex_lock(&engineMutex);
    bigLimit = bytes;
    pthread_mutex_unlock(&engineMutex);
}

void simBigMemoryUsage(uint32_t *used, uint32_t *peak)
{
    pthread_mutex_lock(&engineMutex);
    if (used)
    {
        *used = bigUsed;
    }
    if (peak)
    {
        *peak = bigPeak;
    }
    pthread_mutex_unlock(&engineMutex);
}

uint32_t simBigMemoryAvailable(void)
{
    pthread_mutex_lock(&engineMutex);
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
    pthread_mutex_unlock(&engineMutex);
    return free;
}

void hal_context_cooperate(void)
{
    sleepUs(1000u * clockDivisor);
}
#endif
