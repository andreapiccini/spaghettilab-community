/** DEV-01: Runtime rebuilds while a different context reads whole snapshots. */
#define _POSIX_C_SOURCE 200809L
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>
#include "device_registry.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "sim_control.h"
#include "error_codes.h"
static atomic_uint reads;
static atomic_uint failed;

static void reader(void)
{
    unsigned n = atomic_fetch_add(&reads, 1);
    DeviceEntry entry;
    if (device_registry_entry((uint8_t)(n % 32), &entry) != ERR_OK ||
        entry.class_id != (uint16_t)(entry.device_id ^ 0x5a5a) || !entry.local || entry.board != 42)
    {
        atomic_store(&failed, 1);
    }
}

static int build(unsigned generation)
{
    DeviceDescription devices[32];

    for (unsigned i = 0; i < 32; ++i)
    {
        uint16_t id = (uint16_t)(generation * 32 + i);
        devices[i] = (DeviceDescription){.device_id = id,
                                         .class_id = (uint16_t)(id ^ 0x5a5a),
                                         .driver_chapter = 1,
                                         .bus = 0xff,
                                         .address = 0xffff,
                                         .rows = {0xff, 0xff, 0xff}};
    }
    return device_registry_build(devices, 32, 42) == ERR_OK;
}

int main(void)
{
    simReset();
    internal_bus_init();
    device_registry_init();
    atomic_store(&reads, 0);
    atomic_store(&failed, 0);
    if (!build(0) || hal_context_create(reader, CONTEXT_SYSTEM, GROUP_SYSTEM, 2, 8192) != ERR_OK)
    {
        return 1;
    }

    for (unsigned n = 1; n < 100; ++n)
    {
        if (!build(n))
        {
            return 1;
        }
        struct timespec delay = {0, 100000};
        nanosleep(&delay, NULL);
    }
    uint64_t deadline = hal_time_us() + 1000000;

    while (atomic_load(&reads) < 1000 && hal_time_us() < deadline)
    {
        struct timespec delay = {0, 100000};
        nanosleep(&delay, NULL);
    }
    simReset();
    unsigned bad = atomic_load(&failed);
    unsigned count = atomic_load(&reads);
    if (bad || count < 1000)
    {
        return 1;
    }
    puts("Concurrent registry rebuild and locked metadata snapshots passed");
    return 0;
}
