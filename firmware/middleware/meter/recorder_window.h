/* Internal recorder cursor arithmetic, shared by production and boundary tests. */
#ifndef SBB_RECORDER_WINDOW_H
#define SBB_RECORDER_WINDOW_H
#include <stdint.h>
#include "error_codes.h"

typedef struct
{
    uint32_t first;
    uint32_t slot;
    uint32_t records;
} RecorderWindow;

/* from=0 means the whole retained trace, including after ordinal wrap.
 * Nonzero cursors use modulo-u32 distance strictly below half the range.
 * A cursor from more than one wrap ago is inherently indistinguishable on wire.
 * On failure leave the output untouched. count <= capacity; head < capacity. */
static inline ErrorCode recorder_window(uint64_t written, uint32_t count, uint32_t head,
                                        uint32_t capacity, uint32_t from, RecorderWindow *out)
{
    uint32_t back;
    if (from)
    {
        back = (uint32_t)written - from;
    }
    else
    {
        back = count;
    }
    if ((from && written <= UINT32_MAX && from > written) || back >= UINT32_C(0x80000000))
    {
        return SYS_INVALID_VALUE;
    }
    if (back > count)
    {
        back = count;
    }
    *out = (RecorderWindow){.first = (uint32_t)(written - back),
                            .slot = (head + capacity - back) % capacity,
                            .records = back};
    return ERR_OK;
}
#endif
