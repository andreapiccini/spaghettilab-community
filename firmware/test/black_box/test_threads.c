/** LOG-02: concurrent logging/levels/reads, sequence wrap and factory clear. */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include "diagnostics.h"
#include "hal_storage.h"
#include "sim_control.h"
#include "system_tables.h"
#include "error_codes.h"
static atomic_uchar reading;
static atomic_uchar failed;
static unsigned iterations;

static void *writer(void *arg)
{
    uint32_t id = (uint32_t)(uintptr_t)arg;

    for (unsigned n = 0; n < iterations; ++n)
    {
        int32_t value = (int32_t)((id << 24) | n);
        diagnostics_log(LOG_INFO, LOG_SOURCE_SYSTEM, 0x8001, value, ~value);
    }
    return NULL;
}

static void *reader(void *arg)
{
    (void)arg;
    uint32_t from = 0;

    while (atomic_load(&reading))
    {
        LogRecord records[32];
        uint16_t count;
        uint32_t next;
        if (diagnostics_read(from, records, 32, &count, &next) != ERR_OK)
        {
            atomic_store(&failed, 1);
            break;
        }

        for (unsigned i = 0; i < count; ++i)
        {
            if (records[i].arg1 != ~records[i].arg0)
            {
                atomic_store(&failed, 1);
            }
        }
        from = next;
        struct timespec t = {0, 100000};
        nanosleep(&t, NULL);
    }
    return NULL;
}

static void *levels(void *arg)
{
    (void)arg;

    for (unsigned n = 0; n < 20000; ++n)
    {
        int conditionMatches;
        if (n & 1)
        {
            conditionMatches = (diagnostics_set_level(LOG_SOURCE_SYSTEM, LOG_INFO) != ERR_OK) != 0;
        }
        else
        {
            conditionMatches = (diagnostics_set_level(LOG_SOURCE_SYSTEM, LOG_DEBUG) != ERR_OK) != 0;
        }
        if (conditionMatches)
        {
            atomic_store(&failed, 1);
        }
    }
    return NULL;
}

int main(void)
{
    simReset();
    if (diagnostics_init(5) != ERR_OK)
    {
        return 1;
    }
    pthread_t workers[4];
    pthread_t observer;
    pthread_t editor;
    iterations = 20000;
    atomic_store(&reading, 1);
    if (pthread_create(&observer, NULL, reader, NULL) ||
        pthread_create(&editor, NULL, levels, NULL))
    {
        return 2;
    }

    for (unsigned i = 0; i < 4; ++i)
    {
        if (pthread_create(&workers[i], NULL, writer, (void *)(uintptr_t)i))
        {
            return 3;
        }
    }

    for (unsigned i = 0; i < 4; ++i)
    {
        pthread_join(workers[i], NULL);
    }
    pthread_join(editor, NULL);
    atomic_store(&reading, 0);
    pthread_join(observer, NULL);
    if (atomic_load(&failed))
    {
        return 4;
    }
    simSetResetReason(RESET_CRASH);
    simRestart();
    if (diagnostics_init(6) != ERR_OK)
    {
        return 5;
    }
    LogRecord records[200];
    uint16_t count;
    BlackBoxInfo info;
    if (diagnostics_read_black_box_page(0, records, 200, &count, &info) != ERR_OK || count != 200)
    {
        return 6;
    }

    for (unsigned i = 0; i < count; ++i)
    {
        if (records[i].arg1 != ~records[i].arg0 ||
            (i && records[i].time_ms < records[i - 1].time_ms))
        {
            return 7;
        }
    }
    iterations = 10000;

    for (unsigned i = 0; i < 4; ++i)
    {
        if (pthread_create(&workers[i], NULL, writer, (void *)(uintptr_t)i))
        {
            return 8;
        }
    }
    if (diagnostics_retained_clear() != ERR_OK)
    {
        return 9;
    }

    for (unsigned i = 0; i < 4; ++i)
    {
        pthread_join(workers[i], NULL);
    }
    uint8_t *zone;
    uint32_t size;
    if (hal_retained(&zone, &size) != ERR_OK)
    {
        return 10;
    }

    for (unsigned i = 0; i < size; ++i)
    {
        if (zone[i])
        {
            return 11;
        }
    }
    simReset();
    puts("Concurrent log/level/read, RTC sequence wrap and factory clear passed");
    return 0;
}
