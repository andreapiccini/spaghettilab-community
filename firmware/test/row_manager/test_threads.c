/** ROW-02: actual safety/runtime threads, snapshot reads and fault isolation. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <time.h>
#include "entry.h"
#include "row_manager.h"
#include "safety_supervisor.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "internal_bus.h"
#include "system_tables.h"
#include "error_codes.h"
#include "row_services_sbp.h"
static int wait_state(RowState state)
{
    uint64_t deadline=hal_time_us()+2000000;
    while(hal_time_us()<deadline) {
        RowStatus row;
        if(row_manager_row_state(2,&row)==ERR_OK && row.state==state &&
           (state!=ROW_STATE_LOCKED || (row_manager_detach_status()==ERR_OK && sim_get_gates(2)==GATES_HIZ)))return 1;
        struct timespec delay={0,1000000};nanosleep(&delay,NULL);
    }
    return 0;
}
int main(void)
{
    sim_reset();
    uint8_t regs[16]={0};regs[4]=0x0a;regs[5]=0x50;regs[8]=6;regs[9]=0x40;
    sim_add_i2c_word_device(BUS_I2C_INTERNAL,0x40,regs,sizeof regs);sim_set_row_mv(2,3300);
    sim_add_backbone_expanders();firmware_start_package(row_services_sbp,sizeof row_services_sbp);
    if(!wait_state(ROW_STATE_CONNECTED) || sim_get_gates(2)!=GATES_VCC) {sim_reset();return 1;}
    if(safety_supervisor_vport(1)!=ERR_OK) {sim_reset();return 1;}
    sim_trigger_alert();
    if(sim_get_signal(SIGNAL_VPORT_EN)!=0 || !wait_state(ROW_STATE_LOCKED)) {sim_reset();return 1;}
    Intervention history;uint8_t count;
    if(safety_supervisor_history(&history,1,&count)!=ERR_OK || count!=1 || history.code!=SAF_SHORT_CIRCUIT) {sim_reset();return 1;}
    sim_reset();puts("Threaded row configuration and hardware-alert fault isolation passed");return 0;
}
