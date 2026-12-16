/**
 * @file error_code.h
 * @brief Error code type returned by every public function.
 *
 * Backlog: FND-01. The full catalogue of codes is generated from
 * definitions/errors.yaml (FND-02) into lib/generated/include/error_codes.h.
 */
#pragma once

#include <stdint.h>

/** Error code: 0 means success, see manual 11 "catalogo_errori". */
typedef uint16_t ErrorCode;

/** Success. */
#define ERR_OK ((ErrorCode)0)
