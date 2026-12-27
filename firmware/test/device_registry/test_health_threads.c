/** DEV-03: concurrent publications, real-clock stale detection and recovery. */
#define _POSIX_C_SOURCE 200809L
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>
#include "device_registry.h"
#include "internal_bus.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "error_codes.h"
static atomic_uint enabled;
static atomic_uint quiet;
static atomic_uint publishedCount;
static uint64_t nextPublish;

static void producer(void)
{
    if (!atomic_load(&enabled))
    {
        atomic_store(&quiet, 1);
    }
    else
    {
        atomic_store(&quiet, 0);
        if (hal_time_us() >= nextPublish)
        {
            const uint8_t bytes[4] = {
                42,
                0,
                0,
                0,
            };
            internal_bus_publish(0x600, OWNER_PROTOTHREAD(2), bytes, 4);
            nextPublish = hal_time_us() + 10000;
            atomic_fetch_add(&publishedCount, 1);
        }
    }
    struct timespec delay = {0, 100000};
    nanosleep(&delay, NULL);
}

static int waitState(DeviceState state, unsigned timeout_ms)
{
    uint64_t deadline = hal_time_us() + (uint64_t)timeout_ms * 1000;
    uint64_t nextQuality = 0;

    while (hal_time_us() < deadline)
    {
        if (hal_time_us() >= nextQuality)
        {
            internal_bus_check_quality();
            nextQuality = hal_time_us() + 100000;
        }
        device_registry_round();
        DeviceEntry entry;
        device_registry_entry(0, &entry);
        int conditionMatches;
        conditionMatches = (entry.state == state) != 0;
        if (conditionMatches)
        {
            if (state == DEVICE_ERROR)
            {
                conditionMatches = (entry.retries == 3) != 0;
            }
            else
            {
                conditionMatches = (entry.retries == 0) != 0;
            }
        }
        if (conditionMatches)
        {
            return 1;
        }
        struct timespec delay = {0, 1000000};
        nanosleep(&delay, NULL);
    }
    return 0;
}

int main(void)
{
    simReset();
    internal_bus_init();
    device_registry_init();
    HalQueue *queue;
    hal_queue_create(8, sizeof(HalCompletion), &queue);
    device_registry_bind_queue(queue);
    DeviceDescription d = {.device_id = 7,
                           .class_id = 0x1234,
                           .driver_chapter = 1,
                           .bus = 0xff,
                           .address = 0xffff,
                           .rows = {0xff, 0xff, 0xff},
                           .first_topic_network = 0x600,
                           .topic_count = 1};
    if (device_registry_build(&d, 1, 42) != ERR_OK)
    {
        return 1;
    }
    device_registry_set_instance(7, 2);
    uint8_t local;
    internal_bus_declare(
        0x600, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_PROTOTHREAD(2), 10, 0, &local);
    if (device_registry_resolve_topics() != ERR_OK || device_registry_watch_topics() != ERR_OK)
    {
        return 1;
    }
    device_registry_start();
    atomic_store(&enabled, 1);
    atomic_store(&quiet, 0);
    atomic_store(&publishedCount, 0);
    nextPublish = 0;
    if (hal_context_create(producer, CONTEXT_SYSTEM, GROUP_SYSTEM, 2, 8192) != ERR_OK ||
        !waitState(DEVICE_READY, 1000))
    {
        return 1;
    }
    atomic_store(&enabled, 0);
    uint64_t deadline = hal_time_us() + 1000000;

    while (!atomic_load(&quiet) && hal_time_us() < deadline)
    {
        struct timespec delay = {0, 1000000};
        nanosleep(&delay, NULL);
    }
    if (!atomic_load(&quiet) || !waitState(DEVICE_ERROR, 4500))
    {
        simReset();
        return 1;
    }
    atomic_store(&enabled, 1);
    if (!waitState(DEVICE_READY, 1000) || !atomic_load(&publishedCount))
    {
        simReset();
        return 1;
    }
    device_registry_cancel_all();
    simReset();
    puts("Concurrent device publication, stale retry exhaustion and fresh-value recovery passed");
    return 0;
}
