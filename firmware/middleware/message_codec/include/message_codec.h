/** Stateless protobuf, CRC-32 and COBS. Backlog: COM-01.
 * Caller owns buffers; functions use at most 600 bytes of local scratch.
 * Frame is several KB: keep it in static or allocated memory, never task stack.
 */
#pragma once
#include <stdint.h>
#include "error_code.h"
#include "flow.pb.h"
#define CODEC_MAX_PACKET 600u
#define CODEC_FIRST_BODY_TAG sbb_Frame_hello_tag
#define CODEC_LAST_BODY_TAG sbb_Frame_loader_safety_control_tag
#define CODEC_BODY_COUNT (CODEC_LAST_BODY_TAG + 1u)
#define CODEC_MAX_MESSAGE sbb_Frame_size
ErrorCode message_codec_init(void);
/** Raw protobuf may exceed a transport packet; USB handlers must page it or
 * use their explicit chunk protocol. COM-04 sequences upload chunks only.
 * No body/unknown body, malformed protobuf, insufficient max -> COM_INVALID_MESSAGE. */
ErrorCode message_codec_encode(const sbb_Frame *frame, uint8_t *out, uint16_t max, uint16_t *len);
ErrorCode message_codec_decode(const uint8_t *data, uint16_t len, sbb_Frame *frame);
/** CRC little endian, COBS, final zero. max includes the delimiter.
 * Input/output must not overlap. out_len is zero on failure. */
ErrorCode message_codec_frame(const uint8_t *data, uint16_t len, uint8_t *out, uint16_t max,
                              uint16_t *out_len);
/** packet EXCLUDES final zero. CRC, malformed COBS, over-limit, insufficient
 * max -> COM_INTEGRITY. data_len zero on failure; ignore output on error. */
ErrorCode message_codec_unframe(const uint8_t *packet, uint16_t len, uint8_t *data, uint16_t max,
                                uint16_t *data_len);

/** Compare decoded Frame with the entire canonical wire encoding, streaming
 * without another full Frame/packet copy. Rejects unknown/duplicate fields,
 * overlong varints, explicit defaults and ambiguous string encodings. */
ErrorCode message_codec_canonical(const sbb_Frame *frame, const uint8_t *raw, uint16_t len);
