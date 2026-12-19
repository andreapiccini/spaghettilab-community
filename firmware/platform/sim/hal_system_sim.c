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

#define ROW_COUNT 16
#define IRQ_RING D26_IRQ_RING_SIZE

typedef struct {
    uint8_t used;
    EdgeKind edge;
    uint16_t network;
} IrqSource;

static IrqSource row_irq[ROW_COUNT];
static IrqEvent ring[IRQ_RING];
static uint16_t ring_head, ring_count;
static uint32_t ring_lost;
static HalQueue *irq_queue;
static _Atomic ResetReason reset_reason,next_reset_reason;
static _Atomic uint64_t boot_guard_until;
static _Atomic uint32_t watchdog_ms;
static _Atomic uint64_t watchdog_fed_us;
static _Atomic uint8_t watchdog_fired, restart_requested;
static _Atomic uint32_t free_internal, free_psram,total_internal,total_psram;
static _Atomic uint8_t cpu_load;
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
#include "hal_cpu_profile_window.h"
static HalCpuProfileAnchor cpu_profile_anchor;
static uint64_t cpu_profile_model_idle;
#endif

#define SIM_DEFAULT_UNIQUE_ID UINT64_C(0x5350424241434B01)
static _Atomic uint64_t unique_id = SIM_DEFAULT_UNIQUE_ID;

void sim_system_reset(int power_on)
{
    memset(row_irq, 0, sizeof row_irq);
    ring_head = ring_count = 0;
    ring_lost = 0;
    irq_queue = NULL;
    boot_guard_until=0;
    watchdog_ms = 0;
    watchdog_fed_us = 0;
    watchdog_fired = restart_requested = 0;
    free_internal = 200u * 1024u;
    free_psram = 2u * 1024u * 1024u;
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    cpu_profile_anchor=(HalCpuProfileAnchor){0};cpu_profile_model_idle=0;
#endif
    cpu_load = 0;total_internal=200u*1024u;total_psram=2u*1024u*1024u;
    if (power_on) {
        reset_reason = RESET_POWER_ON;
        unique_id = SIM_DEFAULT_UNIQUE_ID;
    } else reset_reason=next_reset_reason;
    next_reset_reason=RESET_COMMAND;
}

void sim_system_tick(uint64_t now_us)
{
    uint64_t until=atomic_load(&boot_guard_until);
    if(until&&now_us>=until&&atomic_compare_exchange_strong(&boot_guard_until,&until,0)) {
        (void)hal_safety_output_inhibit();
        next_reset_reason=RESET_WATCHDOG;restart_requested=1;
    }
    uint64_t fed=atomic_load(&watchdog_fed_us);uint32_t period=atomic_load(&watchdog_ms);
    if (period != 0 && !watchdog_fired && now_us>=fed &&
        now_us - fed > (uint64_t)period * 1000u) {
        watchdog_fired = 1;next_reset_reason=RESET_WATCHDOG;
    }
}

uint8_t sim_watchdog_fired(void)
{
    return watchdog_fired;
}

uint8_t sim_restart_requested(void)
{
    return restart_requested;
}

void sim_set_reset_reason(ResetReason reason)
{
    reset_reason = reason;next_reset_reason=reason;
}

void sim_set_memory_free(uint32_t internal_bytes, uint32_t psram_bytes)
{
    free_internal = internal_bytes;
    free_psram = psram_bytes;
}

void sim_set_cpu_load(uint8_t percent)
{
    cpu_load = percent;
}

ErrorCode hal_boot_guard_start(uint32_t timeout_ms)
{
    if(!timeout_ms)return HAL_INVALID_PARAM;
    uint8_t slot,trial,failed;ErrorCode err=hal_boot_info(&slot,&trial,&failed);
    if(err!=ERR_OK||!trial)return err;
    err=sim_system_start_clock();if(err!=ERR_OK)return err;
    uint64_t empty=0;
    (void)atomic_compare_exchange_strong(&boot_guard_until,&empty,(uint64_t)timeout_ms*1000u);
    return ERR_OK;
}
ErrorCode hal_boot_guard_finish(void)
{
    atomic_store(&boot_guard_until,0);return ERR_OK;
}
ErrorCode hal_watchdog_start(uint32_t timeout_ms)
{
    if (timeout_ms == 0) {
        return HAL_INVALID_PARAM;
    }
    watchdog_fed_us = hal_time_us();
    watchdog_ms = timeout_ms;
    return ERR_OK;
}

ErrorCode hal_watchdog_feed(void)
{
    watchdog_fed_us = hal_time_us();
    return ERR_OK;
}

ErrorCode hal_reset_reason(ResetReason *reason)
{
    if (reason == NULL) {
        return HAL_INVALID_PARAM;
    }
    *reason = reset_reason;
    return ERR_OK;
}

ErrorCode hal_restart(void)
{
    next_reset_reason=RESET_COMMAND;restart_requested = 1;
    return ERR_OK;
}

/* Backlog: HAL-02 (sim). Only rows can raise interrupts in the simulation. */
ErrorCode hal_interrupt_register(PinRef pin, EdgeKind edge, uint16_t network)
{
    if (pin.is_signal || pin.id >= ROW_COUNT || (unsigned)edge > EDGE_BOTH) {
        return HAL_UNKNOWN_ID;
    }
    row_irq[pin.id] = (IrqSource){1, edge, network};
    return ERR_OK;
}

ErrorCode hal_irq_set_notify(HalQueue *queue)
{
    irq_queue = queue;
    return ERR_OK;
}

ErrorCode hal_irq_take(IrqEvent *event)
{
    if (event == NULL) {
        return HAL_INVALID_PARAM;
    }
    if (ring_count == 0) {
        return HAL_EMPTY;
    }
    *event = ring[ring_head];
    ring_head = (uint16_t)((ring_head + 1) % IRQ_RING);
    ring_count--;
    return ERR_OK;
}

ErrorCode hal_irq_lost(uint32_t *lost)
{
    if (lost == NULL) {
        return HAL_INVALID_PARAM;
    }
    *lost = ring_lost;
    return ERR_OK;
}

/* Backlog: HAL-02. The "immediate part" of the simulated interrupt. */
void sim_trigger_edge(RowId row, uint8_t level)
{
    if (row >= ROW_COUNT) {
        return;
    }
    uint8_t old = sim_pin_level(row);
    sim_pin_set_input(row, level);
    level = level ? 1 : 0;
    const IrqSource *src = &row_irq[row];
    if (!src->used || old == level) {
        return;
    }
    if ((src->edge == EDGE_RISING && !level) ||
        (src->edge == EDGE_FALLING && level)) {
        return;
    }
    if (ring_count >= IRQ_RING) {
        ring_lost++;
        return;
    }
    ring[(ring_head + ring_count) % IRQ_RING] =
        (IrqEvent){src->network, 0, level, hal_time_us()};
    ring_count++;
    if (irq_queue != NULL) {
        HalCompletion wake = {HAL_OPERATION_WAKE, ERR_OK, 0};
        (void)hal_queue_send(irq_queue, &wake);
    }
}

ErrorCode hal_cpu_load(uint8_t *percent)
{
    if (percent == NULL) {
        return HAL_INVALID_PARAM;
    }
    *percent = cpu_load;
    return ERR_OK;
}

ErrorCode hal_memory_free(uint32_t *internal_bytes, uint32_t *psram_bytes)
{
    if (internal_bytes == NULL || psram_bytes == NULL) {
        return HAL_INVALID_PARAM;
    }
    *internal_bytes = free_internal;
    *psram_bytes = free_psram;
    uint32_t available=sim_big_memory_available();
    if(*psram_bytes>available)*psram_bytes=available;
    return ERR_OK;
}

/* TOP-02: tests can reboot the same board or model another physical board. */
ErrorCode sim_set_unique_id(uint64_t id)
{
    if (!id) return HAL_INVALID_PARAM;
    atomic_store(&unique_id, id);
    return ERR_OK;
}

/* COM-02: stable simulated board identity. */
ErrorCode hal_unique_id(uint64_t *id)
{
    if (!id) return HAL_INVALID_PARAM;
    *id = atomic_load(&unique_id);
    return ERR_OK;
}

/* Backlog: SAF-01. Only the platform reads the BSP. */
ErrorCode hal_board_limits(uint16_t *fixed, uint16_t *matrix)
{
    if (!fixed || !matrix) return HAL_INVALID_PARAM;
    *fixed = board_limits.fixed_limit_ma;
    *matrix = board_limits.matrix_switch_ma;
    return ERR_OK;
}

ErrorCode hal_memory_total(uint32_t *internal_bytes,uint32_t *psram_bytes)
{
    if(!internal_bytes || !psram_bytes)return HAL_INVALID_PARAM;
    *internal_bytes=total_internal;*psram_bytes=total_psram;return ERR_OK;
}
void sim_set_memory_total(uint32_t internal_bytes,uint32_t psram_bytes)
{
    total_internal=internal_bytes;total_psram=psram_bytes;
}

ErrorCode hal_cpu_profile_read(HalCpuProfileSnapshot *snapshot)
{
    if(!snapshot)return HAL_INVALID_PARAM;
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    uint64_t now=hal_time_us();unsigned load=atomic_load(&cpu_load);
    if(load>100) {cpu_profile_anchor=(HalCpuProfileAnchor){0};cpu_profile_model_idle=0;return HAL_IO;}
    /* SIM holds the observed percentage across this interval, equally on both
     * logical cores. It does not claim physical per-core CPU measurements. */
    if(cpu_profile_anchor.sampled && now>=cpu_profile_anchor.time_us) {
        uint64_t span=now-cpu_profile_anchor.time_us;
        if(span<=UINT32_MAX)cpu_profile_model_idle+=(span/100)*(100-load)+(span%100)*(100-load)/100;
    }
    return hal_cpu_profile_window(&cpu_profile_anchor,now,(uint32_t)cpu_profile_model_idle,
        (uint32_t)cpu_profile_model_idle,32,snapshot);
#else
    return HAL_NOT_SUPPORTED;
#endif
}

/* Physical task counters are not modeled by the host CPU. */
ErrorCode hal_cpu_tasks_profile_read(HalCpuTasksSnapshot *snapshot)
{return snapshot?HAL_NOT_SUPPORTED:HAL_INVALID_PARAM;}
