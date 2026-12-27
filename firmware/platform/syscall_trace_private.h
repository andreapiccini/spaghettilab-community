#ifndef SBB_SYSCALL_TRACE_PRIVATE_H
#define SBB_SYSCALL_TRACE_PRIVATE_H
#include <stdatomic.h>
#include <stdint.h>
#if defined(__XTENSA__)
/* GCC advertises sometimes-lock-free for the full atomic API. This observer
 * uses ONLY aligned32bit loads/stores; emitted IRAM must be audited for
 * helper calls/locks before flashing. No atomic RMW operation is permitted. */
_Static_assert(sizeof(atomic_uint) == 4 && _Alignof(atomic_uint) >= 4,
               "aligned32bit trace fields required");
#else
_Static_assert(ATOMIC_INT_LOCK_FREE == 2, "trace host requires lock-free32bit atomics");
#endif
typedef struct
{
    atomic_uint sequence;
    atomic_uint meta;
    atomic_uint pc;
} SyscallPublication;

/* Single Runtime writer. All payload is atomic, including on pthread hosts. */
static inline void syscallPublish(SyscallPublication *p, uint32_t meta, uint32_t pc)
{
    uint32_t seq = atomic_load(&p->sequence);
    atomic_store(&p->sequence, seq + 1u);
    atomic_store(&p->meta, meta);
    atomic_store(&p->pc, pc);
    atomic_store(&p->sequence, seq + 2u);
}

/* before is read BEFORE the IRQ timestamp. No retry or partially exposed data. */
static inline uint8_t syscallSnapshot(const SyscallPublication *p, uint32_t before, uint32_t *meta,
                                      uint32_t *pc)
{
    if (before & 1u)
    {
        return 0;
    }
    uint32_t m = atomic_load(&p->meta);
    uint32_t at = atomic_load(&p->pc);
    if (before != atomic_load(&p->sequence))
    {
        return 0;
    }
    *meta = m;
    *pc = at;
    return 1;
}
#endif
