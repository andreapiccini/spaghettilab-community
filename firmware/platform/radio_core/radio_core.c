#include <string.h>
#include <stdatomic.h>
#include "radio_core.h"
#include "hal_platform_services.h"
#include "error_codes.h"

typedef struct
{
    RadioStatus status;
    RadioConfig config;
    uint32_t operation;
    uint16_t txHead;
    uint16_t txCount;
    uint8_t tx[RADIO_TX_BYTES];
} Link;

typedef struct
{
    Link links[RADIO_TRANSPORT_COUNT];
    RadioEvent rx[RADIO_RX_EVENTS];
    uint32_t serial;
    uint8_t count;
    uint8_t enabled;
} Core;

static _Atomic(Core *) core;
static HalLock *lock;

static uint8_t valid(RadioTransport kind)
{
    return (unsigned)kind < RADIO_TRANSPORT_COUNT;
}

void radioCoreReset(void)
{
    core = NULL;
    lock = NULL;
}

static void discard(RadioTransport kind)
{
    unsigned n = 0;

    for (unsigned i = 0; i < core->count; i++)
    {
        if (core->rx[i].transport != kind)
        {
            core->rx[n++] = core->rx[i];
        }
    }
    core->count = (uint8_t)n;
    core->links[kind].txHead = core->links[kind].txCount = 0;
}

static void event(RadioTransport kind, uint8_t type, uint32_t generation)
{
    /* At most14 data slots; two reserved control slots, one per transport.
     * Each control transition discards that transport's previous queued events. */
    if (core->count < RADIO_RX_EVENTS)
    {
        core->rx[core->count++] =
            (RadioEvent){.generation = generation, .kind = type, .transport = (uint8_t)kind};
    }
}

static ErrorCode serial(uint32_t *value)
{
    if (core->serial == UINT32_MAX)
    {
        return HAL_BUSY;
    }
    *value = ++core->serial;
    return ERR_OK;
}

ErrorCode radio_core_enable(uint8_t on)
{
    if (on > 1)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        if (!on)
        {
            return ERR_OK;
        }
        Core *created = NULL;
        HalLock *createdLock = NULL;
        ErrorCode err = hal_big_alloc(sizeof *created, (void **)&created);
        if (err != ERR_OK)
        {
            return err;
        }
        memset(created, 0, sizeof *created);
        err = hal_lock_create(&createdLock);
        if (err != ERR_OK)
        {
            (void)hal_big_free(created);
            return err;
        }
        /* Lifecycle has one Comm writer; status readers may already run.
         * Publish the immutable lock before exposing initialized state. */
        lock = createdLock;
        atomic_store_explicit(&core, created, memory_order_release);
    }
    hal_lock(lock);
    core->enabled = on;
    if (!on)
    {
        for (unsigned i = 0; i < RADIO_TRANSPORT_COUNT; i++)
        {
            Link *link = &core->links[i];
            uint8_t connected = link->status.connected;
            uint32_t generation = link->status.generation;
            discard((RadioTransport)i);
            memset(link, 0, sizeof *link);
            if (connected)
            {
                event((RadioTransport)i, RADIO_DISCONNECTED_EVENT, generation);
            }
        }
    }
    hal_unlock(lock);
    return ERR_OK;
}

ErrorCode radio_core_status(uint8_t *enabled)
{
    if (!enabled)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        *enabled = 0;
        return ERR_OK;
    }
    hal_lock(lock);
    *enabled = core->enabled;
    hal_unlock(lock);
    return ERR_OK;
}

static uint16_t length(const char *text, unsigned bound)
{
    uint16_t n = 0;

    while (n < bound && text[n])
    {
        n++;
    }
    return n;
}

ErrorCode radio_core_start(RadioTransport kind, const RadioConfig *config, uint32_t *operation)
{
    if (!valid(kind) || !operation)
    {
        return HAL_INVALID_PARAM;
    }
    if (kind == RADIO_WIFI)
    {
        if (!config || config->wifi_station > 1 || !config->port)
        {
            return HAL_INVALID_PARAM;
        }
        unsigned ssid = length(config->ssid, sizeof config->ssid);
        unsigned password = length(config->password, sizeof config->password);
        if (!ssid || ssid >= sizeof config->ssid || password < 8 || password >= 64)
        {
            return HAL_INVALID_PARAM;
        }
    }
    else if (config)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    Link *link = &core->links[kind];
    ErrorCode err = HAL_BUSY;
    if (core->enabled && link->status.state == RADIO_OFF)
    {
        uint32_t token;
        err = serial(&token);
        if (err == ERR_OK)
        {
            discard(kind);
            memset(link, 0, sizeof *link);
            if (config)
            {
                link->config = *config;
            }
            link->operation = token;
            link->status = (RadioStatus){.generation = token, .state = RADIO_STARTING};
            *operation = token;
        }
    }
    hal_unlock(lock);
    return err;
}

ErrorCode radio_core_wait(RadioTransport kind, uint32_t operation)
{
    if (!valid(kind) || !operation)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    Link *link = &core->links[kind];
    ErrorCode err = HAL_UNKNOWN_ID;
    if (core->enabled && link->operation == operation && link->status.state != RADIO_OFF &&
        link->status.state != RADIO_ERROR)
    {
        if (link->status.connected)
        {
            uint32_t generation = link->status.generation;
            discard(kind);
            link->status.connected = 0;
            event(kind, RADIO_DISCONNECTED_EVENT, generation);
        }
        link->status.state = RADIO_STARTING;
        err = ERR_OK;
    }
    hal_unlock(lock);
    return err;
}

ErrorCode radio_core_ready(RadioTransport kind, uint32_t operation)
{
    if (!valid(kind) || !operation)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    Link *link = &core->links[kind];
    ErrorCode err = HAL_UNKNOWN_ID;
    if (core->enabled && link->operation == operation && link->status.state == RADIO_STARTING)
    {
        link->status.state = RADIO_LISTENING;
        err = ERR_OK;
    }
    hal_unlock(lock);
    return err;
}

ErrorCode radio_core_attach(RadioTransport kind, uint32_t operation, uint32_t *generation)
{
    if (!valid(kind) || !operation || !generation)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    Link *link = &core->links[kind];
    ErrorCode err = HAL_UNKNOWN_ID;
    if (core->enabled && link->operation == operation && link->status.state == RADIO_LISTENING)
    {
        uint32_t token;
        err = serial(&token);
        if (err == ERR_OK)
        {
            discard(kind);
            link->status.generation = token;
            link->status.connected = 1;
            link->status.state = RADIO_CONNECTED;
            event(kind, RADIO_CONNECTED_EVENT, token);
            *generation = token;
        }
    }
    hal_unlock(lock);
    return err;
}

ErrorCode radio_core_detach(RadioTransport kind, uint32_t operation, uint32_t generation)
{
    if (!valid(kind) || !operation || !generation)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    Link *link = &core->links[kind];
    ErrorCode err = HAL_UNKNOWN_ID;
    if (link->operation == operation && link->status.connected &&
        link->status.generation == generation)
    {
        discard(kind);
        link->status.connected = 0;
        link->status.state = RADIO_LISTENING;
        event(kind, RADIO_DISCONNECTED_EVENT, generation);
        err = ERR_OK;
    }
    hal_unlock(lock);
    return err;
}

ErrorCode radio_core_error(RadioTransport kind, uint32_t operation, ErrorCode error)
{
    if (!valid(kind) || !operation || error == ERR_OK)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    Link *link = &core->links[kind];
    ErrorCode err = HAL_UNKNOWN_ID;
    if (link->operation == operation)
    {
        uint8_t connected = link->status.connected;
        uint32_t generation = link->status.generation;
        discard(kind);
        link->status.connected = 0;
        link->status.state = RADIO_ERROR;
        link->status.error = error;
        if (connected)
        {
            event(kind, RADIO_DISCONNECTED_EVENT, generation);
        }
        err = ERR_OK;
    }
    hal_unlock(lock);
    return err;
}

ErrorCode radio_core_feed(RadioTransport kind, uint32_t operation, uint32_t generation,
                          const uint8_t *bytes, uint16_t size)
{
    if (!valid(kind) || !operation || !generation || !bytes || !size ||
        size > 64u * (RADIO_RX_EVENTS - 2u))
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    Link *link = &core->links[kind];
    ErrorCode err = HAL_UNKNOWN_ID;
    if (core->enabled && link->operation == operation && link->status.connected &&
        link->status.generation == generation)
    {
        unsigned needed = (size + 63u) / 64u;
        unsigned data = 0;

        for (unsigned i = 0; i < core->count; i++)
        {
            data += core->rx[i].kind == RADIO_DATA;
        }
        err = HAL_BUSY;
        if (data + needed <= RADIO_RX_EVENTS - 2u && core->count + needed <= RADIO_RX_EVENTS)
        {
            for (unsigned at = 0; at < size;)
            {
                unsigned n = size - at;
                if (n > 64)
                {
                    n = 64;
                }
                RadioEvent *e = &core->rx[core->count++];
                *e = (RadioEvent){.generation = generation,
                                  .kind = RADIO_DATA,
                                  .transport = (uint8_t)kind,
                                  .length = (uint8_t)n};
                memcpy(e->data, bytes + at, n);
                at += n;
            }
            err = ERR_OK;
        }
    }
    hal_unlock(lock);
    return err;
}

ErrorCode radio_core_send(RadioTransport kind, uint32_t generation, const uint8_t *bytes,
                          uint16_t size, uint16_t *sent)
{
    if (!sent)
    {
        return HAL_INVALID_PARAM;
    }
    *sent = 0;
    if (!valid(kind) || !generation || !bytes || !size)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    Link *link = &core->links[kind];
    ErrorCode err = HAL_UNKNOWN_ID;
    if (core->enabled && link->status.connected && link->status.generation == generation)
    {
        uint16_t n = RADIO_TX_BYTES - link->txCount;
        if (n > size)
        {
            n = size;
        }

        for (unsigned i = 0; i < n; i++)
        {
            link->tx[(link->txHead + link->txCount + i) % RADIO_TX_BYTES] = bytes[i];
        }
        link->txCount += n;
        *sent = n;
        if (n)
        {
            err = ERR_OK;
        }
        else
        {
            err = HAL_BUSY;
        }
    }
    hal_unlock(lock);
    return err;
}

ErrorCode radio_core_receive(RadioEvent *out)
{
    if (!out)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    ErrorCode err = HAL_BUSY;
    if (core->count)
    {
        *out = core->rx[0];
        core->count--;
        memmove(core->rx, core->rx + 1, core->count * sizeof *core->rx);
        err = ERR_OK;
    }
    hal_unlock(lock);
    return err;
}

ErrorCode radio_core_link_status(RadioTransport kind, RadioStatus *status)
{
    if (!valid(kind) || !status)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        *status = (RadioStatus){0};
        return ERR_OK;
    }
    hal_lock(lock);
    *status = core->links[kind].status;
    hal_unlock(lock);
    return ERR_OK;
}

ErrorCode radio_core_configuration(RadioTransport kind, uint32_t operation, RadioConfig *config)
{
    if (!valid(kind) || !operation || !config)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    Link *link = &core->links[kind];
    ErrorCode err = HAL_UNKNOWN_ID;
    if (core->enabled && link->operation == operation)
    {
        *config = link->config;
        err = ERR_OK;
    }
    hal_unlock(lock);
    return err;
}

ErrorCode radio_core_tx_peek(RadioTransport kind, uint32_t generation, uint8_t *bytes,
                             uint16_t capacity, uint16_t *size)
{
    if (!valid(kind) || !generation || !bytes || !capacity || !size)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    Link *link = &core->links[kind];
    ErrorCode err = HAL_UNKNOWN_ID;
    if (core->enabled && link->status.connected && link->status.generation == generation)
    {
        uint16_t n = link->txCount;
        if (n > capacity)
        {
            n = capacity;
        }

        for (unsigned i = 0; i < n; i++)
        {
            bytes[i] = link->tx[(link->txHead + i) % RADIO_TX_BYTES];
        }
        *size = n;
        if (n)
        {
            err = ERR_OK;
        }
        else
        {
            err = HAL_BUSY;
        }
    }
    hal_unlock(lock);
    return err;
}

ErrorCode radio_core_tx_pending(RadioTransport kind, uint32_t generation, uint16_t *bytes)
{
    if (!bytes)
    {
        return HAL_INVALID_PARAM;
    }
    *bytes = 0;
    if (!valid(kind) || !generation)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    Link *link = &core->links[kind];
    ErrorCode err = HAL_UNKNOWN_ID;
    if (core->enabled && link->status.connected && link->status.generation == generation)
    {
        *bytes = link->txCount;
        err = ERR_OK;
    }
    hal_unlock(lock);
    return err;
}

ErrorCode radio_core_tx_consume(RadioTransport kind, uint32_t generation, uint16_t size)
{
    if (!valid(kind) || !generation)
    {
        return HAL_INVALID_PARAM;
    }
    if (!core)
    {
        return HAL_BUSY;
    }
    hal_lock(lock);
    Link *link = &core->links[kind];
    ErrorCode err = HAL_UNKNOWN_ID;
    if (core->enabled && link->status.connected && link->status.generation == generation)
    {
        err = HAL_INVALID_PARAM;
        if (size <= link->txCount)
        {
            link->txCount -= size;
            link->txHead = (link->txHead + size) % RADIO_TX_BYTES;
            err = ERR_OK;
        }
    }
    hal_unlock(lock);
    return err;
}
