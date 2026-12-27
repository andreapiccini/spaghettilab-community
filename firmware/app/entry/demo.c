#if defined(SBB_DEMO_PACKAGE) || !defined(ESP_PLATFORM)
/** VM-07: declare demo topics and print publications in a portable format.
 * Local fixtures use the same verified package/binding path as flash slots.
 */
#include <stdio.h>
#include <string.h>
#include "demo.h"
#include "error_codes.h"
#include "internal_bus.h"
#include "interpreter.h"
#include "program_manager.h"
static uint16_t networks[INTERNAL_BUS_TOPICS];
static uint64_t origin;
static uint8_t haveOrigin;

static uint16_t rd16(const uint8_t *p)
{
    return p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void record(uint8_t local, const Event *event)
{
    if (!haveOrigin)
    {
        origin = event->timestamp_us;
        haveOrigin = 1;
    }
    if (event->timestamp_us - origin >= 10000000u)
    {
        return;
    }
    uint32_t value = 0;
    size_t selectedLength;
    if (event->len < 4)
    {
        selectedLength = event->len;
    }
    else
    {
        selectedLength = 4;
    }
    memcpy(&value, event->data, selectedLength);
    printf("%llu %u %lu\n",
           (unsigned long long)(event->timestamp_us - origin),
           networks[local],
           (unsigned long)value);
    fflush(stdout);
}

ErrorCode demoPrepare(const uint8_t *bytes, uint32_t size)
{
    haveOrigin = 0;
    ErrorCode err = program_manager_prepare_local(bytes, size);
    if (err != ERR_OK)
    {
        return err;
    }
    /* interpreter_load checked every section bound. Section 4 has 12-byte
     * topic records; ownership is a chapter index, translated to a context. */
    const uint8_t *index = bytes + 16 + 4 * 8;
    const uint8_t *topics = bytes + rd32(index);
    uint8_t subscriber;
    err = internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_SYSTEM_ACTION, record, &subscriber);

    for (uint16_t i = 0; err == ERR_OK && i < rd16(index + 4); i++)
    {
        const uint8_t *t = topics + i * 12;
        uint8_t local;
        err = internal_bus_find(rd16(t), &local);
        if (err == ERR_OK)
        {
            networks[local] = rd16(t);
            err = internal_bus_subscribe(rd16(t), subscriber, NULL);
        }
    }
    return err;
}

#endif
