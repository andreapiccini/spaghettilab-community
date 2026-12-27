/** IO-03: Runtime owns descriptors; platform workers own staged bytes
 * until they post completion. Never hand a program buffer to late HAL work. */
#include <string.h>
#include "io_private.h"
#include "hal_bus.h"
#include "hal_platform_services.h"
#include "decisions.h"
#include "error_codes.h"
#define JOBS 32u

typedef struct
{
    uint16_t id;
    uint16_t address;
    uint16_t tx_len;
    uint16_t rx_len;
    uint8_t pt;
    uint8_t bus;
    uint8_t cancelled;
    uint8_t *storage;
    uint8_t *target;
    uint64_t deadline;
} BusJob;

static BusJob jobs[JOBS];

void io_bus_boot_reset(void)
{
    memset(jobs, 0, sizeof jobs);
}

static void detach(BusJob *job)
{
    if (job->cancelled)
    {
        return;
    }
    job->cancelled = 1;
    job->target = NULL;
    (void)io_access_release(job->pt, RES_BUS, job->bus, job->address);
}

void io_bus_detach_all(void)
{
    for (unsigned i = 0; i < JOBS; ++i)
    {
        if (jobs[i].id)
        {
            detach(&jobs[i]);
        }
    }
}

void io_bus_detach_pt(uint8_t pt)
{
    for (unsigned i = 0; i < JOBS; ++i)
    {
        if (jobs[i].id && jobs[i].pt == pt)
        {
            detach(&jobs[i]);
        }
    }
}

uint8_t io_bus_cancel_operation(uint16_t id)
{
    if (!id)
    {
        return 0;
    }

    for (unsigned i = 0; i < JOBS; ++i)
    {
        if (jobs[i].id == id)
        {
            detach(&jobs[i]);
            return 1;
        }
    }
    return 0;
}

ErrorCode io_bus_set_deadline(uint16_t id, uint64_t deadline)
{
    for (unsigned i = 0; i < JOBS; ++i)
    {
        if (jobs[i].id == id)
        {
            jobs[i].deadline = deadline;
            return ERR_OK;
        }
    }
    return SYS_INVALID_VALUE;
}

ErrorCode io_access_bus_transfer(uint8_t pt, uint16_t chapter, BusId bus, uint16_t address,
                                 const uint8_t *tx, uint16_t tx_len, uint8_t *rx, uint16_t rx_len,
                                 uint16_t id)
{
    if (!id || id >= 0x8000)
    {
        return SYS_INVALID_VALUE;
    }
    if (bus < BUS_I2C_USER || bus > BUS_UART_EXP)
    {
        return IO_NOT_DECLARED;
    }
    if (!io_runtime_queue() || (!tx_len && !rx_len) || (tx_len && !tx) || (rx_len && !rx))
    {
        return SYS_INVALID_VALUE;
    }
    BusJob *job = NULL;

    for (unsigned i = 0; i < JOBS; ++i)
    {
        if (jobs[i].id == id || (jobs[i].id && !jobs[i].cancelled && jobs[i].pt == pt))
        {
            return PRG_STATE_NOT_ALLOWED;
        }
        if (!jobs[i].id && !job)
        {
            job = &jobs[i];
        }
    }
    ErrorCode err = io_access_acquire(pt, chapter, RES_BUS, (uint8_t)bus, address, id);
    if (err != ERR_OK)
    {
        return err;
    }
    if (!job)
    {
        err = PRG_LIMITS;
        goto fail;
    }
    void *memory = NULL;
    err = hal_big_alloc((uint32_t)tx_len + rx_len, &memory);
    if (err != ERR_OK)
    {
        goto fail;
    }
    *job = (BusJob){.id = id,
                    .address = address,
                    .tx_len = tx_len,
                    .rx_len = rx_len,
                    .pt = pt,
                    .bus = (uint8_t)bus,
                    .storage = memory,
                    .target = rx,
                    .deadline = hal_time_us() + (uint64_t)D15_BUS_TIMEOUT_MS * 1000u};
    if (tx_len)
    {
        memcpy(memory, tx, tx_len);
    }
    if (rx_len)
    {
        memset(job->storage + tx_len, 0, rx_len);
    }
    err = hal_bus_transfer(bus,
                           address,
                           job->storage,
                           tx_len,
                           job->storage + tx_len,
                           rx_len,
                           (Completion){io_runtime_queue(), id});
    if (err == ERR_OK)
    {
        return ERR_OK;
    }
    (void)hal_big_free(memory);
    memset(job, 0, sizeof *job);
fail:
    (void)io_access_release(pt, RES_BUS, (uint8_t)bus, address);
    return err;
}

uint8_t io_bus_on_completion(HalCompletion *c)
{
    if (!c)
    {
        return 0;
    }

    for (unsigned i = 0; i < JOBS; ++i)
    {
        BusJob *job = &jobs[i];
        if (!job->id || job->id != c->operation_id)
        {
            continue;
        }
        if (job->cancelled || (int64_t)(hal_time_us() - job->deadline) >= 0)
        {
            c->status = IO_TIMEOUT;
        }
        else if (c->status == HAL_NO_ACK)
        {
            c->status = IO_NO_ACK;
        }
        else if (c->status == HAL_TIMEOUT)
        {
            c->status = IO_TIMEOUT;
        }
        if (c->status == ERR_OK && c->length != job->rx_len)
        {
            c->status = HAL_IO;
        }
        if (c->status == ERR_OK && job->rx_len)
        {
            memcpy(job->target, job->storage + job->tx_len, job->rx_len);
        }
        if (c->status != ERR_OK)
        {
            c->length = 0;
        }
        if (!job->cancelled)
        {
            (void)io_access_release(job->pt, RES_BUS, job->bus, job->address);
        }
        (void)hal_big_free(job->storage);
        memset(job, 0, sizeof *job);
        return 1;
    }
    return 0;
}

ErrorCode io_bus_quiescent(void)
{
    for (unsigned i = 0; i < JOBS; ++i)
    {
        if (jobs[i].id)
        {
            return HAL_BUSY;
        }
    }
    return ERR_OK;
}
