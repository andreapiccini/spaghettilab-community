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
struct HalQueue {
    pthread_mutex_t mutex;
    pthread_cond_t available;
    uint16_t slots, item_size, head, count;
    uint8_t *items;
};
struct HalLock { pthread_mutex_t mutex; };
typedef struct { uint32_t period; uint64_t next; HalQueue *queue; } Timer;
typedef struct {
    uint8_t used; uint64_t due; uint32_t sequence;
    Completion done; ErrorCode status; uint16_t length; SimFinish finish; void *arg;
} Op;
typedef struct { ContextRound round; pthread_t thread; uint8_t used, priority; atomic_uchar paused; } Context;
static HalQueue *queues[MAX_QUEUES];
static HalLock *locks[MAX_QUEUES];
static void *big_blocks[512];
static uint32_t big_sizes[512],big_used,big_peak,big_limit;
static unsigned queue_count, lock_count, big_count, timer_count;
static Context contexts[CONTEXT_COUNT];
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
static _Thread_local uint8_t row_trace_context=255;
uint32_t hal_row_lock_trace_context(void)
{return 0xff00u|(row_trace_context<CONTEXT_COUNT?(row_trace_context+1u):hal_runtime_trace_owner()?(CONTEXT_RUNTIME+1u):0u);}
#endif
static Timer timers[MAX_TIMERS];
static Op ops[MAX_OPS];
static uint32_t sequence;
static pthread_mutex_t engine_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_t engine;
static uint8_t engine_started;
static atomic_bool running;
static struct timespec origin;
static atomic_uint_fast64_t engine_max_sleep_us;
uint64_t sim_max_engine_sleep_us(void) {return atomic_load(&engine_max_sleep_us);}
static uint8_t clock_divisor=1; /* Immutable once any simulated resource exists. */

static void sleep_us(uint64_t us)
{
    struct timespec delay = {(time_t)(us / 1000000u), (long)(us % 1000000u) * 1000};
    while (nanosleep(&delay, &delay) != 0 && errno == EINTR) {}
}
uint64_t hal_time_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    int64_t ns = (int64_t)(t.tv_sec - origin.tv_sec) * 1000000000LL +
                 t.tv_nsec - origin.tv_nsec;
    return ns > 0 ? (uint64_t)ns / 1000u / clock_divisor : 0;
}
static void *context_main(void *arg)
{
    Context *ctx = arg;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    row_trace_context=(uint8_t)(((Context *)arg)-contexts);
#endif
#ifdef __APPLE__
    /* Preserve the intended Safety/worker ordering on macOS too. Background
     * QoS can coalesce a 1 ms wait past the actual 3 ms power freshness limit.
     * This is a scheduling hint, never a relaxation of firmware deadlines. */
    (void)pthread_set_qos_class_self_np(ctx->priority>=5?QOS_CLASS_USER_INTERACTIVE:QOS_CLASS_USER_INITIATED,0);
#endif
    while (atomic_load(&running)) {
        if(atomic_load(&ctx->paused))sleep_us(100);else ctx->round();
    }
    return NULL;
}
static void *engine_main(void *unused)
{
    (void)unused;
#ifdef __APPLE__
    (void)pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE,0);
#endif
    while (atomic_load(&running)) {
        uint64_t now = hal_time_us();
        pthread_mutex_lock(&engine_mutex);
        for (unsigned i = 0; i < timer_count; i++) {
            Timer *t = &timers[i];
            if ((int64_t)(now - t->next) >= 0) {
                const HalCompletion tick = {HAL_OPERATION_TIMER, ERR_OK, 0};
                (void)hal_queue_send(t->queue, &tick);
                t->next += ((now - t->next) / t->period + 1u) * t->period;
            }
        }
        for (;;) {
            int best = -1;
            for (unsigned i = 0; i < MAX_OPS; i++) {
                if (!ops[i].used || ops[i].due > now) continue;
                if (best < 0 || ops[i].due < ops[best].due ||
                    (ops[i].due == ops[best].due && ops[i].sequence < ops[best].sequence))
                    best = (int)i;
            }
            if (best < 0) break;
            Op op = ops[best];
            ops[best].finish = NULL; /* Reserved until notice is delivered. */
            pthread_mutex_unlock(&engine_mutex);
            if (op.finish) op.finish(op.arg);
            const HalCompletion notice = {op.done.operation_id, op.status, op.length};
            ErrorCode delivered=op.done.queue?hal_queue_send(op.done.queue,&notice):ERR_OK;
            pthread_mutex_lock(&engine_mutex);
            if(delivered==ERR_OK)ops[best].used=0;
            else ops[best].due=hal_time_us()+100;
        }
        pthread_mutex_unlock(&engine_mutex);
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
        extern void sim_deadline_tick(void);sim_deadline_tick();
#endif
        sim_system_tick(hal_time_us());
        sim_capture_tick(hal_time_us());sim_sampler_tick(hal_time_us());sim_analog_finite_tick(hal_time_us());
        uint64_t before_sleep=hal_time_us();sleep_us(100);
        uint64_t elapsed=hal_time_us()-before_sleep,previous=atomic_load(&engine_max_sleep_us);
        while(previous<elapsed&&!atomic_compare_exchange_weak(&engine_max_sleep_us,&previous,elapsed)) {}
    }
    return NULL;
}
static ErrorCode start_engine(void)
{
    if (!engine_started) {
        if (pthread_create(&engine, NULL, engine_main, NULL) != 0) return SYS_OUT_OF_MEMORY;
        engine_started = 1;
    }
    return ERR_OK;
}
ErrorCode sim_system_start_clock(void){return start_engine();}
ErrorCode sim_set_clock_divisor(uint8_t divisor)
{
    if(!divisor||divisor>16)return HAL_INVALID_PARAM;
    if(queue_count||lock_count||big_count||timer_count||engine_started)return HAL_BUSY;
    for(unsigned i=0;i<CONTEXT_COUNT;i++)if(contexts[i].used)return HAL_BUSY;
    clock_divisor=divisor;return ERR_OK;
}
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
static void runtime_binding_reset(void);
#endif
void sim_services_reset(int power_on)
{
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER && (!defined(SBB_DIAG_R2_ROW_LOCK_TRACE) || !SBB_DIAG_R2_ROW_LOCK_TRACE)
    extern void sim_deadline_reset(void);sim_deadline_reset();
#endif
    (void)power_on;
    atomic_store(&running, 0);
    for (unsigned i = 0; i < queue_count; i++) {
        pthread_mutex_lock(&queues[i]->mutex);
        pthread_cond_broadcast(&queues[i]->available);
        pthread_mutex_unlock(&queues[i]->mutex);
    }
    const char *trace=getenv("SBB_SIM_TRACE_RESET");
    for (unsigned i = 0; i < CONTEXT_COUNT; i++)
        if (contexts[i].used) {
            if(trace)fprintf(stderr,"SIM reset joining context %u\n",i);
            pthread_join(contexts[i].thread, NULL);
            if(trace)fprintf(stderr,"SIM reset joined context %u\n",i);
        }
    if (engine_started) {
        if(trace)fprintf(stderr,"SIM reset joining engine\n");
        pthread_join(engine, NULL);
        if(trace)fprintf(stderr,"SIM reset joined engine\n");
    }
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    extern void sim_deadline_reset(void);sim_deadline_reset();
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    runtime_binding_reset();
#endif
    for (unsigned i = 0; i < queue_count; i++) {
        pthread_mutex_destroy(&queues[i]->mutex);
        pthread_cond_destroy(&queues[i]->available);
        free(queues[i]->items); free(queues[i]);
    }
    for (unsigned i = 0; i < lock_count; i++) {
        pthread_mutex_destroy(&locks[i]->mutex); free(locks[i]);
    }
    big_static_reset();
    for (unsigned i = 0; i < big_count; i++) free(big_blocks[i]);
    big_used=big_peak=big_limit=0;
    queue_count = lock_count = big_count = timer_count = engine_started = sequence = 0;
    memset(contexts, 0, sizeof contexts);
    memset(timers, 0, sizeof timers);
    memset(ops, 0, sizeof ops);
    atomic_store(&engine_max_sleep_us,0);clock_divisor=1;clock_gettime(CLOCK_MONOTONIC, &origin);
    atomic_store(&running, 1);
}
ErrorCode hal_context_create(ContextRound round, ContextId id, ContextGroup group,
                             uint8_t priority, uint32_t stack_bytes)
{
    (void)group; (void)stack_bytes;
    if ((unsigned)id >= CONTEXT_COUNT || round == NULL) return HAL_INVALID_PARAM;
    if (contexts[id].used) return HAL_BUSY;
    contexts[id].round = round;contexts[id].priority=priority;
    if (pthread_create(&contexts[id].thread, NULL, context_main, &contexts[id]) != 0)
        return SYS_OUT_OF_MEMORY;
    contexts[id].used = 1;
    return ERR_OK;
}
void sim_step(ContextId id) { (void)id; /* Threads own the rounds in this mode. */ }
void sim_advance_us(uint64_t us) { sleep_us(us*clock_divisor); }
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
static HalQueue *runtime_events;
static uint8_t runtime_signaled; /* Protected by runtime_events->mutex. */
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) || (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
static atomic_uintptr_t publish_trace_receiver;
uint8_t hal_runtime_trace_owner(void)
{
 uintptr_t owner=atomic_load_explicit(&publish_trace_receiver,memory_order_acquire);
 return owner&&owner==(uintptr_t)pthread_self();
}
#endif
static void runtime_binding_reset(void){runtime_events=NULL;runtime_signaled=0;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
 row_trace_context=255;extern void sim_row_lock_trace_reset(void);sim_row_lock_trace_reset();
#endif
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) || (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
 atomic_store(&publish_trace_receiver,0);
#endif
}
ErrorCode hal_runtime_bind(HalQueue *q)
{if(!q)return HAL_INVALID_PARAM;if(runtime_events&&runtime_events!=q)return HAL_BUSY;runtime_events=q;runtime_signaled=0;return ERR_OK;}
uint8_t hal_runtime_deadline_signal(void)
{
    HalQueue *q=runtime_events;if(!q)return 0;
    pthread_mutex_lock(&q->mutex);runtime_signaled=1;
    pthread_cond_signal(&q->available);pthread_mutex_unlock(&q->mutex);return 0;
}
ErrorCode hal_runtime_receive(HalQueue *q,void *item,uint32_t timeout_us)
{
    if(!q||q!=runtime_events||!item)return HAL_INVALID_PARAM;
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) || (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
    uintptr_t empty=0;
    (void)atomic_compare_exchange_strong(&publish_trace_receiver,&empty,(uintptr_t)pthread_self());
#endif
    struct timespec deadline;clock_gettime(CLOCK_REALTIME,&deadline);
    uint64_t ns=(uint64_t)deadline.tv_nsec+(uint64_t)timeout_us*clock_divisor*1000u;
    deadline.tv_sec+=(time_t)(ns/1000000000u);deadline.tv_nsec=(long)(ns%1000000000u);
    pthread_mutex_lock(&q->mutex);
    while(!q->count&&!runtime_signaled&&timeout_us&&atomic_load(&running))
        if(pthread_cond_timedwait(&q->available,&q->mutex,&deadline)!=0)break;
    ErrorCode err=HAL_TIMEOUT;
    if(q->count){memcpy(item,q->items+q->head*q->item_size,q->item_size);q->head=(q->head+1u)%q->slots;--q->count;err=ERR_OK;}
    else if(runtime_signaled){runtime_signaled=0;err=HAL_EMPTY;}
    pthread_mutex_unlock(&q->mutex);return err;
}
#endif

ErrorCode hal_queue_create(uint16_t slots, uint16_t size, HalQueue **queue)
{
    if (slots == 0 || size == 0 || queue == NULL) return HAL_INVALID_PARAM;
    if (queue_count >= MAX_QUEUES) return SYS_OUT_OF_MEMORY;
    HalQueue *q = calloc(1, sizeof *q);
    if (!q) return SYS_OUT_OF_MEMORY;
    q->items = calloc(slots, size);
    if (!q->items) { free(q); return SYS_OUT_OF_MEMORY; }
    if (pthread_mutex_init(&q->mutex, NULL) != 0) {
        free(q->items); free(q); return SYS_OUT_OF_MEMORY;
    }
    if (pthread_cond_init(&q->available, NULL) != 0) {
        pthread_mutex_destroy(&q->mutex); free(q->items); free(q); return SYS_OUT_OF_MEMORY;
    }
    q->slots = slots; q->item_size = size;
    queues[queue_count++] = q; *queue = q;
    return ERR_OK;
}
ErrorCode hal_queue_send(HalQueue *q, const void *item)
{
    if (!q || !item) return HAL_INVALID_PARAM;
    pthread_mutex_lock(&q->mutex);
    ErrorCode err = HAL_QUEUE_FULL;
    if (q->count < q->slots) {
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
    if (!q || !item) return HAL_INVALID_PARAM;
    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    uint64_t host_timeout=(uint64_t)timeout_us*clock_divisor;
    deadline.tv_sec += (time_t)(host_timeout / 1000000u);
    deadline.tv_nsec += (long)(host_timeout % 1000000u) * 1000;
    if (deadline.tv_nsec >= 1000000000L) { deadline.tv_sec++; deadline.tv_nsec -= 1000000000L; }
    pthread_mutex_lock(&q->mutex);
    while (q->count == 0 && timeout_us && atomic_load(&running)) {
        if (pthread_cond_timedwait(&q->available, &q->mutex, &deadline) != 0) break;
    }
    ErrorCode err = HAL_TIMEOUT;
    if (q->count) {
        memcpy(item, q->items + q->head * q->item_size, q->item_size);
        q->head = (q->head + 1u) % q->slots; q->count--;
        err = ERR_OK;
    }
    pthread_mutex_unlock(&q->mutex);
    return err;
}
ErrorCode hal_lock_create(HalLock **lock)
{
    if (!lock) return HAL_INVALID_PARAM;
    if (lock_count >= MAX_QUEUES) return SYS_OUT_OF_MEMORY;
    HalLock *l = malloc(sizeof *l);
    if (!l) return SYS_OUT_OF_MEMORY;
    if (pthread_mutex_init(&l->mutex, NULL) != 0) { free(l); return SYS_OUT_OF_MEMORY; }
    locks[lock_count++] = l; *lock = l;
    return ERR_OK;
}
ErrorCode hal_lock(HalLock *lock)
{
    if (!lock) return HAL_INVALID_PARAM;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_take_begin(lock,(uint32_t)(uintptr_t)__builtin_return_address(0));
    int taken=pthread_mutex_lock(&lock->mutex);
    hal_row_lock_trace_take_end(lock,(uint32_t)(uintptr_t)__builtin_return_address(0),taken==0);
    return taken==0?ERR_OK:HAL_IO;
#else
    return pthread_mutex_lock(&lock->mutex) == 0 ? ERR_OK : HAL_IO;
#endif
}
ErrorCode hal_try_lock(HalLock *lock)
{
    if(!lock)return HAL_INVALID_PARAM;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_take_begin(lock,(uint32_t)(uintptr_t)__builtin_return_address(0));
#endif
    int taken=pthread_mutex_trylock(&lock->mutex);
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_take_end(lock,(uint32_t)(uintptr_t)__builtin_return_address(0),taken==0);
#endif
    return taken==0?ERR_OK:taken==EBUSY?HAL_BUSY:HAL_IO;
}

ErrorCode hal_unlock(HalLock *lock)
{
    if (!lock) return HAL_INVALID_PARAM;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_unlock(lock);
#endif
    return pthread_mutex_unlock(&lock->mutex) == 0 ? ERR_OK : HAL_IO;
}
ErrorCode hal_big_alloc(uint32_t size, void **ptr)
{
    if (!ptr || !size) return HAL_INVALID_PARAM;
    pthread_mutex_lock(&engine_mutex);
    if (big_count >= sizeof big_blocks / sizeof big_blocks[0] || (big_limit && (size>big_limit || big_used>big_limit-size))) { pthread_mutex_unlock(&engine_mutex); return SYS_OUT_OF_MEMORY; }
    void *p = calloc(1, size);
    if (!p) { pthread_mutex_unlock(&engine_mutex); return SYS_OUT_OF_MEMORY; }
    big_blocks[big_count]=p;big_sizes[big_count++]=size;big_used+=size;
    if(big_used>big_peak)big_peak=big_used;*ptr=p;
    pthread_mutex_unlock(&engine_mutex);
    return ERR_OK;
}
ErrorCode hal_timer_start(uint32_t period, HalQueue *queue)
{
    if (!period || !queue) return HAL_INVALID_PARAM;
    ErrorCode err = start_engine();
    if (err != ERR_OK) return err;
    pthread_mutex_lock(&engine_mutex);
    if (timer_count >= MAX_TIMERS) err = HAL_BUSY;
    else timers[timer_count++] = (Timer){period, hal_time_us() + period, queue};
    pthread_mutex_unlock(&engine_mutex);
    return err;
}
ErrorCode sim_op_schedule(Completion done, uint64_t duration, ErrorCode status,
                          uint16_t length, SimFinish finish, void *arg)
{
    ErrorCode err = start_engine();
    if (err != ERR_OK) return err;
    err = HAL_BUSY;
    pthread_mutex_lock(&engine_mutex);
    for (unsigned i = 0; i < MAX_OPS; i++) if (!ops[i].used) {
        ops[i] = (Op){1, hal_time_us() + duration, sequence++, done, status, length, finish, arg};
        err = ERR_OK; break;
    }
    pthread_mutex_unlock(&engine_mutex);
    return err;
}
/* PRG-02: comm owns verifier allocations; reset occurs after threads join. */
ErrorCode hal_big_free(void *ptr)
{
    if(big_static_reserved(ptr))return HAL_INVALID_PARAM;
    pthread_mutex_lock(&engine_mutex);
    for (unsigned i=0;i<big_count;i++) if (big_blocks[i]==ptr) {
        free(ptr);big_used-=big_sizes[i];--big_count;big_blocks[i]=big_blocks[big_count];big_sizes[i]=big_sizes[big_count];pthread_mutex_unlock(&engine_mutex);return ERR_OK;
    }
    pthread_mutex_unlock(&engine_mutex);return HAL_INVALID_PARAM;
}
ErrorCode hal_queue_wait_startup(HalQueue *queue,void *item,uint32_t timeout_us)
{
    return hal_queue_receive(queue,item,timeout_us);
}

uint8_t sim_context_created(ContextId id) {return (unsigned)id<CONTEXT_COUNT && contexts[id].used;}
void sim_context_pause(ContextId id,uint8_t paused) {if((unsigned)id<CONTEXT_COUNT)atomic_store(&contexts[id].paused,paused!=0);}
/* PRG-02/HLT-02: opt-in real PSRAM capacity for integration tests. Heap
 * fragmentation/allocator overhead remain hardware measurements. */
void sim_set_big_memory_limit(uint32_t bytes) {pthread_mutex_lock(&engine_mutex);big_limit=bytes;pthread_mutex_unlock(&engine_mutex);}
void sim_big_memory_usage(uint32_t *used,uint32_t *peak)
{pthread_mutex_lock(&engine_mutex);if(used)*used=big_used;if(peak)*peak=big_peak;pthread_mutex_unlock(&engine_mutex);}
uint32_t sim_big_memory_available(void)
{pthread_mutex_lock(&engine_mutex);uint32_t free=big_limit?(big_used<big_limit?big_limit-big_used:0):UINT32_MAX;pthread_mutex_unlock(&engine_mutex);return free;}

void hal_context_cooperate(void) {sleep_us(1000u*clock_divisor);}
#endif
