/** PWR-02: announced CAN budget, separate from the real current protection.
 * Runtime/Safety reserve under a lock; only CAN publishes. A permission check
 * never consumes quota. Row claims are idempotent and released on proven HiZ.
 * This announced-sum protocol is not a distributed atomic allocator. */
#include <string.h>
#include "power.h"
#include "can_bridge.h"
#include "flow_channel.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "error_codes.h"
#include "decisions.h"
#include "diagnostics.h"
#include "system_tables.h"
#include "spaghetti/PowerQuota_1_0.h"
#define QUOTA_PEERS 31u
#define QUOTA_SUBJECT 1990u
#define QUOTA_LEASE_US 3000000u
#define DEFAULT_AVAILABLE_MA 1500u

typedef struct
{
    uint64_t seen;
    uint32_t lifetime;
    uint16_t reserved;
    uint16_t available;
    uint8_t node;
} QuotaPeer;

typedef struct
{
    HalLock *lock;
    HalQueue *wake;
    PowerQuotaObserver observer;
    /* node!=0 membership, protected by quota.lock, including stale quotas. */
    uint32_t peersMask;
    QuotaPeer peers[QUOTA_PEERS];
    uint64_t uid;
    uint64_t nextPublish;
    uint64_t lastDenied;
    uint32_t changed;
    uint16_t manual;
    uint16_t rows;
    uint16_t available;
    uint8_t subscribed;
    uint8_t wasMaster;
    uint8_t deniedSeen;
} QuotaState;

_Static_assert(sizeof(QuotaState) <= 1024, "quota bookkeeping must stay bounded");
static QuotaState *quota;

static unsigned rowCount(uint16_t rows)
{
    unsigned count = 0;

    for (; rows; rows &= (uint16_t)(rows - 1))
    {
        count++;
    }
    return count;
}

static uint32_t ownReserved(void)
{
    return quota->manual + rowCount(quota->rows) * D2_USER_CURRENT_LIMIT_MA;
}

static uint8_t localMaster(void)
{
    return flow_channel_gateway_linked();
}

static void changed(void)
{
    if (++quota->changed == 0)
    {
        ++quota->changed;
    }
}

static void wakeCan(void)
{
    if (quota->wake)
    {
        CanFrame event = {.id = UINT32_MAX};
        (void)hal_queue_send(quota->wake, &event);
    }
}

/* The route lifetime fences node reuse. A missing announcement while the same
 * identity remains present is uncertainty, not newly available current. */
static uint32_t remoteReserved(uint16_t *available, uint8_t *uncertain)
{
    uint8_t hasMaster = localMaster();
    uint64_t winner = quota->uid;
    if (hasMaster)
    {
        *available = quota->available;
    }
    else
    {
        *available = DEFAULT_AVAILABLE_MA;
    }
    uint32_t total = 0;
    *uncertain = 0;
    if (!quota->peersMask)
    {
        return 0;
    }
    uint64_t now = hal_time_us();

    for (unsigned i = 0; i < QUOTA_PEERS; i++)
    {
        QuotaPeer *peer = &quota->peers[i];
        if (!peer->node)
        {
            continue;
        }
        CanManagementPeer identity;
        if (can_bridge_management_source(peer->node, &identity) != ERR_OK ||
            identity.lifetime != peer->lifetime)
        {
            memset(peer, 0, sizeof *peer);
            quota->peersMask &= ~(UINT32_C(1) << i);
            continue;
        }
        total += peer->reserved;
        if (now < peer->seen || now - peer->seen >= QUOTA_LEASE_US)
        {
            *uncertain = 1;
            continue;
        }
        if (peer->available && (!hasMaster || identity.unique_id < winner))
        {
            hasMaster = 1;
            winner = identity.unique_id;
            *available = peer->available;
        }
    }
    return total;
}

static ErrorCode fits(uint16_t increase)
{
    if (!increase)
    {
        return ERR_OK;
    }
    uint16_t available;
    uint8_t uncertain;
    uint32_t remote = remoteReserved(&available, &uncertain);
    uint32_t own = ownReserved();
    if (uncertain || own + increase > UINT16_MAX || remote + own + increase > available)
    {
        return PWR_QUOTA_DENIED;
    }
    else
    {
        return ERR_OK;
    }
}

/* Surface a denial through the existing Flow log path without flooding it
 * when a pending row repeatedly checks admission. Never log under quota lock. */
static void reportDenied(uint16_t ma)
{
    uint16_t available = 0;
    uint8_t uncertain = 0;
    uint8_t notify = 0;
    hal_lock(quota->lock);
    uint64_t now = hal_time_us();
    if (!quota->deniedSeen || now - quota->lastDenied >= 1000000u)
    {
        quota->deniedSeen = 1;
        quota->lastDenied = now;
        notify = 1;
        (void)remoteReserved(&available, &uncertain);
    }
    hal_unlock(quota->lock);
    if (notify)
    {
        int32_t selectedArg1;
        if (uncertain)
        {
            selectedArg1 = -1;
        }
        else
        {
            selectedArg1 = available;
        }
        diagnostics_log(LOG_ERROR, LOG_SOURCE_POWER, PWR_QUOTA_DENIED, ma, selectedArg1);
    }
}

ErrorCode power_quota_init(void)
{
    void *memory = NULL;
    quota = NULL;
    ErrorCode err = hal_big_alloc(sizeof(QuotaState), &memory);
    if (err != ERR_OK)
    {
        return err;
    }
    QuotaState *state = memory;
    memset(state, 0, sizeof *state);
    err = hal_lock_create(&state->lock);
    if (err != ERR_OK)
    {
        hal_big_free(state);
        return err;
    }
    err = hal_unique_id(&state->uid);
    if (err != ERR_OK)
    {
        hal_big_free(state);
        return err;
    }
    state->available = DEFAULT_AVAILABLE_MA;
    state->changed = 1;
    quota = state;
    return ERR_OK;
}

ErrorCode power_request_quota(uint16_t ma)
{
    if (!quota)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(quota->lock);
    ErrorCode err = fits(ma);
    if (err == ERR_OK && ma)
    {
        quota->manual = (uint16_t)(quota->manual + ma);
        changed();
    }
    hal_unlock(quota->lock);
    if (err == ERR_OK && ma)
    {
        wakeCan();
    }
    if (err == PWR_QUOTA_DENIED)
    {
        reportDenied(ma);
    }
    return err;
}

ErrorCode power_release_quota(uint16_t ma)
{
    if (!quota)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(quota->lock);
    ErrorCode err;
    if (ma > quota->manual)
    {
        err = HAL_INVALID_PARAM;
    }
    else
    {
        err = ERR_OK;
    }
    if (err == ERR_OK && ma)
    {
        quota->manual -= ma;
        changed();
    }
    hal_unlock(quota->lock);
    if (err == ERR_OK && ma)
    {
        wakeCan();
    }
    return err;
}

static ErrorCode rowClaim(RowId row, uint8_t commit)
{
    if (row >= 16)
    {
        return ROW_UNKNOWN;
    }
    if (!quota)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(quota->lock);
    uint16_t bit = (uint16_t)(1u << row);
    uint16_t selectedIncrease;
    if (quota->rows & bit)
    {
        selectedIncrease = 0;
    }
    else
    {
        selectedIncrease = D2_USER_CURRENT_LIMIT_MA;
    }
    ErrorCode err = fits(selectedIncrease);
    uint8_t notify = err == ERR_OK && commit && !(quota->rows & bit);
    if (notify)
    {
        quota->rows |= bit;
        changed();
    }
    hal_unlock(quota->lock);
    if (notify)
    {
        wakeCan();
    }
    if (err == PWR_QUOTA_DENIED)
    {
        reportDenied(D2_USER_CURRENT_LIMIT_MA);
    }
    return err;
}

ErrorCode power_row_quota_check(RowId row)
{
    return rowClaim(row, 0);
}

ErrorCode power_row_quota_reserve(RowId row)
{
    return rowClaim(row, 1);
}

void power_row_quota_release(RowId row)
{
    if (row >= 16 || !quota)
    {
        return;
    }
    hal_lock(quota->lock);
    uint16_t bit = (uint16_t)(1u << row);
    uint8_t notify = (quota->rows & bit) != 0;
    if (notify)
    {
        quota->rows &= (uint16_t)~bit;
        changed();
    }
    hal_unlock(quota->lock);
    if (notify)
    {
        wakeCan();
    }
}

ErrorCode power_set_available_ma(uint16_t ma)
{
    if (!quota || !ma)
    {
        return HAL_INVALID_PARAM;
    }
    if (!localMaster())
    {
        return HAL_FORBIDDEN;
    }
    hal_lock(quota->lock);
    uint8_t notify = quota->available != ma;
    if (notify)
    {
        quota->available = ma;
        changed();
    }
    hal_unlock(quota->lock);
    if (notify)
    {
        wakeCan();
    }
    return ERR_OK;
}

ErrorCode power_quota_snapshot(uint16_t *reserved, uint16_t *available)
{
    if (!quota || !reserved || !available)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(quota->lock);
    uint8_t uncertain;
    (void)remoteReserved(available, &uncertain);
    *reserved = (uint16_t)ownReserved();
    hal_unlock(quota->lock);
    return ERR_OK;
}

ErrorCode power_peer_quota(uint8_t node, uint16_t *reserved)
{
    if (!quota || !reserved || node < 1 || node > 125)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = COM_UNKNOWN_BOARD;
    hal_lock(quota->lock);
    uint16_t available;
    uint8_t uncertain;
    (void)remoteReserved(&available, &uncertain);

    for (unsigned i = 0; i < QUOTA_PEERS; i++)
    {
        if (quota->peers[i].node == node)
        {
            QuotaPeer *peer = &quota->peers[i];
            uint64_t now = hal_time_us();
            if (now >= peer->seen && now - peer->seen < QUOTA_LEASE_US)
            {
                *reserved = peer->reserved;
                err = ERR_OK;
            }
            else
            {
                err = PWR_QUOTA_DENIED;
            }
            break;
        }
    }
    hal_unlock(quota->lock);
    return err;
}

static void receiveQuota(uint8_t node, const uint8_t *data, uint16_t len, uint8_t tid)
{
    (void)tid;
    if (!quota || !data || len != 4)
    {
        return;
    }
    uint64_t received;
    uint64_t now = hal_time_us();
    CanManagementPeer identity;
    if (can_bridge_message_received_at(node, QUOTA_SUBJECT, &received) != ERR_OK ||
        received > now || now - received >= QUOTA_LEASE_US ||
        can_bridge_management_source(node, &identity) != ERR_OK ||
        received < identity.confirmed_at_us)
    {
        return;
    }
    spaghetti_PowerQuota_1_0 value;
    size_t size = len;
    if (spaghetti_PowerQuota_1_0_deserialize_(&value, data, &size) < 0)
    {
        return;
    }
    hal_lock(quota->lock);
    uint16_t available;
    uint8_t uncertain;
    (void)remoteReserved(&available, &uncertain);
    int slot = -1;

    for (unsigned i = 0; i < QUOTA_PEERS; i++)
    {
        if (quota->peers[i].node == node)
        {
            slot = (int)i;
            break;
        }
        if (!quota->peers[i].node && slot < 0)
        {
            slot = (int)i;
        }
    }
    if (slot >= 0)
    {
        quota->peers[slot] = (QuotaPeer){.seen = received,
                                         .lifetime = identity.lifetime,
                                         .reserved = value.reserved_ma,
                                         .available = value.available_ma,
                                         .node = node};
        quota->peersMask |= UINT32_C(1) << slot;
    }
    PowerQuotaObserver observer = quota->observer;
    hal_unlock(quota->lock);
    if (slot >= 0 && observer)
    {
        observer(identity.unique_id, value.reserved_ma);
    }
}

void power_set_quota_observer(PowerQuotaObserver observer)
{
    if (!quota)
    {
        return;
    }
    hal_lock(quota->lock);
    quota->observer = observer;
    hal_unlock(quota->lock);
}

ErrorCode power_can_init(HalQueue *queue)
{
    if (!quota || !queue)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err =
        can_bridge_subscribe(QUOTA_SUBJECT, spaghetti_PowerQuota_1_0_EXTENT_BYTES_, receiveQuota);
    if (err == ERR_OK)
    {
        hal_lock(quota->lock);
        quota->wake = queue;
        quota->subscribed = 1;
        changed();
        hal_unlock(quota->lock);
    }
    return err;
}

ErrorCode power_can_round(void)
{
    if (!quota || !quota->subscribed)
    {
        return HAL_INVALID_PARAM;
    }
    uint64_t now = hal_time_us();
    hal_lock(quota->lock);
    uint8_t master = localMaster();
    if (master != quota->wasMaster)
    {
        quota->wasMaster = master;
        changed();
    }
    uint16_t available;
    uint8_t uncertain;
    (void)remoteReserved(&available, &uncertain);
    if (!quota->changed && now < quota->nextPublish)
    {
        hal_unlock(quota->lock);
        return ERR_OK;
    }
    uint16_t selectedAvailableMa;
    if (master)
    {
        selectedAvailableMa = quota->available;
    }
    else
    {
        selectedAvailableMa = 0;
    }
    spaghetti_PowerQuota_1_0 value = {.reserved_ma = (uint16_t)ownReserved(),
                                      .available_ma = selectedAvailableMa};
    uint32_t version = quota->changed;
    PowerQuotaObserver observer = quota->observer;
    uint64_t uid = quota->uid;
    hal_unlock(quota->lock);
    if (observer)
    {
        observer(uid, value.reserved_ma);
    }
    uint8_t data[4];
    size_t size = sizeof data;
    if (spaghetti_PowerQuota_1_0_serialize_(&value, data, &size) < 0)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = can_bridge_publish(QUOTA_SUBJECT, 4, data, (uint16_t)size);
    if (err == ERR_OK)
    {
        hal_lock(quota->lock);
        if (quota->changed == version)
        {
            quota->changed = 0;
        }
        quota->nextPublish = hal_time_us() + 1000000u;
        hal_unlock(quota->lock);
    }
    return err;
}
