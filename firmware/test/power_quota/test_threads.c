/** PWR-02: actual concurrent reservation calls, not sequential interleaving. */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>
#include "power.h"
#include "can_bridge.h"
#include "flow_channel.h"
#include "sim_control.h"
#include "hal_platform_services.h"
#include "error_codes.h"
static atomic_uint start;
static atomic_uint releaseClaims;
static atomic_uint arrived;
static atomic_uint granted;
static atomic_uint denied;
static atomic_uint failed;
static atomic_uint finished;

/* Match the quota module's explicit gateway-status boundary. Do not define
 * unrelated real Flow entry points, which may be linked transitively. */
uint8_t flow_channel_gateway_linked(void)
{
    return 0;
}

ErrorCode can_bridge_management_source(uint8_t node, CanManagementPeer *out)
{
    (void)node;
    (void)out;
    return COM_UNKNOWN_BOARD;
}

ErrorCode can_bridge_message_received_at(uint8_t node, uint16_t subject, uint64_t *at)
{
    (void)node;
    (void)subject;
    (void)at;
    return HAL_INVALID_PARAM;
}

ErrorCode can_bridge_subscribe(uint16_t subject, uint16_t extent, CanHandler callback)
{
    (void)subject;
    (void)extent;
    (void)callback;
    return HAL_INVALID_PARAM;
}

ErrorCode can_bridge_publish(uint16_t subject, uint8_t priority, const uint8_t *data, uint16_t len)
{
    (void)subject;
    (void)priority;
    (void)data;
    (void)len;
    return HAL_INVALID_PARAM;
}

static void pauseUs(unsigned us)
{
    struct timespec delay = {0, (long)us * 1000};
    nanosleep(&delay, NULL);
}

static void snapshotLimit(void)
{
    uint16_t reserved;
    uint16_t available;
    if (power_quota_snapshot(&reserved, &available) != ERR_OK || available != 1500 ||
        reserved > 1500)
    {
        atomic_store(&failed, 1);
    }
}

static void *worker(void *argument)
{
    unsigned row = (unsigned)(uintptr_t)argument;

    while (!atomic_load(&start))
    {
        pauseUs(100);
    }
    ErrorCode err = power_request_quota(300);
    if (err == ERR_OK)
    {
        atomic_fetch_add(&granted, 1);
    }
    else if (err == PWR_QUOTA_DENIED)
    {
        atomic_fetch_add(&denied, 1);
    }
    else
    {
        atomic_store(&failed, 1);
    }
    atomic_fetch_add(&arrived, 1);

    while (!atomic_load(&releaseClaims))
    {
        pauseUs(100);
    }
    if (err == ERR_OK && power_release_quota(300) != ERR_OK)
    {
        atomic_store(&failed, 1);
    }

    for (unsigned i = 0; i < 1000; i++)
    {
        if (row & 1)
        {
            err = power_request_quota(300);
        }
        else
        {
            err = power_row_quota_reserve((RowId)row);
        }
        if (err == ERR_OK)
        {
            if (!(row & 1) && power_row_quota_reserve((RowId)row) != ERR_OK)
            {
                atomic_store(&failed, 1);
            }
            snapshotLimit();
            pauseUs(10);
            if (row & 1)
            {
                if (power_release_quota(300) != ERR_OK)
                {
                    atomic_store(&failed, 1);
                }
            }
            else
            {
                power_row_quota_release((RowId)row);
            }
        }
        else if (err != PWR_QUOTA_DENIED)
        {
            atomic_store(&failed, 1);
        }
    }
    atomic_fetch_add(&finished, 1);
    return NULL;
}

static int waitCount(atomic_uint *counter, unsigned target)
{
    uint64_t deadline = hal_time_us() + 5000000;

    while (atomic_load(counter) < target && hal_time_us() < deadline)
    {
        pauseUs(100);
    }
    return atomic_load(counter) == target;
}

int main(void)
{
    simReset();
    if (power_quota_init() != ERR_OK)
    {
        return 1;
    }
    pthread_t workers[8];

    for (unsigned i = 0; i < 8; i++)
    {
        if (pthread_create(&workers[i], NULL, worker, (void *)(uintptr_t)i))
        {
            return 2;
        }
    }
    atomic_store(&start, 1);
    if (!waitCount(&arrived, 8))
    {
        return 3;
    }
    uint16_t reserved;
    uint16_t available;
    if (power_quota_snapshot(&reserved, &available) != ERR_OK || reserved != 1500 ||
        atomic_load(&granted) != 5 || atomic_load(&denied) != 3)
    {
        return 4;
    }
    atomic_store(&releaseClaims, 1);
    if (!waitCount(&finished, 8))
    {
        return 5;
    }

    for (unsigned i = 0; i < 8; i++)
    {
        pthread_join(workers[i], NULL);
    }
    if (power_quota_snapshot(&reserved, &available) != ERR_OK || reserved || atomic_load(&failed))
    {
        return 6;
    }
    simReset();
    puts(
        "Eight simultaneous claims admit exactly five; 8000 concurrent manual/row operations retain a bounded, fully released quota");
    return 0;
}
