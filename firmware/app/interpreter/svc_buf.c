/**
 * @file svc_buf.c
 * @brief Buffer services 0x0700-0x0704 (manual 7.8). Backlog: VM-05.
 *
 * Every index and length is checked against the buffer size
 * (VM_OUT_OF_BOUNDS). CRC-8: MSB first, initial value 0x00, no final XOR
 * (Q-CRC8: confirm; Sensirion sensors use initial value 0xFF).
 */
#include <stddef.h>

#include "interpreter_private.h"

static const VmBuffer *buf(uint32_t ref)
{
    return ref < package.nBuffers && ref < VM_MAX_BUFFERS ? &buffers[ref] : NULL;
}

/* 1 if [start, start + len) is inside the buffer. */
static int inside(const VmBuffer *b, uint32_t start, uint32_t len)
{
    return b != NULL && start <= b->size && len <= b->size - start;
}

/* Backlog: VM-05. buf_get16(buf, i index, i big_endian) -> i value. */
ErrorCode svc_buf_get16(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    const VmBuffer *b = buf(ARG(ctx, 3, 0));
    const uint32_t i = ARG(ctx, 3, 1);
    if (!inside(b, i, 2))
    {
        return VM_OUT_OF_BOUNDS;
    }
    const uint32_t v = ARG(ctx, 3, 2) ? ((uint32_t)b->data[i] << 8) | b->data[i + 1]
                                      : ((uint32_t)b->data[i + 1] << 8) | b->data[i];
    ctx->sp -= 3;
    return push(ctx, v);
}

/* Backlog: VM-05. buf_set16(buf, i index, i value, i big_endian). */
ErrorCode svc_buf_set16(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    const VmBuffer *b = buf(ARG(ctx, 4, 0));
    const uint32_t i = ARG(ctx, 4, 1), v = ARG(ctx, 4, 2);
    if (!inside(b, i, 2))
    {
        return VM_OUT_OF_BOUNDS;
    }
    const uint8_t hi = (uint8_t)(v >> 8), lo = (uint8_t)v;
    b->data[i] = ARG(ctx, 4, 3) ? hi : lo;
    b->data[i + 1] = ARG(ctx, 4, 3) ? lo : hi;
    ctx->sp -= 4;
    return ERR_OK;
}

/* Backlog: VM-05. buf_crc8(buf, i start, i len, i polynomial) -> i crc. */
ErrorCode svc_buf_crc8(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    const VmBuffer *b = buf(ARG(ctx, 4, 0));
    const uint32_t start = ARG(ctx, 4, 1), len = ARG(ctx, 4, 2);
    const uint8_t poly = (uint8_t)ARG(ctx, 4, 3);
    if (!inside(b, start, len))
    {
        return VM_OUT_OF_BOUNDS;
    }
    uint8_t crc = 0x00;
    for (uint32_t i = start; i < start + len; i++)
    {
        crc ^= b->data[i];
        for (int bit = 0; bit < 8; bit++)
        {
            crc = (uint8_t)((crc & 0x80u) ? (crc << 1) ^ poly : crc << 1);
        }
    }
    ctx->sp -= 4;
    return push(ctx, crc);
}

/* Backlog: VM-05. buf_copy(buf dst, i dst_idx, buf src, i src_idx, i len). */
ErrorCode svc_buf_copy(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    const VmBuffer *dst = buf(ARG(ctx, 5, 0)), *src = buf(ARG(ctx, 5, 2));
    const uint32_t di = ARG(ctx, 5, 1), si = ARG(ctx, 5, 3), len = ARG(ctx, 5, 4);
    if (!inside(dst, di, len) || !inside(src, si, len))
    {
        return VM_OUT_OF_BOUNDS;
    }
    for (uint32_t k = 0; k < len; k++)
    { /* memmove semantics, same buffer ok */
        const uint32_t j = (dst->data + di > src->data + si) ? len - 1u - k : k;
        dst->data[di + j] = src->data[si + j];
    }
    ctx->sp -= 5;
    return ERR_OK;
}

/* Backlog: VM-05. buf_fill(buf, i value). */
ErrorCode svc_buf_fill(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    const VmBuffer *b = buf(ARG(ctx, 2, 0));
    if (b == NULL)
    {
        return VM_OUT_OF_BOUNDS;
    }
    for (uint32_t i = 0; i < b->size; i++)
    {
        b->data[i] = (uint8_t)ARG(ctx, 2, 1);
    }
    ctx->sp -= 2;
    return ERR_OK;
}
