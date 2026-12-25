#ifndef SBB_SIM_THREADS
/**
 * @file hal_platform_services_sim.c
 * @brief Simulated platform services: time, queues, locks, timers, contexts
 *        and the list of long operations. Backlog: HAL-02.
 *
 * Time is a uint64_t counter that only moves with sim_advance_us. Contexts
 * are only stored: sim_step(id) runs one round. Queues are rings in memory;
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

struct HalQueue {
    uint16_t slots;
    uint16_t item_size;
    uint16_t head;
    uint16_t count;
    uint8_t *items;
};

struct HalLock {
    uint8_t taken;
};

typedef struct {
    uint32_t period_us;
    uint64_t next_us;
    HalQueue *queue;
} SimTimer;

typedef struct {
    uint8_t used;
    uint64_t due_us;
    uint32_t seq; /* keeps operations with the same due time in order */
    Completion done;
    ErrorCode status;
    uint16_t length;
    SimFinish finish;
    void *arg;
} SimOp;

static uint64_t now_us;
static HalQueue *queues[SIM_MAX_QUEUES];
static unsigned queue_count;
static HalLock *locks[SIM_MAX_QUEUES];
static unsigned lock_count;
static uint32_t try_busy_remaining;
void sim_try_lock_busy(uint32_t attempts) {try_busy_remaining=attempts;}
static SimTimer timers[SIM_MAX_TIMERS];
static unsigned timer_count;
static SimOp ops[SIM_MAX_OPS];
static uint32_t op_seq;
static ContextRound rounds[CONTEXT_COUNT];
static uint8_t paused_contexts[CONTEXT_COUNT];
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) || (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
static int publish_trace_context=-1;
static uint8_t publish_trace_bound;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
uint32_t hal_row_lock_trace_context(void)
{
 int id=publish_trace_context;
 if(id<0&&publish_trace_bound)id=CONTEXT_RUNTIME;
 return (id==CONTEXT_RUNTIME?0x100u:0u)|(id>=0?(uint32_t)id+1u:0u);
}
#endif
uint8_t hal_runtime_trace_owner(void)
{return publish_trace_bound&&(publish_trace_context<0||publish_trace_context==CONTEXT_RUNTIME);}
#endif
static void *big_blocks[512];
static uint32_t big_sizes[512],big_used,big_peak,big_limit;
static unsigned big_count;

/* Backlog: HAL-02. power_on is 1 for sim_reset, 0 for sim_restart; both
 * clear volatile state (time restarts at 0 after a restart too). */
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
extern void sim_deadline_reset(void);
extern uint64_t sim_deadline_next(void);
extern void sim_deadline_tick(void);
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
static void runtime_binding_reset(void);
#endif
void sim_services_reset(int power_on)
{
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    sim_deadline_reset();
#endif
    (void)power_on;
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    runtime_binding_reset();
#endif
    for (unsigned i = 0; i < queue_count; i++) {
        free(queues[i]->items);
        free(queues[i]);
    }
    for (unsigned i = 0; i < lock_count; i++) {
        free(locks[i]);
    }
    big_static_reset();
    for (unsigned i = 0; i < big_count; i++) {
        free(big_blocks[i]);
    }
    big_used=big_peak=big_limit=0;
    queue_count = lock_count = big_count = timer_count = 0;try_busy_remaining=0;
    memset(ops, 0, sizeof ops);
    memset(rounds, 0, sizeof rounds);
    memset(paused_contexts,0,sizeof paused_contexts);
    op_seq = 0;
    now_us = 0;
}

#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
static HalQueue *runtime_events;
static uint8_t runtime_signaled;
static void runtime_binding_reset(void){runtime_events=NULL;runtime_signaled=0;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
 extern void sim_row_lock_trace_reset(void);sim_row_lock_trace_reset();
#endif
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) || (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
publish_trace_bound=0;publish_trace_context=-1;
#endif
}
ErrorCode hal_runtime_bind(HalQueue *q)
{if(!q)return HAL_INVALID_PARAM;if(runtime_events&&runtime_events!=q)return HAL_BUSY;runtime_events=q;runtime_signaled=0;return ERR_OK;}
uint8_t hal_runtime_deadline_signal(void){runtime_signaled=1;return 0;}
ErrorCode hal_runtime_receive(HalQueue *q,void *item,uint32_t us)
{
    if(!q||q!=runtime_events||!item)return HAL_INVALID_PARAM;
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) || (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
    if(publish_trace_context<0||publish_trace_context==CONTEXT_RUNTIME)publish_trace_bound=1;
#endif
    ErrorCode err=hal_queue_receive(q,item,us);
    if(err==HAL_TIMEOUT&&runtime_signaled){runtime_signaled=0;return HAL_EMPTY;}
    return err;
}
#endif

/* Backlog: HAL-02. */
ErrorCode hal_context_create(ContextRound round, ContextId id,
                             ContextGroup group, uint8_t priority,
                             uint32_t stack_bytes)
{
    (void)group;
    (void)priority;
    (void)stack_bytes;
    if ((unsigned)id >= CONTEXT_COUNT || round == NULL) {
        return HAL_INVALID_PARAM;
    }
    rounds[id] = round;
    return ERR_OK;
}

/* Backlog: HAL-02. */
void sim_step(ContextId id)
{
    if ((unsigned)id < CONTEXT_COUNT && rounds[id] != NULL && !paused_contexts[id]) {
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) || (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
        int previous=publish_trace_context;publish_trace_context=(int)id;
#endif
        rounds[id]();
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) || (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
        publish_trace_context=previous;
#endif
    }
}

/* Backlog: HAL-02. */
ErrorCode hal_queue_create(uint16_t slots, uint16_t item_size,
                           HalQueue **queue)
{
    if (slots == 0 || item_size == 0 || queue == NULL) {
        return HAL_INVALID_PARAM;
    }
    if (queue_count >= SIM_MAX_QUEUES) {
        return SYS_OUT_OF_MEMORY;
    }
    HalQueue *q = calloc(1, sizeof *q);
    if (q == NULL) {
        return SYS_OUT_OF_MEMORY;
    }
    q->items = calloc(slots, item_size);
    if (q->items == NULL) {
        free(q);
        return SYS_OUT_OF_MEMORY;
    }
    q->slots = slots;
    q->item_size = item_size;
    queues[queue_count++] = q;
    *queue = q;
    return ERR_OK;
}

/* Backlog: HAL-02. */
ErrorCode hal_queue_send(HalQueue *queue, const void *item)
{
    if (queue == NULL || item == NULL) {
        return HAL_INVALID_PARAM;
    }
    if (queue->count >= queue->slots) {
        return HAL_QUEUE_FULL;
    }
    uint16_t tail = (uint16_t)((queue->head + queue->count) % queue->slots);
    memcpy(queue->items + (size_t)tail * queue->item_size, item,
           queue->item_size);
    queue->count++;
    return ERR_OK;
}

/* Backlog: HAL-02. Never waits on the PC: empty -> HAL_TIMEOUT. */
ErrorCode hal_queue_receive(HalQueue *queue, void *item, uint32_t timeout_us)
{
    (void)timeout_us;
    if (queue == NULL || item == NULL) {
        return HAL_INVALID_PARAM;
    }
    if (queue->count == 0) {
        return HAL_TIMEOUT;
    }
    memcpy(item, queue->items + (size_t)queue->head * queue->item_size,
           queue->item_size);
    queue->head = (uint16_t)((queue->head + 1) % queue->slots);
    queue->count--;
    return ERR_OK;
}

/* Backlog: HAL-02. Locks do nothing without threads. */
ErrorCode hal_lock_create(HalLock **lock)
{
    if (lock == NULL) {
        return HAL_INVALID_PARAM;
    }
    if (lock_count >= SIM_MAX_QUEUES) {
        return SYS_OUT_OF_MEMORY;
    }
    *lock = calloc(1, sizeof **lock);
    if (*lock == NULL) {
        return SYS_OUT_OF_MEMORY;
    }
    locks[lock_count++] = *lock;
    return ERR_OK;
}

ErrorCode hal_lock(HalLock *lock)
{
    if (lock == NULL) {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_take_begin(lock,(uint32_t)(uintptr_t)__builtin_return_address(0));
#endif
    lock->taken = 1;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_take_end(lock,(uint32_t)(uintptr_t)__builtin_return_address(0),1);
#endif
    return ERR_OK;
}

ErrorCode hal_try_lock(HalLock *lock)
{
    if(!lock)return HAL_INVALID_PARAM;
    if(lock->taken)return HAL_BUSY;
    if(try_busy_remaining){--try_busy_remaining;return HAL_BUSY;}
    return hal_lock(lock);
}

ErrorCode hal_unlock(HalLock *lock)
{
    if (lock == NULL) {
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
    if (ptr == NULL || size == 0) {
        return HAL_INVALID_PARAM;
    }
    if (big_count >= sizeof big_blocks / sizeof big_blocks[0] ||
        (big_limit && (size>big_limit || big_used>big_limit-size))) {
        return SYS_OUT_OF_MEMORY;
    }
    *ptr = calloc(1, size);
    if (*ptr == NULL) {
        return SYS_OUT_OF_MEMORY;
    }
    big_blocks[big_count]=*ptr;big_sizes[big_count++]=size;big_used+=size;
    if(big_used>big_peak)big_peak=big_used;
    return ERR_OK;
}

/* Backlog: HAL-02. */
uint64_t hal_time_us(void)
{
    return now_us;
}

/* Backlog: HAL-02. */
ErrorCode hal_timer_start(uint32_t period_us, HalQueue *queue)
{
    if (period_us == 0 || queue == NULL) {
        return HAL_INVALID_PARAM;
    }
    if (timer_count >= SIM_MAX_TIMERS) {
        return HAL_BUSY;
    }
    timers[timer_count].period_us = period_us;
    timers[timer_count].next_us = now_us + period_us;
    timers[timer_count].queue = queue;
    timer_count++;
    return ERR_OK;
}

/* Backlog: HAL-02. */
ErrorCode sim_op_schedule(Completion done, uint64_t duration_us,
                          ErrorCode status, uint16_t length, SimFinish finish,
                          void *arg)
{
    for (unsigned i = 0; i < SIM_MAX_OPS; i++) {
        if (!ops[i].used) {
            ops[i] = (SimOp){1, now_us + duration_us, op_seq++, done, status,
                             length, finish, arg};
            return ERR_OK;
        }
    }
    return HAL_BUSY;
}

/* Earliest due operation index, or -1. */
static int next_op(void)
{
    int best = -1;
    for (unsigned i = 0; i < SIM_MAX_OPS; i++) {
        if (!ops[i].used) {
            continue;
        }
        if (best < 0 || ops[i].due_us < ops[best].due_us ||
            (ops[i].due_us == ops[best].due_us && ops[i].seq < ops[best].seq)) {
            best = (int)i;
        }
    }
    return best;
}

/* Backlog: HAL-02. Events are delivered in time order up to the target. */
void sim_advance_us(uint64_t us)
{
    const uint64_t target = now_us + us;
    for (;;) {
        uint64_t next = target;
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
        if(sim_deadline_next()<next)next=sim_deadline_next();
#endif
        int op = next_op();
        if (op >= 0 && ops[op].due_us < next) {
            next = ops[op].due_us;
        }
        for (unsigned t = 0; t < timer_count; t++) {
            if (timers[t].next_us < next) {
                next = timers[t].next_us;
            }
        }
        now_us = next;
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
        sim_deadline_tick();
#endif
        sim_capture_tick(now_us);sim_sampler_tick(now_us);sim_analog_finite_tick(now_us);
        sim_system_tick(now_us);
        int fired = 0;
        for (unsigned t = 0; t < timer_count; t++) {
            if (timers[t].next_us <= now_us) {
                HalCompletion tick = {HAL_OPERATION_TIMER, ERR_OK, 0};
                (void)hal_queue_send(timers[t].queue, &tick); /* full: lost */
                timers[t].next_us += timers[t].period_us;
                fired = 1;
            }
        }
        while ((op = next_op()) >= 0 && ops[op].due_us <= now_us) {
            SimOp done = ops[op];
            ops[op].finish = NULL; /* Keep descriptor reserved through delivery. */
            if (done.finish != NULL) {
                done.finish(done.arg);
            }
            if (done.done.queue != NULL) {
                HalCompletion c = {done.done.operation_id, done.status,
                                   done.length};
                if(hal_queue_send(done.done.queue,&c)!=ERR_OK) {
                    ops[op].due_us=now_us+1;fired=1;continue;
                }
            }
            ops[op].used=0;
            fired = 1;
        }
        if (now_us >= target && !fired) {
            break;
        }
    }
}

/* PRG-02: remove scratch from the reset registry, preventing double free. */
ErrorCode hal_big_free(void *ptr)
{
    if(big_static_reserved(ptr))return HAL_INVALID_PARAM;
    for (unsigned i=0;i<big_count;i++) if (big_blocks[i]==ptr) {
        free(ptr);big_used-=big_sizes[i];--big_count;big_blocks[i]=big_blocks[big_count];big_sizes[i]=big_sizes[big_count];return ERR_OK;
    }
    return HAL_INVALID_PARAM;
}
ErrorCode hal_queue_wait_startup(HalQueue *queue,void *item,uint32_t timeout_us)
{
    uint64_t deadline=now_us+timeout_us;
    for(;;) {
        ErrorCode err=hal_queue_receive(queue,item,0);
        if(err!=HAL_TIMEOUT || now_us>=deadline)return err;
        uint64_t next=deadline;
        for(unsigned i=0;i<SIM_MAX_OPS;++i)if(ops[i].used && ops[i].due_us<next)next=ops[i].due_us;
        if(next<=now_us)next=now_us+1;
        if(next>deadline)next=deadline;
        sim_advance_us(next-now_us);
    }
}

uint8_t sim_context_created(ContextId id) {return (unsigned)id<CONTEXT_COUNT && rounds[id]!=NULL;}

void sim_context_pause(ContextId id,uint8_t paused) {if((unsigned)id<CONTEXT_COUNT)paused_contexts[id]=paused!=0;}
/* PRG-02/HLT-02: opt-in real PSRAM capacity for integration tests. Heap
 * fragmentation/allocator overhead remain hardware measurements. */
void sim_set_big_memory_limit(uint32_t bytes) {big_limit=bytes;}
void sim_big_memory_usage(uint32_t *used,uint32_t *peak)
{if(used)*used=big_used;if(peak)*peak=big_peak;}
uint32_t sim_big_memory_available(void)
{uint32_t free=big_limit?(big_used<big_limit?big_limit-big_used:0):UINT32_MAX;return free;}

void hal_context_cooperate(void) {}
ErrorCode sim_system_start_clock(void){return ERR_OK;}
#endif
