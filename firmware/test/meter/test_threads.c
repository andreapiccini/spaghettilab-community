/** MEAS-02: concurrent edges/ADC input, retained queue notices and cancel. */
#define _POSIX_C_SOURCE 200809L
#include <stdatomic.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include "meter.h"
#include "settings.h"
#include "flow_channel.h"
#include "row_manager.h"
#include "internal_bus.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "error_codes.h"
static atomic_uint producing;
static unsigned publications;

void row_manager_note_voltage(RowId row, float value)
{
    (void)row;
    (void)value;
}

ErrorCode row_manager_row_state(RowId row, RowStatus *out)
{
    if (row != 2)
    {
        return ROW_UNKNOWN;
    }
    *out = (RowStatus){.mode = ROW_MODE_INPUT, .state = ROW_STATE_CONNECTED};
    return ERR_OK;
}

static void count(uint8_t local, const Event *event)
{
    (void)local;
    (void)event;
    ++publications;
}

static void pauseUs(unsigned us)
{
    struct timespec t = {0, (long)us * 1000};
    nanosleep(&t, NULL);
}

static void producer(void)
{
    static uint8_t level;
    if (atomic_load(&producing))
    {
        level ^= 1;
        simSetRowLevel(2, level);
        simSetRowMv(2, (uint16_t)(1200 + level));
    }
    pauseUs(100);
}

int main(void)
{
    simReset();
    if (settings_init() != ERR_OK)
    {
        return 13;
    }
    internal_bus_init();
    HalQueue *queue;
    hal_queue_create(1, sizeof(HalCompletion), &queue);
    HalQueue *comm;
    hal_queue_create(16, sizeof(UsbEvent), &comm);
    flow_channel_init(comm);
    meter_init(queue);
    uint8_t local, subscriber;
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_REAL, 0, OWNER_PROTOTHREAD(0), 10, 0,
                         &local);
    internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_SYSTEM_ACTION, count, &subscriber);
    internal_bus_subscribe(0x200, subscriber, NULL);
    atomic_store(&producing, 1);
    if (hal_context_create(producer, CONTEXT_SYSTEM, GROUP_SYSTEM, 2, 8192) != ERR_OK)
    {
        return 1;
    }
    if (meter_start_continuous(0, 2, 1, 10, 0x200) != ERR_OK ||
        meter_measure_frequency(0, 2, 30, 17) != ERR_OK)
    {
        return 2;
    }
    HalCompletion filler = {.operation_id = 777};
    hal_queue_send(queue, &filler);
    uint64_t deadline = hal_time_us() + 60000;
    while (hal_time_us() < deadline)
    {
        meter_round();
        pauseUs(100);
    }
    if (!publications || meter_quiescent() != HAL_BUSY)
    {
        return 3;
    }
    HalCompletion notice;
    hal_queue_receive(queue, &notice, 0);
    if (notice.operation_id != 777)
    {
        return 4;
    }
    if (hal_queue_receive(queue, &notice, 100000) != ERR_OK || notice.operation_id != 17)
    {
        return 5;
    }
    uint32_t values[2];
    if (!meter_take_result(17, notice.status, notice.length, values) || values[1] != ERR_OK)
    {
        return 6;
    }
    float hz;
    memcpy(&hz, values, 4);
    if (!(hz > 100 && hz < 10000))
    {
        return 7;
    }
    if (meter_measure_frequency(0, 2, 100, 18) != ERR_OK)
    {
        return 8;
    }
    meter_cancel_pt(0);
    if (meter_quiescent() != HAL_BUSY)
    {
        return 9;
    }
    if (hal_queue_receive(queue, &notice, 100000) != ERR_OK || notice.operation_id != 18)
    {
        return 10;
    }
    if (!meter_take_result(18, notice.status, notice.length, values) || values[1] != IO_TIMEOUT)
    {
        return 11;
    }
    if (meter_quiescent() != ERR_OK)
    {
        return 12;
    }
    atomic_store(&producing, 0);
    simReset();
    puts("Concurrent meter samples/edges, queue pressure and cancellation passed");
    return 0;
}
