/** IO-03: Runtime on main thread, independent POSIX HAL completion engine. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <time.h>
#include "io_access.h"
#include "interpreter.h"
#include "scheduler.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "sim_control.h"
#include "error_codes.h"
#include "bus_threads_sbp.h"

int main(void)
{
    simReset();
    diagnostics_init(0);
    internal_bus_init();
    interpreter_init();
    scheduler_init(NULL);
    HalQueue *queue;
    hal_queue_create(1, sizeof(HalCompletion), &queue);
    io_access_init(queue);
    uint8_t regs[] = {
        0x12,
        0x34,
        0x56,
        0x78,
    };
    simAddI2cDevice(BUS_I2C_USER, 0x48, regs, sizeof regs);
    if (interpreter_load(bus_threads_sbp, sizeof bus_threads_sbp) != ERR_OK)
    {
        return 1;
    }
    scheduler_round();
    const HalCompletion wake = {0, ERR_OK, 0};
    hal_queue_send(queue, &wake);
    struct timespec delay = {0, 5000000};
    nanosleep(&delay, NULL); /* force backpressure */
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
        io_access_round();
        scheduler_round();
        ProtothreadContext *a;
        ProtothreadContext *b;
        ProtothreadContext *intruder;
        interpreter_context(0, &a);
        interpreter_context(1, &b);
        interpreter_context(2, &intruder);
        if (a->state == PT_DONE && b->state == PT_DONE)
        {
            done = a->locals[0] == ERR_OK && b->locals[0] == ERR_OK && a->locals[1] == 0x3412 &&
                   b->locals[1] == 0x3412 && intruder->state == PT_ERROR &&
                   intruder->error_code == IO_NOT_DECLARED && io_access_quiescent() == ERR_OK;
            break;
        }
        delay.tv_nsec = 100000;
        nanosleep(&delay, NULL);
    }
    scheduler_stop_all();
    simReset();
    if (!done)
    {
        return 1;
    }
    puts("Threaded bus completion, queue backpressure and SYSCALL arbitration retry passed");
    return 0;
}
