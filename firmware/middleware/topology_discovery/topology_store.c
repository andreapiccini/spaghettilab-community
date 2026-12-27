/** TOP-02: explicit little-endian storage, CRC on header and payload, footer
 * written last. No allocation, no KV/package/blackbox partition mutations. */
#include <string.h>
#include "topology_store.h"
#include "hal_storage.h"
#include "error_codes.h"
#include "crc32.h"
#define BANK_SIZE 32768u
#define HEADER_SIZE 32u
#define FOOTER_OFFSET (BANK_SIZE - 16u)

static uint32_t read32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void write32(uint8_t *p, uint32_t v)
{
    for (unsigned i = 0; i < 4; i++)
    {
        p[i] = (uint8_t)(v >> (i * 8));
    }
}

static int erased(const uint8_t *p, unsigned n)
{
    for (unsigned i = 0; i < n; i++)
    {
        if (p[i] != 0xff)
        {
            return 0;
        }
    }
    return 1;
}

static ErrorCode mapping(const uint8_t **bytes)
{
    uint32_t size;
    ErrorCode err = hal_storage_map(PARTITION_TOPOLOGY, bytes, &size);
    if (err == ERR_OK && size != 2 * BANK_SIZE)
    {
        return PRG_INTEGRITY;
    }
    return err;
}

static ErrorCode inspect(const uint8_t *bytes, uint8_t bank, uint8_t committed,
                         TopologyStoreTicket *out)
{
    const uint8_t *h = bytes + bank * BANK_SIZE;
    const uint8_t *f = h + FOOTER_OFFSET;
    if (committed && erased(f, 16))
    {
        return HAL_EMPTY;
    }
    if (erased(h, HEADER_SIZE))
    {
        return HAL_EMPTY;
    }
    if (memcmp(h, "SBT2", 4) || read32(h + 4) != 1 || read32(h + 24) != 0 ||
        crc32_update(0, h, 28) != read32(h + 28))
    {
        return PRG_INTEGRITY;
    }
    TopologyStoreTicket t = {.bank = bank,
                             .generation = read32(h + 8),
                             .version = read32(h + 12),
                             .length = read32(h + 16),
                             .checksum = read32(h + 20)};
    if (!t.length || t.length > TOPOLOGY_STORE_MAX_PAYLOAD ||
        crc32_update(0, h + HEADER_SIZE, t.length) != t.checksum)
    {
        return PRG_INTEGRITY;
    }
    if (committed)
    {
        if (erased(f, 16))
        {
            return HAL_EMPTY;
        }
        if (memcmp(f, "TCMT", 4) || read32(f + 4) != t.generation ||
            read32(f + 8) != read32(h + 28) || crc32_update(0, f, 12) != read32(f + 12))
        {
            return PRG_INTEGRITY;
        }
    }
    else if (!erased(f, 16))
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    *out = t;
    return ERR_OK;
}

static ErrorCode selectBank(const uint8_t *bytes, TopologyStoreTicket *out)
{
    TopologyStoreTicket a;
    TopologyStoreTicket b;
    ErrorCode ea = inspect(bytes, 0, 1, &a);
    ErrorCode eb = inspect(bytes, 1, 1, &b);
    if (ea == ERR_OK && eb == ERR_OK)
    {
        uint32_t delta = a.generation - b.generation;
        if (!delta || delta == UINT32_C(0x80000000))
        {
            return PRG_INTEGRITY;
        }
        if (delta < UINT32_C(0x80000000))
        {
            *out = a;
        }
        else
        {
            *out = b;
        }
        return ERR_OK;
    }
    if (ea == ERR_OK)
    {
        *out = a;
        return ERR_OK;
    }
    if (eb == ERR_OK)
    {
        *out = b;
        return ERR_OK;
    }
    if (ea == HAL_EMPTY && eb == HAL_EMPTY)
    {
        return HAL_EMPTY;
    }
    else
    {
        return PRG_INTEGRITY;
    }
}

ErrorCode topology_store_load(const uint8_t **payload, TopologyStoreTicket *ticket)
{
    if (!payload || !ticket)
    {
        return SYS_INVALID_VALUE;
    }
    *payload = NULL;
    memset(ticket, 0, sizeof *ticket);
    const uint8_t *bytes;
    ErrorCode err = mapping(&bytes);
    if (err != ERR_OK)
    {
        return err;
    }
    err = selectBank(bytes, ticket);
    if (err == ERR_OK)
    {
        *payload = bytes + ticket->bank * BANK_SIZE + HEADER_SIZE;
    }
    return err;
}

static ErrorCode prepare(const uint8_t *payload, uint32_t length, uint32_t version,
                         TopologyStoreTicket *ticket, uint8_t repair)
{
    if (!payload || !ticket || !length || length > TOPOLOGY_STORE_MAX_PAYLOAD)
    {
        return SYS_INVALID_VALUE;
    }
    const uint8_t *bytes;
    ErrorCode err = mapping(&bytes);
    if (err != ERR_OK)
    {
        return err;
    }
    TopologyStoreTicket current;
    err = selectBank(bytes, &current);
    if (err != ERR_OK && err != HAL_EMPTY && !(repair && err == PRG_INTEGRITY))
    {
        return err;
    }
    uint8_t repairing = err == PRG_INTEGRITY;
    /* Input must be an owned RAM encoding: erasing the inactive bank must not
     * invalidate a flash-backed payload (including a mapping of another bank). */
    uintptr_t address = (uintptr_t)payload;
    uintptr_t start = (uintptr_t)bytes;
    if (address >= start && address - start < 2 * BANK_SIZE)
    {
        return SYS_INVALID_VALUE;
    }
    uint8_t selectedBank;
    if (err == ERR_OK)
    {
        selectedBank = (uint8_t)(current.bank ^ 1);
    }
    else
    {
        selectedBank = 0;
    }
    uint32_t selectedGeneration;
    if (err == ERR_OK)
    {
        selectedGeneration = current.generation + 1;
    }
    else
    {
        selectedGeneration = 1;
    }
    TopologyStoreTicket next = {.bank = selectedBank,
                                .generation = selectedGeneration,
                                .version = version,
                                .length = length,
                                .checksum = crc32_update(0, payload, length),
                                .repair = repairing};
    uint8_t header[HEADER_SIZE] = {0};
    memcpy(header, "SBT2", 4);
    write32(header + 4, 1);
    write32(header + 8, next.generation);
    write32(header + 12, version);
    write32(header + 16, length);
    write32(header + 20, next.checksum);
    write32(header + 28, crc32_update(0, header, 28));
    uint32_t offset = next.bank * BANK_SIZE;
    err = hal_storage_erase(PARTITION_TOPOLOGY, offset, BANK_SIZE);
    if (err == ERR_OK)
    {
        err = hal_storage_write(PARTITION_TOPOLOGY, offset, header, sizeof header);
    }
    if (err == ERR_OK)
    {
        err = hal_storage_write(PARTITION_TOPOLOGY, offset + HEADER_SIZE, payload, length);
    }
    if (err == ERR_OK)
    {
        err = mapping(&bytes);
    }
    TopologyStoreTicket verified;
    if (err == ERR_OK)
    {
        err = inspect(bytes, next.bank, 0, &verified);
    }
    if (err == ERR_OK)
    {
        *ticket = next;
    }
    return err;
}

ErrorCode topology_store_prepare(const uint8_t *payload, uint32_t length, uint32_t version,
                                 TopologyStoreTicket *ticket)
{
    return prepare(payload, length, version, ticket, 0);
}

ErrorCode topology_store_prepare_repair(const uint8_t *payload, uint32_t length, uint32_t version,
                                        TopologyStoreTicket *ticket)
{
    return prepare(payload, length, version, ticket, 1);
}

static int same(const TopologyStoreTicket *a, const TopologyStoreTicket *b)
{
    return a->bank == b->bank && a->generation == b->generation && a->version == b->version &&
           a->length == b->length && a->checksum == b->checksum;
}

ErrorCode topology_store_commit(const TopologyStoreTicket *ticket)
{
    if (!ticket || ticket->bank > 1)
    {
        return SYS_INVALID_VALUE;
    }
    const uint8_t *bytes;
    ErrorCode err = mapping(&bytes);
    if (err != ERR_OK)
    {
        return err;
    }
    TopologyStoreTicket verified;
    TopologyStoreTicket current;
    /* Repeated commit is harmless, but a stale ticket can never select an old
     * bank after a newer transaction committed. */
    ErrorCode selected = selectBank(bytes, &current);
    if (selected == ERR_OK && same(ticket, &current))
    {
        return ERR_OK;
    }
    if (selected != ERR_OK && selected != HAL_EMPTY &&
        !(selected == PRG_INTEGRITY && ticket->repair && ticket->generation == 1))
    {
        return selected;
    }
    if (selected == ERR_OK && ticket->repair)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (selected == ERR_OK &&
        (ticket->bank == current.bank || ticket->generation != current.generation + 1))
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (selected == HAL_EMPTY && ticket->generation != 1)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    err = inspect(bytes, ticket->bank, 0, &verified);
    if (err != ERR_OK)
    {
        return err;
    }
    if (!same(ticket, &verified))
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    uint8_t footer[16];
    memcpy(footer, "TCMT", 4);
    write32(footer + 4, ticket->generation);
    write32(footer + 8, read32(bytes + ticket->bank * BANK_SIZE + 28));
    write32(footer + 12, crc32_update(0, footer, 12));
    err = hal_storage_write(
        PARTITION_TOPOLOGY, ticket->bank * BANK_SIZE + FOOTER_OFFSET, footer, sizeof footer);
    if (err == ERR_OK)
    {
        err = mapping(&bytes);
    }
    if (err == ERR_OK)
    {
        err = inspect(bytes, ticket->bank, 1, &verified);
    }
    return err;
}
