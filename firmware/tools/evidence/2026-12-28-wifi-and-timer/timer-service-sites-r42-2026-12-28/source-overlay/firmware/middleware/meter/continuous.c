/** MEAS-02: Runtime-paced streams. Never manufacture missed samples. */
#include <string.h>
#include "meter_private.h"
#include "internal_bus.h"
#include "row_manager.h"
#include "hal_platform_services.h"
#include "error_codes.h"

#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
#define LIGHT_SPAN(n) hal_latency_light_span(n)
#else
#define LIGHT_SPAN(n) ((void)0)
#endif
typedef struct
{
    uint8_t active;
    uint8_t kind;
    uint8_t owner;
    uint16_t topic;
    uint32_t intervalUs;
    uint64_t nextUs;
} Stream;

static Stream streams[16];
static uint8_t paused;

void meter_async_init(HalQueue *queue)
{
    meter_frequency_init(queue);
    memset(streams, 0, sizeof streams);
    paused = 0;
}

static MeterResource resource(uint8_t kind)
{
    if (kind)
    {
        return METER_ADC;
    }
    else
    {
        return METER_DIGITAL;
    }
}

ErrorCode meter_start_continuous(uint8_t pt, RowId row, uint8_t kind, uint32_t interval_ms,
                                 uint16_t topic)
{
    if (pt >= 32 || row >= 16 || kind > 1 || !interval_ms || interval_ms > UINT32_MAX / 1000u)
    {
        return SYS_INVALID_VALUE;
    }
    if (streams[row].active)
    {
        return MEAS_BUSY;
    }
    RowStatus status;
    if (row_manager_row_state(row, &status) != ERR_OK || status.mode != ROW_MODE_INPUT ||
        status.state != ROW_STATE_CONNECTED)
    {
        return MEAS_ROW_NOT_READY;
    }
    TopicInfo info;
    ErrorCode err = internal_bus_info(topic, &info);
    if (err != ERR_OK)
    {
        return err;
    }
    if (info.owner != OWNER_PROTOTHREAD(pt))
    {
        return BUS_NOT_OWNER;
    }
    int conditionMatches;
    conditionMatches = (info.kind != TOPIC_KIND_VALUE) != 0;
    if (!conditionMatches)
    {
        if (kind)
        {
            conditionMatches = (info.format != (TOPIC_FORMAT_REAL)) != 0;
        }
        else
        {
            conditionMatches = (info.format != (TOPIC_FORMAT_INT)) != 0;
        }
    }
    if (conditionMatches)
    {
        return SYS_INVALID_VALUE;
    }
    err = meter_reserve(pt, resource(kind));
    if (err != ERR_OK)
    {
        return err;
    }
    uint32_t interval = interval_ms * 1000u;
    streams[row] = (Stream){1, kind, pt, topic, interval, hal_time_us() + interval};
    return ERR_OK;
}

static ErrorCode stopStream(RowId row)
{
    if (row >= 16)
    {
        return SYS_INVALID_VALUE;
    }
    Stream *s = &streams[row];
    if (s->active)
    {
        (void)meter_release(s->owner, resource(s->kind));
        (void)internal_bus_mark_stale(s->topic);
        s->active = 0;
    }
    return ERR_OK;
}

ErrorCode meter_stop(RowId row)
{
    if (row >= 16)
    {
        return SYS_INVALID_VALUE;
    }
    (void)meter_frequency_stop(0xff, row);
    return stopStream(row);
}

ErrorCode meter_stop_for(uint8_t pt, RowId row)
{
    if (pt >= 32 || row >= 16)
    {
        return SYS_INVALID_VALUE;
    }
    if (streams[row].active && streams[row].owner != pt)
    {
        return IO_NOT_DECLARED;
    }
    ErrorCode err = meter_frequency_stop(pt, row);
    if (err == ERR_OK)
    {
        return stopStream(row);
    }
    else
    {
        return err;
    }
}

void meter_async_cancel_pt(uint8_t pt)
{
    meter_frequency_cancel_pt(pt);

    for (unsigned row = 0; row < 16; ++row)
    {
        if (streams[row].active && streams[row].owner == pt)
        {
            stopStream((RowId)row);
        }
    }
}

void meter_pause(uint8_t value)
{
    if (paused && !value)
    {
        for (unsigned row = 0; row < 16; ++row)
        {
            if (streams[row].active)
            {
                streams[row].nextUs = hal_time_us() + streams[row].intervalUs;
            }
        }
    }
    paused = value != 0;
}

ErrorCode meter_round(void)
{
    LIGHT_SPAN(201);
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    hal_native_timer_mark(6210u);
#endif
    meter_capture_round();
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    hal_native_timer_mark(6211u);
#endif

    LIGHT_SPAN(202);
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    hal_native_timer_mark(6220u);
#endif
    meter_recorder_round();
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    hal_native_timer_mark(6221u);
#endif

    LIGHT_SPAN(203);
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    hal_native_timer_mark(6230u);
#endif
    meter_frequency_round();
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    hal_native_timer_mark(6231u);
#endif

    LIGHT_SPAN(204);
    if (paused)
    {
        return ERR_OK;
    }
    uint64_t now = hal_time_us();

    for (unsigned row = 0; row < 16; ++row)
    {
        Stream *s = &streams[row];
        if (!s->active || (int64_t)(now - s->nextUs) < 0)
        {
            continue;
        }
        uint32_t bits = 0;
        ErrorCode err;
        if (s->kind)
        {
            float volts = 0;
            err = meter_sample_voltage((RowId)row, &volts);
            memcpy(&bits, &volts, 4);
        }
        else
        {
            uint8_t level = 0;
            err = meter_sample_level((RowId)row, &level);
            bits = level;
        }
        if (err == ERR_OK)
        {
            err = internal_bus_publish(s->topic, OWNER_PROTOTHREAD(s->owner), (uint8_t *)&bits, 4);
        }
        if (err != ERR_OK)
        {
            stopStream((RowId)row);
            continue;
        }
        /* Skip late deadlines, preserving phase without publishing fake history. */
        s->nextUs += ((now - s->nextUs) / s->intervalUs + 1) * s->intervalUs;
    }
    return ERR_OK;
}
