/** FW-03/04 stable update filename carried by standard ExecuteCommand 65533.
 * It remains an ordinary ASCII Path.2.0, not a binary extension of that RPC. */
#pragma once
#include <stdint.h>
#include "hal_storage.h"
#define FW_IMAGE_PATH_MAX 138u
#define FW_IMAGE_READ_BYTES 256u
#define FW_CONFIRM_COMMAND 0x5B01u /* vendor range <=32767, ExecuteCommand 435 */

typedef struct
{
    uint32_t size;
    uint8_t sha256[32];
    char hardware[24];
    char version[16];
} FirmwareManifest;

/** Canonical sbb-fw1/HARDWARE/VERSIONHEX-or--/SIZE6HEX/SHA64HEX.bin.
 * Lowercase hex only. Output is unchanged on failure. Length excludes NUL. */
ErrorCode firmware_manifest_path(const FirmwareManifest *manifest, char *path, uint16_t capacity,
                                 uint16_t *length);
/** Parse bounded non-NUL-terminated DSDL bytes; output unchanged on failure. */
ErrorCode firmware_manifest_parse(const uint8_t *path, uint16_t length, FirmwareManifest *manifest);
/** Read primitive only: the Comm server must independently authorize source
 * UID/lifetime, permit token, active target and verified-image lifetime.
 * Exact filename, firmware partitions and offsets only; <=256 bytes, EOF at
 * offset==size. No metadata or other flash partition is exposed. */
ErrorCode firmware_manifest_read(const FirmwareManifest *manifest, PartitionId part,
                                 const uint8_t *path, uint16_t path_length, uint64_t offset,
                                 uint8_t bytes[FW_IMAGE_READ_BYTES], uint16_t *length);
