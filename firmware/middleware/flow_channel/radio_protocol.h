#pragma once
#include "radio_pairing.h"
/** Semantic request validation AFTER canonical Frame comparison. Response-only
 * fields and wrong roles are rejected, never narrowed to HAL integers. */
ErrorCode radio_protocol_control(const sbb_RadioControl *wire, RadioConfig *config);
ErrorCode radio_protocol_handshake(const sbb_RadioHandshake *wire);
ErrorCode radio_protocol_challenge(sbb_RadioHandshake *wire, const RadioChallenge *challenge);
ErrorCode radio_protocol_accept(sbb_RadioHandshake *wire, const RadioChallenge *challenge,
                                const uint8_t proof[32]);
