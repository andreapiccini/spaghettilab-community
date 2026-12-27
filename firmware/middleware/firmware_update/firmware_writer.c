/** FW-01: bounded-memory streaming receiver; errors discard the candidate. */
#include <string.h>
#include "firmware_writer.h"
#include "error_codes.h"

void firmware_writer_cancel(FirmwareWriter *w)
{
    if (w)
    {
        memset(w, 0, sizeof *w);
    }
}

static ErrorCode failed(FirmwareWriter *w, ErrorCode error)
{
    firmware_writer_cancel(w);
    return error;
}

ErrorCode firmware_writer_prepare(FirmwareWriter *w, uint32_t size, const uint8_t digest[32])
{
    if (!w || !digest)
    {
        return HAL_INVALID_PARAM;
    }
    if (w->state != FW_WRITER_EMPTY)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (!size || size > FIRMWARE_SLOT_BYTES)
    {
        return FW_INVALID_IMAGE;
    }
    uint8_t slot;
    uint8_t trial;
    uint8_t previousFailed;
    ErrorCode err = hal_boot_info(&slot, &trial, &previousFailed);
    if (err != ERR_OK)
    {
        return err;
    }
    /* A trial must become definitive before overwriting its rollback image. */
    if (slot > 1 || trial)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    w->slot = slot ^ 1u;
    if (w->slot)
    {
        w->partition = PARTITION_FW_1;
    }
    else
    {
        w->partition = PARTITION_FW_0;
    }
    w->size = size;
    w->received = w->next_index = w->erase_offset = w->verifyOffset = 0;
    memcpy(w->expected, digest, 32);
    sha256_init(&w->sha);
    w->state = FW_WRITER_PREPARED;
    return ERR_OK;
}

ErrorCode firmware_writer_erase(FirmwareWriter *w)
{
    if (!w)
    {
        return HAL_INVALID_PARAM;
    }
    if (w->state != FW_WRITER_PREPARED)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    uint32_t rounded = (w->size + 4095u) & ~4095u;
    ErrorCode err = hal_storage_erase(w->partition, w->erase_offset, 4096);
    if (err != ERR_OK)
    {
        return failed(w, err);
    }
    w->erase_offset += 4096;
    if (w->erase_offset < rounded)
    {
        return HAL_BUSY;
    }
    w->state = FW_WRITER_RECEIVING;
    return ERR_OK;
}

ErrorCode firmware_writer_chunk(FirmwareWriter *w, uint32_t index, const uint8_t *bytes,
                                uint32_t size)
{
    if (!w)
    {
        return HAL_INVALID_PARAM;
    }
    if (w->state != FW_WRITER_RECEIVING)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    /* Generic Flow verifies CRC and repeats; this independent check also
     * protects a future CAN file receiver from skips/overflow/reordering. */
    if (!bytes || !size || size > 512u || index != w->next_index || size > w->size - w->received)
    {
        return failed(w, FW_INVALID_IMAGE);
    }
    ErrorCode err = hal_storage_write(w->partition, w->received, bytes, size);
    if (err != ERR_OK)
    {
        return failed(w, err);
    }
    sha256_update(&w->sha, bytes, size);
    w->received += size;
    w->next_index++;
    return ERR_OK;
}

ErrorCode firmware_writer_end(FirmwareWriter *w)
{
    if (!w)
    {
        return HAL_INVALID_PARAM;
    }
    if (w->state != FW_WRITER_RECEIVING && w->state != FW_WRITER_VERIFYING)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    uint8_t digest[32];
    if (w->state == FW_WRITER_RECEIVING)
    {
        if (w->received != w->size)
        {
            return failed(w, FW_INVALID_IMAGE);
        }
        sha256_final(&w->sha, digest);
        if (memcmp(digest, w->expected, 32))
        {
            return failed(w, FW_INVALID_IMAGE);
        }
        sha256_init(&w->sha);
        w->verifyOffset = 0;
        w->state = FW_WRITER_VERIFYING;
    }
    /* DEC-FW-READBACK-MMAP-20261217: fresh read-only flash view for this
     * round only. Do not retain/copy its pointer into writer/master state.
     * Keep independent stored-byte SHA,256B scratch and4096B work budget. */
    const uint8_t *stored = NULL;
    uint32_t mappedSize = 0;
    if (!w->size || w->size > FIRMWARE_SLOT_BYTES || w->verifyOffset > w->size)
    {
        return failed(w, FW_INVALID_IMAGE);
    }
    ErrorCode err = hal_storage_map(w->partition, &stored, &mappedSize);
    if (err != ERR_OK)
    {
        return failed(w, err);
    }
    if (!stored || mappedSize < w->size)
    {
        return failed(w, HAL_IO);
    }
    uint8_t block[256];
    uint32_t budget = 4096;

    while (w->verifyOffset < w->size && budget)
    {
        uint32_t n = w->size - w->verifyOffset;
        if (n > sizeof block)
        {
            n = sizeof block;
        }
        memcpy(block, stored + w->verifyOffset, n);
        sha256_update(&w->sha, block, n);
        w->verifyOffset += n;
        budget -= n;
    }
    if (w->verifyOffset < w->size)
    {
        return HAL_BUSY;
    }
    sha256_final(&w->sha, digest);
    if (memcmp(digest, w->expected, 32))
    {
        return failed(w, FW_INVALID_IMAGE);
    }
    w->state = FW_WRITER_VERIFIED;
    return ERR_OK;
}
