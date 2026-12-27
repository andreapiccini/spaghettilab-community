/** FW-04: durable image identity, independent of transport and firmware version.
 * Private NVS key 0x0053, 48-byte little-endian FWC1 record; never a Flow setting.
 * Written after readback verification and BEFORE selecting the trial slot.
 * Proof requires the matching running slot, completed healthy startup, no trial,
 * and an incremental SHA-256 of that running slot. */
#pragma once
#include "firmware_manifest.h"
#include "firmware_writer.h"
#define FW_PROOF_KEY 0x0053u
#define FW_PROOF_RECORD_BYTES 48u

typedef struct
{
    Sha256 sha;
    uint8_t expected[32];
    uint32_t size;
    uint32_t offset;
    uint8_t slot;
    uint8_t state;
    ErrorCode error;
} FirmwareProof;

/** Fail closed: invalid/missing record yields no proof, but does not stop boot. */
ErrorCode firmware_proof_init(FirmwareProof *proof);
/** Record only a verified candidate, never the active or trial slot. */
ErrorCode firmwareProofSave(const FirmwareWriter *writer);
/** Validate and encode without persisting; caller owns the copied record. */
ErrorCode firmware_proof_encode(const FirmwareWriter *writer,
                                uint8_t record[FW_PROOF_RECORD_BYTES]);
/** At most 4096 bytes read per call. Call from Comm, outside CAN callback. */
ErrorCode firmware_proof_round(FirmwareProof *proof, uint8_t healthy);
/** Progressive work only, never a validity/acceptance predicate. Query still
 * checks current boot metadata independently, including after READY. */
uint8_t firmware_proof_needs_round(const FirmwareProof *proof);
/** ERR_OK only after successful full readback. HAL_BUSY means no proof yet.
 * Output is the standard vendor-command payload: size LE32 + full SHA-256. */
ErrorCode firmware_proof_query(const FirmwareProof *proof, const FirmwareManifest *image,
                               uint8_t output[36]);
