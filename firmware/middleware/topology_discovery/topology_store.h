/** TOP-02 private persistence. Comm/startup only, single writer.
 * Two 32 KiB banks in PARTITION_TOPOLOGY; prepare never changes the selected
 * committed configuration. Commit only after Runtime accepts the new plan.
 * Payload is a versioned compact topology encoding, not a C struct image. */
#pragma once
#include <stdint.h>
#include "error_code.h"
#define TOPOLOGY_STORE_MAX_PAYLOAD (32768u - 48u)

typedef struct
{
    uint32_t generation;
    uint32_t version;
    uint32_t length;
    uint32_t checksum;
    uint8_t bank;
    uint8_t repair;
} TopologyStoreTicket;

/** HAL_EMPTY if erased/uncommitted; PRG_INTEGRITY if no valid committed copy
 * survives corrupt data. Returned mapping expires on the next flash write. */
ErrorCode topology_store_load(const uint8_t **payload, TopologyStoreTicket *ticket);
/** Erase/write/verify the inactive bank, leaving its commit footer erased. */
ErrorCode topology_store_prepare(const uint8_t *payload, uint32_t length, uint32_t version,
                                 TopologyStoreTicket *ticket);
/** Explicit replacement of an unreadable topology, only after the caller has
 * validated a new user-supplied plan. Retains the other corrupt bank; no
 * automatic repair/erase is performed by load or ordinary prepare. */
ErrorCode topology_store_prepare_repair(const uint8_t *payload, uint32_t length, uint32_t version,
                                        TopologyStoreTicket *ticket);
/** Validate the prepared bytes again, then program the commit footer last. */
ErrorCode topology_store_commit(const TopologyStoreTicket *ticket);
