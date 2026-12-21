#ifndef HEALTH_ATOMIC_HEARTBEAT_PRIVATE_H
#define HEALTH_ATOMIC_HEARTBEAT_PRIVATE_H
#include <stdatomic.h>
#include <stdint.h>
/* Snapshot publication BEFORE sampling now. A cross-core publisher may advance
 * during System's scan; now-before-load would unsigned-wrap a fresh heartbeat.
 * Private clock argument permits a deterministic interleaving regression test;
 * production passes hal_time_us, without new hooks, shared APIs or scheduling. */
static inline uint8_t health_atomic_heartbeat_late(const atomic_uint *stamp,
                                                  uint32_t maximum,
                                                  uint64_t (*clock_us)(void))
{
    uint32_t last=atomic_load_explicit(stamp,memory_order_acquire);
    uint32_t now=(uint32_t)clock_us();
    return (uint32_t)(now-last)>maximum;
}
#endif
