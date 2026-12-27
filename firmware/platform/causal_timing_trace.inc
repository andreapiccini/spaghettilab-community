/* Bench-only, included once in each deadline backend. Runtime owns current
 * and totals; ISR publishes only atomic32 words. No allocation/lock/log in ISR. */
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
#include <stdatomic.h>
#include <limits.h>
#ifndef SBB_CAUSAL_IRAM
#define SBB_CAUSAL_IRAM
#endif
volatile HalCausalTiming sbb_causal_timing;
static atomic_uint causalRequest;
static atomic_uint causalEnabled;
static atomic_uint causalMode;
static uint32_t causalBadBase;
static atomic_uint causalArmSeq;
static atomic_uint causalArmLo;
static atomic_uint causalArmHi;
static atomic_uint causalArmDue;
static atomic_uint causalIrqSeq;
static atomic_uint causalIrqDue;
static atomic_uint causalIrqWhen;
static atomic_uint causalIrqBad;

static struct
{
    uint32_t active;
    uint32_t due;
    uint32_t entered;
    uint32_t irq_before;
    uint32_t ready;
    uint32_t entry;
    uint32_t phase;
    uint32_t phaseAt;
    uint32_t receiveBefore;
    uint32_t receiveAfter;
    uint32_t phase_us[14];
    uint32_t observed;
    uint32_t checkpoint;
    uint32_t drained;
    uint32_t guarded;
} causalCurrent;

_Static_assert(sizeof(atomic_uint) == 4 && _Alignof(atomic_uint) >= 4,
               "Lock-free aligned32 diagnostic words");
_Static_assert(sizeof(HalCausalTiming) + sizeof(causalCurrent) + 11u * sizeof(atomic_uint) <= 1024,
               "causal observer1KiB budget");

static void causalAdd(volatile uint32_t *to, uint32_t value)
{
    if (value > UINT32_MAX - *to)
    {
        ++sbb_causal_timing.invalid;
        return;
    }
    *to += value;
}

void hal_causal_registry_mode(uint8_t exclude)
{
#if !defined(SBB_DIAG_R2_CAUSAL_REGISTRY_ABLATION) || !SBB_DIAG_R2_CAUSAL_REGISTRY_ABLATION
    exclude = 0; /* The observer by itself must remain functionally read-only. */
#endif
    atomic_store_explicit(&causalMode, exclude != 0, memory_order_release);
}

uint8_t hal_causal_registry_excluded(void)
{
#if defined(SBB_DIAG_R2_CAUSAL_REGISTRY_ABLATION) && SBB_DIAG_R2_CAUSAL_REGISTRY_ABLATION
    return sbb_causal_timing.enabled && sbb_causal_timing.mode == 1u;
#else
    return 0;
#endif
}

void hal_causal_request(uint8_t on)
{
    unsigned old = atomic_load_explicit(&causalRequest, memory_order_relaxed);
    unsigned next;

    do
    {
        if (on)
        {
            if (old)
            {
                next = old | 1u;
            }
            else
            {
                next = 0u;
            }
        }
        else
        {
            next = ((old & ~1u) + 2u);
        }
        if (!on && !next)
        {
            next = 2u;
        }
    } while (!atomic_compare_exchange_weak_explicit(
        &causalRequest, &old, next, memory_order_release, memory_order_relaxed));
}

void hal_causal_cancel(void)
{
    if (causalCurrent.active)
    {
        ++sbb_causal_timing.canceled;
        causalCurrent.active = 0;
    }
}

uint8_t hal_causal_poll(void)
{
    uint32_t request = atomic_load_explicit(&causalRequest, memory_order_acquire);
    if (request == sbb_causal_timing.applied_request)
    {
        return 0;
    }
    atomic_store_explicit(&causalEnabled, 0, memory_order_release);
    uint8_t report = sbb_causal_timing.enabled && !(request & 1u);
    if (request & 1u)
    {
        volatile unsigned char *p = (volatile unsigned char *)&sbb_causal_timing;

        for (unsigned i = 0; i < sizeof sbb_causal_timing; ++i)
        {
            p[i] = 0;
        }
        causalBadBase = atomic_load_explicit(&causalIrqBad, memory_order_acquire);
        causalCurrent.active = 0;
        sbb_causal_timing.version = 3;
        sbb_causal_timing.mode = atomic_load_explicit(&causalMode, memory_order_acquire);
        sbb_causal_timing.min_us = UINT32_MAX;
    }
    else
    {
        hal_causal_cancel();
    }
    sbb_causal_timing.applied_request = request;
    sbb_causal_timing.enabled = request & 1u;
    sbb_causal_timing.irq_rejected =
        atomic_load_explicit(&causalIrqBad, memory_order_acquire) - causalBadBase;
    atomic_store_explicit(&causalEnabled, request & 1u, memory_order_release);
    return report;
}

static void causalFlush(uint32_t now)
{
    uint32_t begin = causalCurrent.phaseAt;
    if (now - begin >= 0x80000000u)
    {
        ++sbb_causal_timing.invalid;
        return;
    }
    if ((int32_t)(now - causalCurrent.due) > 0)
    {
        if ((int32_t)(begin - causalCurrent.due) < 0)
        {
            begin = causalCurrent.due;
        }
        if (causalCurrent.phase < 14)
        {
            causalCurrent.phase_us[causalCurrent.phase] += now - begin;
        }
        else
        {
            ++sbb_causal_timing.invalid;
        }
    }
    causalCurrent.phaseAt = now;
}

void hal_causal_phase(uint32_t phase)
{
    if (causalCurrent.active)
    {
        causalFlush((uint32_t)hal_time_us());
    }
    causalCurrent.phase = phase;
}

void hal_causal_wait(uint64_t due)
{
    if (!sbb_causal_timing.enabled)
    {
        return;
    }
    hal_causal_cancel();
    uint32_t now = (uint32_t)hal_time_us();
    if ((int32_t)((uint32_t)due - now) > 2000 || (int32_t)((uint32_t)due - now) < -2000)
    {
        return;
    }
    causalCurrent.active = 1;
    causalCurrent.due = (uint32_t)due;
    causalCurrent.entered = now;
    causalCurrent.irq_before = atomic_load_explicit(&causalIrqSeq, memory_order_acquire);
    causalCurrent.ready = causalCurrent.entry = 0;
    causalCurrent.observed = causalCurrent.checkpoint = causalCurrent.drained =
        causalCurrent.guarded = 0;
    causalCurrent.receiveBefore = causalCurrent.receiveAfter = 0;
    causalCurrent.phaseAt = now;

    for (unsigned i = 0; i < 14; ++i)
    {
        causalCurrent.phase_us[i] = 0;
    }
}

void hal_causal_observed(void)
{
    if (causalCurrent.active && !causalCurrent.ready && !causalCurrent.observed)
    {
        causalCurrent.observed = (uint32_t)hal_time_us();
    }
}

void hal_causal_checkpoint(uint8_t stage)
{
    if (!causalCurrent.active || causalCurrent.ready)
    {
        return;
    }
    if (stage == 0 && !causalCurrent.checkpoint)
    {
        causalCurrent.checkpoint = (uint32_t)hal_time_us();
    }
    if (!causalCurrent.checkpoint)
    {
        return;
    }
    if (stage == 1 && !causalCurrent.drained)
    {
        causalCurrent.drained = (uint32_t)hal_time_us();
    }
    if (stage == 2 && !causalCurrent.guarded)
    {
        causalCurrent.guarded = (uint32_t)hal_time_us();
    }
}

void hal_causal_ready(void)
{
    if (causalCurrent.active)
    {
        causalCurrent.ready = (uint32_t)hal_time_us();
    }
}

void hal_causal_entry(void)
{
    if (causalCurrent.active && !causalCurrent.entry)
    {
        causalCurrent.entry = (uint32_t)hal_time_us();
    }
}

void hal_causal_receive(uint32_t before, uint32_t after)
{
    if (causalCurrent.active)
    {
        causalCurrent.receiveBefore = before;
        causalCurrent.receiveAfter = after;
    }
}

static void causalArm(uint64_t due, uint64_t count)
{
    if (!atomic_load_explicit(&causalEnabled, memory_order_acquire))
    {
        return;
    }
    uint32_t serial = atomic_load_explicit(&causalArmSeq, memory_order_relaxed);
    atomic_store_explicit(&causalArmSeq, serial + 1u, memory_order_release);
    atomic_store_explicit(&causalArmLo, (uint32_t)count, memory_order_relaxed);
    atomic_store_explicit(&causalArmHi, (uint32_t)(count >> 32), memory_order_relaxed);
    atomic_store_explicit(&causalArmDue, (uint32_t)due, memory_order_relaxed);
    atomic_store_explicit(&causalArmSeq, serial + 2u, memory_order_release);
}

static void SBB_CAUSAL_IRAM causalIrq(uint64_t alarm, uint32_t when)
{
    if (!atomic_load_explicit(&causalEnabled, memory_order_acquire))
    {
        return;
    }
    uint32_t before = atomic_load_explicit(&causalArmSeq, memory_order_acquire);
    uint32_t lo = atomic_load_explicit(&causalArmLo, memory_order_relaxed);
    uint32_t hi = atomic_load_explicit(&causalArmHi, memory_order_relaxed);
    uint32_t due = atomic_load_explicit(&causalArmDue, memory_order_relaxed);
    if (!before || (before & 1u) ||
        before != atomic_load_explicit(&causalArmSeq, memory_order_acquire) ||
        lo != (uint32_t)alarm || hi != (uint32_t)(alarm >> 32))
    {
        uint32_t bad = atomic_load_explicit(&causalIrqBad, memory_order_relaxed);
        atomic_store_explicit(&causalIrqBad, bad + 1u, memory_order_release);
        return;
    }
    uint32_t serial = atomic_load_explicit(&causalIrqSeq, memory_order_relaxed);
    atomic_store_explicit(&causalIrqSeq, serial + 1u, memory_order_release);
    atomic_store_explicit(&causalIrqDue, due, memory_order_relaxed);
    atomic_store_explicit(&causalIrqWhen, when, memory_order_relaxed);
    atomic_store_explicit(&causalIrqSeq, serial + 2u, memory_order_release);
}

void hal_causal_value(uint64_t time)
{
    if (!causalCurrent.active || !causalCurrent.entry)
    {
        return;
    }
    uint32_t now = (uint32_t)time;
    uint32_t due = causalCurrent.due;
    uint32_t ready = causalCurrent.ready;
    uint32_t entry = causalCurrent.entry;
    uint32_t total = now - due;
    if (!ready || total >= 0x80000000u || ready - due >= 0x80000000u ||
        entry - ready >= 0x80000000u || now - entry >= 0x80000000u)
    {
        ++sbb_causal_timing.invalid;
        causalCurrent.active = 0;
        return;
    }
    causalFlush(now);
    causalCurrent.active = 0;
    ++sbb_causal_timing.count;
    causalAdd(&sbb_causal_timing.total_us, total);
    if (total < sbb_causal_timing.min_us)
    {
        sbb_causal_timing.min_us = total;
    }
    if (total > sbb_causal_timing.max_us)
    {
        sbb_causal_timing.max_us = total;
    }
    uint32_t sum = 0;

    for (unsigned i = 0; i < 14; ++i)
    {
        sum += causalCurrent.phase_us[i];
        causalAdd(&sbb_causal_timing.phase_us[i], causalCurrent.phase_us[i]);
    }
    if (sum != total)
    {
        ++sbb_causal_timing.phase_mismatch;
    }
    uint32_t serial = atomic_load_explicit(&causalIrqSeq, memory_order_acquire);
    uint32_t irq = atomic_load_explicit(&causalIrqWhen, memory_order_relaxed);
    uint32_t irqDue = atomic_load_explicit(&causalIrqDue, memory_order_relaxed);
    if ((serial & 1u) || serial != atomic_load_explicit(&causalIrqSeq, memory_order_acquire) ||
        serial == causalCurrent.irq_before || irqDue != due || irq - due >= 0x80000000u ||
        ready - irq >= 0x80000000u)
    {
        ++sbb_causal_timing.no_irq;
        return;
    }
    uint32_t part[4] = {
        irq - due,
        ready - irq,
        entry - ready,
        now - entry,
    };
    ++sbb_causal_timing.matched;

    for (unsigned i = 0; i < 4; ++i)
    {
        causalAdd(&sbb_causal_timing.stage_us[i], part[i]);
        if (part[i] > sbb_causal_timing.stage_max_us[i])
        {
            sbb_causal_timing.stage_max_us[i] = part[i];
        }
    }
    uint32_t c = causalCurrent.checkpoint;
    uint32_t g = causalCurrent.drained;
    uint32_t h = causalCurrent.guarded;
    uint32_t p = causalCurrent.observed;
    if (c && g && h && c - irq < 0x80000000u && g - c < 0x80000000u && h - g < 0x80000000u &&
        ready - h < 0x80000000u)
    {
        ++sbb_causal_timing.ready_parts_count;
        uint32_t pieces[4] = {
            c - irq,
            g - c,
            h - g,
            ready - h,
        };

        for (unsigned i = 0; i < 4; ++i)
        {
            causalAdd(&sbb_causal_timing.ready_parts_us[i], pieces[i]);
        }
        if (p && p - irq < 0x80000000u && c - p < 0x80000000u)
        {
            ++sbb_causal_timing.poll_parts_count;
            causalAdd(&sbb_causal_timing.poll_parts_us[0], p - irq);
            causalAdd(&sbb_causal_timing.poll_parts_us[1], c - p);
        }
    }
    uint32_t before = causalCurrent.receiveBefore;
    uint32_t after = causalCurrent.receiveAfter;
    if (before && irq - before < 0x80000000u && after - irq < 0x80000000u &&
        ready - after < 0x80000000u)
    {
        ++sbb_causal_timing.receive_span;
        causalAdd(&sbb_causal_timing.receive_us[0], after - irq);
        causalAdd(&sbb_causal_timing.receive_us[1], ready - after);
    }
    else
    {
        ++sbb_causal_timing.without_receive_span;
    }
}
#endif
