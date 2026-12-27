#include <string.h>
#include "radio_security.h"
#include "hmac_sha256.h"
#include "error_codes.h"
#include "pb_encode.h"

static void le64(uint8_t *p, uint64_t n)
{
    for (unsigned i = 0; i < 8; i++)
    {
        p[i] = (uint8_t)n;
        n >>= 8;
    }
}

static uint64_t rd64(const uint8_t *p)
{
    uint64_t n = 0;

    for (unsigned i = 0; i < 8; i++)
    {
        n |= (uint64_t)p[i] << (8 * i);
    }
    return n;
}

void radioSecurityClear(RadioSecurity *s)
{
    if (s)
    {
        crypto_wipe(s, sizeof *s);
    }
}

ErrorCode radio_security_start(RadioSecurity *s, const uint8_t psk[32], uint64_t uid,
                               uint64_t session, const uint8_t nonce[32], uint8_t direction)
{
    if (!s)
    {
        return COM_INVALID_MESSAGE;
    }
    radioSecurityClear(s);
    if (!psk || !nonce || !uid || !session || direction > 1)
    {
        return COM_INVALID_MESSAGE;
    }
    uint8_t context[17];
    le64(context, uid);
    le64(context + 8, session);

    for (unsigned d = 0; d < 2; d++)
    {
        HmacSha256 h;
        context[16] = (uint8_t)d;
        hmac_sha256_init(&h, psk, 32);
        const uint8_t domain[] = "SBB-RADIO-KDF-v1";
        hmac_sha256_update(&h, domain, sizeof domain - 1);
        hmac_sha256_update(&h, context, sizeof context);
        hmac_sha256_update(&h, nonce, 32);
        hmac_sha256_final(&h, s->keys[d]);
    }
    s->uid = uid;
    s->session = session;
    s->txDirection = direction;
    s->active = 1;
    return ERR_OK;
}

typedef struct
{
    HmacSha256 *h;
    const uint8_t *raw;
    size_t len;
    size_t pos;
} Sink;

static bool sinkWrite(pb_ostream_t *stream, const pb_byte_t *buf, size_t count)
{
    Sink *s = stream->state;
    if (s->h)
    {
        hmac_sha256_update(s->h, buf, (uint32_t)count);
    }
    else if (count > s->len - s->pos || memcmp(s->raw + s->pos, buf, count))
    {
        return false;
    }
    s->pos += count;
    return true;
}

static int encodeTo(sbb_Frame *frame, Sink *sink)
{
    pb_ostream_t out = {0};
    out.callback = sinkWrite;
    out.state = sink;
    out.max_size = CODEC_MAX_PACKET;
    return pb_encode(&out, sbb_Frame_fields, frame);
}

static int tag(RadioSecurity *s, sbb_Frame *frame, uint8_t direction, uint8_t digest[32])
{
    HmacSha256 h;
    uint8_t context[9];
    context[0] = direction;
    le64(context + 1, s->uid);
    const uint8_t domain[] = "SBB-RADIO-FRAME-v1";
    hmac_sha256_init(&h, s->keys[direction], 32);
    hmac_sha256_update(&h, domain, sizeof domain - 1);
    hmac_sha256_update(&h, context, sizeof context);
    Sink sink = {.h = &h};
    int ok = encodeTo(frame, &sink);
    hmac_sha256_final(&h, digest);
    return ok;
}

ErrorCode radioSecuritySeal(RadioSecurity *s, sbb_Frame *f, uint8_t *raw, uint16_t max,
                            uint16_t *len)
{
    if (len)
    {
        *len = 0;
    }
    if (!s || !s->active || !f || !raw || !len || s->tx == UINT64_MAX || f->security.size)
    {
        return COM_INVALID_MESSAGE;
    }
    f->security.size = 32;
    memset(f->security.bytes, 0, 32);
    le64(f->security.bytes, s->session);
    le64(f->security.bytes + 8, s->tx + 1);
    uint8_t digest[32];
    int ok = tag(s, f, s->txDirection, digest);
    if (ok)
    {
        memcpy(f->security.bytes + 16, digest, 16);
    }
    crypto_wipe(digest, sizeof digest);
    ErrorCode err;
    if (ok)
    {
        uint16_t selectedMax;
        if (max > CODEC_MAX_PACKET)
        {
            selectedMax = CODEC_MAX_PACKET;
        }
        else
        {
            selectedMax = max;
        }
        err = message_codec_encode(f, raw, selectedMax, len);
    }
    else
    {
        err = COM_INVALID_MESSAGE;
    }
    if (err == ERR_OK)
    {
        s->tx++;
    }
    else
    {
        f->security.size = 0;
        crypto_wipe(f->security.bytes, 32);
    }
    return err;
}

ErrorCode radio_security_open(RadioSecurity *s, const uint8_t *raw, uint16_t len, sbb_Frame *f)
{
    if (!f)
    {
        return COM_INVALID_MESSAGE;
    }
    if (!s || !s->active || !raw || !len || len > CODEC_MAX_PACKET)
    {
        goto bad;
    }
    if (message_codec_decode(raw, len, f) != ERR_OK || f->security.size != 32)
    {
        goto bad;
    }
    uint64_t counter = rd64(f->security.bytes + 8);
    if (rd64(f->security.bytes) != s->session || !counter || counter <= s->rx)
    {
        goto bad;
    }
    Sink compare = {.raw = raw, .len = len};
    if (!encodeTo(f, &compare) || compare.pos != len)
    {
        goto bad;
    }
    uint8_t supplied[16];
    uint8_t digest[32];
    memcpy(supplied, f->security.bytes + 16, 16);
    memset(f->security.bytes + 16, 0, 16);
    int ok = tag(s, f, s->txDirection ^ 1, digest);
    memcpy(f->security.bytes + 16, supplied, 16);
    unsigned diff = 0;

    for (unsigned i = 0; i < 16; i++)
    {
        diff |= digest[i] ^ supplied[i];
    }
    crypto_wipe(digest, sizeof digest);
    crypto_wipe(supplied, sizeof supplied);
    if (!ok || diff)
    {
        goto bad;
    }
    s->rx = counter;
    return ERR_OK;
bad:
    memset(f, 0, sizeof *f);
    return COM_INTEGRITY;
}

static int rawVarint(const uint8_t *raw, unsigned len, unsigned *at, uint64_t *value)
{
    *value = 0;

    for (unsigned i = 0; i < 10 && *at < len; i++)
    {
        uint8_t b = raw[(*at)++];
        if (i == 9 && (b & 0xfe))
        {
            return 0;
        }
        *value |= (uint64_t)(b & 127) << (7 * i);
        if (!(b & 128))
        {
            return !i || b != 0;
        }
    }
    return 0;
}

ErrorCode radio_security_seal_raw(RadioSecurity *s, const uint8_t *raw, uint16_t len, uint8_t *out,
                                  uint16_t max, uint16_t *out_len)
{
    if (out_len)
    {
        *out_len = 0;
    }
    if (!s || !s->active || s->tx == UINT64_MAX || !raw || !len || !out || !out_len ||
        (unsigned)len + 34u > max || (unsigned)len + 34u > CODEC_MAX_PACKET)
    {
        return COM_INVALID_MESSAGE;
    }
    uintptr_t source = (uintptr_t)raw;
    uintptr_t destination = (uintptr_t)out;
    int conditionMatches;
    if (source <= destination)
    {
        conditionMatches = (destination - source < len) != 0;
    }
    else
    {
        conditionMatches = (source - destination < (unsigned)len + 34u) != 0;
    }
    if (conditionMatches)
    {
        return COM_INVALID_MESSAGE;
    }
    unsigned at = 0;
    uint64_t value = 0;
    if (raw[at] == 8)
    {
        at++;
        if (!rawVarint(raw, len, &at, &value) || !value || value > UINT32_MAX)
        {
            return COM_INVALID_MESSAGE;
        }
    }
    if (at < len && raw[at] == 16)
    {
        at++;
        if (!rawVarint(raw, len, &at, &value) || !value)
        {
            return COM_INVALID_MESSAGE;
        }
    }
    unsigned prefix = at;
    uint64_t key = 0;
    uint64_t bodyLen = 0;
    if (!rawVarint(raw, len, &at, &key) || key > UINT32_MAX || (key & 7) != 2 || (key >> 3) < 10 ||
        !rawVarint(raw, len, &at, &bodyLen) || bodyLen != len - at)
    {
        return COM_INVALID_MESSAGE;
    }
    memcpy(out, raw, prefix);
    out[prefix] = 0x1a;
    out[prefix + 1] = 32;
    le64(out + prefix + 2, s->session);
    le64(out + prefix + 10, s->tx + 1);
    memset(out + prefix + 18, 0, 16);
    memcpy(out + prefix + 34, raw + prefix, len - prefix);
    HmacSha256 h;
    uint8_t context[9];
    uint8_t digest[32];
    context[0] = s->txDirection;
    le64(context + 1, s->uid);
    const uint8_t domain[] = "SBB-RADIO-FRAME-v1";
    hmac_sha256_init(&h, s->keys[s->txDirection], 32);
    hmac_sha256_update(&h, domain, sizeof domain - 1);
    hmac_sha256_update(&h, context, sizeof context);
    hmac_sha256_update(&h, out, (uint32_t)len + 34u);
    hmac_sha256_final(&h, digest);
    memcpy(out + prefix + 18, digest, 16);
    crypto_wipe(digest, sizeof digest);
    s->tx++;
    *out_len = (uint16_t)(len + 34u);
    return ERR_OK;
}
