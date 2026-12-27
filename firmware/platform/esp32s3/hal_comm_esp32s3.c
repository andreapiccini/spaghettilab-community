#include "hal_cpu_tasks_esp32s3.h"
/**
 * @file hal_comm_esp32s3.c
 * @brief HAL "comm" USB Serial/JTAG (HAL-08) on ESP32-S3.
 *        CAN/TWAI (HAL-09) is implemented in hal_can_esp32s3.c.
 *
 * Backlog: HAL-08. A platform task (system group, priority 3) reads up to
 * 64 bytes every 10 ms and posts USB_DATA events; every 10 ms it checks the
 * connection. DEC-USB-LINK-20261216 confirms observed absence for30ms
 * before USB_DISCONNECTED; a positive observation cancels the candidate.
 */
#include <string.h>
#include <stdatomic.h>

#include "driver/usb_serial_jtag.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "error_codes.h"
#include "hal_comm.h"
#include "hal_platform_services.h"
#include "usb_link_filter.h"

#define USB_BUFFER_BYTES 4096
#define USB_READ_MS 10
#define USB_TASK_PRIORITY 3
#define USB_TASK_STACK 4096

static _Atomic(HalQueue *) usb_queue;
static int usb_ready;

static void usbTask(void *arg)
{
    (void)arg;
    SBB_CPU_TASK_REGISTER(HAL_CPU_TASK_USB, xTaskGetCurrentTaskHandle());
    UsbLinkFilter link_state = {0};

    for (;;)
    {
        UsbEvent ev = {USB_DATA, 0, {0}};
        int n = usb_serial_jtag_read_bytes(ev.data, sizeof ev.data, pdMS_TO_TICKS(USB_READ_MS));
        HalQueue *queue = atomic_load(&usb_queue);
        if (n > 0 && queue != NULL)
        {
            ev.len = (uint8_t)n;
            (void)hal_queue_send(queue, &ev); /* queue full: data lost */
        }
        int now;
        if (usb_serial_jtag_is_connected())
        {
            now = 1;
        }
        else
        {
            now = 0;
        }
        int change = usbLinkFilterUpdate(&link_state, now, hal_time_us());
        if (change >= 0)
        {
            uint8_t selectedKind;
            if (change)
            {
                selectedKind = USB_CONNECTED;
            }
            else
            {
                selectedKind = USB_DISCONNECTED;
            }
            UsbEvent link = {selectedKind, 0, {0}};
            queue = atomic_load(&usb_queue);
            if (queue != NULL)
            {
                (void)hal_queue_send(queue, &link);
            }
        }
    }
}

/* Install the driver and start the reader task once. */
static ErrorCode usbStart(void)
{
    if (usb_ready)
    {
        return ERR_OK;
    }
    usb_serial_jtag_driver_config_t config = {
        .tx_buffer_size = USB_BUFFER_BYTES,
        .rx_buffer_size = USB_BUFFER_BYTES,
    };
    if (usb_serial_jtag_driver_install(&config) != ESP_OK)
    {
        return HAL_IO;
    }
    /* System group = core 0 (D83). */
    if (xTaskCreatePinnedToCore(
            usbTask, "usb", USB_TASK_STACK, NULL, tskIDLE_PRIORITY + USB_TASK_PRIORITY, NULL, 0) !=
        pdPASS)
    {
        (void)usb_serial_jtag_driver_uninstall();
        return SYS_OUT_OF_MEMORY;
    }
    usb_ready = 1;
    return ERR_OK;
}

/* Backlog: HAL-08. Never waits: *accepted = bytes taken by the driver. */
ErrorCode hal_usb_send(const uint8_t *data, uint16_t len, uint16_t *accepted)
{
    if (data == NULL && len > 0)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = usbStart();
    if (err != ERR_OK)
    {
        return err;
    }
    int n = usb_serial_jtag_write_bytes(data, len, 0);
    if (accepted != NULL)
    {
        if (n > 0)
        {
            *accepted = (uint16_t)(n);
        }
        else
        {
            *accepted = (uint16_t)(0);
        }
    }
    return ERR_OK;
}

/* Backlog: HAL-08. */
ErrorCode hal_usb_set_receiver(HalQueue *queue)
{
    atomic_store(&usb_queue, queue);
    ErrorCode err = usbStart();
    if (err != ERR_OK)
    {
        atomic_store(&usb_queue, NULL);
    }
    return err;
}

/* CAN uses the new TWAI callback driver; implementation is separate below. */
