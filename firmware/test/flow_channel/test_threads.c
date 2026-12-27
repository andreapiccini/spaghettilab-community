/** COM-03: replies concurrently produced by four contexts, flushed by comm.
 * Built only against the POSIX-thread HAL. No thread touches caller Frames. */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "flow_channel.h"
#include "message_codec.h"
#include "hal_platform_services.h"
#include "diagnostics.h"
#include "internal_bus.h"
#include "sim_control.h"
#include "error_codes.h"
static atomic_uint finished;
static atomic_uint failed;
static uint8_t seen[400];
static sbb_Frame frame;

static void *producer(void *arg)
{
    unsigned worker = (unsigned)(uintptr_t)arg;

    for (unsigned i = 0; i < 100; i++)
    {
        unsigned id = worker * 100 + i + 1;
        ErrorCode err;

        do
        {
            err = flow_channel_reply_result(CHANNEL_USB, id, ERR_OK, id);
            if (err == COM_QUEUE_FULL)
            {
                struct timespec delay = {0, 100000};
                nanosleep(&delay, NULL);
            }
        } while (err == COM_QUEUE_FULL);
        if (err != ERR_OK)
        {
            atomic_store(&failed, 1);
        }
    }
    atomic_fetch_add(&finished, 1);
    return NULL;
}

int main(void)
{
    simReset();
    HalQueue *queue;
    if (diagnostics_init(0) != ERR_OK || internal_bus_init() != ERR_OK ||
        hal_queue_create(32, sizeof(UsbEvent), &queue) != ERR_OK ||
        flow_channel_init(queue) != ERR_OK)
    {
        return 1;
    }
    simUsbSetSendLimit(5);
    pthread_t workers[4];

    for (unsigned i = 0; i < 4; i++)
    {
        if (pthread_create(&workers[i], NULL, producer, (void *)(uintptr_t)i))
        {
            return 1;
        }
    }
    uint8_t packet[600];
    uint8_t raw[600];
    uint8_t bytes[8192];
    unsigned used = 0;
    unsigned count = 0;
    uint64_t deadline = hal_time_us() + 10000000;

    while (count < 400 && hal_time_us() < deadline)
    {
        if (flow_channel_round() != ERR_OK)
        {
            return 1;
        }
        uint16_t n = simUsbTake(bytes, sizeof bytes);

        for (unsigned i = 0; i < n; i++)
        {
            if (bytes[i])
            {
                if (used >= sizeof packet)
                {
                    return 1;
                }
                packet[used++] = bytes[i];
            }
            else
            {
                uint16_t len;
                if (message_codec_unframe(packet, used, raw, sizeof raw, &len) != ERR_OK ||
                    message_codec_decode(raw, len, &frame) != ERR_OK)
                {
                    return 1;
                }
                unsigned id = frame.request_id;
                if (!id || id > 400 || seen[id - 1] || frame.which_body != sbb_Frame_result_tag ||
                    frame.body.result.position != id)
                {
                    return 1;
                }
                seen[id - 1] = 1;
                count++;
                used = 0;
            }
        }
    }
    if (count != 400)
    {
        fprintf(stderr, "Only %u replies delivered\n", count);
        return 1;
    }

    for (unsigned i = 0; i < 4; i++)
    {
        pthread_join(workers[i], NULL);
    }
    if (atomic_load(&failed) || atomic_load(&finished) != 4)
    {
        return 1;
    }
    simReset();
    puts("400 concurrent replies delivered intact through short USB writes");
    return 0;
}
