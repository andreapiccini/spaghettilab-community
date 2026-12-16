/** SYS-03: execute the real demo-only blocking syscall, with native workers.
 * Do not join the deliberately stuck Runtime; process exit models MCU reset. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <time.h>
#include "entry.h"
#include "health_supervisor.h"
#include "sim_control.h"
#include "error_codes.h"
int main(void)
{
    sim_reset();static uint8_t power[16];power[8]=6;power[9]=0x40;
    sim_add_i2c_word_device(BUS_I2C_INTERNAL,0x40,power,sizeof power);sim_add_backbone_expanders();
    firmware_start();uint64_t deadline=hal_time_us()+2000000;
    while(hal_time_us()<deadline && !sim_restart_requested()) {
        struct timespec delay={0,1000000};nanosleep(&delay,NULL);
    }
    HealthResetCause cause;
    if(!sim_restart_requested() || health_supervisor_peek_reset(&cause)!=ERR_OK ||
       cause.part!=PART_RUNTIME || cause.cause!=SYS_WATCHDOG || !cause.isolated)return 1;
    puts("Demo-only 0xFFF0 stalls Runtime; Safety/System verify isolation and request reset");return 0;
}
