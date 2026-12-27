/** Gate bench commands. Backlog: ROW-01. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bench.h"
#include "hal_rows.h"
#include "hal_platform_services.h"
#include "error_codes.h"
static HalQueue *queue;

static ErrorCode prepare(void)
{
    if (queue)
    {
        return ERR_OK;
    }
    else
    {
        return hal_queue_create(4, sizeof(HalCompletion), &queue);
    }
}

static ErrorCode waitDone(void)
{
    HalCompletion c;

    while (hal_queue_receive(queue, &c, 1000000) != ERR_OK)
    {
    }
    return c.status;
}

ErrorCode benchGates(int argc, char **argv)
{
    if (argc != 3)
    {
        return HAL_INVALID_PARAM;
    }
    char *end;
    long row = strtol(argv[1], &end, 10);
    if (*end || row < 0 || row >= 16)
    {
        return HAL_INVALID_PARAM;
    }
    GateState state;
    if (!strcmp(argv[2], "hiz"))
    {
        state = GATES_HIZ;
    }
    else if (!strcmp(argv[2], "vcc"))
    {
        state = GATES_VCC;
    }
    else if (!strcmp(argv[2], "gnd"))
    {
        state = GATES_GND;
    }
    else
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = prepare();
    if (err == ERR_OK)
    {
        err = hal_row_set_gates((RowId)row, state, (Completion){queue, 1});
    }
    if (err == ERR_OK)
    {
        return waitDone();
    }
    else
    {
        return err;
    }
}

ErrorCode benchGatesRead(int argc, char **argv)
{
    if (argc != 2)
    {
        return HAL_INVALID_PARAM;
    }
    char *end;
    long row = strtol(argv[1], &end, 10);
    if (*end || row < 0 || row >= 16)
    {
        return HAL_INVALID_PARAM;
    }
    GateState state;
    ErrorCode err = prepare();
    if (err == ERR_OK)
    {
        err = hal_row_read_gates((RowId)row, &state, (Completion){queue, 2});
    }
    if (err == ERR_OK)
    {
        err = waitDone();
    }
    if (err == ERR_OK)
    {
        const char *selectedText;
        if (state == GATES_VCC)
        {
            selectedText = "vcc";
        }
        else
        {
            if (state == GATES_GND)
            {
                selectedText = "gnd";
            }
            else
            {
                selectedText = "hiz";
            }
        }
        printf("%s\n", selectedText);
    }
    return err;
}
