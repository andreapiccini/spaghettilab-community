/** Strict command input before narrowing to row/duty/byte fields. */
#pragma once
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include "error_codes.h"

static inline ErrorCode bench_number(const char *text, uint32_t maximum, uint32_t *value)
{
    if (!text || text[0] < '0' || text[0] > '9')
    {
        return HAL_INVALID_PARAM;
    }
    char *end;
    errno = 0;
    unsigned long n = strtoul(text, &end, 0);
    if (errno || *end || n > maximum)
    {
        return HAL_INVALID_PARAM;
    }
    *value = (uint32_t)n;
    return ERR_OK;
}
