/** Native workers: concurrent heartbeat snapshots and failed Runtime cleanup. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <time.h>
#include "entry.h"
#include "health_supervisor.h"
#include "sim_control.h"
#include "error_codes.h"
static void delay(void) {struct timespec t={0,1000000};nanosleep(&t,NULL);}
int main(void)
{
    sim_reset();uint8_t power[16]={0};power[8]=6;power[9]=0x40;
    sim_add_i2c_word_device(BUS_I2C_INTERNAL,0x40,power,sizeof power);sim_add_backbone_expanders();
    firmware_start();uint64_t deadline=hal_time_us()+2200000;
    while(hal_time_us()<deadline && !sim_restart_requested())delay();
    if(sim_restart_requested() || sim_watchdog_fired()) {sim_reset();return 1;}
    sim_context_pause(CONTEXT_RUNTIME,1);deadline=hal_time_us()+2000000;
    while(hal_time_us()<deadline && !sim_restart_requested())delay();
    /* Stop all writers before inspecting the retained capsule. */
    if(!sim_restart_requested()) {sim_reset();return 2;}
    sim_restart();HealthResetCause cause;
    int failed=health_supervisor_peek_reset(&cause)!=ERR_OK || cause.cause!=SYS_WATCHDOG ||
        cause.part!=PART_RUNTIME || !cause.isolated || cause.cleanup_error!=ERR_OK;
    sim_reset();if(failed)return 3;
    puts("Concurrent entry heartbeats and verified Runtime-stall shutdown passed");return 0;
}
