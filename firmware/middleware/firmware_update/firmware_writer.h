/** FW-01: Comm-owned inactive-slot writer. No scheduler or Flow dependency.
 * prepare only validates; erase is separate and requires the caller's
 * completed Runtime stop/Hi-Z barrier. No function selects a boot slot. */
#pragma once
#include "hal_storage.h"
#include "sha256.h"
#define FIRMWARE_SLOT_BYTES (1536u * 1024u)

typedef struct
{
    Sha256 sha;
    uint8_t expected[32];
    uint32_t size;
    uint32_t received;
    uint32_t next_index;
    uint32_t erase_offset;
    uint32_t verifyOffset;
    PartitionId partition;
    uint8_t slot;
    uint8_t state;
} FirmwareWriter;

enum
{
    FW_WRITER_EMPTY,
    FW_WRITER_PREPARED,
    FW_WRITER_RECEIVING,
    FW_WRITER_VERIFYING,
    FW_WRITER_VERIFIED
};

void firmware_writer_cancel(FirmwareWriter *writer);
ErrorCode firmware_writer_prepare(FirmwareWriter *writer, uint32_t size, const uint8_t digest[32]);
/** Erase one sector per call; HAL_BUSY means more sectors remain. */
ErrorCode firmware_writer_erase(FirmwareWriter *writer);
ErrorCode firmware_writer_chunk(FirmwareWriter *writer, uint32_t index, const uint8_t *bytes,
                                uint32_t size);
/** Verify at most4096 stored bytes per call (256B scratch), through a fresh
 * HAL read-only mapping local to the call. No retained pointer. HAL_BUSY
 * means retry next round. DEC-FW-READBACK-MMAP-20261217 approved. */
ErrorCode firmware_writer_end(FirmwareWriter *writer);
