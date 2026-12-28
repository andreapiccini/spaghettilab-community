/** Bounded storage admission. The backend remains the owner of flash IO. */
#include <stddef.h>
#include "hal_storage.h"
#include "error_codes.h"

ErrorCode hal_storage_write_fenced(PartitionId part, uint32_t offset, const uint8_t *data,
                                   uint32_t len, const HalStorageFence *fence)
{
    if (!fence || !fence->begin || !fence->end)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode error = fence->begin(fence->context);
    if (error != ERR_OK)
    {
        return error;
    }
    error = hal_storage_write(part, offset, data, len);
    fence->end(fence->context, error);
    return error;
}

ErrorCode hal_storage_erase_fenced(PartitionId part, uint32_t offset, uint32_t len,
                                   const HalStorageFence *fence)
{
    if (!fence || !fence->begin || !fence->end)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode error = fence->begin(fence->context);
    if (error != ERR_OK)
    {
        return error;
    }
    error = hal_storage_erase(part, offset, len);
    fence->end(fence->context, error);
    return error;
}
