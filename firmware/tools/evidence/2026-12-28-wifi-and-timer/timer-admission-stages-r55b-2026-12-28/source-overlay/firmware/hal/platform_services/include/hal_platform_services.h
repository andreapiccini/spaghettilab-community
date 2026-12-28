/**
 * @file hal_platform_services.h
 * @brief HAL family "platform_services": contexts, queues, locks, time,
 *        timers and large memory.
 *
 * Backlog: HAL-01 (interface), HAL-02 (sim), HAL-03 / CTX-01 (micro).
 * Manual 11 "contesti_esecuzione" (D83: trust groups and priorities; the
 * mapping on cores belongs to the platform only).
 */
#pragma once

#include "error_code.h"
#include "hal_types.h"

typedef enum
{
    CONTEXT_SAFETY,
    CONTEXT_RUNTIME,
    CONTEXT_COMM,
    CONTEXT_CAN,
    CONTEXT_SYSTEM
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    ,
    CONTEXT_SERVICE /* Appended private role; existing IDs remain stable. */
#endif
} ContextId;

/** Number of contexts. */
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
#define CONTEXT_COUNT 6
#else
#define CONTEXT_COUNT 5
#endif

typedef enum
{
    GROUP_SYSTEM,
    GROUP_USER
} ContextGroup;

/** One round of a context: does its work and returns. */
typedef void (*ContextRound)(void);

/** The platform calls round() continuously. */
ErrorCode hal_context_create(ContextRound round, ContextId id, ContextGroup group, uint8_t priority,
                             uint32_t stack_bytes);
ErrorCode hal_queue_create(uint16_t slots, uint16_t item_size, HalQueue **queue);
/** Also callable from the immediate part of an interrupt. */
ErrorCode hal_queue_send(HalQueue *queue, const void *item);
/** timeout_us 0 = do not wait; empty queue -> HAL_TIMEOUT. */
ErrorCode hal_queue_receive(HalQueue *queue, void *item, uint32_t timeout_us);
ErrorCode hal_lock_create(HalLock **lock);
ErrorCode hal_lock(HalLock *lock);
/** Task-only immediate attempt: ERR_OK owns the lock; HAL_BUSY owns nothing. */
ErrorCode hal_try_lock(HalLock *lock);
ErrorCode hal_unlock(HalLock *lock);
/** Large memory (PSRAM on the micro), released by hal_big_free when transient. */
ErrorCode hal_big_alloc(uint32_t size, void **ptr);
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
/** Startup only, at most8 owners. slot must have static lifetime. Identity is
 * the slot address, never its incoming pointer value. Repeated calls return the
 * same block/size. Reset retires all reservations. No concurrent init callers. */
ErrorCode hal_big_static_alloc(uint32_t size, void **slot);
/** Startup rollback only. Releases this owner's block; normal hal_big_free
 * refuses a reserved block. Not for program Stop or active-context teardown. */
ErrorCode hal_big_static_release(void **slot);
#endif

/** Time since start in microseconds. Cannot fail. */
uint64_t hal_time_us(void);
/** Every period a HalCompletion with operation_id HAL_OPERATION_TIMER. */
ErrorCode hal_timer_start(uint32_t period_us, HalQueue *queue);

#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
/** Startup-only queue binding. Runtime remains the sole receiver. */
ErrorCode hal_runtime_bind(HalQueue *queue);
/** Wait for data OR a persistent deadline notification, never two waits.
 * HAL_EMPTY denotes an advisory wake without a data item; caller rechecks time.
 * Only Runtime may call; timeout follows the existing HAL tick convention. */
ErrorCode hal_runtime_receive(HalQueue *queue, void *item, uint32_t timeout_us);
/** ISR-only, IRAM-safe: returns whether the driver should request a yield.
 * Does not yield itself, allocate, acquire locks, or run user code. */
uint8_t hal_runtime_deadline_signal(void);
#endif

/** PRG-02: release verifier scratch allocated by hal_big_alloc. */
ErrorCode hal_big_free(void *ptr);

/** Startup only, before application contexts exist. Unlike deterministic
 * round polling, this waits for actual HAL completion and advances SIM time. */
ErrorCode hal_queue_wait_startup(HalQueue *queue, void *item, uint32_t timeout_us);

/** PRG-02: yield a bounded CPU job to other contexts (one scheduler tick). */
void hal_context_cooperate(void);

/** DEC-DEADLINE-TIMER-PRIORITY-R1: singleton, startup init, Runtime arms/cancels.
 * ISR only latches pending and notifies the supplied queue; no VM pointers.
 * Absolute times use hal_time_us. Pending is an advisory hint, never permission
 * to execute before an actual deadline. OFF backend returns NOT_SUPPORTED. */
ErrorCode hal_deadline_init(HalQueue *queue);
ErrorCode hal_deadline_arm(uint64_t absolute_us);
void hal_deadline_cancel(void);
/* Early-handoff experiment may retain pending beyond the settle window.
 * Runtime owns bounded rechecks and cancellation of the same target. */
void hal_deadline_ack(void);
uint8_t hal_deadline_pending(void);
uint8_t hal_deadline_active(void);

#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
/** Temporary bench observer. Level requests may come from Comm; poll/reset and
 * lock sampling belong only to Runtime. IRQ writes only an atomic timestamp.
 * No task/queue/allocation; all time values are low32 microseconds. The IRQ
 * samples are advisory: they do not prove alarm-generation correlation. */
typedef struct
{
    uint32_t count;
    uint32_t invalid;
    uint32_t max_us;
    uint32_t begin_us;
    uint32_t end_us;
    uint32_t lock;
    uint32_t caller_pc;
    uint32_t irq_before;
    uint32_t irq_after;
    uint32_t deadline_us;
    uint32_t first_us;
    uint32_t last_us;
    uint32_t applied_request;
    uint32_t enabled;
} HalDeadlineLockTrace;

typedef struct
{
    uint32_t active;
    uint32_t begin_us;
    uint32_t irq_before;
    uint32_t deadline_us;
} HalDeadlineLockSample;

extern volatile HalDeadlineLockTrace sbb_deadline_lock_trace;
void hal_deadline_trace_request(uint8_t on);
void hal_deadline_trace_poll(void);
void hal_deadline_trace_lock_begin(HalDeadlineLockSample *sample);
void hal_deadline_trace_lock_end(const HalDeadlineLockSample *sample, uint32_t lock,
                                 uint32_t caller_pc);

/** Phase2: only bench PT0. Ready/first instruction are Runtime observations,
 * not user callbacks in ISR. flags:1active,2armed,4ready,8coherent fresh IRQ,
 * 16 IRQ interrupted the same Runtime task that later resumed (ESP only).
 * Separate counters mark cancellation/incomplete/ambiguous samples. */
typedef struct
{
    uint32_t deadline_us;
    uint32_t entered_us;
    uint32_t armed_us;
    uint32_t ready_us;
    uint32_t irq_entry;
    uint32_t flags;
} HalDeadlineWaitSample;

typedef struct
{
    uint32_t deadline_us;
    uint32_t entered_us;
    uint32_t armed_us;
    uint32_t irq_us;
    uint32_t ready_us;
    uint32_t resume_us;
    uint32_t phase;
    uint32_t irq_phase;
    uint32_t flags;
} HalDeadlineResumeRecord;

typedef struct
{
    HalDeadlineWaitSample current;
    HalDeadlineResumeRecord worst;
    uint32_t count;
    uint32_t invalid;
    uint32_t canceled;
} HalDeadlineResumeTrace;

extern volatile HalDeadlineResumeTrace sbb_deadline_resume_trace;
void hal_deadline_trace_wait(uint64_t deadline_us);
void hal_deadline_trace_ready(void);
void hal_deadline_trace_resume(void);
void hal_deadline_trace_cancel(void);
void hal_deadline_trace_phase(uint32_t phase);
#endif

#if defined(SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE) && SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE
/** Version1, separate from the existing trace. meta: ((pt+1)<<16)|service;
 * meta=0 means outside a syscall, pc is the VM byte offset, never native RAM.
 * flags:1 coherent matching IRQ,2 inside syscall. flags0 => no attribution.
 * invalid_irq_samples is cumulative since boot, not reset by log-level gates.
 * Runtime alone publishes enter/exit; ISR snapshots once, never retries.
 * Record belongs to the SAME worst PT0 resume and is joined by IRQ/deadline. */
typedef struct
{
    uint32_t version;
    uint32_t irq_us;
    uint32_t deadline_us;
    uint32_t context_meta;
    uint32_t vm_pc;
    uint32_t flags;
    uint32_t invalid_irq_samples;
} HalDeadlineSyscallTrace;

extern volatile HalDeadlineSyscallTrace sbb_deadline_syscall_trace;
void hal_deadline_syscall_enter(uint8_t pt, uint32_t pc, uint16_t service);
void hal_deadline_syscall_exit(void);
#endif

#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
/** Runtime-only observer, version1. All times low32us; intervals <2^31us.
 * flags:1 complete valid window (private current: active),2 ready,4 armed,
 * 8 saturated counters/bins,16 invalid/dropped interval. Counts:low16 other
 * fragments,high16 syscalls. phase_us is non-overlapping top-level time;
 * fragment/syscall durations are NESTED subsets, never additive to phases.
 * fragment end = fragment_begin_us+fragment_max_us, both clipped to window.
 * Epoch is the Scheduler program identity; retired worst evidence remains
 * readable after Delete but cannot become the next program's worst sample. */
typedef struct
{
    uint32_t id;
    uint32_t program_epoch;
    uint32_t deadline_us;
    uint32_t ready_us;
    uint32_t resume_us;
    uint32_t armed_us;
    uint32_t flags;
    uint16_t phase_us[14];
    uint32_t other_vm_us;
    uint32_t fragment_max_us;
    uint32_t fragment_pt;
    uint32_t fragment_begin_us;
    uint32_t syscall_pre_us;
    uint32_t syscall_post_us;
    uint32_t syscall_max_us;
    uint32_t syscall_meta;
    uint32_t syscall_pc;
    uint32_t syscall_begin_us;
    uint32_t syscall_end_us;
    uint32_t counts;
} HalCriticalWindowSample;

typedef struct
{
    uint32_t version;
    uint32_t current_epoch;
    uint32_t invalid;
    uint32_t canceled;
    HalCriticalWindowSample worst;
} HalCriticalWindowTrace;

extern volatile HalCriticalWindowTrace sbb_critical_window_trace;
void hal_critical_window_program(uint32_t epoch);
void hal_critical_window_fragment_begin(uint8_t pt, uint64_t start_us);
void hal_critical_window_fragment_end(uint64_t end_us);
#endif

#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
/** Version1, same waitID/epoch as critical_window.worst. No topic data.
 * flags:1 completed,2 nested bus publish included in outer callback phase,
 * 4 saturated bins,8 invalid/incomplete interval. flags0 => no overlapping
 * publish for the retained window. Times are clipped low32us wall time,
 * nested within the existing syscall/window, never additive to them.
 * phase_us:0validation,1lock wait,2locked body,3callbacks/post-unlock,
 * 4remote hooks,5wake/overflow,6service return,7reserved.
 * Only the registered Runtime task writes; read with Runtime stopped. */
typedef struct
{
    uint32_t wait_id;
    uint32_t program_epoch;
    uint32_t context_meta;
    uint32_t vm_pc;
    uint32_t begin_us;
    uint32_t end_us;
    uint32_t flags;
    uint16_t phase_us[8];
} HalPublishCostSample;

typedef struct
{
    uint32_t version;
    uint32_t current_epoch;
    uint32_t invalid;
    uint32_t canceled;
    HalPublishCostSample worst;
} HalPublishCostTrace;

extern volatile HalPublishCostTrace sbb_publish_cost_trace;

void hal_publish_trace_bus_begin(void);
void hal_publish_trace_phase(uint8_t phase);
void hal_publish_trace_bus_end(void);
#endif

#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) ||                 \
    (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
uint8_t hal_runtime_trace_owner(void);
#endif
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
/** Version1, independent maximum watched-mutex acquisition overlapping PT0 wait.
 * Own waitID/epoch AND complete deadline/ready/resume witness: may differ from
 * critical_window.worst; never associate different IDs as the same event.
 * flags:1 completed,2 coherent active holder at begin,4 matched release,
 * 8 unknown/ambiguous holder,16 invalid time. All times low32us,<2^31us.
 * holder_meta:low8 context+1(0 unknown),next8 core(255 unknown in native).
 * Acquisition/hold/release intervals are wall time, not exclusive CPU. */
typedef struct
{
    uint32_t wait_id;
    uint32_t program_epoch;
    uint32_t deadline_us;
    uint32_t ready_us;
    uint32_t resume_us;
    uint32_t wait_begin_us;
    uint32_t wait_end_us;
    uint32_t holder_begin_us;
    uint32_t holder_release_us;
    uint32_t holder_pc;
    uint32_t holder_meta;
    uint32_t waiter_pc;
    uint32_t flags;
} HalRowLockWaitSample;

typedef struct
{
    uint32_t version;
    uint32_t current_epoch;
    uint32_t invalid;
    uint32_t canceled;
    HalRowLockWaitSample worst;
} HalRowLockTrace;

extern volatile HalRowLockTrace sbb_row_lock_trace;
ErrorCode hal_row_lock_trace_watch(HalLock *lock);
uint32_t hal_row_lock_trace_context(void);
void hal_row_lock_trace_take_begin(HalLock *lock, uint32_t pc);
void hal_row_lock_trace_take_end(HalLock *lock, uint32_t pc, uint8_t acquired);
void hal_row_lock_trace_unlock(HalLock *lock);
#endif

#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
/** Bench-only PT0 timing. Sums are wall time, not exclusive CPU. A receive
 * interval spanning IRQ is NOT proof of kernel-blocked task state. */
typedef struct
{
    uint32_t version;
    uint32_t applied_request;
    uint32_t enabled;
    uint32_t count;
    uint32_t invalid;
    uint32_t canceled;
    uint32_t matched;
    uint32_t no_irq;
    uint32_t receive_span;
    uint32_t without_receive_span;
    uint32_t total_us;
    uint32_t min_us;
    uint32_t max_us;
    uint32_t stage_us[4];
    uint32_t stage_max_us[4];
    uint32_t receive_us[2];
    uint32_t phase_us[14];
    uint32_t phase_mismatch;
    uint32_t irq_rejected;
    uint32_t mode;
    uint32_t ready_parts_count;
    uint32_t ready_parts_us[4];
    uint32_t poll_parts_count;
    uint32_t poll_parts_us[2];
} HalCausalTiming;

extern volatile HalCausalTiming sbb_causal_timing;
void hal_causal_request(uint8_t on);
void hal_causal_registry_mode(uint8_t exclude);
uint8_t hal_causal_registry_excluded(void);
uint8_t hal_causal_poll(void);
void hal_causal_phase(uint32_t phase);
void hal_causal_wait(uint64_t due);
void hal_causal_ready(void);
void hal_causal_observed(void);
void hal_causal_checkpoint(uint8_t stage);
void hal_causal_entry(void);
void hal_causal_value(uint64_t now);
void hal_causal_receive(uint32_t before, uint32_t after);
void hal_causal_cancel(void);
#endif

#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
/** Diagnostic only: value captured before observation; never replaces clock. */
void hal_latency_light_value(uint32_t value);
void hal_latency_light_span(uint32_t span);
#endif

#if defined(SBB_DIAG_TIMER_PERF) && SBB_DIAG_TIMER_PERF
extern volatile uint32_t sbb_perf_ready_due;
extern volatile uint32_t sbb_perf_ready;
extern volatile uint32_t sbb_perf_switches;
void hal_timer_perf_reset(void);
void hal_timer_perf_stop(void);
void hal_timer_perf_value(uint32_t value, uint32_t cache, uint32_t normal, uint32_t cycles,
                          uint32_t switches);

static inline __attribute__((always_inline)) uint32_t hal_timer_perf_reg(uint32_t address)
{
    uint32_t value;
    __asm__ volatile("rer %0,%1" : "=r"(value) : "r"(address) : "memory");
    return value;
}

static inline __attribute__((always_inline)) uint32_t hal_timer_perf_cycles(void)
{
    uint32_t value;
    __asm__ volatile("rsr.ccount %0" : "=r"(value)::"memory");
    return value;
}

static inline __attribute__((always_inline)) void hal_timer_perf_sample(uint32_t value)
{
    /* ESP32-S3 ERI: ERI_DEBUG_OFFSET+PERFMON_OFFSET+PM0/PM1. HAL only. */
    uint32_t cache = hal_timer_perf_reg(0x101080u);
    uint32_t normal = hal_timer_perf_reg(0x101084u);
    uint32_t cycles = hal_timer_perf_cycles();
    uint32_t switches = sbb_perf_switches;
    hal_timer_perf_value(value, cache, normal, cycles, switches);
}
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
/* Temporary per-loaded-program observer. Reset before Start; value is recorded
 * only AFTER the original time_now timestamp. Never a scheduling decision. */
void hal_timer_mini_reset(void);
extern volatile uint32_t hal_timer_mini_current_phase;

static inline void hal_timer_mini_phase(uint32_t phase)
{
    hal_timer_mini_current_phase = phase;
}

void hal_timer_mini_ready(uint32_t due);
void hal_timer_mini_value(uint32_t value);
#if defined(SBB_DIAG_MINI_PREFIX) && SBB_DIAG_MINI_PREFIX
extern volatile uint32_t sbb_timer_mini_stages[5];

static inline void hal_timer_mini_prefix(unsigned stage)
{
    if (stage >= 5)
    {
        return;
    }
    if (stage == 0)
    {
        for (unsigned i = 1; i < 5; ++i)
        {
            sbb_timer_mini_stages[i] = 0;
        }
    }
    sbb_timer_mini_stages[stage] = (uint32_t)hal_time_us();
}
#endif
#endif

#if defined(SBB_DIAG_FLASH_CACHE_PROBE) && SBB_DIAG_FLASH_CACHE_PROBE
void hal_flash_cache_probe_reset(void);
void hal_flash_cache_probe_freeze(void);
#endif

#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
typedef struct
{
    uint32_t enabled;
    uint32_t lastCounter;
    uint32_t clockBefore;
    uint32_t clockAfter;
    uint32_t clockValue;
    uint32_t waitSequence;
    uint32_t liveSequence[4];
    uint32_t liveCycles[4];
    uint32_t capturedSequence[4];
    uint32_t capturedCycles[4];
    uint32_t capturedWaitSequence;
    uint32_t currentPhase;
    uint32_t capturedPhase;
    uint32_t pollBefore;
    uint32_t pollAfter;
    uint32_t capturedPollBefore;
    uint32_t capturedPollAfter;
} HalNativeTimerState;

extern volatile HalNativeTimerState sbb_native_timer_state;

static inline __attribute__((always_inline)) uint32_t hal_native_timer_cycles(void)
{
    uint32_t cycles;
    __asm__ volatile("rsr.ccount %0" : "=a"(cycles) : : "memory");
    return cycles;
}

void hal_native_timer_mark(uint32_t phase);
void hal_native_timer_reset(void);
void hal_native_timer_snapshot(void);
void hal_native_timer_stop(void);
void hal_native_timer_sample(uint32_t counter, uint32_t value, int32_t extra, uint32_t peerPc);

enum
{
    HAL_NATIVE_TIMER_REPORT_WORDS = 666
};

uint8_t hal_native_timer_report_word(uint32_t index, uint32_t *value);
#define NATIVE_TIMER_MARK(phase) ((void)0)
#else
#define NATIVE_TIMER_MARK(phase) ((void)0)
#endif
