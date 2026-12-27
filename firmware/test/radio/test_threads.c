/** Native concurrency: real HAL locks, byte order, stale backend callbacks.
 * This is a radio-core test, not a claim about the existing CAN/Safety failure. */
#include <pthread.h>
#include <stdatomic.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include "hal_radio.h"
#include "sim_control.h"
#include "error_codes.h"
#define PACKETS 10000u
static uint32_t generation;
static atomic_uint failed;
static atomic_uint done;
static atomic_uint lateDone;

static void *producer(void *arg)
{
    (void)arg;
    unsigned rx = 0;
    unsigned tx = 0;

    while ((rx < PACKETS || tx < PACKETS) && !atomic_load(&failed))
    {
        if (rx < PACKETS)
        {
            uint32_t packet[2] = {
                rx,
                ~rx,
            };
            ErrorCode err =
                simRadioInject(RADIO_WIFI, generation, (const uint8_t *)packet, sizeof packet);
            if (err == ERR_OK)
            {
                rx++;
            }
            else if (err != HAL_BUSY)
            {
                atomic_store(&failed, 1);
            }
        }
        if (tx < PACKETS)
        {
            uint32_t packet[2] = {
                tx,
                tx ^ 0xa5a5a5a5u,
            };
            uint16_t sent = 0;
            ErrorCode err = hal_radio_send(
                RADIO_WIFI, generation, (const uint8_t *)packet, sizeof packet, &sent);
            if (err == ERR_OK && sent == sizeof packet)
            {
                tx++;
            }
            else if (err != HAL_BUSY || sent)
            {
                atomic_store(&failed, 2);
            }
        }
        sched_yield();
    }
    atomic_store(&done, 1);
    return NULL;
}

static void *consumer(void *arg)
{
    (void)arg;
    unsigned rx = 0;
    unsigned tx = 0;

    while ((rx < PACKETS || tx < PACKETS) && !atomic_load(&failed))
    {
        RadioEvent event;
        if (hal_radio_receive(&event) == ERR_OK)
        {
            uint32_t packet[2] = {0};
            if (event.kind != RADIO_DATA || event.generation != generation ||
                event.length != sizeof packet)
            {
                atomic_store(&failed, 3);
                break;
            }
            memcpy(packet, event.data, sizeof packet);
            if (packet[0] != rx || packet[1] != ~rx)
            {
                atomic_store(&failed, 4);
                break;
            }
            rx++;
        }
        uint32_t packet[2];
        uint16_t size = simRadioTake(RADIO_WIFI, generation, (uint8_t *)packet, sizeof packet);
        if (size)
        {
            if (size != sizeof packet || packet[0] != tx || packet[1] != (tx ^ 0xa5a5a5a5u))
            {
                atomic_store(&failed, 5);
                break;
            }
            tx++;
        }
        sched_yield();
    }
    if (rx != PACKETS || tx != PACKETS)
    {
        atomic_store(&failed, 6);
    }
    return NULL;
}

static void *lateBackend(void *arg)
{
    (void)arg;
    uint8_t old[8] = {0};

    while (!atomic_load(&lateDone))
    {
        (void)simRadioInject(RADIO_WIFI, generation, old, sizeof old);
        uint16_t sent = 0;
        (void)hal_radio_send(RADIO_WIFI, generation, old, sizeof old, &sent);
        sched_yield();
    }
    return NULL;
}

int main(void)
{
    simReset();
    RadioConfig config = {.port = 3333};
    strcpy(config.ssid, "radio-thread-test");
    strcpy(config.password, "temporary-test-code");
    if (hal_radio_enable(1) != ERR_OK || hal_radio_connect(RADIO_WIFI, &config) != ERR_OK ||
        simRadioPeer(RADIO_WIFI, 1, &generation) != ERR_OK)
    {
        return 1;
    }
    RadioEvent event;
    if (hal_radio_receive(&event) != ERR_OK || event.kind != RADIO_CONNECTED_EVENT)
    {
        return 2;
    }
    pthread_t writer;
    pthread_t reader;
    if (pthread_create(&writer, NULL, producer, NULL))
    {
        return 3;
    }
    if (pthread_create(&reader, NULL, consumer, NULL))
    {
        atomic_store(&failed, 7);
        pthread_join(writer, NULL);
        return 4;
    }
    pthread_join(writer, NULL);
    pthread_join(reader, NULL);
    if (atomic_load(&failed) || !atomic_load(&done))
    {
        fprintf(stderr, "radio concurrent order failure %u\n", atomic_load(&failed));
        return 5;
    }
    pthread_t late;
    if (pthread_create(&late, NULL, lateBackend, NULL))
    {
        return 6;
    }
    uint32_t fresh = 0;
    ErrorCode err = hal_radio_disconnect(RADIO_WIFI, generation);
    if (err == ERR_OK)
    {
        err = simRadioPeer(RADIO_WIFI, 1, &fresh);
    }
    atomic_store(&lateDone, 1);
    pthread_join(late, NULL);
    if (err != ERR_OK || fresh == generation)
    {
        return 7;
    }
    uint8_t bytes[64];
    if (simRadioTake(RADIO_WIFI, fresh, bytes, sizeof bytes))
    {
        return 8;
    }
    if (hal_radio_receive(&event) != ERR_OK || event.kind != RADIO_CONNECTED_EVENT ||
        event.generation != fresh)
    {
        return 9;
    }
    if (hal_radio_receive(&event) != HAL_BUSY)
    {
        return 10;
    }
    simReset();
    puts("Radio core: 10000 ordered RX/TX packets and stale concurrent callbacks fenced.");
    return 0;
}
