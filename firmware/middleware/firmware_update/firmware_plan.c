#include <string.h>
#include "firmware_plan.h"
#include "error_codes.h"

ErrorCode firmware_plan_init(FirmwarePlan *plan, uint64_t local, const uint64_t *boards,
                             uint8_t count)
{
    if (!plan || !boards)
    {
        return HAL_INVALID_PARAM;
    }
    if (!local || !count || count > FW_PLAN_TARGETS)
    {
        return SYS_INVALID_VALUE;
    }
    FirmwarePlan next = {.local_uid = local};
    uint8_t hasLocal = 0;

    for (unsigned i = 0; i < count; i++)
    {
        if (!boards[i])
        {
            return SYS_INVALID_VALUE;
        }

        for (unsigned j = 0; j < i; j++)
        {
            if (boards[j] == boards[i])
            {
                return SYS_INVALID_VALUE;
            }
        }
        if (boards[i] == local)
        {
            hasLocal = 1;
        }
        else
        {
            if (next.count >= FW_PLAN_REMOTE_TARGETS)
            {
                return SYS_INVALID_VALUE;
            }
            next.boards[next.count++] = boards[i];
        }
    }
    if (hasLocal)
    {
        next.boards[next.count++] = local;
    }
    *plan = next;
    return ERR_OK;
}

ErrorCode firmware_plan_next(FirmwarePlan *plan, uint64_t *board)
{
    if (!plan || !board)
    {
        return HAL_INVALID_PARAM;
    }
    if (!plan->local_uid)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (plan->error != ERR_OK)
    {
        return plan->error;
    }
    if (plan->inflight)
    {
        return HAL_BUSY;
    }
    if (plan->index == plan->count)
    {
        return BUS_EMPTY;
    }
    if (plan->halted)
    {
        return HAL_BUSY;
    }
    *board = plan->boards[plan->index];
    plan->inflight = 1;
    return ERR_OK;
}

ErrorCode firmware_plan_current(const FirmwarePlan *plan, uint64_t *board)
{
    if (!plan || !board)
    {
        return HAL_INVALID_PARAM;
    }
    if (!plan->inflight)
    {
        return BUS_EMPTY;
    }
    *board = plan->boards[plan->index];
    return ERR_OK;
}

ErrorCode firmware_plan_complete(FirmwarePlan *plan, uint64_t board, ErrorCode result)
{
    if (!plan)
    {
        return HAL_INVALID_PARAM;
    }
    if (!plan->inflight || plan->boards[plan->index] != board)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    plan->inflight = 0;
    plan->error = result;
    if (result == ERR_OK)
    {
        plan->index++;
    }
    return result;
}

void firmware_plan_disconnect(FirmwarePlan *plan)
{
    if (plan)
    {
        plan->halted = 1;
    }
}
