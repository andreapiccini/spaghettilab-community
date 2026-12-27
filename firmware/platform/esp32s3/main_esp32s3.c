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
#include "hal_pin.h"
#include "hal_analog.h"
#include "hal_platform_services.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>

/* Diagnostic only: no firmware contexts, matrix accesses or energizers.
 * The inhibit API needs an armed Alert; calling it on cold boot alone fails.
 * Keep the bounded ISR notice queue alive for the lifetime of the diagnostic.
 * Approved diagnostic startup plan, 16 December 2026 (HAL-08).
 */
static HalQueue *usbEchoAlertQueue;

static ErrorCode usbEchoPrepareOutputs(void)
{
    ErrorCode err = hal_signal_write(SIGNAL_VPORT_EN, 0);
    ErrorCode next = hal_analog_write(SIGNAL_GEN_PWM, 0);
    if (err == ERR_OK)
    {
        err = next;
    }

    for (RowId row = 0; row < 16; ++row)
    {
        next = hal_pin_mode(row, PIN_INPUT);
        if (err == ERR_OK)
        {
            err = next;
        }
    }
    if (err != ERR_OK)
    {
        return err;
    }
    if (!usbEchoAlertQueue)
    {
        err = hal_queue_create(4, sizeof(HalCompletion), &usbEchoAlertQueue);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    err = hal_safety_alert_arm(usbEchoAlertQueue);
    if (err == ERR_OK)
    {
        err = hal_safety_output_inhibit();
    }
    return err;
}
#endif
#ifdef SBB_BENCH
#include "bench.h"
#endif

void app_main(void)
{
    /* Arm before firmware_start: even its first instruction may hang in a
     * deliberately broken trial image used for final rollback validation. */
    if (hal_boot_guard_start(30000) != ERR_OK)
    {
        (void)hal_safety_output_inhibit();
        (void)hal_restart();
        return;
    }
#ifdef SBB_USB_ECHO
    ErrorCode err = usbEchoPrepareOutputs();
    if (err == ERR_OK)
    {
        err = usbEchoStart();
    }

    while (err == ERR_OK)
    {
        err = usbEchoRound();
        if (err == ERR_OK)
        {
            vTaskDelay(1);
        }
    }
    printf("USB echo retired 0x%04X; reset before another run\n", (unsigned)err);
#elif defined(SBB_BENCH)
    bench_main();
#else
    firmware_start();
#endif
}
