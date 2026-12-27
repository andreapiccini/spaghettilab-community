/** DEV-01. The middleware owns no interpreter and interprets no class id. */
#include <string.h>
#include <stdatomic.h>
#include "device_registry.h"
#include "registry_private.h"
#include "hal_platform_services.h"
#include "hal_types.h"
#include "internal_bus.h"
#include "error_codes.h"
_Static_assert(sizeof(Command) == 12, "driver command layout must be 12 bytes");
RegistryState registry;
#if defined(SBB_EXPERIMENT_REGISTRY_TABLES_PSRAM) && SBB_EXPERIMENT_REGISTRY_TABLES_PSRAM
static void *registry_tables_storage;

static void releaseRegistryTables(void)
{
    (void)hal_big_static_release(&registry_tables_storage);
    registry.entries = NULL;
    registry.requests = NULL;
    registry.raw = NULL;
}
#endif
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
static void *registry_token_storage_slot;
#endif
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_B) && SBB_EXPERIMENT_R2_EVENT_SERVICES_B
atomic_uint registryWorkNeeded;
_Static_assert(sizeof(atomic_uint) == 4 && _Alignof(atomic_uint) >= 4,
               "Aligned registry work hint");

uint8_t device_registry_maintenance_needed(void)
{
    return !registry.lock || atomic_load_explicit(&registryWorkNeeded, memory_order_acquire) != 0;
}

void registry_mark_work_locked(void)
{
    atomic_store_explicit(&registryWorkNeeded, 1, memory_order_release);
}
#endif

DeviceEntry *registry_find(uint16_t id)
{
    for (unsigned i = 0; i < registry.count; ++i)
    {
        if (registry.entries[i].device_id == id)
        {
            return &registry.entries[i];
        }
    }
    return NULL;
}

ErrorCode device_registry_init(void)
{
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_B) && SBB_EXPERIMENT_R2_EVENT_SERVICES_B
    atomic_store_explicit(&registryWorkNeeded, 0, memory_order_relaxed);
#endif
    memset(&registry, 0, sizeof registry);
    ErrorCode err = ERR_OK;
#if defined(SBB_EXPERIMENT_REGISTRY_TABLES_PSRAM) && SBB_EXPERIMENT_REGISTRY_TABLES_PSRAM
    err = hal_big_static_alloc(sizeof(RegistryTables), &registry_tables_storage);
    if (err != ERR_OK)
    {
        return err; /* lock stays NULL: ordinary pre-init guards hold. */
    }
    RegistryTables *tables = registry_tables_storage;
    memset(tables, 0, sizeof *tables);
    registry.entries = tables->entries;
    registry.requests = tables->requests;
    registry.raw = tables->raw;
#endif
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
    err = hal_big_static_alloc(REGISTRY_TOKEN_BYTES, &registry_token_storage_slot);
    registry.token_storage = registry_token_storage_slot;
    if (err != ERR_OK)
    {
#if defined(SBB_EXPERIMENT_REGISTRY_TABLES_PSRAM) && SBB_EXPERIMENT_REGISTRY_TABLES_PSRAM
        releaseRegistryTables();
#endif
        return err;
    }
    memset(REGISTRY_TOKENS, 0, REGISTRY_TOKEN_BYTES);
#endif
    registry.epoch = 1;
    registry_remote_init();
    err = hal_lock_create(&registry.lock);
    if (err == ERR_OK)
    {
        err = registry_health_init();
    }
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
    if (err != ERR_OK)
    {
        (void)hal_big_static_release(&registry_token_storage_slot);
        registry.token_storage = NULL;
        registry.lock = NULL;
    }
#endif
#if defined(SBB_EXPERIMENT_REGISTRY_TABLES_PSRAM) && SBB_EXPERIMENT_REGISTRY_TABLES_PSRAM
    if (err != ERR_OK)
    {
        releaseRegistryTables();
    }
#endif
    return err;
}

static ErrorCode valid(const DeviceDescription *d)
{
    if (d->device_id == 0xffff)
    {
        return SYS_INVALID_VALUE; /* VM_NO_DEVICE sentinel. */
    }
    if (d->bus != 0xff && (d->bus < BUS_I2C_USER || d->bus > BUS_UART_EXP))
    {
        return SYS_INVALID_VALUE;
    }
    if (d->bus == BUS_I2C_USER && (d->address < 8 || d->address > 0x77))
    {
        return SYS_INVALID_VALUE;
    }

    for (unsigned r = 0; r < 3; ++r)
    {
        if (d->rows[r] != 0xff && d->rows[r] >= 16)
        {
            return SYS_INVALID_VALUE;
        }
    }
    if (d->topic_count && (d->first_topic_network < 256 ||
                           (uint32_t)d->first_topic_network + d->topic_count > 65536u))
    {
        return SYS_INVALID_VALUE;
    }
    return ERR_OK;
}

ErrorCode device_registry_build(const DeviceDescription *devices, uint8_t count,
                                uint64_t this_board)
{
    if (!registry.lock || count > DEVICE_REGISTRY_MAX || (count && !devices))
    {
        return SYS_INVALID_VALUE;
    }
    if (device_registry_quiescent() != ERR_OK)
    {
        return HAL_BUSY;
    }

    for (unsigned i = 0; i < count; ++i)
    {
        ErrorCode err = valid(&devices[i]);
        if (err != ERR_OK)
        {
            return err;
        }

        for (unsigned j = 0; j < i; ++j)
        {
            if (devices[j].device_id == devices[i].device_id)
            {
                return SYS_INVALID_VALUE;
            }
            if (devices[i].topic_count && devices[j].topic_count &&
                devices[i].first_topic_network <
                    (uint32_t)devices[j].first_topic_network + devices[j].topic_count &&
                devices[j].first_topic_network <
                    (uint32_t)devices[i].first_topic_network + devices[i].topic_count)
            {
                return SYS_INVALID_VALUE;
            }
        }
    }
    hal_lock(registry.lock);
    if (++registry.epoch == 0)
    {
        ++registry.epoch;
    }
    registry_health_detach_locked();
    memset(registry.entries, 0, DEVICE_REGISTRY_MAX * sizeof registry.entries[0]);
    registry.count = count;
    if (count)
    {
        registry_mark_work_locked();
    }
    memset(registry.remoteKnown, 0, sizeof registry.remoteKnown);
    memset(registry.remoteReachable, 0, sizeof registry.remoteReachable);
    memset(registry.remoteDirty, 0, sizeof registry.remoteDirty);
    memset(registry.remoteLost, 0, sizeof registry.remoteLost);

    for (unsigned i = 0; i < count; ++i)
    {
        const DeviceDescription *d = &devices[i];
        uint64_t selectedBoard;
        if (d->board)
        {
            selectedBoard = d->board;
        }
        else
        {
            selectedBoard = this_board;
        }
        DeviceState selectedState;
        if ((!d->board || d->board == this_board))
        {
            selectedState = DEVICE_STARTING;
        }
        else
        {
            selectedState = DEVICE_UNREACHABLE;
        }
        ErrorCode selectedLastError;
        if ((!d->board || d->board == this_board))
        {
            selectedLastError = ERR_OK;
        }
        else
        {
            selectedLastError = DEV_UNREACHABLE;
        }
        registry.entries[i] =
            (DeviceEntry){.device_id = d->device_id,
                          .class_id = d->class_id,
                          .board = selectedBoard,
                          .node = 0xff,
                          .driver_chapter = d->driver_chapter,
                          .instance = DEVICE_NO_INSTANCE,
                          .local = !d->board || d->board == this_board,
                          .binding = {.bus = d->bus,
                                      .address = d->address,
                                      .rows = {d->rows[0], d->rows[1], d->rows[2]}},
                          .first_topic = 0xff,
                          .topic_count = d->topic_count,
                          .first_topic_network = d->first_topic_network,
                          .state = selectedState,
                          .last_error = selectedLastError};
        registry.remoteKnown[i] = registry.remoteLost[i] = !registry.entries[i].local;
    }
    hal_unlock(registry.lock);

    for (unsigned i = 0; i < count; ++i)
    {
        DeviceEntry e;
        device_registry_entry((uint8_t)i, &e);
        registry_state_event(&e);
    }
    return ERR_OK;
}

ErrorCode device_registry_detach(void)
{
    if (!registry.lock)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(registry.lock);
    registry_cancel_all_locked();
    if (!registry_quiet_locked())
    {
        hal_unlock(registry.lock);
        return HAL_BUSY;
    }
    registry_health_detach_locked();
    registry.commandTable = NULL;
    registry.commandCount = 0;
    uint32_t changed = 0;

    for (unsigned i = 0; i < registry.count; ++i)
    {
        DeviceEntry *e = &registry.entries[i];
        DeviceState next;
        if (!e->local && registry.remoteKnown[i] && !registry.remoteReachable[i])
        {
            next = DEVICE_UNREACHABLE;
        }
        else
        {
            next = DEVICE_STARTING;
        }
        ErrorCode error;
        if (next == DEVICE_UNREACHABLE)
        {
            error = DEV_UNREACHABLE;
        }
        else
        {
            error = ERR_OK;
        }
        if (e->state != next || e->last_error != error)
        {
            changed |= 1u << i;
        }
        e->instance = DEVICE_NO_INSTANCE;
        e->first_topic = 0xff;
        e->state = next;
        e->retries = 0;
        e->last_error = error;
        memset(e->commands, 0, sizeof e->commands);
    }
    hal_unlock(registry.lock);

    for (unsigned i = 0; i < registry.count; ++i)
    {
        if (changed & (1u << i))
        {
            DeviceEntry e;
            device_registry_entry((uint8_t)i, &e);
            registry_state_event(&e);
        }
    }
    return ERR_OK;
}

ErrorCode device_registry_resolve_topics(void)
{
    if (!registry.lock)
    {
        return SYS_INVALID_VALUE;
    }
    uint8_t first[DEVICE_REGISTRY_MAX];
    ErrorCode err = ERR_OK;
    hal_lock(registry.lock);

    for (unsigned i = 0; i < registry.count && err == ERR_OK; ++i)
    {
        DeviceEntry *e = &registry.entries[i];
        first[i] = 0xff;

        for (unsigned n = 0; n < e->topic_count; ++n)
        {
            uint8_t local;
            err = internal_bus_find((uint16_t)(e->first_topic_network + n), &local);
            if (err != ERR_OK)
            {
                break;
            }
            if (!n)
            {
                first[i] = local;
            }
            else if ((unsigned)first[i] + n != local)
            {
                err = SYS_INVALID_VALUE;
                break;
            }
        }
    }
    if (err == ERR_OK)
    {
        for (unsigned i = 0; i < registry.count; ++i)
        {
            registry.entries[i].first_topic = first[i];
        }
    }
    hal_unlock(registry.lock);
    return err;
}

ErrorCode device_registry_set_instance(uint16_t id, uint8_t pt)
{
    if (!registry.lock || pt >= 32)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(registry.lock);
    DeviceEntry *e = registry_find(id);
    ErrorCode err = DEV_UNKNOWN;
    if (e && e->local)
    {
        err = ERR_OK;
        if (e->instance != DEVICE_NO_INSTANCE && e->instance != pt)
        {
            err = PRG_STATE_NOT_ALLOWED;
        }

        for (unsigned i = 0; i < registry.count; ++i)
        {
            if (registry.entries[i].instance == pt && &registry.entries[i] != e)
            {
                err = PRG_STATE_NOT_ALLOWED;
            }
        }
        if (err == ERR_OK)
        {
            e->instance = pt;
        }
    }
    hal_unlock(registry.lock);
    return err;
}

ErrorCode device_registry_locate(uint16_t id, uint64_t *board, uint8_t *instance)
{
    if (!registry.lock || !board || !instance)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(registry.lock);
    DeviceEntry *e = registry_find(id);
    if (e)
    {
        *board = e->board;
        *instance = e->instance;
    }
    hal_unlock(registry.lock);
    if (e)
    {
        return ERR_OK;
    }
    else
    {
        return DEV_UNKNOWN;
    }
}

ErrorCode device_registry_status(uint16_t id, DeviceState *state)
{
    if (!registry.lock || !state)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(registry.lock);
    DeviceEntry *e = registry_find(id);
    if (e)
    {
        unsigned i = (unsigned)(e - registry.entries);
        if (!e->local && registry.remoteKnown[i] && !registry.remoteReachable[i])
        {
            *state = DEVICE_UNREACHABLE;
        }
        else
        {
            *state = e->state;
        }
    }
    hal_unlock(registry.lock);
    if (e)
    {
        return ERR_OK;
    }
    else
    {
        return DEV_UNKNOWN;
    }
}

ErrorCode device_registry_binding(uint8_t pt, uint8_t field, uint32_t *value)
{
    if (!registry.lock || !value || pt >= 32 || field > 5)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = DEV_UNKNOWN;
    hal_lock(registry.lock);

    for (unsigned i = 0; i < registry.count; ++i)
    {
        DeviceEntry *e = &registry.entries[i];
        if (!e->local || e->instance != pt)
        {
            continue;
        }
        if (field == 0)
        {
            *value = e->binding.bus;
        }
        else
        {
            if (field == 1)
            {
                if (e->binding.bus == 0xff)
                {
                    *value = 0xff;
                }
                else
                {
                    *value = e->binding.address;
                }
            }
            else
            {
                if (field == 5)
                {
                    *value = e->device_id;
                }
                else
                {
                    *value = e->binding.rows[field - 2];
                }
            }
        }
        err = ERR_OK;
        break;
    }
    hal_unlock(registry.lock);
    return err;
}

ErrorCode device_registry_count(uint8_t *count)
{
    if (!registry.lock || !count)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(registry.lock);
    *count = registry.count;
    hal_unlock(registry.lock);
    return ERR_OK;
}

ErrorCode device_registry_entry(uint8_t index, DeviceEntry *entry)
{
    if (!registry.lock || !entry)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(registry.lock);
    ErrorCode err;
    if (index < registry.count)
    {
        err = ERR_OK;
    }
    else
    {
        err = DEV_UNKNOWN;
    }
    if (err == ERR_OK)
    {
        *entry = registry.entries[index];
        if (!entry->local && registry.remoteKnown[index] && !registry.remoteReachable[index])
        {
            entry->state = DEVICE_UNREACHABLE;
            entry->last_error = DEV_UNREACHABLE;
            entry->node = 255;
        }
    }
    hal_unlock(registry.lock);
    return err;
}

ErrorCode device_registry_topic(uint8_t pt, uint16_t ordinal, uint16_t *network)
{
    if (!registry.lock || !network || pt >= 32)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = DEV_UNKNOWN;
    hal_lock(registry.lock);

    for (unsigned i = 0; i < registry.count; ++i)
    {
        DeviceEntry *e = &registry.entries[i];
        if (!e->local || e->instance != pt)
        {
            continue;
        }
        if (ordinal < e->topic_count)
        {
            err = ERR_OK;
        }
        else
        {
            err = IO_NOT_DECLARED;
        }
        if (err == ERR_OK)
        {
            *network = (uint16_t)(e->first_topic_network + ordinal);
        }
        break;
    }
    hal_unlock(registry.lock);
    return err;
}

ErrorCode device_registry_set_board_reachable(uint64_t board, uint8_t reachable)
{
    if (!registry.lock || !board || reachable > 1)
    {
        return SYS_INVALID_VALUE;
    }
    uint8_t changed = 0;
    hal_lock(registry.lock);

    for (unsigned i = 0; i < registry.count; i++)
    {
        if (registry.entries[i].local || registry.entries[i].board != board)
        {
            continue;
        }
        if (!registry.remoteKnown[i] || registry.remoteReachable[i] != reachable)
        {
            registry.remoteKnown[i] = 1;
            registry.remoteReachable[i] = reachable;
            registry.remoteDirty[i] = 1;
            if (!reachable)
            {
                registry.remoteLost[i] = 1;
            }
            registry_health_reachability_capture_locked(i);
            changed = 1;
        }
    }
    HalQueue *queue = registry.runtime;
    hal_unlock(registry.lock);
    if (changed && queue)
    {
        HalCompletion wake = {HAL_OPERATION_WAKE, ERR_OK, 0};
        (void)hal_queue_send(queue, &wake);
    }
    return ERR_OK;
}

void registry_reachability_round(void)
{
    struct Change
    {
        uint16_t id;
        DeviceState state;
        ErrorCode error;
    } changed[DEVICE_REGISTRY_MAX];

    uint8_t count = 0;
    hal_lock(registry.lock);

    for (unsigned i = 0; i < registry.count; i++)
    {
        if (registry.remoteDirty[i])
        {
            registry.remoteDirty[i] = 0;
            uint8_t lost = registry.remoteLost[i];
            registry.remoteLost[i] = 0;
            DeviceEntry *e = &registry.entries[i];
            if (e->local)
            {
                continue;
            }
            registry_health_reachability_apply_locked(i);
            DeviceState state;
            if (registry.remoteReachable[i])
            {
                state = DEVICE_STARTING;
            }
            else
            {
                state = DEVICE_UNREACHABLE;
            }
            ErrorCode error;
            if (registry.remoteReachable[i])
            {
                error = ERR_OK;
            }
            else
            {
                error = DEV_UNREACHABLE;
            }
            if ((!registry.remoteReachable[i] && (e->state != state || e->last_error != error)) ||
                (registry.remoteReachable[i] && (lost || e->state == DEVICE_UNREACHABLE)))
            {
                e->state = state;
                e->last_error = error;
                e->retries = 0;
                changed[count++] = (struct Change){e->device_id, state, error};
            }
        }
    }
    hal_unlock(registry.lock);

    for (unsigned i = 0; i < count; i++)
    {
        DeviceEntry event = {
            .device_id = changed[i].id, .state = changed[i].state, .last_error = changed[i].error};
        registry_state_event(&event);
    }
}
