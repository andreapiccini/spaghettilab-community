#include "radio_entropy.h"
#include "hmac_sha256.h"
#include "error_codes.h"

ErrorCode radio_entropy_fill(const _Atomic uint32_t *rfOperation, const _Atomic uint32_t *wanted,
                             uint8_t *bytes, uint16_t len, RadioEntropyRead read, void *context)
{
    if (!bytes || !len || len > 64 || !rfOperation || !wanted || !read)
    {
        return HAL_INVALID_PARAM;
    }
    crypto_wipe(bytes, len);
    uint32_t operation = atomic_load(rfOperation);
    if (!operation || atomic_load(wanted) != operation)
    {
        return HAL_BUSY;
    }
    read(bytes, len, context);
    if (atomic_load(rfOperation) != operation || atomic_load(wanted) != operation)
    {
        crypto_wipe(bytes, len);
        return HAL_BUSY;
    }
    return ERR_OK;
}
