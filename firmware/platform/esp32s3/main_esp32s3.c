/**
 * @file main_esp32s3.c
 * @brief ESP-IDF entry point.
 *
 * Backlog: FND-04 (app_main), FND-07 (bench firmware when SBB_BENCH).
 */
#include "entry.h"
#include "hal_system.h"
#include "error_codes.h"

#if defined(SBB_BENCH) && defined(SBB_USB_ECHO)
#error "Bench console and binary USB echo are mutually exclusive"
#endif
#ifdef SBB_USB_ECHO
#include "usb_echo.h"
#include "hal_comm.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#endif
#ifdef SBB_BENCH
#include "bench.h"
#endif

void app_main(void)
{
    /* Arm before firmware_start: even its first instruction may hang in a
     * deliberately broken trial image used for final rollback validation. */
    if(hal_boot_guard_start(30000)!=ERR_OK){(void)hal_safety_output_inhibit();(void)hal_restart();return;}
#ifdef SBB_USB_ECHO
    ErrorCode err=hal_safety_output_inhibit();
    if(err==ERR_OK)err=usb_echo_start();
    while(err==ERR_OK){err=usb_echo_round();if(err==ERR_OK)vTaskDelay(1);}
    printf("USB echo retired 0x%04X; reset before another run\n",(unsigned)err);
#elif defined(SBB_BENCH)
    bench_main();
#else
    firmware_start();
#endif
}
