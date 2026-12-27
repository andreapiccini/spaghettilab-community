/** HAL-10 diagnostics: validate ranges before modifying persistent storage. */
#include <stdio.h>
#include <string.h>
#include "bench.h"
#include "bench_number.h"
#include "hal_storage.h"
#include "hal_system.h"
#define SECTOR_BYTES 4096u
#define RETAINED_TEXT_MAX 250u

ErrorCode benchKvSet(int argc, char **argv)
{
    uint32_t key;
    uint32_t value;
    if (argc != 3 || bench_number(argv[1], UINT16_MAX, &key) ||
        bench_number(argv[2], UINT32_MAX, &value))
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t data[4] = {
        value & 255,
        (value >> 8) & 255,
        (value >> 16) & 255,
        value >> 24,
    };
    return hal_kv_set((uint16_t)key, data, sizeof data);
}

ErrorCode benchKvGet(int argc, char **argv)
{
    uint32_t key;
    if (argc != 2 || bench_number(argv[1], UINT16_MAX, &key))
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t data[64];
    uint16_t len = 0;
    ErrorCode err = hal_kv_get((uint16_t)key, data, sizeof data, &len);
    if (err != ERR_OK)
    {
        return err;
    }
    if (len > sizeof data)
    {
        return HAL_IO;
    }
    uint32_t value = 0;

    for (unsigned i = 0; i < 4 && i < len; ++i)
    {
        value |= (uint32_t)data[i] << (8 * i);
    }
    printf("%lu (%u bytes)\n", (unsigned long)value, len);
    return ERR_OK;
}

/* Destructive diagnostic: erase exactly the sectors intersecting the text.
 * Preflight the complete erase range with a read, without remapping partitions
 * or changing live mapping ownership. Erase/write failures are not atomic. */
ErrorCode benchPartWrite(int argc, char **argv)
{
    uint32_t part;
    uint32_t offset;
    if (argc != 4 || bench_number(argv[1], PARTITION_FW_1, &part) ||
        bench_number(argv[2], UINT32_MAX, &offset))
    {
        return HAL_INVALID_PARAM;
    }
    size_t n = strlen(argv[3]);
    if (!n || n > UINT32_MAX)
    {
        return HAL_INVALID_PARAM;
    }
    uint64_t end = (uint64_t)offset + n;
    uint64_t eraseEnd = (end + SECTOR_BYTES - 1) & ~(uint64_t)(SECTOR_BYTES - 1);
    if (eraseEnd > UINT32_MAX)
    {
        return HAL_INVALID_PARAM;
    }
    uint32_t eraseStart = offset & ~(SECTOR_BYTES - 1);
    uint8_t probe;
    ErrorCode err = hal_storage_read((PartitionId)part, (uint32_t)eraseEnd - 1, &probe, 1);
    if (err != ERR_OK)
    {
        return err;
    }
    err = hal_storage_erase((PartitionId)part, eraseStart, (uint32_t)eraseEnd - eraseStart);
    if (err != ERR_OK)
    {
        return err;
    }
    return hal_storage_write((PartitionId)part, offset, (const uint8_t *)argv[3], (uint32_t)n);
}

ErrorCode benchPartRead(int argc, char **argv)
{
    uint32_t part;
    uint32_t offset;
    uint32_t n;
    if (argc != 4 || bench_number(argv[1], PARTITION_FW_1, &part) ||
        bench_number(argv[2], UINT32_MAX, &offset) || bench_number(argv[3], 64, &n))
    {
        return HAL_INVALID_PARAM;
    }
    char text[65] = {0};
    ErrorCode err = hal_storage_read((PartitionId)part, offset, (uint8_t *)text, n);
    if (err == ERR_OK)
    {
        printf("%s\n", text);
    }
    return err;
}

ErrorCode benchBootInfo(int argc, char **argv)
{
    (void)argv;
    if (argc != 1)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    ErrorCode err = hal_boot_info(&slot, &trial, &failed);
    if (err == ERR_OK)
    {
        printf("slot %u trial %u last_trial_failed %u\n", slot, trial, failed);
    }
    return err;
}

ErrorCode benchRetainedWrite(int argc, char **argv)
{
    if (argc != 2)
    {
        return HAL_INVALID_PARAM;
    }
    size_t n = strlen(argv[1]);
    if (n > RETAINED_TEXT_MAX)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t *zone = NULL;
    uint32_t size = 0;
    ErrorCode err = hal_retained(&zone, &size);
    if (err != ERR_OK)
    {
        return err;
    }
    if (!zone || !size)
    {
        return HAL_IO;
    }
    if (n >= size)
    {
        return HAL_INVALID_PARAM;
    }
    memcpy(zone + 1, argv[1], n);
    zone[0] = (uint8_t)n;
    return ERR_OK;
}

ErrorCode benchRetainedRead(int argc, char **argv)
{
    (void)argv;
    if (argc != 1)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t *zone = NULL;
    uint32_t size = 0;
    ErrorCode err = hal_retained(&zone, &size);
    if (err != ERR_OK)
    {
        return err;
    }
    if (!zone || !size)
    {
        return HAL_IO;
    }
    if (zone[0] > RETAINED_TEXT_MAX || zone[0] >= size)
    {
        return HAL_IO;
    }
    printf("%.*s\n", zone[0], (const char *)zone + 1);
    return ERR_OK;
}
