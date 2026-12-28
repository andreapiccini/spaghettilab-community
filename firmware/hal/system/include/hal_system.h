/**
 * @file hal_system.h
 * @brief HAL family "system": watchdog, reset, interrupts, load, memory.
 *
 * Backlog: HAL-01 (interface), HAL-02 (sim), HAL-03 / HAL-12 (micro).
 */
#pragma once

#include "error_code.h"
#include "hal_types.h"

typedef enum
{
    RESET_POWER_ON,
    RESET_WATCHDOG,
    RESET_CRASH,
    RESET_COMMAND,
    RESET_BROWNOUT
} ResetReason;

typedef enum
{
    EDGE_RISING,
    EDGE_FALLING,
    EDGE_BOTH
} EdgeKind;

/** Event written by the immediate part of an interrupt into the ring. */
typedef struct
{
    uint16_t network;
    uint16_t reserved;
    uint32_t value;
    uint64_t timestamp_us;
} IrqEvent;

/** Startup-only opaque 16-byte boot identifier; not a key or authentication entropy.
 * Does not enable RF/ADC or write persistent state. Caller caches it for this boot.
 * Error/zero output is UNKNOWN; never substitute uptime or the program slot.
 */
ErrorCode hal_boot_identity(uint8_t out[16]);

ErrorCode hal_watchdog_start(uint32_t timeout_ms);
ErrorCode hal_watchdog_feed(void);
/** FW-02: independent trial-boot deadline measured from reset, not from this
 * call. Idempotent start must not extend it. Non-trial boots are a no-op.
 * Entry arms before firmware initialization; successful confirmation finishes. */
ErrorCode hal_boot_guard_start(uint32_t timeout_ms);
ErrorCode hal_boot_guard_finish(void);
ErrorCode hal_reset_reason(ResetReason *reason);
ErrorCode hal_restart(void);
ErrorCode hal_interrupt_register(PinRef pin, EdgeKind edge, uint16_t network);
/** A HalCompletion (operation_id 0) is sent here when the ring gets data. */
ErrorCode hal_irq_set_notify(HalQueue *queue);
/** Empty ring -> HAL_EMPTY. */
ErrorCode hal_irq_take(IrqEvent *event);
ErrorCode hal_irq_lost(uint32_t *lost);
ErrorCode hal_cpu_load(uint8_t *percent);

/** Diagnostic-only observer, independent of hal_cpu_load's sampling state.
 * Single caller (Health/System). First sample -> HAL_BUSY; incoherent window
 * -> HAL_IO; errors leave *snapshot untouched and re-anchor the next window.
 * OFF builds return HAL_NOT_SUPPORTED. Values are microseconds, not percent.
 */
typedef struct
{
    uint64_t elapsed_us;
    uint64_t idle_us[2];
} HalCpuProfileSnapshot;

ErrorCode hal_cpu_profile_read(HalCpuProfileSnapshot *snapshot);

/* DEC-CPU-TASK-ATTRIBUTION-20261219: fixed diagnostic IDs, not SDK handles. */
typedef enum
{
    HAL_CPU_TASK_SAFETY,
    HAL_CPU_TASK_RUNTIME,
    HAL_CPU_TASK_COMM,
    HAL_CPU_TASK_CAN_APP,
    HAL_CPU_TASK_SYSTEM,
    HAL_CPU_TASK_USB,
    HAL_CPU_TASK_CAN_HAL,
    HAL_CPU_TASK_I2C_INTERNAL,
    HAL_CPU_TASK_LED,
    HAL_CPU_TASK_ESP_TIMER,
    HAL_CPU_TASK_TIMER_SERVICE,
    HAL_CPU_TASK_FW,
    HAL_CPU_TASK_COUNT
} HalCpuTaskId;

typedef enum
{
    HAL_CPU_TASK_ABSENT,
    HAL_CPU_TASK_PRIMING,
    HAL_CPU_TASK_VALID
} HalCpuTaskState;

typedef struct
{
    uint32_t cpu_us;
    uint8_t state;
    int8_t core; /* -1 = unknown/unpinned; 0/1 = SDK affinity. */
    uint16_t reserved;
} HalCpuTaskSample;

typedef struct
{
    uint64_t elapsed_us;
    HalCpuTaskSample tasks[HAL_CPU_TASK_COUNT];
} HalCpuTasksSnapshot;

/** Health/System only. Read-only SDK counters; no stack scan or allocation.
 * First call returns HAL_BUSY and anchors the counters. Errors leave output
 * untouched and re-anchor. OFF/unsupported backends return HAL_NOT_SUPPORTED.
 * ABSENT/PRIMING are unavailable data, never measured zero-percent CPU.
 * ISR execution may be charged by the kernel to the interrupted task.
 */
ErrorCode hal_cpu_tasks_profile_read(HalCpuTasksSnapshot *snapshot);

ErrorCode hal_memory_free(uint32_t *internal_bytes, uint32_t *psram_bytes);

/** COM-02: factory identity, stable across reboot. */
ErrorCode hal_unique_id(uint64_t *id);

/** SAF-01: board limits without exposing BSP tables above HAL. */
ErrorCode hal_board_limits(uint16_t *fixed_limit_ma, uint16_t *matrix_switch_ma);

/** SAF-02: immediate, latched VPORT inhibit and queue notice 0xFFFE. */
#define HAL_OPERATION_SAFETY_ALERT ((uint16_t)0xfffe)
ErrorCode hal_safety_alert_arm(HalQueue *queue);
ErrorCode hal_safety_alert_state(uint8_t *active, uint8_t *latched);
ErrorCode hal_safety_output_inhibit(void);
/** Clears the inhibit only with the alert input inactive; never enables EN. */
ErrorCode hal_safety_alert_clear(void);

ErrorCode hal_safety_output_state(uint8_t *inhibited);

/** Allocatable heap capacities, sampled once at startup for resource ratios. */
ErrorCode hal_memory_total(uint32_t *internal_bytes, uint32_t *psram_bytes);
