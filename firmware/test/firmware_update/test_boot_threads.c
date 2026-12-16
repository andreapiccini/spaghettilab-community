/** FW-02: native independent boot timer and actual concurrent startup. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "entry.h"
#include "hal_storage.h"
#include "hal_system.h"
#include "hal_platform_services.h"
#include "mode_manager.h"
#include "sim_control.h"
#include "error_codes.h"
static void delay_us(unsigned us)
{struct timespec t={us/1000000u,(long)(us%1000000u)*1000};nanosleep(&t,NULL);}
static int failed(int stage)
{fprintf(stderr,"Native firmware boot failed at stage %d\n",stage);sim_reset();return stage;}
int main(void)
{
    sim_reset();
    if(hal_boot_slot(1,0)!=ERR_OK)return failed(1);
    sim_restart();
    uint8_t slot,trial,prior_failed;
    if(hal_boot_info(&slot,&trial,&prior_failed)!=ERR_OK||slot!=1||!trial||prior_failed)return failed(13);
    /* No queue/context/firmware initialization may be needed for expiry. */
    if(hal_boot_guard_start(100)!=ERR_OK)return failed(2);
    delay_us(60000);if(sim_restart_requested())return failed(3);
    if(hal_boot_guard_start(100)!=ERR_OK)return failed(4);
    uint64_t deadline=hal_time_us()+1000000;
    while(!sim_restart_requested()&&hal_time_us()<deadline)delay_us(1000);
    if(!sim_restart_requested())return failed(5);
    sim_restart();
    if(hal_boot_info(&slot,&trial,&prior_failed)!=ERR_OK||slot||trial||!prior_failed)return failed(6);
    sim_reset();if(hal_boot_slot(1,1)!=ERR_OK)return failed(7);sim_restart();
    static uint8_t power[16];power[4]=0x0a;power[5]=0x50;power[8]=6;power[9]=0x40;
    if(sim_add_i2c_word_device(BUS_I2C_INTERNAL,0x40,power,sizeof power)!=ERR_OK)return failed(8);
    sim_add_backbone_expanders();firmware_start();
    deadline=hal_time_us()+2000000;
    do {
        if(hal_boot_info(&slot,&trial,&prior_failed)!=ERR_OK)return failed(9);
        if(!trial)break;delay_us(1000);
    }while(hal_time_us()<deadline);
    BoardMode mode;
    if(slot!=1||trial||prior_failed||mode_manager_current(&mode)!=ERR_OK||mode!=BOARD_MODE_IDLE)return failed(10);
    for(unsigned id=0;id<CONTEXT_COUNT;id++)if(!sim_context_created((ContextId)id))return failed(11);
    delay_us(100000);if(sim_restart_requested()||sim_watchdog_fired())return failed(12);
    sim_reset();puts("Native trial timer expires without firmware contexts; complete concurrent startup confirms without USB.");
    return 0;
}
