/** LOG-04: delayed old callbacks, topic reuse and concurrent publishers. */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "meter.h"
#include "flow_channel.h"
#include "diagnostics.h"
#include "internal_bus.h"
#include "message_codec.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "system_tables.h"
#include "error_codes.h"
#include "crc32.h"
static HalQueue *comm;
static HalQueue *runtime;
static sbb_Frame tx;
static sbb_Frame rx;
static sbb_Frame decoded;
static uint8_t wire[8192];
static uint8_t data[524288];
static unsigned used;
static unsigned data_size;
static uint32_t ids;
static uint32_t wanted;
static uint32_t downloadId;
static uint32_t nextBlock;
static uint8_t answered;
static uint8_t last;
static atomic_uint armed;
static atomic_uint entered;
static atomic_uint released;
static atomic_uint publishedCount;
static atomic_uint failed;
static unsigned iterations;

static void delay(void)
{
    struct timespec t = {0, 100000};
    nanosleep(&t, NULL);
}

static uint32_t get(const uint8_t *p, unsigned width)
{
    uint32_t n = 0;

    for (unsigned i = 0; i < width; ++i)
    {
        n |= (uint32_t)p[i] << (8 * i);
    }
    return n;
}

static int pump(void)
{
    UsbEvent event;

    while (hal_queue_receive(comm, &event, 0) == ERR_OK)
    {
        if (flow_channel_on_usb(&event) != ERR_OK)
        {
            return 0;
        }
    }
    if (meter_round() != ERR_OK || flow_channel_round() != ERR_OK)
    {
        return 0;
    }
    used += simUsbTake(wire + used, sizeof wire - used);
    unsigned at = 0;

    while (at < used)
    {
        unsigned end = at;

        while (end < used && wire[end])
        {
            ++end;
        }
        if (end == used)
        {
            break;
        }
        if (end > at)
        {
            uint8_t raw[600];
            uint16_t size;
            if (message_codec_unframe(wire + at, end - at, raw, sizeof raw, &size) != ERR_OK ||
                message_codec_decode(raw, size, &decoded) != ERR_OK)
            {
                return 0;
            }
            if (decoded.request_id == wanted && decoded.which_body != sbb_Frame_samples_tag)
            {
                rx = decoded;
                answered = 1;
            }
            if (decoded.request_id == downloadId && decoded.which_body == sbb_Frame_samples_tag)
            {
                sbb_Samples *sample = &decoded.body.samples;
                if (sample->capture_id != 0xffff || sample->index != nextBlock++ || last ||
                    data_size + sample->data.size > sizeof data)
                {
                    return 0;
                }
                memcpy(data + data_size, sample->data.bytes, sample->data.size);
                data_size += sample->data.size;
                last = sample->last;
            }
        }
        at = end + 1;
    }
    memmove(wire, wire + at, used - at);
    used -= at;
    return 1;
}

static int send(void)
{
    uint8_t raw[600];
    uint8_t packet[600];
    uint16_t size;
    uint16_t n;
    tx.request_id = wanted = ++ids;
    answered = 0;
    if (message_codec_encode(&tx, raw, sizeof raw, &size) != ERR_OK ||
        message_codec_frame(raw, size, packet, sizeof packet, &n) != ERR_OK)
    {
        return 0;
    }
    simUsbInject(packet, n);
    uint64_t deadline = hal_time_us() + 2000000;

    while (!answered && hal_time_us() < deadline)
    {
        if (!pump())
        {
            return 0;
        }
        delay();
    }
    return answered;
}

static int configure(unsigned count)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_recorder_tag;
    tx.body.recorder.start = count != 0;
    tx.body.recorder.networks_count = count;

    for (unsigned i = 0; i < count; ++i)
    {
        tx.body.recorder.networks[i] = 0x200 + i;
    }
    return send() && rx.which_body == sbb_Frame_result_tag && rx.body.result.error == ERR_OK;
}

static int read_all(void)
{
    data_size = nextBlock = 0;
    last = 0;
    downloadId = ids + 1;
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_recorder_tag;
    if (!send() || rx.which_body != sbb_Frame_result_tag || rx.body.result.error != ERR_OK)
    {
        return 0;
    }
    uint64_t deadline = hal_time_us() + 3000000;

    while (!last && hal_time_us() < deadline)
    {
        if (!pump())
        {
            return 0;
        }
        delay();
    }
    return last && data_size % 12 == 0 && pump();
}

static ErrorCode publish(unsigned topic, uint32_t value)
{
    uint8_t bytes[4];

    for (unsigned i = 0; i < 4; ++i)
    {
        bytes[i] = (uint8_t)(value >> (8 * i));
    }
    return internal_bus_publish((uint16_t)(0x200 + topic), OWNER_PROTOTHREAD(0), bytes, 4);
}

static void blocker(uint8_t local, const Event *event)
{
    (void)local;
    (void)event;
    if (atomic_load(&armed))
    {
        atomic_store(&entered, 1);

        while (!atomic_load(&released))
        {
            delay();
        }
    }
}

static void *oldPublish(void *arg)
{
    if (publish(0, (uint32_t)(uintptr_t)arg) != ERR_OK)
    {
        atomic_store(&failed, 1);
    }
    return NULL;
}

static int delayedRestart(uint32_t old_value, uint32_t new_value, uint8_t replaceTopic)
{
    if (!configure(1))
    {
        return 0;
    }
    atomic_store(&armed, 1);
    atomic_store(&entered, 0);
    atomic_store(&released, 0);
    pthread_t thread;
    if (pthread_create(&thread, NULL, oldPublish, (void *)(uintptr_t)old_value))
    {
        return 0;
    }
    uint64_t deadline = hal_time_us() + 1000000;

    while (!atomic_load(&entered) && hal_time_us() < deadline)
    {
        delay();
    }
    if (!atomic_load(&entered) || !configure(0))
    {
        return 0;
    }
    if (replaceTopic)
    {
        uint8_t local;
        if (internal_bus_remove_user_topics() != ERR_OK ||
            internal_bus_declare(
                0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_PROTOTHREAD(0), 0, 0, &local) !=
                ERR_OK)
        {
            return 0;
        }
    }
    if (!configure(1))
    {
        return 0;
    }
    atomic_store(&released, 1);
    pthread_join(thread, NULL);
    atomic_store(&armed, 0);
    return !atomic_load(&failed) && publish(0, new_value) == ERR_OK && configure(0) && read_all() &&
           data_size == 12 && get(data + 8, 4) == new_value;
}

static void *producer(void *arg)
{
    unsigned topic = (unsigned)(uintptr_t)arg;

    for (unsigned i = 0; i < iterations; ++i)
    {
        if (publish(topic, (i << 2) | topic) != ERR_OK)
        {
            atomic_store(&failed, 1);
        }
        atomic_fetch_add(&publishedCount, 1);
    }
    return NULL;
}

static int checkRecords(void)
{
    unsigned next[3] = {0};
    uint32_t time[3] = {0};

    for (unsigned at = 0; at < data_size; at += 12)
    {
        uint32_t topic = get(data + at + 4, 2) - 0x200;
        uint32_t value = get(data + at + 8, 4);
        uint32_t timestamp = get(data + at, 4);
        if (topic >= 3 || (value & 3) != topic || value >> 2 != next[topic]++ ||
            timestamp < time[topic] || get(data + at + 6, 2))
        {
            return 0;
        }
        time[topic] = timestamp;
    }
    return 1;
}

int main(void)
{
    simReset();
    if (diagnostics_init(0) != ERR_OK || internal_bus_init() != ERR_OK)
    {
        return 1;
    }
    if (hal_queue_create(32, sizeof(UsbEvent), &comm) != ERR_OK ||
        hal_queue_create(64, sizeof(HalCompletion), &runtime) != ERR_OK ||
        flow_channel_init(comm) != ERR_OK || meter_init(runtime) != ERR_OK)
    {
        return 2;
    }
    uint8_t local;
    uint8_t subscriber;
    if (internal_bus_declare(
            0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_PROTOTHREAD(0), 0, 0, &local) !=
            ERR_OK ||
        internal_bus_add_subscriber(
            LOG_SOURCE_SYSTEM, SUBSCRIBER_SYSTEM_ACTION, blocker, &subscriber) != ERR_OK ||
        internal_bus_subscribe(0x200, subscriber, NULL) != ERR_OK)
    {
        return 3;
    }
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    if (!send())
    {
        return 4;
    }
    if (!delayedRestart(1, 2, 0))
    {
        return 5;
    }
    /* Topic removal drops the subscription, while its already-copied old
     * callback remains safely in flight. */
    if (!delayedRestart(3, 4, 1))
    {
        return 6;
    }

    for (unsigned topic = 1; topic < 3; ++topic)
    {
        if (internal_bus_declare(0x200 + topic,
                                 TOPIC_KIND_VALUE,
                                 TOPIC_FORMAT_INT,
                                 0,
                                 OWNER_PROTOTHREAD(0),
                                 0,
                                 0,
                                 &local) != ERR_OK)
        {
            return 7;
        }
    }
    if (!configure(3))
    {
        return 8;
    }
    iterations = 1000;
    atomic_store(&publishedCount, 0);
    pthread_t workers[3];

    for (unsigned i = 0; i < 3; ++i)
    {
        if (pthread_create(&workers[i], NULL, producer, (void *)(uintptr_t)i))
        {
            return 9;
        }
    }

    for (unsigned i = 0; i < 3; ++i)
    {
        pthread_join(workers[i], NULL);
    }
    if (atomic_load(&failed) || !configure(0) || !read_all() || data_size != 3000 * 12 ||
        !checkRecords())
    {
        return 10;
    }
    if (!configure(3))
    {
        return 11;
    }
    iterations = 5000;
    atomic_store(&publishedCount, 0);

    for (unsigned i = 0; i < 3; ++i)
    {
        if (pthread_create(&workers[i], NULL, producer, (void *)(uintptr_t)i))
        {
            return 12;
        }
    }

    while (atomic_load(&publishedCount) < 300)
    {
        delay();
    }
    if (!configure(0) || !read_all() || data_size < 300 * 12 || !checkRecords())
    {
        return 13;
    }
    uint32_t checksum = crc32_update(0, data, data_size);
    unsigned bytes = data_size;

    for (unsigned i = 0; i < 3; ++i)
    {
        pthread_join(workers[i], NULL);
    }
    if (!read_all() || bytes != data_size || checksum != crc32_update(0, data, data_size))
    {
        return 14;
    }
    simReset();
    puts(
        "Recorder delayed callbacks, topic reuse, concurrent publication and frozen download passed");
    return 0;
}
