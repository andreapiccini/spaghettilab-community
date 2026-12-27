/** Exact publication observations remain correct when callbacks arrive out of order. */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "internal_bus.h"
#include "sim_control.h"
#include "error_codes.h"
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
static unsigned waiting;
static unsigned released;
static unsigned count;
static unsigned failed;
static _Thread_local int heldPublisher;
static PublishObservation observed[2];
static Event events[2];

static void hold(uint8_t local, const Event *event)
{
    (void)local;
    (void)event;
    if (!heldPublisher)
    {
        return;
    }
    pthread_mutex_lock(&mutex);
    waiting = 1;
    pthread_cond_broadcast(&cond);

    while (!released)
    {
        pthread_cond_wait(&cond, &mutex);
    }
    pthread_mutex_unlock(&mutex);
}

static void observe(uint8_t local, const Event *event, const PublishObservation *previous)
{
    (void)local;
    /* Reading here proves the callback does not own the Bus lock. */
    uint8_t bytes[8];
    uint8_t len;
    uint64_t time;
    Quality quality;
    if (internal_bus_read(0x200, bytes, &len, &time, &quality) != ERR_OK)
    {
        failed = 1;
    }
    pthread_mutex_lock(&mutex);
    if (count < 2)
    {
        observed[count] = *previous;
        events[count] = *event;
        count++;
    }
    else
    {
        failed = 1;
    }
    pthread_mutex_unlock(&mutex);
}

static void *publish(void *unused)
{
    (void)unused;
    heldPublisher = 1;
    int32_t value = 31;
    if (internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4) != ERR_OK)
    {
        failed = 1;
    }
    return NULL;
}

int main(void)
{
    simReset();
    uint8_t action;
    uint8_t observer;
    if (internal_bus_init() ||
        internal_bus_declare(
            0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_FLOW, 0, 0, NULL) ||
        internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_SYSTEM_ACTION, hold, &action) ||
        internal_bus_add_observer(OWNER_FLOW, observe, &observer) ||
        internal_bus_subscribe(0x200, action, NULL) ||
        internal_bus_subscribe(0x200, observer, NULL))
    {
        return 1;
    }
    pthread_t thread;
    if (pthread_create(&thread, NULL, publish, NULL))
    {
        return 2;
    }
    pthread_mutex_lock(&mutex);

    while (!waiting)
    {
        pthread_cond_wait(&cond, &mutex);
    }
    pthread_mutex_unlock(&mutex);
    uint64_t cut;
    uint32_t epoch;
    if (internal_bus_observation_cursor(&cut, &epoch) || cut != 1)
    {
        return 3;
    }
    int32_t value = 31;
    if (internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4))
    {
        return 4;
    }
    /* Second publication arrives first: it is NOT a raw change. */
    if (count != 1 || observed[0].previous_len != 4 ||
        memcmp(observed[0].previous, events[0].data, 4) || observed[0].publication != 2 ||
        observed[0].program_epoch != epoch)
    {
        return 5;
    }
    pthread_mutex_lock(&mutex);
    released = 1;
    pthread_cond_broadcast(&cond);
    pthread_mutex_unlock(&mutex);
    pthread_join(thread, NULL);
    /* Delayed first publication keeps its own empty previous value and cut. */
    if (failed || count != 2 || observed[1].previous_len || observed[1].publication != 1 ||
        observed[1].publication > cut || memcmp(events[1].data, &value, 4))
    {
        return 6;
    }
    puts("Concurrent Bus observers preserved exact previous values and publication cuts");
    return 0;
}
