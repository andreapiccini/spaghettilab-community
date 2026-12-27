/** LOG-04/MEAS-03: Runtime owns a whole immutable Samples transfer lease. */
#include "meter_private.h"
#include "error_codes.h"
static uint8_t holder;

void meter_samples_init(void)
{
    holder = 0;
}

ErrorCode meter_samples_claim(uint8_t owner)
{
    if (owner != METER_SAMPLES_CAPTURE && owner != METER_SAMPLES_RECORDER)
    {
        return SYS_INVALID_VALUE;
    }
    if (holder && holder != owner)
    {
        return MEAS_BUSY;
    }
    holder = owner;
    return ERR_OK;
}

ErrorCode meterSamplesSend(uint8_t owner, FlowChannel channel, const sbb_Frame *frame,
                           uint32_t epoch)
{
    if (holder != owner)
    {
        return MEAS_BUSY;
    }
    if (!frame || frame->which_body != sbb_Frame_samples_tag)
    {
        return SYS_INVALID_VALUE;
    }
    return flow_channel_send_session(channel, frame, PRIORITY_VALUES, epoch, 1);
}

ErrorCode meter_samples_send_acquired(uint8_t owner, FlowChannel channel, uint32_t epoch)
{
    if (holder != owner)
    {
        flow_channel_frame_release();
        return MEAS_BUSY;
    }
    return flow_channel_send_acquired(channel, PRIORITY_VALUES, epoch, 1);
}

uint8_t meter_samples_pending(uint8_t owner, uint32_t epoch)
{
    return holder == owner && flow_channel_retained_pending(epoch);
}

void meter_samples_release(uint8_t owner)
{
    if (holder == owner)
    {
        holder = 0;
    }
}

uint8_t meter_samples_runtime_idle(void)
{
    return holder == 0;
}
