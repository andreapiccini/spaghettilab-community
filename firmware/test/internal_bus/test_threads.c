/** Actual POSIX mutex/log/bus paths; no synthetic clock or HAL completions. */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "internal_bus.h"
#include "diagnostics.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "system_tables.h"
#include "error_codes.h"
#define OWNER LOG_SOURCE_SYSTEM
#define EVENT_NET 0x3000
#define VALUE_NET 0x3001
static atomic_uint ready;
static atomic_uint start;
static atomic_uint errors;
static unsigned producerMode;
static unsigned action_count;
static ErrorCode nested;

static void action(uint8_t local, const Event *event)
{
    (void)local;
    ++action_count;
    nested = internal_bus_publish(VALUE_NET, OWNER, event->data, event->len);
}

static void *producer(void *arg)
{
    unsigned who = *(unsigned *)arg;
    atomic_fetch_add(&ready, 1);

    while (!atomic_load_explicit(&start, memory_order_acquire))
    {
        sched_yield();
    }
    unsigned count;
    if (producerMode)
    {
        count = 100;
    }
    else
    {
        count = 250;
    }

    for (unsigned n = 0; n < count; ++n)
    {
        if (!producerMode)
        {
            diagnostics_log(LOG_INFO, LOG_SOURCE_SYSTEM, 0xf001, (int32_t)who, (int32_t)n);
        }
        else
        {
            uint32_t value = (who << 16) | n;
            if (internal_bus_publish(EVENT_NET, OWNER, (const uint8_t *)&value, 4) != ERR_OK)
            {
                atomic_fetch_add(&errors, 1);
            }
        }
    }
    return NULL;
}

static int producers(unsigned count, unsigned mode)
{
    pthread_t threads[4];
    unsigned ids[4];
    producerMode = mode;
    atomic_store(&ready, 0);
    atomic_store(&start, 0);
    atomic_store(&errors, 0);

    for (unsigned i = 0; i < count; ++i)
    {
        ids[i] = i;
        if (pthread_create(&threads[i], NULL, producer, &ids[i]))
        {
            atomic_store(&start, 1);

            for (unsigned n = 0; n < i; ++n)
            {
                if (pthread_join(threads[n], NULL))
                {
                    _Exit(20);
                }
            }
            return 0;
        }
    }
    uint64_t deadline = hal_time_us() + 2000000;

    while (atomic_load(&ready) != count && hal_time_us() < deadline)
    {
        struct timespec t = {0, 1000000};
        nanosleep(&t, NULL);
    }
    int allReady = atomic_load(&ready) == count;
    atomic_store_explicit(&start, 1, memory_order_release);

    for (unsigned i = 0; i < count; ++i)
    {
        if (pthread_join(threads[i], NULL))
        {
            _Exit(20);
        }
    }
    return allReady && !atomic_load(&errors);
}

static int modules(void)
{
    simReset();
    return diagnostics_init(0) == ERR_OK && internal_bus_init() == ERR_OK;
}

static int failure(int stage)
{
    fprintf(stderr, "Native bus/log contract failed at stage %d\n", stage);
    simReset();
    return stage;
}

int main(void)
{
    uint8_t local;
    uint8_t subscriber;
    uint8_t data[8];
    uint8_t length;
    uint64_t time;
    Quality quality;
    if (!modules())
    {
        return failure(1);
    }
    if (internal_bus_declare(
            EVENT_NET, TOPIC_KIND_EVENT, TOPIC_FORMAT_INT, UNIT_NONE, OWNER, 0, 0, &local) !=
            ERR_OK ||
        internal_bus_declare(
            VALUE_NET, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, UNIT_NONE, OWNER, 0, 0, &local) !=
            ERR_OK ||
        internal_bus_add_subscriber(OWNER, SUBSCRIBER_SYSTEM_ACTION, action, &subscriber) !=
            ERR_OK ||
        internal_bus_subscribe(EVENT_NET, subscriber, NULL) != ERR_OK)
    {
        return failure(2);
    }
    int32_t value = 42;
    action_count = 0;
    nested = HAL_IO;
    if (internal_bus_publish(EVENT_NET, OWNER, (const uint8_t *)&value, 4) != ERR_OK ||
        action_count != 1 || nested != ERR_OK ||
        internal_bus_read(VALUE_NET, data, &length, &time, &quality) != ERR_OK || length != 4 ||
        memcmp(data, &value, 4))
    {
        return failure(3);
    }
    if (!modules() || !producers(4, 0))
    {
        return failure(4);
    }
    static LogRecord records[1000];
    static uint8_t seen[4][250];
    uint16_t count;
    uint32_t next;
    uint32_t lost;
    if (diagnostics_read(0, records, 1000, &count, &next) != ERR_OK || count != 1000 ||
        next != 1000 || diagnostics_lost(&lost) != ERR_OK || lost)
    {
        return failure(5);
    }

    for (unsigned i = 0; i < 1000; ++i)
    {
        LogRecord *r = &records[i];
        if (r->arg0 < 0 || r->arg0 >= 4 || r->arg1 < 0 || r->arg1 >= 250 ||
            seen[r->arg0][r->arg1]++ || r->message_id != 0xf001 ||
            (i && r->time_ms < records[i - 1].time_ms))
        {
            return failure(6);
        }
    }
    if (!modules())
    {
        return failure(7);
    }
    if (internal_bus_declare(
            EVENT_NET, TOPIC_KIND_EVENT, TOPIC_FORMAT_INT, UNIT_NONE, OWNER, 0, 0, &local) !=
            ERR_OK ||
        internal_bus_add_subscriber(
            OWNER_PROTOTHREAD(0), SUBSCRIBER_PROTOTHREAD, NULL, &subscriber) != ERR_OK ||
        internal_bus_subscribe(EVENT_NET, subscriber, NULL) != ERR_OK || !producers(2, 1))
    {
        return failure(8);
    }
    uint16_t dropped;
    if (internal_bus_dropped(subscriber, &dropped) != ERR_OK || dropped != 192)
    {
        return failure(9);
    }
    Event event;

    for (unsigned i = 0; i < 8; ++i)
    {
        uint32_t word;
        if (internal_bus_next_event(subscriber, &event) != ERR_OK || event.len != 4 ||
            event.publication != 193 + i)
        {
            return failure(10);
        }
        memcpy(&word, event.data, 4);
        if ((word >> 16) > 1 || (word & 0xffff) >= 100)
        {
            return failure(11);
        }
    }
    if (internal_bus_next_event(subscriber, &event) != BUS_EMPTY)
    {
        return failure(12);
    }
    simReset();
    puts(
        "Native log:1000 unique ordered records; reentrant bus action; event FIFO193..200 and192 drops.");
    return 0;
}
