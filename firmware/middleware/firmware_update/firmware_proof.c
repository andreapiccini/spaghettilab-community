#include <string.h>
#include "firmware_proof.h"
#include "crc32.h"
#include "error_codes.h"

enum
{
    PROOF_ABSENT,
    PROOF_WAIT,
    PROOF_HASH,
    PROOF_READY,
    PROOF_FAILED
};

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void put32(uint8_t *p, uint32_t x)
{
    for (unsigned i = 0; i < 4; i++)
    {
        p[i] = (uint8_t)(x >> (8 * i));
    }
}

ErrorCode firmware_proof_encode(const FirmwareWriter *w, uint8_t record[FW_PROOF_RECORD_BYTES])
{
    if (!w || !record)
    {
        return HAL_INVALID_PARAM;
    }
    if (w->state != FW_WRITER_VERIFIED || !w->size || w->size > FIRMWARE_SLOT_BYTES)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    ErrorCode err = hal_boot_info(&slot, &trial, &failed);
    if (err != ERR_OK)
    {
        return err;
    }
    int conditionMatches;
    conditionMatches = (slot > 1) != 0;
    if (!conditionMatches)
    {
        conditionMatches = (trial) != 0;
    }
    if (!conditionMatches)
    {
        conditionMatches = (w->slot != (slot ^ 1u)) != 0;
    }
    if (!conditionMatches)
    {
        if (w->slot)
        {
            conditionMatches = (w->partition != (PARTITION_FW_1)) != 0;
        }
        else
        {
            conditionMatches = (w->partition != (PARTITION_FW_0)) != 0;
        }
    }
    if (conditionMatches)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    memset(record, 0, FW_PROOF_RECORD_BYTES);
    memcpy(record, "FWC1", 4);
    record[4] = w->slot;
    put32(record + 8, w->size);
    memcpy(record + 12, w->expected, 32);
    put32(record + 44, crc32_update(0, record, 44));
    return ERR_OK;
}

ErrorCode firmwareProofSave(const FirmwareWriter *w)
{
    uint8_t record[FW_PROOF_RECORD_BYTES];
    ErrorCode err = firmware_proof_encode(w, record);
    if (err == ERR_OK)
    {
        return hal_kv_set(FW_PROOF_KEY, record, sizeof record);
    }
    else
    {
        return err;
    }
}

ErrorCode firmware_proof_init(FirmwareProof *p)
{
    if (!p)
    {
        return HAL_INVALID_PARAM;
    }
    memset(p, 0, sizeof *p);
    uint8_t record[FW_PROOF_RECORD_BYTES];
    uint16_t size = 0;
    ErrorCode err = hal_kv_get(FW_PROOF_KEY, record, sizeof record, &size);
    if (err == HAL_UNKNOWN_ID || err == HAL_INVALID_PARAM)
    {
        return ERR_OK;
    }
    if (err != ERR_OK)
    {
        return err;
    }
    if (size != sizeof record || memcmp(record, "FWC1", 4) || record[4] > 1 || record[5] ||
        record[6] || record[7] || get32(record + 44) != crc32_update(0, record, 44))
    {
        return ERR_OK;
    }
    p->size = get32(record + 8);
    if (!p->size || p->size > FIRMWARE_SLOT_BYTES)
    {
        p->size = 0;
        return ERR_OK;
    }
    p->slot = record[4];
    memcpy(p->expected, record + 12, 32);
    p->state = PROOF_WAIT;
    return ERR_OK;
}

uint8_t firmware_proof_needs_round(const FirmwareProof *p)
{
    return p && (p->state == PROOF_WAIT || p->state == PROOF_HASH);
}

ErrorCode firmware_proof_round(FirmwareProof *p, uint8_t healthy)
{
    if (!p)
    {
        return HAL_INVALID_PARAM;
    }
    if (p->state == PROOF_ABSENT)
    {
        return HAL_BUSY;
    }
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    ErrorCode err = hal_boot_info(&slot, &trial, &failed);
    if (err != ERR_OK)
    {
        return err;
    }
    if (!healthy || trial || slot != p->slot)
    {
        return HAL_BUSY;
    }
    if (p->state == PROOF_READY)
    {
        return ERR_OK;
    }
    if (p->state == PROOF_FAILED)
    {
        return p->error;
    }
    if (p->state == PROOF_WAIT)
    {
        sha256_init(&p->sha);
        p->offset = 0;
        p->state = PROOF_HASH;
    }
    uint8_t bytes[256];
    uint32_t budget = 4096;

    while (p->offset < p->size && budget)
    {
        uint32_t n = p->size - p->offset;
        if (n > sizeof bytes)
        {
            n = sizeof bytes;
        }
        PartitionId selectedPart;
        if (slot)
        {
            selectedPart = PARTITION_FW_1;
        }
        else
        {
            selectedPart = PARTITION_FW_0;
        }
        err = hal_storage_read(selectedPart, p->offset, bytes, n);
        if (err != ERR_OK)
        {
            p->error = err;
            p->state = PROOF_FAILED;
            return err;
        }
        sha256_update(&p->sha, bytes, n);
        p->offset += n;
        budget -= n;
    }
    if (p->offset < p->size)
    {
        return HAL_BUSY;
    }
    uint8_t digest[32];
    sha256_final(&p->sha, digest);
    if (memcmp(digest, p->expected, 32))
    {
        p->error = FW_INVALID_IMAGE;
        p->state = PROOF_FAILED;
        return p->error;
    }
    p->state = PROOF_READY;
    return ERR_OK;
}

ErrorCode firmware_proof_query(const FirmwareProof *p, const FirmwareManifest *image,
                               uint8_t output[36])
{
    if (!p || !image || !output)
    {
        return HAL_INVALID_PARAM;
    }
    if (p->state == PROOF_ABSENT || p->size != image->size ||
        memcmp(p->expected, image->sha256, 32))
    {
        return HAL_BUSY;
    }
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    ErrorCode err = hal_boot_info(&slot, &trial, &failed);
    if (err != ERR_OK)
    {
        return err;
    }
    if (trial || slot != p->slot)
    {
        return HAL_BUSY;
    }
    if (p->state == PROOF_FAILED)
    {
        return p->error;
    }
    if (p->state != PROOF_READY)
    {
        return HAL_BUSY;
    }
    put32(output, p->size);
    memcpy(output + 4, p->expected, 32);
    return ERR_OK;
}
