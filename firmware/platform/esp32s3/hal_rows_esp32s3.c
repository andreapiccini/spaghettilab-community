/** Safe TCA9555 row gates. Backlog: ROW-01.
 * This platform worker serializes row requests; every physical transaction
 * uses hal_bus_transfer and thus the existing internal-I2C queue/task.
 * Transfer buffers remain live until the actual bus completion arrives.
 */
#include <stdatomic.h>
#include "../common/ch446_protocol.h"
#include "hal_rows.h"
#include "hal_bus.h"
#include "hal_pin.h"
#include "hal_platform_services.h"
#include "board.h"
#include "error_codes.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

typedef struct
{
    RowId row;
    GateState state;
    GateState *out;
    Completion done;
    uint8_t matrix;
} Request;

static HalQueue *requests;
static HalQueue *bus_done;
static atomic_uchar initialized;
static atomic_uchar matrix_presence;
static uint8_t ready;
static uint8_t matrix_ready;
static uint16_t shadow[2];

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

static ErrorCode transfer(uint8_t addr, uint8_t *tx, uint16_t n, uint8_t *rx, uint16_t len)
{
    ErrorCode err =
        hal_bus_transfer(BUS_I2C_INTERNAL, addr, tx, n, rx, len, (Completion){bus_done, 1});
    if (err != ERR_OK)
    {
        return err;
    }
    HalCompletion c;

    /* Do not abandon a buffer that the bus driver may still be using. */
    while (hal_queue_receive(bus_done, &c, 1000000) != ERR_OK)
    {
    }
    if (c.status != ERR_OK)
    {
        return c.status;
    }
    else
    {
        if (c.length == len)
        {
            return ERR_OK;
        }
        else
        {
            return HAL_IO;
        }
    }
}

static ErrorCode writeWord(uint8_t addr, uint8_t reg, uint16_t value)
{
    uint8_t tx[3] = {
        reg,
        (uint8_t)value,
        (uint8_t)(value >> 8),
    };
    return transfer(addr, tx, 3, NULL, 0);
}

static ErrorCode safeStart(void)
{
    if (ready)
    {
        return ERR_OK;
    }

    /* Latch safe values on BOTH expanders before enabling ANY output. */
    for (unsigned i = 0; i < 2; ++i)
    {
        uint8_t selectedAddr;
        if (i)
        {
            selectedAddr = 0x22;
        }
        else
        {
            selectedAddr = 0x20;
        }
        ErrorCode err = writeWord(selectedAddr, 2, 0x5555);
        if (err != ERR_OK)
        {
            return err;
        }
        shadow[i] = 0x5555;
    }

    for (unsigned i = 0; i < 2; ++i)
    {
        uint8_t selectedAddr2;
        if (i)
        {
            selectedAddr2 = 0x22;
        }
        else
        {
            selectedAddr2 = 0x20;
        }
        ErrorCode err = writeWord(selectedAddr2, 6, 0);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    ready = 1;
    return ERR_OK;
}

/* ROW-03: the protocol table is CH446_PROTOCOL.md; P/S is tied low. */
static ErrorCode matrixWrite(uint8_t level)
{
    uint8_t tx[2] = {
        2,
        level,
    };
    return transfer(board_matrix.expander_addr, tx, 2, NULL, 0);
}

static ErrorCode matrixExecute(RowId row, uint8_t connect)
{
    ErrorCode err;
    if (!matrix_ready)
    {
        err = writeWord(board_matrix.expander_addr, 2, 1); /* RST preload */
        if (err == ERR_OK)
        {
            err = writeWord(board_matrix.expander_addr, 6, 0xfff0);
        }
        if (err == ERR_OK)
        {
            err = matrixWrite(0); /* release reset, all open */
        }
        if (err != ERR_OK)
        {
            return err;
        }
        matrix_ready = 1;
    }
    uint8_t levels[CH446_STEPS];
    ch446Levels(row, 7, connect, levels);

    for (unsigned i = 0; i < CH446_STEPS; ++i)
    {
        err = matrixWrite(levels[i]);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    return ERR_OK;
}

static ErrorCode execute(const Request *r)
{
    /* Disconnect must remain possible if another gate expander is missing.
     * Enabling a connection still requires both banks safely preloaded. */
    if (r->matrix && !r->state)
    {
        return matrixExecute(r->row, 0);
    }
    ErrorCode err = safeStart();
    if (err != ERR_OK)
    {
        return err;
    }
    if (r->matrix)
    {
        const RowPin *p = &board_rows[r->row];
        uint16_t bits = shadow[p->expander_addr == 0x22];
        if (r->state && (!(bits & (1u << p->p_bit)) || (bits & (1u << p->n_bit))))
        {
            return HAL_FORBIDDEN;
        }
        return matrixExecute(r->row, (uint8_t)r->state);
    }
    const RowPin *pin = &board_rows[r->row];
    unsigned bank = pin->expander_addr == 0x22;
    uint16_t p = (uint16_t)(1u << pin->p_bit);
    uint16_t n = (uint16_t)(1u << pin->n_bit);
    if (r->out)
    {
        uint8_t reg = 2;
        uint8_t rx[2];
        err = transfer(pin->expander_addr, &reg, 1, rx, 2);
        if (err != ERR_OK)
        {
            return err;
        }
        uint16_t actual = (uint16_t)(rx[0] | (rx[1] << 8));
        /* Refuse an unsafe readback anywhere in this expander. */
        if (((uint16_t)~actual & (actual >> 1) & 0x5555u) != 0)
        {
            return HAL_FORBIDDEN;
        }
        shadow[bank] = actual;
        if (!(actual & p))
        {
            *r->out = GATES_VCC;
        }
        else
        {
            if ((actual & n))
            {
                *r->out = GATES_GND;
            }
            else
            {
                *r->out = GATES_HIZ;
            }
        }
        return ERR_OK;
    }
    uint16_t off = (uint16_t)((shadow[bank] | p) & ~n);
    err = writeWord(pin->expander_addr, 2, off);
    if (err != ERR_OK)
    {
        return err;
    }
    shadow[bank] = off;
    uint16_t target;
    if (r->state == GATES_VCC)
    {
        target = (uint16_t)(off & ~p);
    }
    else
    {
        if (r->state == GATES_GND)
        {
            target = (uint16_t)(off | n);
        }
        else
        {
            target = off;
        }
    }
    err = writeWord(pin->expander_addr, 2, target);
    if (err == ERR_OK)
    {
        shadow[bank] = target;
    }
    return err;
}

static void rowsTask(void *arg)
{
    (void)arg;

    for (;;)
    {
        Request r;
        if (hal_queue_receive(requests, &r, 1000000) != ERR_OK)
        {
            continue;
        }
        ErrorCode err = execute(&r);
        if (err != ERR_OK)
        {
            if (r.matrix)
            {
                matrix_ready = 0;
            }
            ready = 0; /* next operation starts from a known-safe latch */
            (void)hal_signal_write(SIGNAL_VPORT_EN, 0);
        }
        HalCompletion c = {r.done.operation_id, err, 0};
        if (r.done.queue)
        {
            /* Dedicated request owner must eventually consume its result. */
            while (hal_queue_send(r.done.queue, &c) != ERR_OK)
            {
                vTaskDelay(1);
            }
        }
    }
}

static ErrorCode startWorker(void)
{
    unsigned char expected = 0;
    if (!atomic_compare_exchange_strong(&initialized, &expected, 1))
    {
        if (expected == 2)
        {
            return ERR_OK;
        }
        else
        {
            return HAL_BUSY;
        }
    }
    ErrorCode err = hal_queue_create(16, sizeof(Request), &requests);
    if (err == ERR_OK)
    {
        err = hal_queue_create(2, sizeof(HalCompletion), &bus_done);
    }
    if (err == ERR_OK &&
        xTaskCreatePinnedToCore(rowsTask, "rows", 4096, NULL, 4, NULL, 0) != pdPASS)
    {
        err = SYS_OUT_OF_MEMORY;
    }
    /* A failed initialization is latched; do not leak queues on each retry. */
    uint32_t selectedState;
    if (err == ERR_OK)
    {
        selectedState = 2;
    }
    else
    {
        selectedState = 3;
    }
    atomic_store(&initialized, selectedState);
    return err;
}

ErrorCode hal_row_set_gates(RowId row, GateState state, Completion done)
{
    if (row >= BOARD_ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    if ((unsigned)state > GATES_GND)
    {
        return HAL_FORBIDDEN;
    }
    ErrorCode err = startWorker();
    if (err != ERR_OK)
    {
        return err;
    }
    Request r = {row, state, NULL, done, 0};
    return hal_queue_send(requests, &r);
}

ErrorCode hal_row_read_gates(RowId row, GateState *state, Completion done)
{
    if (row >= BOARD_ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    if (!state)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = startWorker();
    if (err != ERR_OK)
    {
        return err;
    }
    Request r = {row, GATES_HIZ, state, done, 0};
    return hal_queue_send(requests, &r);
}

/* ROW-03: Backbone v1 permits only the generator column Y7. */
ErrorCode hal_matrix_connect(RowId row, uint8_t column, uint8_t connect, Completion done)
{
    if (row >= BOARD_ROW_COUNT)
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
    ErrorCode err = startWorker();
    if (err != ERR_OK)
    {
        return err;
    }
    Request r = {row, (GateState)connect, NULL, done, 1};
    return hal_queue_send(requests, &r);
}
