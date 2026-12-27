/** Protocol Buffers wrapper. Backlog: COM-01. */
#include <stddef.h>
#include <string.h>
#include "message_codec.h"
#include "error_codes.h"
#include "pb_encode.h"
#include "pb_decode.h"

ErrorCode message_codec_init(void)
{
    return ERR_OK;
}

static int valid(const sbb_Frame *frame)
{
    return frame->which_body >= CODEC_FIRST_BODY_TAG && frame->which_body <= CODEC_LAST_BODY_TAG;
}

ErrorCode message_codec_encode(const sbb_Frame *frame, uint8_t *out, uint16_t max, uint16_t *len)
{
    if (len == NULL)
    {
        return COM_INVALID_MESSAGE;
    }
    *len = 0;
    if (frame == NULL || out == NULL || !valid(frame))
    {
        return COM_INVALID_MESSAGE;
    }
    pb_ostream_t stream = pb_ostream_from_buffer(out, max);
    if (!pb_encode(&stream, sbb_Frame_fields, frame))
    {
        return COM_INVALID_MESSAGE;
    }
    *len = (uint16_t)stream.bytes_written;
    return ERR_OK;
}

ErrorCode message_codec_decode(const uint8_t *data, uint16_t len, sbb_Frame *frame)
{
    if (frame == NULL)
    {
        return COM_INVALID_MESSAGE;
    }
    memset(frame, 0, sizeof *frame);
    if (data == NULL || len == 0 || len > CODEC_MAX_MESSAGE)
    {
        return COM_INVALID_MESSAGE;
    }
    pb_istream_t stream = pb_istream_from_buffer(data, len);
    if (!pb_decode(&stream, sbb_Frame_fields, frame) || !valid(frame))
    {
        memset(frame, 0, sizeof *frame);
        return COM_INVALID_MESSAGE;
    }
    return ERR_OK;
}

typedef struct
{
    const uint8_t *raw;
    size_t len;
    size_t pos;
} CanonicalSink;

static bool canonicalWrite(pb_ostream_t *stream, const pb_byte_t *bytes, size_t count)
{
    CanonicalSink *sink = stream->state;
    if (count > sink->len - sink->pos || (count && memcmp(sink->raw + sink->pos, bytes, count)))
    {
        return false;
    }
    sink->pos += count;
    return true;
}

ErrorCode message_codec_canonical(const sbb_Frame *frame, const uint8_t *raw, uint16_t len)
{
    if (!frame || !valid(frame) || !raw || !len)
    {
        return COM_INVALID_MESSAGE;
    }
    CanonicalSink sink = {.raw = raw, .len = len};
    pb_ostream_t stream = {0};
    stream.callback = canonicalWrite;
    stream.state = &sink;
    stream.max_size = len;
    if (pb_encode(&stream, sbb_Frame_fields, frame) && sink.pos == len)
    {
        return ERR_OK;
    }
    else
    {
        return COM_INTEGRITY;
    }
}
