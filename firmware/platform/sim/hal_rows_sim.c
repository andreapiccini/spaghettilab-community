/**
 * @file hal_rows_sim.c
 * @brief Simulated HAL "rows": gates and matrix, each change takes 100 us
 *        (one internal I2C write). Backlog: HAL-02.
 */
#include <string.h>
#include <stdatomic.h>
#include "../common/ch446_protocol.h"
#include "hal_platform_services.h"

#include "error_codes.h"
#include "hal_rows.h"
#include "sim_control.h"
#include "sim_private.h"

#define ROW_COUNT 16
#define MATRIX_COLUMNS 8
#define ROW_OP_US 100

static GateState gates[ROW_COUNT];
static GateState readOverride[ROW_COUNT];
static uint8_t overrideEnabled[ROW_COUNT];
static uint8_t matrix[ROW_COUNT][MATRIX_COLUMNS];
static uint8_t matrix_ready;
/* The existing low-level SIM fixture represents a complete board. Actual
 * startup clears this and discovers its injected I2C assembly, just as on MCU.
 */
static atomic_uchar matrix_presence = MATRIX_PRESENT;
static SimMatrixWrite matrix_trace[4096];
static uint16_t matrixTraceCount;

static void resetJobs(void);
static void enter(void);
static void leave(void);

ErrorCode hal_matrix_presence_set(MatrixPresence presence)
{
    if ((unsigned)presence > MATRIX_PRESENT)
    {
        return HAL_INVALID_PARAM;
    }
    atomic_store_explicit(&matrix_presence, (unsigned char)presence, memory_order_release);
    return ERR_OK;
}

ErrorCode hal_matrix_presence(MatrixPresence *presence)
{
    if (!presence)
    {
        return HAL_INVALID_PARAM;
    }
    *presence = (MatrixPresence)atomic_load_explicit(&matrix_presence, memory_order_acquire);
    return ERR_OK;
}

void simRowsReset(void)
{
    atomic_store_explicit(&matrix_presence, MATRIX_PRESENT, memory_order_release);
    memset(gates, 0, sizeof gates); /* GATES_HIZ */
    memset(matrix, 0, sizeof matrix);
    resetJobs();
}

GateState simGetGates(RowId row)
{
    enter();
    GateState result;
    if (row < ROW_COUNT)
    {
        result = gates[row];
    }
    else
    {
        result = GATES_HIZ;
    }
    leave();
    return result;
}

uint8_t simGetMatrix(RowId row, uint8_t column)
{
    enter();
    uint8_t value;
    if ((row < ROW_COUNT && column < MATRIX_COLUMNS))
    {
        value = matrix[row][column];
    }
    else
    {
        value = 0;
    }
    leave();
    return value;
}

/* ROW-01: one active gate operation, two ordered writes. */
typedef struct
{
    uint8_t busy;
    uint8_t reading;
    uint8_t second;
    RowId row;
    GateState target;
    GateState *out;
    Completion done;
    uint8_t matrix;
    uint8_t connect;
    uint8_t step;
    uint8_t reset;
    uint8_t finishing;
    uint8_t levels[CH446_STEPS];
    ErrorCode result;
} GateJob;

static GateJob job;
static uint16_t latch[2];
static SimGateWrite trace[1024];
static uint16_t traceCount;
static atomic_flag guard = ATOMIC_FLAG_INIT;

static void enter(void)
{
    while (atomic_flag_test_and_set_explicit(&guard, memory_order_acquire))
    {
    }
}

static void leave(void)
{
    atomic_flag_clear_explicit(&guard, memory_order_release);
}

static void record(RowId row, GateState state)
{
    unsigned bank = row / 8;
    unsigned bit = (row % 8) * 2;
    uint16_t p = (uint16_t)(1u << bit);
    uint16_t n = (uint16_t)(2u << bit);
    latch[bank] = (uint16_t)((latch[bank] | p) & ~n);
    if (state == GATES_VCC)
    {
        latch[bank] &= (uint16_t)~p;
    }
    if (state == GATES_GND)
    {
        latch[bank] |= n;
    }
    gates[row] = state;
    if (traceCount < 1024)
    {
        trace[traceCount++] = (SimGateWrite){hal_time_us(), bank, latch[bank]};
    }
}

uint16_t simGateWrites(SimGateWrite *out, uint16_t capacity)
{
    enter();
    uint16_t count;
    if (traceCount < capacity)
    {
        count = traceCount;
    }
    else
    {
        count = capacity;
    }
    if (out)
    {
        memcpy(out, trace, count * sizeof *out);
    }
    leave();
    return count;
}

static void gateFinish(void *arg)
{
    (void)arg;
    enter();
    ErrorCode err = ERR_OK;
    if (job.finishing)
    {
        err = job.result;
        goto notify;
    }
    if (job.matrix)
    {
        if (job.reset)
        {
            uint8_t level;
            if (job.reset == 2)
            {
                level = 1;
            }
            else
            {
                level = 0;
            }
            if (matrixTraceCount < 4096)
            {
                matrix_trace[matrixTraceCount++] = (SimMatrixWrite){hal_time_us(), level};
            }
            if (level)
            {
                memset(matrix, 0, sizeof matrix);
            }
            else
            {
                matrix_ready = 1;
            }
            --job.reset;
            err = simOpSchedule((Completion){0}, ROW_OP_US, ERR_OK, 0, gateFinish, NULL);
            if (err == ERR_OK)
            {
                leave();
                return;
            }
            goto notify;
        }
        if (matrixTraceCount < 4096)
        {
            matrix_trace[matrixTraceCount++] =
                (SimMatrixWrite){hal_time_us(), job.levels[job.step]};
        }
        if (++job.step < CH446_STEPS)
        {
            err = simOpSchedule((Completion){0}, ROW_OP_US, ERR_OK, 0, gateFinish, NULL);
            if (err == ERR_OK)
            {
                leave();
                return;
            }
        }
        else
        {
            matrix[job.row][7] = job.connect;
        }
    }
    else if (job.reading)
    {
        if (overrideEnabled[job.row])
        {
            *job.out = readOverride[job.row];
        }
        else
        {
            *job.out = gates[job.row];
        }
    }
    else if (!job.second)
    {
        record(job.row, GATES_HIZ);
        job.second = 1;
        err = simOpSchedule((Completion){0}, ROW_OP_US, ERR_OK, 0, gateFinish, NULL);
        if (err == ERR_OK)
        {
            leave();
            return;
        }
    }
    else
    {
        record(job.row, job.target);
    }
notify:;
    HalCompletion c = {job.done.operation_id, err, 0};
    if (job.done.queue && hal_queue_send(job.done.queue, &c) != ERR_OK)
    {
        job.finishing = 1;
        job.result = err;
        (void)simOpSchedule((Completion){0}, ROW_OP_US, ERR_OK, 0, gateFinish, NULL);
        leave();
        return;
    }
    job.busy = 0;
    leave();
}

ErrorCode hal_row_set_gates(RowId row, GateState state, Completion done)
{
    if (row >= ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    if ((unsigned)state > GATES_GND)
    {
        return HAL_FORBIDDEN;
    }
    enter();
    if (job.busy)
    {
        leave();
        return HAL_BUSY;
    }
    job = (GateJob){.busy = 1, .row = row, .target = state, .done = done};
    ErrorCode err = simOpSchedule((Completion){0}, ROW_OP_US, ERR_OK, 0, gateFinish, NULL);
    if (err != ERR_OK)
    {
        job.busy = 0;
    }
    leave();
    return err;
}

ErrorCode hal_row_read_gates(RowId row, GateState *state, Completion done)
{
    if (row >= ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    if (!state)
    {
        return HAL_INVALID_PARAM;
    }
    enter();
    if (job.busy)
    {
        leave();
        return HAL_BUSY;
    }
    job = (GateJob){.busy = 1, .reading = 1, .row = row, .out = state, .done = done};
    ErrorCode err = simOpSchedule((Completion){0}, ROW_OP_US, ERR_OK, 0, gateFinish, NULL);
    if (err != ERR_OK)
    {
        job.busy = 0;
    }
    leave();
    return err;
}

ErrorCode hal_matrix_connect(RowId row, uint8_t column, uint8_t connect, Completion done)
{
    if (row >= ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    if (column != 7 || connect > 1)
    {
        return HAL_FORBIDDEN;
    }
    MatrixPresence presence;
    ErrorCode known = hal_matrix_presence(&presence);
    if (known != ERR_OK)
    {
        return known;
    }
    if (connect && presence != MATRIX_PRESENT)
    {
        return HAL_NOT_SUPPORTED;
    }
    if (presence == MATRIX_ABSENT)
    {
        HalCompletion complete = {done.operation_id, ERR_OK, 0};
        if (done.queue)
        {
            return hal_queue_send(done.queue, &complete);
        }
        else
        {
            return ERR_OK;
        }
    }
    enter();
    if (job.busy)
    {
        leave();
        return HAL_BUSY;
    }
    if (connect && gates[row] != GATES_HIZ)
    {
        leave();
        return HAL_FORBIDDEN;
    }
    uint8_t selectedReset;
    if (matrix_ready)
    {
        selectedReset = 0;
    }
    else
    {
        selectedReset = 2;
    }
    job = (GateJob){.busy = 1,
                    .row = row,
                    .done = done,
                    .matrix = 1,
                    .connect = connect,
                    .reset = selectedReset};
    ch446Levels(row, column, connect, job.levels);
    ErrorCode err = simOpSchedule((Completion){0}, ROW_OP_US, ERR_OK, 0, gateFinish, NULL);
    if (err != ERR_OK)
    {
        job.busy = 0;
    }
    leave();
    return err;
}

uint16_t simMatrixWrites(SimMatrixWrite *out, uint16_t capacity)
{
    enter();
    uint16_t n;
    if (capacity < matrixTraceCount)
    {
        n = capacity;
    }
    else
    {
        n = matrixTraceCount;
    }
    if (out)
    {
        memcpy(out, matrix_trace, n * sizeof *out);
    }
    leave();
    return n;
}

static void resetJobs(void)
{
    matrix_ready = 0;
    matrixTraceCount = 0;
    memset(overrideEnabled, 0, sizeof overrideEnabled);
    memset(&job, 0, sizeof job);
    latch[0] = latch[1] = 0x5555;
    traceCount = 0;
    atomic_flag_clear(&guard);
}

/* ROW-02: simulate a stuck output-register readback independently of writes. */
void simOverrideGateReadback(RowId row, GateState state, uint8_t enabled)
{
    if (row >= ROW_COUNT)
    {
        return;
    }
    enter();
    readOverride[row] = state;
    overrideEnabled[row] = enabled;
    leave();
}
