#include <stdatomic.h>
/**
 * @file hal_system_sim.c
 * @brief Simulated HAL "system": watchdog, reset reason, interrupt ring
 *        (64 events, D26), load and free memory. Backlog: HAL-02.
 */
#include <string.h>

#include "decisions.h"
#include "error_codes.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "hal_storage.h"
#include "board.h"
#include "sim_control.h"
#include "sim_private.h"

/* Process-local synthetic startup identities; intentionally survive simRestart. */
static uint64_t bootIdentitySerial;

ErrorCode hal_boot_identity(uint8_t out[16])
{
    if (!out)
    {
        return HAL_INVALID_PARAM;
    }
    memset(out, 0, 16);
    if (bootIdentitySerial == UINT64_MAX)
    {
        return HAL_IO;
    }
    uint64_t serial = ++bootIdentitySerial;

    for (unsigned index = 0; index < 8; index++)
    {
        out[index] = (uint8_t)(serial >> (8u * index));
        out[index + 8] = (uint8_t)~out[index];
    }
    return ERR_OK;
}

#define ROW_COUNT 16
#define IRQ_RING D26_IRQ_RING_SIZE

typedef struct
{
    uint8_t used;
    EdgeKind edge;
    uint16_t network;
} IrqSource;

static IrqSource rowIrq[ROW_COUNT];
static IrqEvent ring[IRQ_RING];
static uint16_t ringHead;
static uint16_t ringCount;
static uint32_t ringLost;
static HalQueue *irq_queue;
static _Atomic ResetReason reset_reason;
static _Atomic ResetReason nextResetReason;
static _Atomic uint64_t bootGuardUntil;
static _Atomic uint32_t watchdogMs;
static _Atomic uint64_t watchdogFedUs;
static _Atomic uint8_t watchdogFired;
static _Atomic uint8_t restartRequested;
static _Atomic uint32_t freeInternal;
static _Atomic uint32_t freePsram;
static _Atomic uint32_t totalInternal;
static _Atomic uint32_t totalPsram;
static _Atomic uint8_t cpu_load;
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
#include "hal_cpu_profile_window.h"
static HalCpuProfileAnchor cpuProfileAnchor;
static uint64_t cpuProfileModelIdle;
#endif

#define SIM_DEFAULT_UNIQUE_ID UINT64_C(0x5350424241434B01)
static _Atomic uint64_t unique_id = SIM_DEFAULT_UNIQUE_ID;

void simSystemReset(int power_on)
{
    memset(rowIrq, 0, sizeof rowIrq);
    ringHead = ringCount = 0;
    ringLost = 0;
    irq_queue = NULL;
    bootGuardUntil = 0;
    watchdogMs = 0;
    watchdogFedUs = 0;
    watchdogFired = restartRequested = 0;
    freeInternal = 200u * 1024u;
    freePsram = 2u * 1024u * 1024u;
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    cpuProfileAnchor = (HalCpuProfileAnchor){0};
    cpuProfileModelIdle = 0;
#endif
    cpu_load = 0;
    totalInternal = 200u * 1024u;
    totalPsram = 2u * 1024u * 1024u;
    if (power_on)
    {
        reset_reason = RESET_POWER_ON;
        unique_id = SIM_DEFAULT_UNIQUE_ID;
    }
    else
    {
        reset_reason = nextResetReason;
    }
    nextResetReason = RESET_COMMAND;
}

void simSystemTick(uint64_t nowUs)
{
    uint64_t until = atomic_load(&bootGuardUntil);
    if (until && nowUs >= until && atomic_compare_exchange_strong(&bootGuardUntil, &until, 0))
    {
        (void)hal_safety_output_inhibit();
        nextResetReason = RESET_WATCHDOG;
        restartRequested = 1;
    }
    uint64_t fed = atomic_load(&watchdogFedUs);
    uint32_t period = atomic_load(&watchdogMs);
    if (period != 0 && !watchdogFired && nowUs >= fed && nowUs - fed > (uint64_t)period * 1000u)
    {
        watchdogFired = 1;
        nextResetReason = RESET_WATCHDOG;
    }
}

uint8_t simWatchdogFired(void)
{
    return watchdogFired;
}

uint8_t simRestartRequested(void)
{
    return restartRequested;
}

void simSetResetReason(ResetReason reason)
{
    reset_reason = reason;
    nextResetReason = reason;
}

void simSetMemoryFree(uint32_t internal_bytes, uint32_t psram_bytes)
{
    freeInternal = internal_bytes;
    freePsram = psram_bytes;
}

void simSetCpuLoad(uint8_t percent)
{
    cpu_load = percent;
}

ErrorCode hal_boot_guard_start(uint32_t timeout_ms)
{
    if (!timeout_ms)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    ErrorCode err = hal_boot_info(&slot, &trial, &failed);
    if (err != ERR_OK || !trial)
    {
        return err;
    }
    err = simSystemStartClock();
    if (err != ERR_OK)
    {
        return err;
    }
    uint64_t empty = 0;
    (void)atomic_compare_exchange_strong(&bootGuardUntil, &empty, (uint64_t)timeout_ms * 1000u);
    return ERR_OK;
}

ErrorCode hal_boot_guard_finish(void)
{
    atomic_store(&bootGuardUntil, 0);
    return ERR_OK;
}

ErrorCode hal_watchdog_start(uint32_t timeout_ms)
{
    if (timeout_ms == 0)
    {
        return HAL_INVALID_PARAM;
    }
    watchdogFedUs = hal_time_us();
    watchdogMs = timeout_ms;
    return ERR_OK;
}

ErrorCode hal_watchdog_feed(void)
{
    watchdogFedUs = hal_time_us();
    return ERR_OK;
}

ErrorCode hal_reset_reason(ResetReason *reason)
{
    if (reason == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    *reason = reset_reason;
    return ERR_OK;
}

ErrorCode hal_restart(void)
{
    nextResetReason = RESET_COMMAND;
    restartRequested = 1;
    return ERR_OK;
}

/* Backlog: HAL-02 (sim). Only rows can raise interrupts in the simulation. */
ErrorCode hal_interrupt_register(PinRef pin, EdgeKind edge, uint16_t network)
{
    if (pin.is_signal || pin.id >= ROW_COUNT || (unsigned)edge > EDGE_BOTH)
    {
        return HAL_UNKNOWN_ID;
    }
    rowIrq[pin.id] = (IrqSource){1, edge, network};
    return ERR_OK;
}

ErrorCode hal_irq_set_notify(HalQueue *queue)
{
    irq_queue = queue;
    return ERR_OK;
}

ErrorCode hal_irq_take(IrqEvent *event)
{
    if (event == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    if (ringCount == 0)
    {
        return HAL_EMPTY;
    }
    *event = ring[ringHead];
    ringHead = (uint16_t)((ringHead + 1) % IRQ_RING);
    ringCount--;
    return ERR_OK;
}

ErrorCode hal_irq_lost(uint32_t *lost)
{
    if (lost == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    *lost = ringLost;
    return ERR_OK;
}

/* Backlog: HAL-02. The "immediate part" of the simulated interrupt. */
void simTriggerEdge(RowId row, uint8_t level)
{
    if (row >= ROW_COUNT)
    {
        return;
    }
    uint8_t old = simPinLevel(row);
    simPinSetInput(row, level);
    if (level)
    {
        level = 1;
    }
    else
    {
        level = 0;
    }
    const IrqSource *src = &rowIrq[row];
    if (!src->used || old == level)
    {
        return;
    }
    if ((src->edge == EDGE_RISING && !level) || (src->edge == EDGE_FALLING && level))
    {
        return;
    }
    if (ringCount >= IRQ_RING)
    {
        ringLost++;
        return;
    }
    ring[(ringHead + ringCount) % IRQ_RING] = (IrqEvent){src->network, 0, level, hal_time_us()};
    ringCount++;
    if (irq_queue != NULL)
    {
        HalCompletion wake = {HAL_OPERATION_WAKE, ERR_OK, 0};
        (void)hal_queue_send(irq_queue, &wake);
    }
}

ErrorCode hal_cpu_load(uint8_t *percent)
{
    if (percent == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    *percent = cpu_load;
    return ERR_OK;
}

ErrorCode hal_memory_free(uint32_t *internal_bytes, uint32_t *psram_bytes)
{
    if (internal_bytes == NULL || psram_bytes == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    *internal_bytes = freeInternal;
    *psram_bytes = freePsram;
    uint32_t available = simBigMemoryAvailable();
    if (*psram_bytes > available)
    {
        *psram_bytes = available;
    }
    return ERR_OK;
}

/* TOP-02: tests can reboot the same board or model another physical board. */
ErrorCode simSetUniqueId(uint64_t id)
{
    if (!id)
    {
        return HAL_INVALID_PARAM;
    }
    atomic_store(&unique_id, id);
    return ERR_OK;
}

/* COM-02: stable simulated board identity. */
ErrorCode hal_unique_id(uint64_t *id)
{
    if (!id)
    {
        return HAL_INVALID_PARAM;
    }
    *id = atomic_load(&unique_id);
    return ERR_OK;
}

/* Backlog: SAF-01. Only the platform reads the BSP. */
ErrorCode hal_board_limits(uint16_t *fixed, uint16_t *matrix)
{
    if (!fixed || !matrix)
    {
        return HAL_INVALID_PARAM;
    }
    *fixed = board_limits.fixed_limit_ma;
    *matrix = board_limits.matrix_switch_ma;
    return ERR_OK;
}

ErrorCode hal_memory_total(uint32_t *internal_bytes, uint32_t *psram_bytes)
{
    if (!internal_bytes || !psram_bytes)
    {
        return HAL_INVALID_PARAM;
    }
    *internal_bytes = totalInternal;
    *psram_bytes = totalPsram;
    return ERR_OK;
}

void simSetMemoryTotal(uint32_t internal_bytes, uint32_t psram_bytes)
{
    totalInternal = internal_bytes;
    totalPsram = psram_bytes;
}

ErrorCode hal_cpu_profile_read(HalCpuProfileSnapshot *snapshot)
{
    if (!snapshot)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    uint64_t now = hal_time_us();
    unsigned load = atomic_load(&cpu_load);
    if (load > 100)
    {
        cpuProfileAnchor = (HalCpuProfileAnchor){0};
        cpuProfileModelIdle = 0;
        return HAL_IO;
    }
    /* SIM holds the observed percentage across this interval, equally on both
     * logical cores. It does not claim physical per-core CPU measurements. */
    if (cpuProfileAnchor.sampled && now >= cpuProfileAnchor.time_us)
    {
        uint64_t span = now - cpuProfileAnchor.time_us;
        if (span <= UINT32_MAX)
        {
            cpuProfileModelIdle += (span / 100) * (100 - load) + (span % 100) * (100 - load) / 100;
        }
    }
    return hal_cpu_profile_window(&cpuProfileAnchor,
                                  now,
                                  (uint32_t)cpuProfileModelIdle,
                                  (uint32_t)cpuProfileModelIdle,
                                  32,
                                  snapshot);
#else
    return HAL_NOT_SUPPORTED;
#endif
}

/* Physical task counters are not modeled by the host CPU. */
ErrorCode hal_cpu_tasks_profile_read(HalCpuTasksSnapshot *snapshot)
{
    if (snapshot)
    {
        return HAL_NOT_SUPPORTED;
    }
    else
    {
        return HAL_INVALID_PARAM;
    }
}
