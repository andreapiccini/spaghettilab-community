/* DEC-DEADLINE-TIMER-PRIORITY-R1: one-shot on user core, no user code in ISR. */
#include "hal_platform_services.h"
#include "error_codes.h"
#include "esp_attr.h"
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#define SBB_DEADLINE_TRACE_TASK() ((uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle())
#endif
#define SBB_SYSCALL_TRACE_IRAM IRAM_ATTR
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
#define SBB_LIGHT_TRACE_ATTR IRAM_ATTR
#endif
#include "../deadline_trace.inc"
#define SBB_CAUSAL_IRAM IRAM_ATTR
#include "../causal_timing_trace.inc"
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
#include <stdatomic.h>
#include "driver/gptimer.h"
#if defined(SBB_DIAG_MINI_TASK) && SBB_DIAG_MINI_TASK
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#endif
#include "esp_ipc.h"
#include "esp_heap_caps.h"
#include "esp_cpu.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "esp_attr.h"
#if defined(SBB_EXPERIMENT_DEADLINE_LEAD192_DIAGNOSTIC) &&                                         \
    SBB_EXPERIMENT_DEADLINE_LEAD192_DIAGNOSTIC
#define DEADLINE_WAKE_LEAD_US 192u
#elif defined(SBB_EXPERIMENT_DEADLINE_LEAD_64US) && SBB_EXPERIMENT_DEADLINE_LEAD_64US
#define DEADLINE_WAKE_LEAD_US 64u
#elif defined(SBB_EXPERIMENT_DEADLINE_LEAD_48US) && SBB_EXPERIMENT_DEADLINE_LEAD_48US
#define DEADLINE_WAKE_LEAD_US 48u
#elif defined(SBB_EXPERIMENT_DEADLINE_LEAD_32US) && SBB_EXPERIMENT_DEADLINE_LEAD_32US
#define DEADLINE_WAKE_LEAD_US 32u
#elif defined(SBB_EXPERIMENT_DEADLINE_LEAD_16US) && SBB_EXPERIMENT_DEADLINE_LEAD_16US
#define DEADLINE_WAKE_LEAD_US 16u
#else
#define DEADLINE_WAKE_LEAD_US 0u
#endif
#if defined(SBB_EXPERIMENT_TIMER_NOTIFY_ONLY_WAITING) && SBB_EXPERIMENT_TIMER_NOTIFY_ONLY_WAITING
#include "deadline_notify_esp32s3.h"
#define SBB_TIMER_DEADLINE_SIGNAL() platform_runtime_timer_signal()
#else
#define SBB_TIMER_DEADLINE_SIGNAL() hal_runtime_deadline_signal()
#endif
static gptimer_handle_t deadline_timer;
static HalQueue *deadline_queue;
static atomic_uint pending;
static atomic_uint active;
static uint64_t target;
#if defined(SBB_DIAG_DEADLINE_ACK_HISTOGRAM) && SBB_DIAG_DEADLINE_ACK_HISTOGRAM
/* Runtime-only counters, inspected after Stop; no logging on the timed path. */
volatile struct
{
    uint64_t lastTarget;
    uint32_t bins[8];
    uint32_t maximumLateUs;
} sbb_deadline_ack_histogram;
#endif

/* Read-only bench evidence; no API or allocation in the steady-state. */
volatile uint32_t sbb_deadline_heap_bytes;
volatile int sbb_deadline_irq_core = -1;
static esp_err_t initialized;
#if defined(SBB_DIAG_CORE1_TICK_PHASE) && SBB_DIAG_CORE1_TICK_PHASE
#include "esp_freertos_hooks.h"

volatile struct
{
    uint32_t bins[10];
    uint32_t firstUs;
    uint32_t lastUs;
    uint32_t minimumPhaseUs;
    uint32_t maximumPhaseUs;
} sbb_core1_tick_phase = {.minimumPhaseUs = UINT32_MAX};

/* Core1 ISR-only writer; read after the functional test has stopped. */
static void deadlineTickPhase(void)
{
    uint32_t now = (uint32_t)esp_timer_get_time();
    uint32_t phaseUs = now % 1000u;
    sbb_core1_tick_phase.bins[phaseUs / 100u]++;
    if (!sbb_core1_tick_phase.firstUs)
    {
        sbb_core1_tick_phase.firstUs = now;
    }
    sbb_core1_tick_phase.lastUs = now;
    if (phaseUs < sbb_core1_tick_phase.minimumPhaseUs)
    {
        sbb_core1_tick_phase.minimumPhaseUs = phaseUs;
    }
    if (phaseUs > sbb_core1_tick_phase.maximumPhaseUs)
    {
        sbb_core1_tick_phase.maximumPhaseUs = phaseUs;
    }
}
#endif

#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
#define SBB_DEADLINE_CALLBACK_ATTR __attribute__((optimize("Os"))) /* Complete budget. */
#elif defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
#include "timer_mini_trace.inc"
#define SBB_DEADLINE_CALLBACK_ATTR /* Explicit linker placement, counted with mini helpers. */
#else
#if defined(SBB_DIAG_TIMER_PERF) && SBB_DIAG_TIMER_PERF
#define SBB_DEADLINE_CALLBACK_ATTR
#else
#define SBB_DEADLINE_CALLBACK_ATTR IRAM_ATTR
#endif
#endif
#if defined(SBB_DIAG_TIMER_PERF) && SBB_DIAG_TIMER_PERF
#include "timer_perf_trace.inc"
#endif
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
/* PM counters filtered to level0 remain frozen for this entire ISR. */
static inline __attribute__((always_inline)) void hal_native_irq_snapshot(uint32_t due)
{
    uint32_t address = 0x101080u;
    uint32_t cache;
    uint32_t normal;
    uint32_t cycles;
    /* Equivalent aligned relaxed stores followed by one release publication. */
    __asm__ volatile("rer %0,%3\n"
                     "_addi.n %3,%3,4\n"
                     "rer %1,%3\n"
                     "rsr.ccount %2\n"
                     "_s32i.n %0,%4,0\n"
                     "_s32i.n %1,%4,4\n"
                     "_s32i.n %5,%4,8\n"
                     "memw\n"
                     "_s32i.n %2,%4,12"
                     : "=&r"(cache), "=&r"(normal), "=&r"(cycles), "+r"(address)
                     : "r"(&sbb_native_irq), "r"(due)
                     : "memory");
}
#endif
static bool SBB_DEADLINE_CALLBACK_ATTR alarm_callback(gptimer_handle_t timer,
                                                      const gptimer_alarm_event_data_t *event,
                                                      void *arg)
{
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    hal_native_irq_snapshot((uint32_t)target);
#endif
#if defined(SBB_DIAG_TIMER_PERF) && SBB_DIAG_TIMER_PERF
    perf_irq.cache = hal_timer_perf_reg(ERI_PERFMON_PM0);
    perf_irq.normal = hal_timer_perf_reg(ERI_PERFMON_PM1);
    perf_irq.cycles = hal_timer_perf_cycles();
    perf_irq.when = (uint32_t)esp_timer_get_time();
    perf_irq.due = (uint32_t)target;
    perf_irq.switches = sbb_perf_switches;
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    sbb_timer_mini.irqTime = (uint32_t)esp_timer_get_time();
    sbb_timer_mini.irqDue = (uint32_t)target;
#if defined(SBB_DIAG_MINI_TASK) && SBB_DIAG_MINI_TASK
    sbb_timer_mini.irq_phase = (uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle();
#elif !defined(SBB_DIAG_MINI_IRQ_EXIT) || !SBB_DIAG_MINI_IRQ_EXIT
    sbb_timer_mini.irq_phase = hal_timer_mini_current_phase;
#endif
#endif
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    uint32_t lightEntryUs = (uint32_t)esp_timer_get_time();
    atomic_store_explicit(&lightMarksActive, 1, memory_order_release);
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    atomic_store_explicit(&traceIrqTask, SBB_DEADLINE_TRACE_TASK(), memory_order_release);
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    atomic_store_explicit(&lightIrqSpan,
                          atomic_load_explicit(&lightSpan, memory_order_acquire),
                          memory_order_release);
    atomic_store_explicit(&lightIrqDue,
                          atomic_load_explicit(&lightAlarmDue, memory_order_acquire),
                          memory_order_release);
#endif
#if defined(SBB_DIAG_R2_LATENCY_CENSUS) && SBB_DIAG_R2_LATENCY_CENSUS
    atomic_store_explicit(&censusIrqDeadline,
                          atomic_load_explicit(&censusAlarmDeadline, memory_order_acquire),
                          memory_order_release);
#endif
#endif
    (void)timer;
    (void)event;
    (void)arg;
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    causalIrq(event->alarm_value, (uint32_t)esp_timer_get_time());
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    atomic_store_explicit(&traceIrqPhase,
                          atomic_load_explicit(&tracePhase, memory_order_acquire),
                          memory_order_release);
#if defined(SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE) && SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE
    uint32_t syscallBefore = atomic_load(&syscallPublication.sequence);
    uint32_t when = (uint32_t)esp_timer_get_time();
    atomic_store_explicit(&traceIrq, when, memory_order_release);
    syscallTraceIrq(when, syscallBefore);
#else
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    atomic_store_explicit(&traceIrq, lightEntryUs, memory_order_release);
#else
    atomic_store_explicit(&traceIrq, (uint32_t)esp_timer_get_time(), memory_order_release);
#endif
#endif
#endif
    atomic_store_explicit(&active, 0, memory_order_release);
    atomic_store_explicit(&pending, 1, memory_order_release);
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
#if defined(SBB_DIAG_R2_LATENCY_CENSUS) && SBB_DIAG_R2_LATENCY_CENSUS
    uint32_t notifyBegin = (uint32_t)esp_timer_get_time();
    uint8_t notifyWoken = SBB_TIMER_DEADLINE_SIGNAL();
    atomic_store_explicit(
        &censusNotifyUs, (uint32_t)esp_timer_get_time() - notifyBegin, memory_order_release);
    return notifyWoken != 0;
#else
#if defined(SBB_DIAG_TIMER_PERF) && SBB_DIAG_TIMER_PERF
    bool woken = SBB_TIMER_DEADLINE_SIGNAL() != 0;
    uint32_t delta = hal_timer_perf_reg(ERI_PERFMON_PM1) - perf_irq.normal;
    if (delta > sbb_perf_irq_normal_max)
    {
        sbb_perf_irq_normal_max = delta;
    }
    sbb_perf_irq_last_cycles = hal_timer_perf_cycles() - perf_irq.cycles;
    return woken;
#elif defined(SBB_DIAG_MINI_TASK) && SBB_DIAG_MINI_TASK
    bool woken = SBB_TIMER_DEADLINE_SIGNAL() != 0;
    if (woken)
    {
        sbb_timer_mini.irq_phase |= 0x80000000u;
    }
    return woken;
#elif defined(SBB_DIAG_MINI_IRQ_EXIT) && SBB_DIAG_MINI_IRQ_EXIT
    bool woken = SBB_TIMER_DEADLINE_SIGNAL() != 0;
    sbb_timer_mini.irq_phase = (uint32_t)esp_timer_get_time();
    return woken; /* Same single signal/yield, timestamp only. */
#else
    return SBB_TIMER_DEADLINE_SIGNAL() != 0; /* Driver yields once; pending persists. */
#endif
#endif
#else
    BaseType_t woken = pdFALSE;
    const HalCompletion wake = {HAL_OPERATION_WAKE, ERR_OK, 0};
    (void)xQueueSendFromISR((QueueHandle_t)deadline_queue, &wake, &woken);
    return woken == pdTRUE; /* SDK performs the yield once. Full queue stays ready. */
#endif
}

static void initializeCore1(void *arg)
{
    (void)arg;
    gptimer_config_t config = {.clk_src = GPTIMER_CLK_SRC_DEFAULT,
                               .direction = GPTIMER_COUNT_UP,
                               .resolution_hz = 1000000,
                               .intr_priority = 1};
    initialized = gptimer_new_timer(&config, &deadline_timer);
    if (initialized != ESP_OK)
    {
        return;
    }
    const gptimer_event_callbacks_t callbacks = {.on_alarm = alarm_callback};
    initialized = gptimer_register_event_callbacks(deadline_timer, &callbacks, NULL);
    if (initialized == ESP_OK)
    {
        initialized = gptimer_enable(deadline_timer);
    }
    if (initialized == ESP_OK)
    {
        initialized = gptimer_start(deadline_timer);
    }
#if defined(SBB_DIAG_CORE1_TICK_PHASE) && SBB_DIAG_CORE1_TICK_PHASE
    if (initialized == ESP_OK)
    {
        initialized = esp_register_freertos_tick_hook_for_cpu(deadlineTickPhase, 1);
    }
#endif
    if (initialized == ESP_OK)
    {
        sbb_deadline_irq_core = esp_cpu_get_core_id();
    }
}

ErrorCode hal_deadline_init(HalQueue *queue)
{
    if (!queue)
    {
        return HAL_INVALID_PARAM;
    }
    if (deadline_timer)
    {
        if (deadline_queue == queue && initialized == ESP_OK)
        {
            return ERR_OK;
        }
        else
        {
            return HAL_BUSY;
        }
    }
    deadline_queue = queue;
    size_t before = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    esp_err_t result = esp_ipc_call_blocking(1, initializeCore1, NULL);
    size_t after = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (before > after)
    {
        sbb_deadline_heap_bytes = (uint32_t)(before - after);
    }
    else
    {
        sbb_deadline_heap_bytes = 0;
    }
    if (result != ESP_OK || initialized != ESP_OK || sbb_deadline_irq_core != 1)
    {
        return HAL_IO;
    }
    if (sbb_deadline_heap_bytes > 4096)
    {
        return SYS_OUT_OF_MEMORY;
    }
    return ERR_OK;
}

void hal_deadline_cancel(void)
{
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    traceShort = 0;
#endif
    /* Runtime-only target: a retired alarm needs no repeated SDK/lock work. */
    if (!target && !atomic_load_explicit(&active, memory_order_acquire) &&
        !atomic_load_explicit(&pending, memory_order_acquire))
    {
        return;
    }
    if (deadline_timer && initialized == ESP_OK)
    {
        (void)gptimer_set_alarm_action(deadline_timer, NULL);
    }
    atomic_store_explicit(&active, 0, memory_order_release);
    atomic_store_explicit(&pending, 0, memory_order_release);
    target = 0;
}

ErrorCode hal_deadline_arm(uint64_t absolute_us)
{
    if (!deadline_timer || initialized != ESP_OK)
    {
        return HAL_INVALID_PARAM;
    }
    if (target == absolute_us && (atomic_load(&active) || atomic_load(&pending)))
    {
        return ERR_OK;
    }
    hal_deadline_cancel();
    target = absolute_us;
    uint64_t wakeAt = absolute_us;
#if DEADLINE_WAKE_LEAD_US
    if (wakeAt > DEADLINE_WAKE_LEAD_US)
    {
        wakeAt -= DEADLINE_WAKE_LEAD_US;
    }
#endif
#if defined(SBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET) && SBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET
    /* A time read AFTER the counter capture subtracts the read latency from
     * the physical deadline. Use its preceding bound and one 1MHz tick. */
    uint64_t now = hal_time_us();
    if ((int64_t)(wakeAt - now) <= 0)
    {
        atomic_store(&pending, 1);
        return ERR_OK;
    }
    uint64_t count = 0;
    if (gptimer_get_raw_count(deadline_timer, &count) != ESP_OK)
    {
        return HAL_IO;
    }
    uint64_t afterCount = hal_time_us();
    if ((int64_t)(wakeAt - afterCount) <= 0)
    {
        atomic_store(&pending, 1);
        return ERR_OK;
    }
#if defined(SBB_EXPERIMENT_DEADLINE_POST_CAPTURE_TIME) && SBB_EXPERIMENT_DEADLINE_POST_CAPTURE_TIME
    /* Pair the count with its following clock bound. User wake is still
     * guarded against the ORIGINAL absolute deadline, even for an early IRQ. */
    now = afterCount;
#endif
#else
    uint64_t count = 0;
    if (gptimer_get_raw_count(deadline_timer, &count) != ESP_OK)
    {
        return HAL_IO;
    }
    uint64_t now = hal_time_us();
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    deadlineTraceArm(absolute_us, now);
#endif
    if ((int64_t)(wakeAt - now) <= 0)
    {
        atomic_store(&pending, 1);
        return ERR_OK;
    }
    /* Independent counters: an early interrupt is rechecked by Runtime. */
    gptimer_alarm_config_t alarm = {
        .alarm_count = count + (wakeAt - now)
#if defined(SBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET) && SBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET
                       + 1u /* One tick, not an allowance on the software deadline. */
#endif
    };
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    causalArm(absolute_us, alarm.alarm_count);
#endif
    atomic_store_explicit(&active, 1, memory_order_release);
    if (gptimer_set_alarm_action(deadline_timer, &alarm) != ESP_OK)
    {
        hal_deadline_cancel();
        return HAL_IO;
    }
#if defined(SBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET) && SBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET
    /* Also cover an alarm passed during SDK programming, independently of
     * whether hardware had time to observe/raise it. Runtime sees pending. */
    if ((int64_t)(wakeAt - hal_time_us()) <= 0)
    {
        atomic_store_explicit(&pending, 1, memory_order_release);
    }
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    deadlineTraceArmed(absolute_us);
#endif
    return ERR_OK;
}

void hal_deadline_ack(void)
{
#if DEADLINE_WAKE_LEAD_US
    /* Runtime owns target. IRQs stay enabled; never resume a future wait.
     * Only the admitted R2 executor uses this experimental early wake. */
    if (atomic_load_explicit(&pending, memory_order_acquire))
    {
        uint64_t now = hal_time_us();
        int64_t remaining = (int64_t)(target - now);
#if defined(SBB_DIAG_DEADLINE_ACK_HISTOGRAM) && SBB_DIAG_DEADLINE_ACK_HISTOGRAM
        if (sbb_deadline_ack_histogram.lastTarget != target)
        {
            sbb_deadline_ack_histogram.lastTarget = target;
            unsigned bin;
            if (remaining > 40)
            {
                bin = 0;
            }
            else if (remaining > 20)
            {
                bin = 1;
            }
            else if (remaining > 5)
            {
                bin = 2;
            }
            else if (remaining > 0)
            {
                bin = 3;
            }
            else
            {
                uint64_t lateUs = (uint64_t)(-remaining);
                if (lateUs <= 10)
                {
                    bin = 4;
                }
                else if (lateUs <= 30)
                {
                    bin = 5;
                }
                else if (lateUs <= 60)
                {
                    bin = 6;
                }
                else
                {
                    bin = 7;
                }
                if (lateUs > sbb_deadline_ack_histogram.maximumLateUs)
                {
                    sbb_deadline_ack_histogram.maximumLateUs = (uint32_t)lateUs;
                }
            }
            sbb_deadline_ack_histogram.bins[bin]++;
        }
#endif
#if defined(SBB_EXPERIMENT_EARLY_WAKE_HANDOFF) && SBB_EXPERIMENT_EARLY_WAKE_HANDOFF
        /* Preserve the early target for Runtime's bounded recheck. */
        if (remaining > DEADLINE_WAKE_LEAD_US)
        {
            return;
        }
#endif
        if (remaining > 0 && remaining <= DEADLINE_WAKE_LEAD_US)
        {
            while ((int64_t)(target - hal_time_us()) > 0)
            { /* Bounded settle. */
            }
        }
    }
#endif
    atomic_store_explicit(&pending, 0, memory_order_release);
}

uint8_t hal_deadline_pending(void)
{
    return atomic_load_explicit(&pending, memory_order_acquire) != 0;
}

uint8_t hal_deadline_active(void)
{
    return atomic_load_explicit(&active, memory_order_acquire) || hal_deadline_pending();
}
#else
ErrorCode hal_deadline_init(HalQueue *queue)
{
    (void)queue;
    return HAL_NOT_SUPPORTED;
}

ErrorCode hal_deadline_arm(uint64_t at)
{
    (void)at;
    return HAL_NOT_SUPPORTED;
}

void hal_deadline_cancel(void)
{
}

void hal_deadline_ack(void)
{
}

uint8_t hal_deadline_pending(void)
{
    return 0;
}

uint8_t hal_deadline_active(void)
{
    return 0;
}
#endif
