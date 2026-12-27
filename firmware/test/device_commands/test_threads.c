/** DEV-02: actual POSIX clock/queue waits and a parallel registry reader. */
#define _POSIX_C_SOURCE 200809L
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>
#include "device_registry.h"
#include "interpreter.h"
#include "scheduler.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "sim_control.h"
#include "error_codes.h"
#include "device_commands_sbp.h"
#include "device_commands_slow_sbp.h"
static atomic_uint failed;
static atomic_uint reads;

static void reader(void)
{
    DeviceEntry e;
    if (device_registry_entry(0, &e) != ERR_OK || e.device_id != 7 || !e.local)
    {
        atomic_store(&failed, 1);
    }
    else
    {
        for (unsigned i = 0; i < 4; ++i)
        {
            if (e.commands[i].token &&
                (e.commands[i].command != 1 || (e.commands[i].token & 31) != e.instance))
            {
                atomic_store(&failed, 1);
            }
        }
    }
    atomic_fetch_add(&reads, 1);
}

static uint16_t u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t u32(const uint8_t *p)
{
    return p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int execute(const uint8_t *bytes, uint32_t size, int slow)
{
    simReset();
    atomic_store(&failed, 0);
    atomic_store(&reads, 0);
    diagnostics_init(0);
    internal_bus_init();
    interpreter_init();
    scheduler_init(NULL);
    device_registry_init();
    HalQueue *queue;
    hal_queue_create(1, sizeof(HalCompletion), &queue);
    device_registry_bind_queue(queue);
    if (interpreter_load(bytes, size) != ERR_OK)
    {
        return 0;
    }
    const uint8_t *index = bytes + 16 + 6 * 8;
    device_registry_load_commands(bytes + u32(index), u16(index + 4));
    DeviceDescription d = {.device_id = 7,
                           .class_id = 0x1234,
                           .driver_chapter = 1,
                           .bus = 0xff,
                           .address = 0xffff,
                           .rows = {0xff, 0xff, 0xff}};
    if (device_registry_build(&d, 1, 42) != ERR_OK)
    {
        return 0;
    }
    uint8_t pt;
    interpreter_add_instance(1, 7, &pt);
    device_registry_set_instance(7, pt);
    uint8_t local;
    internal_bus_declare(
        0x500, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_PROTOTHREAD(0), 0, 0, &local);
    if (hal_context_create(reader, CONTEXT_SYSTEM, GROUP_SYSTEM, 2, 8192) != ERR_OK)
    {
        return 0;
    }
    uint64_t deadline = hal_time_us() + 2000000;
    int done = 0;

    while (hal_time_us() < deadline)
    {
        HalCompletion c;

        while (hal_queue_receive(queue, &c, 0) == ERR_OK)
        {
            if (c.operation_id)
            {
                scheduler_operation_done(c.operation_id, c.status, c.length);
            }
        }
        device_registry_round();
        scheduler_round();
        device_registry_round();
        ProtothreadContext *caller;
        interpreter_context(0, &caller);
        if (caller->state == PT_DONE)
        {
            if (slow)
            {
                done = caller->locals[0] == IO_TIMEOUT && caller->locals[1] == 0 &&
                       caller->locals[2] == ERR_OK && caller->locals[3] == 223;
            }
            else
            {
                done = caller->locals[0] == ERR_OK && caller->locals[1] == 123456790;
            }
            break;
        }
        struct timespec delay = {0, 100000};
        nanosleep(&delay, NULL);
    }
    scheduler_stop_all();
    simReset();
    return done && !atomic_load(&failed) && atomic_load(&reads) > 0;
}

int main(void)
{
    if (!execute(device_commands_sbp, sizeof device_commands_sbp, 0) ||
        !execute(device_commands_slow_sbp, sizeof device_commands_slow_sbp, 1))
    {
        return 1;
    }
    puts("POSIX device-command handoff, late-reply isolation and concurrent snapshots passed");
    return 0;
}
