/** CAN-05 process boundary: one complete firmware instance per virtual board.
 * Commands control simulated hardware/time, never dispatch firmware handlers.
 * USB goes through HAL, CAN goes through HAL, packages/topology arrive from PC.
 * Five contexts are stepped deterministically; this is not a native-thread or
 * physical timing measurement. The separate native tests exercise concurrency. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "entry.h"
#include "can_bridge.h"
#include "device_registry.h"
#include "internal_bus.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#ifdef SBB_FIRMWARE_TEST
#include "hal_storage.h"
#endif
#ifdef SBB_RADIO_TEST
#include "radio_socket.h"
static RadioSocket radio_socket;
static uint8_t radioListening;
static uint32_t bleGeneration;
static ErrorCode bleError;
#endif
#include "sim_control.h"
#include "error_codes.h"
static uint8_t sensor[4];
static uint8_t powerRegs[16];
static uint8_t isA;
#ifdef SBB_FIRMWARE_TEST
static uint8_t firmwareRunning;
#endif
static void hardware(void)
{
    memset(powerRegs, 0, sizeof powerRegs);
    powerRegs[4] = 0x0a;
    powerRegs[5] = 0x50;
    powerRegs[8] = 6;
    powerRegs[9] = 0x40;
    if (simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, powerRegs, sizeof powerRegs) != ERR_OK)
    {
        exit(4);
    }
    simAddBackboneExpanders();
    if (isA)
    {
        memset(sensor, 0, sizeof sensor);
        sensor[0] = 0x17;
        sensor[1] = 0x80;
        if (simAddI2cWordDevice(BUS_I2C_USER, 0x48, sensor, sizeof sensor) != ERR_OK)
        {
            exit(5);
        }
    }
    else
    {
        simUsbConnect(0);
    }
}

static int nibble(char value)
{
    if (value >= '0' && value <= '9')
    {
        return value - '0';
    }
    if (value >= 'a' && value <= 'f')
    {
        return value - 'a' + 10;
    }
    if (value >= 'A' && value <= 'F')
    {
        return value - 'A' + 10;
    }
    return -1;
}

static int unhex(const char *text, uint8_t *bytes, unsigned capacity)
{
    unsigned count = 0;

    while (*text && *text != '\n' && *text != '\r')
    {
        if (count == capacity || !text[1])
        {
            return -1;
        }
        int high = nibble(text[0]);
        int low = nibble(text[1]);
        if (high < 0 || low < 0)
        {
            return -1;
        }
        bytes[count++] = (uint8_t)((high << 4) | low);
        text += 2;
    }
    return (int)count;
}

static void hex(const uint8_t *bytes, unsigned count)
{
    for (unsigned i = 0; i < count; i++)
    {
        printf("%02x", bytes[i]);
    }
}

static void value(uint16_t network, uint32_t *bits, uint8_t *quality, uint64_t *at)
{
    uint8_t data[8] = {0};
    uint8_t len = 0;
    Quality q = QUALITY_UNREACHABLE;
    *at = 0;
    *bits = 0;
#ifdef SBB_FIRMWARE_TEST
    if (!firmwareRunning)
    {
        *quality = (uint8_t)q;
        return;
    }
#endif
    if (internal_bus_read(network, data, &len, at, &q) == ERR_OK && len >= 4)
    {
        memcpy(bits, data, 4);
    }
    *quality = (uint8_t)q;
}

static void respond(void)
{
#ifdef SBB_RADIO_TEST
    int selectedValue;
    if (radioListening)
    {
        selectedValue = radio_socket.port;
    }
    else
    {
        selectedValue = 0;
    }
    printf("@RADIO %u\n", selectedValue);
    uint8_t notification[244];
    uint16_t amount;

    while (bleGeneration &&
           (amount = simRadioTake(RADIO_BLE, bleGeneration, notification, sizeof notification)))
    {
        printf("@BLE ");
        hex(notification, amount);
        putchar('\n');
    }
    RadioStatus bleStatus;
    hal_radio_link_status(RADIO_BLE, &bleStatus);
    printf("@BLESTATUS %u %u %u\n", bleError, bleStatus.connected, bleGeneration);
    bleError = ERR_OK;
#endif
    CanFrame frame;

    while (simCanTake(&frame))
    {
        printf("@CAN %u ", frame.id);
        hex(frame.data, frame.len);
        putchar('\n');
    }
    uint8_t bytes[600];
    uint16_t count;

    while ((count = simUsbTake(bytes, sizeof bytes)))
    {
        printf("@USB ");
        hex(bytes, count);
        putchar('\n');
    }
    uint32_t temperature;
    uint32_t led;
    uint32_t observed;
    uint8_t tq;
    uint8_t lq;
    uint8_t oq;
    uint64_t tt;
    uint64_t lt;
    uint64_t ot;
    value(0x200, &temperature, &tq, &tt);
    value(0x201, &led, &lq, &lt);
    value(0x202, &observed, &oq, &ot);
    uint8_t node = 255;
#ifdef SBB_FIRMWARE_TEST
    if (firmwareRunning)
    {
#endif
        (void)can_bridge_node_id(&node);
#ifdef SBB_FIRMWARE_TEST
    }
#endif
    uint32_t used = 0;
    uint32_t peak = 0;
    simBigMemoryUsage(&used, &peak);
    printf("@STATE %" PRIu64 " %u %u %u %u %u %u %u %u %u %u %" PRIu64 " %" PRIu64 " %u %u\n",
           hal_time_us(),
           node,
           simGetRowPinMode(2),
           simGetRowLevel(2),
           (unsigned)simGetGates(2),
           temperature,
           tq,
           led,
           lq,
           observed,
           oq,
           tt,
           lt,
           used,
           peak);
    uint8_t devices = 0;
#ifdef SBB_FIRMWARE_TEST
    if (firmwareRunning)
    {
#endif
        if (device_registry_count(&devices) == ERR_OK)
        {
            for (unsigned i = 0; i < devices; i++)
            {
                DeviceEntry entry;
                if (device_registry_entry((uint8_t)i, &entry) == ERR_OK)
                {
                    printf("@DEV %u %u %u %u\n",
                           entry.device_id,
                           entry.state,
                           entry.last_error,
                           entry.local);
                }
            }
        }
#ifdef SBB_FIRMWARE_TEST
    }
#endif
#ifdef SBB_FIRMWARE_TEST
    uint8_t slot = 255;
    uint8_t trial = 255;
    uint8_t failed = 255;
    (void)hal_boot_info(&slot, &trial, &failed);
    printf("@BOOT %u %u %u\n", slot, trial, failed);
#endif
    printf("@HEALTH %u %u\n", simRestartRequested(), simWatchdogFired());
    puts("@END");
    fflush(stdout);
}

int main(int argc, char **argv)
{
    if (argc != 3 || (strcmp(argv[1], "A") && strcmp(argv[1], "B")))
    {
        return 2;
    }
    isA = argv[1][0] == 'A';
    char *end = NULL;
    uint64_t uid = strtoull(argv[2], &end, 0);
    if (!uid || !end || *end)
    {
        return 2;
    }
#ifdef SBB_RADIO_TEST
    radio_socket_init(&radio_socket);
#endif
    simReset();
    simSetBigMemoryLimit(2u * 1024u * 1024u);
    if (simSetUniqueId(uid) != ERR_OK)
    {
        return 3;
    }
    hardware();
    firmware_start();
#ifdef SBB_FIRMWARE_TEST
    firmwareRunning = 1;
#endif
    respond();
    char command[4096];
    while (fgets(command, sizeof command, stdin))
    {
        if (!strncmp(command, "STEP ", 5))
        {
            unsigned remaining;
            if (sscanf(command + 5, "%u", &remaining) != 1 || remaining > 10000)
            {
                return 6;
            }

            while (remaining)
            {
                unsigned step;
                if (remaining > 100)
                {
                    step = 100;
                }
                else
                {
                    step = remaining;
                }
                simAdvanceUs(step);
                remaining -= step;
#ifdef SBB_RADIO_TEST
                if (radioListening)
                {
                    (void)radio_socket_pump(&radio_socket);
                }
#endif
                for (unsigned context = 0; context < CONTEXT_COUNT; context++)
                {
                    simStep((ContextId)context);
                }
#ifdef SBB_RADIO_TEST
                if (radioListening)
                {
                    (void)radio_socket_pump(&radio_socket);
                }
#endif
            }
        }
        else if (!strncmp(command, "USB ", 4))
        {
            uint8_t bytes[600];
            int count = unhex(command + 4, bytes, sizeof bytes);
            if (count < 0)
            {
                return 7;
            }
            simUsbInject(bytes, (uint16_t)count);
        }
        else if (!strncmp(command, "CAN ", 4))
        {
            unsigned id;
            char data[32];
            if (sscanf(command + 4, "%u %31s", &id, data) != 2 || id > 0x1fffffff)
            {
                return 8;
            }
            CanFrame frame = {.id = id, .timestamp_us = hal_time_us()};
            int count = unhex(data, frame.data, sizeof frame.data);
            if (count < 0)
            {
                return 8;
            }
            frame.len = (uint8_t)count;
            simCanInject(&frame);
            simStep(CONTEXT_CAN);
        }
        else if (!strncmp(command, "READ ", 5))
        {
            unsigned network;
            if (sscanf(command + 5, "%u", &network) != 1 || network > 65535)
            {
                return 15;
            }
            uint32_t bits;
            uint8_t quality;
            uint64_t at;
            value((uint16_t)network, &bits, &quality, &at);
            printf("@TOPIC %u %u %u %" PRIu64 "\n", network, bits, quality, at);
        }
        else if (!strncmp(command, "CLOCK", 5))
        {
            uint64_t common = 0;
            uint64_t origin = 0;
            uint8_t fresh = 0;
            ErrorCode mapped = can_bridge_common_time(hal_time_us(), &common);
            if (mapped == ERR_OK)
            {
                (void)can_bridge_origin_time((uint16_t)(common / 1000), &origin, &fresh);
            }
            printf("@CLOCK %u %" PRIu64 " %u\n", mapped == ERR_OK, common, fresh);
        }
        else if (!strncmp(command, "TEMP ", 5))
        {
            unsigned raw;
            if (!isA || sscanf(command + 5, "%u", &raw) != 1 || raw > 65535)
            {
                return 9;
            }
            sensor[0] = (uint8_t)(raw >> 8);
            sensor[1] = (uint8_t)raw;
#ifdef SBB_FIRMWARE_TEST
#ifdef SBB_RADIO_TEST
        }
        else if (!strncmp(command, "TCP_LISTEN", 10))
        {
            if (!isA || radioListening)
            {
                return 14;
            }
            uint32_t operation = simRadioOperation(RADIO_WIFI);
            if (radio_core_wait(RADIO_WIFI, operation) != ERR_OK ||
                radio_socket_start(&radio_socket, operation, 0, 1) != ERR_OK)
            {
                return 14;
            }
            radioListening = 1;
        }
        else if (!strncmp(command, "BLE_ATTACH", 10))
        {
            if (!isA)
            {
                return 16;
            }
            bleError = simRadioPeer(RADIO_BLE, 1, &bleGeneration);
        }
        else if (!strncmp(command, "BLE_DETACH", 10))
        {
            if (!isA)
            {
                return 16;
            }
            bleError = simRadioPeer(RADIO_BLE, 0, &bleGeneration);
        }
        else if (!strncmp(command, "BLE_WRITE ", 10))
        {
            uint8_t data[244];
            int count = unhex(command + 10, data, sizeof data);
            if (count <= 0)
            {
                bleError = HAL_INVALID_PARAM;
            }
            else
            {
                bleError = simRadioInject(RADIO_BLE, bleGeneration, data, (uint16_t)count);
            }
        }
        else if (!strncmp(command, "BLE_POLL", 8))
        {
            /* The Python GATT boundary drives the same five-context network ticks. */
        }
        else if (!strncmp(command, "RADIO_CUT", 9))
        {
            RadioStatus status;
            if (hal_radio_link_status(RADIO_WIFI, &status) == ERR_OK && status.connected)
            {
                (void)hal_radio_disconnect(RADIO_WIFI, status.generation);
            }
#endif
        }
        else if (!strncmp(command, "USB_LINK ", 9))
        {
            unsigned linked;
            if (sscanf(command + 9, "%u", &linked) != 1 || linked > 1)
            {
                return 13;
            }
            simUsbConnect((uint8_t)linked);
        }
        else if (!strncmp(command, "CORRUPT_FW ", 11))
        {
            unsigned part;
            unsigned offset;
            uint8_t zero = 0;
            int conditionMatches;
            conditionMatches = (sscanf(command + 11, "%u %u", &part, &offset) != 2) != 0;
            if (!conditionMatches)
            {
                conditionMatches = (part > 1) != 0;
            }
            if (!conditionMatches)
            {
                if (part)
                {
                    conditionMatches =
                        (hal_storage_write(PARTITION_FW_1, offset, &zero, 1) != ERR_OK) != 0;
                }
                else
                {
                    conditionMatches =
                        (hal_storage_write(PARTITION_FW_0, offset, &zero, 1) != ERR_OK) != 0;
                }
            }
            if (conditionMatches)
            {
                return 11;
            }
        }
        else if (!strncmp(command, "REBOOT_HANG", 11))
        {
            firmwareRunning = 0;
#ifdef SBB_RADIO_TEST
            radio_socket_close(&radio_socket);
            radioListening = 0;
#endif
            simRestart();
            simSetBigMemoryLimit(2u * 1024u * 1024u);
            hardware();
            if (hal_boot_guard_start(30000) != ERR_OK)
            {
                return 12;
            }
#endif
        }
        else if (!strncmp(command, "REBOOT", 6))
        {
#ifdef SBB_RADIO_TEST
            radio_socket_close(&radio_socket);
            radioListening = 0;
#endif
            simRestart();
            simSetBigMemoryLimit(2u * 1024u * 1024u);
            hardware();
            firmware_start();
#ifdef SBB_FIRMWARE_TEST
            firmwareRunning = 1;
#endif
        }
        else if (!strncmp(command, "QUIT", 4))
        {
            puts("@END");
            fflush(stdout);
            break;
        }
        else if (strncmp(command, "STATE", 5))
        {
            return 10;
        }
        respond();
    }
#ifdef SBB_RADIO_TEST
    radio_socket_close(&radio_socket);
#endif
    simReset();
    return 0;
}
