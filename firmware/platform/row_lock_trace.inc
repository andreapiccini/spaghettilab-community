/* One watched mutex. Holders publish only while owning it, before Give.
 * Runtime readers use one sequenced snapshot; no retry/spin or ISR work. */
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
#include <stdatomic.h>

enum
{
    RO_GEN,
    RO_ACTIVE,
    RO_META,
    RO_PC,
    RO_BEGIN,
    RO_RELEASE_GEN,
    RO_RELEASE_META,
    RO_RELEASE_PC,
    RO_RELEASE_BEGIN,
    RO_RELEASE_AT,
    RO_FIELDS
};

static struct
{
    atomic_uint sequence;
    atomic_uint value[RO_FIELDS];
} rowOwner;

static atomic_uintptr_t rowWatched;
static HalRowLockWaitSample rowPending;
static HalRowLockWaitSample rowCandidate;
static uint32_t rowPendingGeneration;
static uint32_t rowPendingActive;
volatile HalRowLockTrace sbb_row_lock_trace;
#ifdef ESP_PLATFORM
#define ROW_TRACE_PLATFORM_BYTES (CONTEXT_COUNT * sizeof(uintptr_t))
#elif defined(SBB_SIM_THREADS) && SBB_SIM_THREADS
#define ROW_TRACE_PLATFORM_BYTES (sizeof(uintptr_t) + sizeof(uint8_t))
#else
#define ROW_TRACE_PLATFORM_BYTES (sizeof(int) + sizeof(uint8_t))
#endif
_Static_assert(sizeof(HalRowLockWaitSample) == 52, "row witness layout");
_Static_assert(sizeof(rowOwner) + sizeof(rowWatched) + sizeof(rowPending) + sizeof(rowCandidate) +
                       sizeof(rowPendingGeneration) + sizeof(rowPendingActive) +
                       sizeof(sbb_row_lock_trace) + ROW_TRACE_PLATFORM_BYTES <=
                   256,
               "row observer256B incl platform identity");

typedef struct
{
    uint32_t value[RO_FIELDS];
} RowOwnerSnapshot;

static uint8_t rowSnapshot(RowOwnerSnapshot *out)
{
    uint32_t a = atomic_load(&rowOwner.sequence);
    if (a & 1u)
    {
        return 0;
    }

    for (unsigned i = 0; i < RO_FIELDS; ++i)
    {
        out->value[i] = atomic_load(&rowOwner.value[i]);
    }
    return a == atomic_load(&rowOwner.sequence);
}

static uint8_t rowIsWatched(HalLock *lock)
{
    uintptr_t p = atomic_load_explicit(&rowWatched, memory_order_acquire);
    return p && p == (uintptr_t)lock;
}

ErrorCode hal_row_lock_trace_watch(HalLock *lock)
{
    if (!lock)
    {
        return HAL_INVALID_PARAM;
    }
    uintptr_t empty = 0;
    if (atomic_compare_exchange_strong(&rowWatched, &empty, (uintptr_t)lock) ||
        empty == (uintptr_t)lock)
    {
        return ERR_OK;
    }
    return HAL_BUSY; /* Immutable until a quiescent platform reset. */
}

static void rowInvalid(void)
{
    criticalIncrement(&sbb_row_lock_trace.invalid);
}

static uint32_t rowOverlap(const HalRowLockWaitSample *p)
{
    if (p->wait_end_us - p->wait_begin_us >= UINT32_C(0x80000000))
    {
        return 0;
    }
    if ((int32_t)(p->wait_end_us - p->deadline_us) <= 0)
    {
        return 0;
    }
    uint32_t start;
    if ((int32_t)(p->wait_begin_us - p->deadline_us) < 0)
    {
        start = p->deadline_us;
    }
    else
    {
        start = p->wait_begin_us;
    }
    return p->wait_end_us - start;
}

void hal_row_lock_trace_take_begin(HalLock *lock, uint32_t pc)
{
    if (!rowIsWatched(lock) || !hal_runtime_trace_owner())
    {
        return;
    }
    if (!criticalActive())
    {
        return;
    }
    if (rowPendingActive)
    {
        rowInvalid();
    }
    memset(&rowPending, 0, sizeof rowPending);
    rowPendingActive = 1;
    rowPending.wait_begin_us = (uint32_t)hal_time_us();
    rowPending.waiter_pc = pc;
    rowPending.wait_id = criticalCurrent.id;
    rowPending.program_epoch = criticalCurrent.program_epoch;
    rowPending.deadline_us = criticalCurrent.deadline_us;
    RowOwnerSnapshot before;
    if (rowSnapshot(&before) && before.value[RO_ACTIVE])
    {
        rowPending.flags = 2u;
        rowPendingGeneration = before.value[RO_GEN];
        rowPending.holder_meta = before.value[RO_META];
        rowPending.holder_pc = before.value[RO_PC];
        rowPending.holder_begin_us = before.value[RO_BEGIN];
    }
    else
    {
        rowPending.flags = 8u;
        rowPendingGeneration = 0;
    }
}

void hal_row_lock_trace_take_end(HalLock *lock, uint32_t pc, uint8_t acquired)
{
    if (!rowIsWatched(lock))
    {
        return;
    }
    uint8_t runtimeOwner = hal_runtime_trace_owner();
    if (!acquired)
    {
        if (runtimeOwner && rowPendingActive)
        {
            rowInvalid();
            rowPendingActive = 0;
        }
        return;
    }
    uint32_t now = (uint32_t)hal_time_us();
    RowOwnerSnapshot before;
    uint8_t coherent = rowSnapshot(&before);
    if (runtimeOwner && rowPendingActive)
    {
        rowPendingActive = 0;
        rowPending.wait_end_us = now;
        if (criticalActive() && rowPending.wait_id == criticalCurrent.id &&
            rowPending.program_epoch == criticalCurrent.program_epoch)
        {
            if (coherent && (rowPending.flags & 2u) && !before.value[RO_ACTIVE] &&
                before.value[RO_GEN] == rowPendingGeneration &&
                before.value[RO_RELEASE_GEN] == rowPendingGeneration &&
                before.value[RO_RELEASE_META] == rowPending.holder_meta &&
                before.value[RO_RELEASE_PC] == rowPending.holder_pc &&
                before.value[RO_RELEASE_BEGIN] == rowPending.holder_begin_us &&
                (int32_t)(before.value[RO_RELEASE_AT] - rowPending.wait_begin_us) >= 0 &&
                (int32_t)(now - before.value[RO_RELEASE_AT]) >= 0)
            {
                rowPending.holder_release_us = before.value[RO_RELEASE_AT];
                rowPending.flags |= 4u;
            }
            else
            {
                rowPending.flags |= 8u;
            }
            if (now - rowPending.wait_begin_us >= UINT32_C(0x80000000))
            {
                rowPending.flags |= 16u;
                rowInvalid();
            }
            uint32_t span = rowOverlap(&rowPending);
            if (span && (!rowCandidate.wait_id || span > rowOverlap(&rowCandidate)))
            {
                rowCandidate = rowPending;
            }
        }
    }
    /* The actual mutex is owned now, so only this holder can publish. No CAS loop. */
    uint32_t seq = atomic_load(&rowOwner.sequence) & ~1u;
    atomic_store(&rowOwner.sequence, seq + 1u);
    uint32_t gen = atomic_load(&rowOwner.value[RO_GEN]) + 1u;
    if (!gen)
    {
        gen = 1;
    }
    atomic_store(&rowOwner.value[RO_GEN], gen);
    atomic_store(&rowOwner.value[RO_ACTIVE], 1);
    atomic_store(&rowOwner.value[RO_META], hal_row_lock_trace_context());
    atomic_store(&rowOwner.value[RO_PC], pc);
    atomic_store(&rowOwner.value[RO_BEGIN], now);
    atomic_store(&rowOwner.sequence, seq + 2u);
}

void hal_row_lock_trace_unlock(HalLock *lock)
{
    if (!rowIsWatched(lock))
    {
        return;
    }
    uint32_t now = (uint32_t)hal_time_us();
    uint32_t seq = atomic_load(&rowOwner.sequence) & ~1u;
    atomic_store(&rowOwner.sequence, seq + 1u);
    if (atomic_load(&rowOwner.value[RO_ACTIVE]))
    {
        atomic_store(&rowOwner.value[RO_RELEASE_GEN], atomic_load(&rowOwner.value[RO_GEN]));
        atomic_store(&rowOwner.value[RO_RELEASE_META], atomic_load(&rowOwner.value[RO_META]));
        atomic_store(&rowOwner.value[RO_RELEASE_PC], atomic_load(&rowOwner.value[RO_PC]));
        atomic_store(&rowOwner.value[RO_RELEASE_BEGIN], atomic_load(&rowOwner.value[RO_BEGIN]));
        atomic_store(&rowOwner.value[RO_RELEASE_AT], now);
    }
    atomic_store(&rowOwner.value[RO_ACTIVE], 0);
    atomic_store(&rowOwner.sequence, seq + 2u);
    /* The backend calls xSemaphoreGive/pthread_mutex_unlock only AFTER this returns. */
}

static void rowTraceReset(uint32_t epoch)
{
    memset(&rowPending, 0, sizeof rowPending);
    memset(&rowCandidate, 0, sizeof rowCandidate);
    rowPendingGeneration = rowPendingActive = 0;
    volatile unsigned char *p = (volatile unsigned char *)&sbb_row_lock_trace;

    for (unsigned i = 0; i < sizeof sbb_row_lock_trace; ++i)
    {
        p[i] = 0;
    }
    sbb_row_lock_trace.version = 1;
    sbb_row_lock_trace.current_epoch = epoch;
    /* No reset of shared owner data while another core may hold the mutex. */
}
#ifndef ESP_PLATFORM
static void rowTracePlatformReset(void)
{
    atomic_store(&rowWatched, 0);
    atomic_store(&rowOwner.sequence, 0);

    for (unsigned i = 0; i < RO_FIELDS; ++i)
    {
        atomic_store(&rowOwner.value[i], 0);
    }
    rowTraceReset(0); /* Native caller has already joined every task/engine. */
}
#endif
static void rowTraceCancel(uint8_t active)
{
    if (active && (rowPendingActive || rowCandidate.wait_id))
    {
        criticalIncrement(&sbb_row_lock_trace.canceled);
    }
    rowPendingActive = 0;
    memset(&rowCandidate, 0, sizeof rowCandidate);
}

static void rowTraceWait(void)
{
    if (rowPendingActive)
    {
        rowInvalid();
        rowPendingActive = 0;
    }
    memset(&rowCandidate, 0, sizeof rowCandidate);
}

static void rowTraceFinish(uint32_t now)
{
    if (rowPendingActive)
    {
        rowInvalid();
        rowPendingActive = 0;
    }
    if (!rowCandidate.wait_id)
    {
        return;
    }
    if (rowCandidate.wait_id != criticalCurrent.id ||
        rowCandidate.program_epoch != criticalCurrent.program_epoch)
    {
        rowInvalid();
        memset(&rowCandidate, 0, sizeof rowCandidate);
        return;
    }
    rowCandidate.ready_us = criticalCurrent.ready_us;
    rowCandidate.resume_us = now;
    rowCandidate.flags |= 1u;
    uint32_t previousSpan = 0;
    if (sbb_row_lock_trace.worst.wait_id)
    {
        uint32_t begin = sbb_row_lock_trace.worst.wait_begin_us;
        uint32_t deadline = sbb_row_lock_trace.worst.deadline_us;
        if ((int32_t)(begin - deadline) < 0)
        {
            begin = deadline;
        }
        previousSpan = sbb_row_lock_trace.worst.wait_end_us - begin;
    }
    if (!sbb_row_lock_trace.worst.wait_id ||
        sbb_row_lock_trace.worst.program_epoch != rowCandidate.program_epoch ||
        rowOverlap(&rowCandidate) > previousSpan)
    {
        const unsigned char *a = (const unsigned char *)&rowCandidate;
        volatile unsigned char *b = (volatile unsigned char *)&sbb_row_lock_trace.worst;

        for (unsigned i = 0; i < sizeof rowCandidate; ++i)
        {
            b[i] = a[i];
        }
    }
    memset(&rowCandidate, 0, sizeof rowCandidate);
}
#endif
