/** DEV-02: Runtime-owned four-command FIFOs and retained reply records.
 * Token low bits identify the driver; high bits are a generation. Tokens
 * handed to a driver stay reserved across caller timeout until retired. */
#include <string.h>
#include <stdatomic.h>
#include "registry_private.h"
#include "decisions.h"
#include "error_codes.h"

static uint16_t u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint8_t used(uint16_t t)
{
    return (REGISTRY_TOKENS[t >> 3] >> (t & 7)) & 1;
}

static void reserve(uint16_t t)
{
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
    if (used(t))
    {
        return;
    }
    ++registry.tokenUsed;
#endif
    REGISTRY_TOKENS[t >> 3] |= (uint8_t)(1u << (t & 7));
}

static void retire(uint16_t t)
{
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
    if (!used(t))
    {
        return;
    }
    --registry.tokenUsed;
#endif
    REGISTRY_TOKENS[t >> 3] &= (uint8_t)~(1u << (t & 7));
}

static DeviceRequest *byToken(uint16_t t)
{
    for (unsigned i = 0; i < 32; ++i)
    {
        if (registry.requests[i].state && registry.requests[i].token == t)
        {
            return &registry.requests[i];
        }
    }
    return NULL;
}

static ErrorCode allowed(uint16_t chapter, uint16_t command)
{
    if (command == 0xffff)
    {
        return DEV_COMMAND_REJECTED; /* reserved for DEV-03 reinit */
    }

    for (unsigned i = 0; i < registry.commandCount; ++i)
    {
        const uint8_t *e = registry.commandTable + 4 * i;
        if (u16(e) == chapter && u16(e + 2) == command)
        {
            return ERR_OK;
        }
    }
    return DEV_COMMAND_REJECTED;
}

ErrorCode registry_target_locked(uint16_t id, uint16_t command, DeviceEntry **out)
{
    DeviceEntry *e = registry_find(id);
    if (!e)
    {
        return DEV_UNKNOWN;
    }
    unsigned index = (unsigned)(e - registry.entries);
    if ((e->local && e->instance == DEVICE_NO_INSTANCE) ||
        (!e->local && (!registry.peer || !registry.remoteReachable[index])) ||
        e->state == DEVICE_UNREACHABLE || e->state == DEVICE_ABSENT)
    {
        return DEV_UNREACHABLE;
    }
    if (e->state == DEVICE_ERROR)
    {
        return DEV_DRIVER_ERROR;
    }
    /* DEV-04: only the owning board knows the driver template/command table.
     * A proxy needs neither a local DriverDef nor a matching chapter number. */
    ErrorCode err;
    if (e->local)
    {
        err = allowed(e->driver_chapter, command);
    }
    else
    {
        if (command == 0xffff)
        {
            err = DEV_COMMAND_REJECTED;
        }
        else
        {
            err = ERR_OK;
        }
    }
    if (err != ERR_OK)
    {
        return err;
    }
    if (registry.queued[e - registry.entries] >= 4)
    {
        return DEV_COMMAND_REJECTED;
    }
    *out = e;
    return ERR_OK;
}

static void wake(void)
{
    registry_mark_work_locked();
    const HalCompletion c = {HAL_OPERATION_WAKE, ERR_OK, 0};
    registry.wakePending = !registry.runtime || hal_queue_send(registry.runtime, &c) != ERR_OK;
}

static void enqueue(DeviceEntry *e, uint16_t command, int32_t arg, uint16_t token,
                    uint64_t deadline)
{
    unsigned i = (unsigned)(e - registry.entries);
    e->commands[registry.queued[i]++] =
        (Command){command, token, arg, (uint32_t)((deadline + 999u) / 1000u)};
    wake();
}

static void post(DeviceRequest *r)
{
    if (r->state == REQUEST_READY && registry.runtime)
    {
        const HalCompletion c = {r->operation, r->status, 0};
        if (hal_queue_send(registry.runtime, &c) == ERR_OK)
        {
            r->state = REQUEST_POSTED;
        }
    }
}

void registryCompleteLocked(DeviceRequest *r, int32_t value, ErrorCode status)
{
    r->result = value;
    r->status = status;
    r->state = REQUEST_READY;
    wake();
}

ErrorCode device_registry_bind_queue(HalQueue *runtime)
{
    if (!registry.lock || !runtime)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(registry.lock);
    registry.runtime = runtime;
    hal_unlock(registry.lock);
    return ERR_OK;
}

ErrorCode device_registry_load_commands(const uint8_t *commands, uint16_t count)
{
    if (!registry.lock || (count && !commands))
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(registry.lock);
    registry.commandTable = commands;
    registry.commandCount = count;
    hal_unlock(registry.lock);
    return ERR_OK;
}

ErrorCode device_registry_allowed(uint16_t chapter, uint16_t command)
{
    if (!registry.lock)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(registry.lock);
    ErrorCode err = allowed(chapter, command);
    hal_unlock(registry.lock);
    return err;
}

ErrorCode device_registry_command(uint16_t id, uint16_t command, int32_t argument, uint16_t token)
{
    if (!registry.lock || !token)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(registry.lock);
    DeviceEntry *e;
    ErrorCode err = registry_target_locked(id, command, &e);
    RawCommandToken *slot = NULL;
    if (err == ERR_OK && used(token))
    {
        err = DEV_COMMAND_REJECTED;
    }

    for (unsigned i = 0; i < 128; ++i)
    {
        if (!registry.raw[i].token && !slot)
        {
            slot = &registry.raw[i];
        }
    }
    if (err == ERR_OK && !slot)
    {
        err = DEV_COMMAND_REJECTED;
    }
    if (err == ERR_OK)
    {
        uint8_t endpoint;
        if (e->local)
        {
            endpoint = e->instance;
        }
        else
        {
            endpoint = (uint8_t)(e - registry.entries);
        }
        uint32_t generation = 0;
        if (!e->local)
        {
            generation = ++registry.remoteSerial;
            if (!generation)
            {
                generation = ++registry.remoteSerial;
            }
        }
        uint64_t deadline = hal_time_us() + (uint64_t)D36_REMOTE_COMMAND_TIMEOUT_MS * 1000u;
        *slot = (RawCommandToken){.token = token,
                                  .driver = endpoint,
                                  .remote = !e->local,
                                  .remoteGeneration = generation,
                                  .deadline = deadline};
        reserve(token);
        enqueue(e, command, argument, token, deadline);
    }
    hal_unlock(registry.lock);
    return err;
}

ErrorCode device_registry_submit(uint8_t caller, uint16_t operation, uint64_t deadline, uint16_t id,
                                 uint16_t command, int32_t argument)
{
    if (!registry.lock || !registry.runtime || caller >= 32 || !operation || operation >= 0x8000)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(registry.lock);
    DeviceEntry *e;
    ErrorCode err = registry_target_locked(id, command, &e);
    DeviceRequest *slot = NULL;
    if (err == ERR_OK && (int64_t)(hal_time_us() - deadline) >= 0)
    {
        err = IO_TIMEOUT;
    }

    for (unsigned i = 0; i < 32 && err == ERR_OK; ++i)
    {
        DeviceRequest *r = &registry.requests[i];
        if (r->state && (r->operation == operation || (r->caller == caller && !r->cancelled)))
        {
            err = DEV_COMMAND_REJECTED;
        }
        if (!r->state && !slot)
        {
            slot = r;
        }
    }
    if (err == ERR_OK && !slot)
    {
        err = DEV_COMMAND_REJECTED;
    }
    uint16_t token = 0;
    if (err == ERR_OK)
    {
        uint8_t endpoint;
        if (e->local)
        {
            endpoint = e->instance;
        }
        else
        {
            endpoint = (uint8_t)(e - registry.entries);
        }

        for (unsigned n = 0; n < 2047; ++n)
        {
            uint16_t gen = (uint16_t)(registry.generation[endpoint] + 1);
            if (gen > 2047)
            {
                gen = 1;
            }
            registry.generation[endpoint] = gen;
            uint16_t t = (uint16_t)((gen << 5) | endpoint);
            if (!used(t))
            {
                token = t;
                reserve(t);
                break;
            }
        }
        if (!token)
        {
            err = DEV_COMMAND_REJECTED;
        }
    }
    if (err == ERR_OK)
    {
        uint8_t endpoint;
        if (e->local)
        {
            endpoint = e->instance;
        }
        else
        {
            endpoint = (uint8_t)(e - registry.entries);
        }
        uint32_t generation = 0;
        if (!e->local)
        {
            generation = ++registry.remoteSerial;
            if (!generation)
            {
                generation = ++registry.remoteSerial;
            }
        }
        *slot = (DeviceRequest){.state = REQUEST_WAITING,
                                .caller = caller,
                                .driver = endpoint,
                                .remote = !e->local,
                                .remoteGeneration = generation,
                                .operation = operation,
                                .token = token,
                                .deadline = deadline};
        enqueue(e, command, argument, token, deadline);
    }
    hal_unlock(registry.lock);
    return err;
}

ErrorCode device_registry_next_command(uint8_t pt, Command *command)
{
    if (!registry.lock || !command || pt >= 32)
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
        err = DEV_NO_COMMAND;

        while (registry.queued[i])
        {
            Command c = e->commands[0];
            --registry.queued[i];
            memmove(e->commands, e->commands + 1, registry.queued[i] * sizeof c);
            memset(e->commands + registry.queued[i], 0, sizeof c);
            DeviceRequest *r = byToken(c.token);
            uint8_t expired;
            if (!c.token && c.command == 0xffff)
            {
                expired = 0;
            }
            else
            {
                if (r)
                {
                    expired = (int64_t)(hal_time_us() - r->deadline) >= 0;
                }
                else
                {
                    expired = (int32_t)((uint32_t)(hal_time_us() / 1000u) - c.deadline_ms) >= 0;
                }
            }
            if (expired)
            {
                if (r && r->state == REQUEST_WAITING)
                {
                    registryCompleteLocked(r, 0, IO_TIMEOUT);
                }
                else
                {
                    retire(c.token);

                    for (unsigned k = 0; k < 128; ++k)
                    {
                        if (registry.raw[k].token == c.token)
                        {
                            registry.raw[k].token = 0;
                        }
                    }
                }
                continue;
            }
            if (r)
            {
                r->dispatched = 1;
            }
            else if (c.token)
            {
                for (unsigned k = 0; k < 128; ++k)
                {
                    if (registry.raw[k].token == c.token)
                    {
                        registry.raw[k].dispatched = 1;
                    }
                }
            }
            *command = c;
            err = ERR_OK;
            break;
        }
        break;
    }
    hal_unlock(registry.lock);
    return err;
}

static ErrorCode replyLocked(uint8_t pt, uint16_t token, int32_t result, ErrorCode status)
{
    DeviceRequest *r = byToken(token);
    if (r)
    {
        if (r->remote)
        {
            return DEV_COMMAND_REJECTED;
        }
        if (pt != 0xff && r->driver != pt)
        {
            return DEV_COMMAND_REJECTED;
        }
        if (r->state != REQUEST_WAITING || !r->dispatched)
        {
            return DEV_UNKNOWN;
        }
        uint8_t late = (int64_t)(hal_time_us() - r->deadline) >= 0;
        registry_health_driver_reply_locked(r->driver, status, r->deadline);
        int32_t selectedValue;
        if (late)
        {
            selectedValue = 0;
        }
        else
        {
            selectedValue = result;
        }
        ErrorCode selectedStatus;
        if (late)
        {
            selectedStatus = IO_TIMEOUT;
        }
        else
        {
            selectedStatus = status;
        }
        registryCompleteLocked(r, selectedValue, selectedStatus);
        return ERR_OK;
    }

    for (unsigned i = 0; i < 128; ++i)
    {
        if (registry.raw[i].token == token)
        {
            if (registry.raw[i].remote)
            {
                return DEV_COMMAND_REJECTED;
            }
            if (pt != 0xff && registry.raw[i].driver != pt)
            {
                return DEV_COMMAND_REJECTED;
            }
            if (!registry.raw[i].dispatched)
            {
                return DEV_UNKNOWN;
            }
            registry_health_driver_reply_locked(
                registry.raw[i].driver, status, registry.raw[i].deadline);
            uint8_t routed = registry_remote_driver_reply_locked(token, result, status);
            registry.raw[i].token = 0;
            retire(token);
            if (routed)
            {
                return ERR_OK;
            }
            else
            {
                return DEV_UNKNOWN;
            }
        }
    }
    if (used(token))
    {
        if (pt != 0xff && (token & 31) != pt)
        {
            return DEV_COMMAND_REJECTED;
        }
        retire(token); /* retire a timed-out driver's generation tombstone */
    }
    return DEV_UNKNOWN;
}

ErrorCode device_registry_reply_from(uint8_t pt, uint16_t token, int32_t result, ErrorCode status)
{
    if (!registry.lock || pt >= 32 || !token)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(registry.lock);
    ErrorCode err = replyLocked(pt, token, result, status);
    hal_unlock(registry.lock);
    return err;
}

ErrorCode device_registry_reply(uint16_t token, int32_t result, ErrorCode status)
{
    if (!registry.lock || !token)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(registry.lock);
    ErrorCode err = replyLocked(0xff, token, result, status);
    hal_unlock(registry.lock);
    return err;
}

uint8_t device_registry_cancel_operation(uint16_t operation)
{
    if (!registry.lock || !operation)
    {
        return 0;
    }
    uint8_t cancelled = 0;
    hal_lock(registry.lock);

    for (unsigned i = 0; i < 32; ++i)
    {
        DeviceRequest *r = &registry.requests[i];
        if (!r->state || r->operation != operation)
        {
            continue;
        }
        if (r->state == REQUEST_POSTED)
        {
            r->cancelled = 1;
            cancelled = 2;
            break;
        }

        for (unsigned d = 0; d < registry.count; ++d)
        {
            for (unsigned q = 0; q < registry.queued[d];)
            {
                if (registry.entries[d].commands[q].token == r->token)
                {
                    --registry.queued[d];
                    memmove(registry.entries[d].commands + q,
                            registry.entries[d].commands + q + 1,
                            (registry.queued[d] - q) * sizeof(Command));
                    memset(registry.entries[d].commands + registry.queued[d], 0, sizeof(Command));
                }
                else
                {
                    ++q;
                }
            }
        }
        if (!r->dispatched || r->state == REQUEST_READY)
        {
            retire(r->token);
        }
        memset(r, 0, sizeof *r);
        cancelled = 1;
        break;
    }
    hal_unlock(registry.lock);
    return cancelled;
}

uint8_t device_registry_take_result(uint16_t operation, uint32_t values[2])
{
    if (!registry.lock || !values)
    {
        return 0;
    }
    uint8_t found = 0;
    hal_lock(registry.lock);

    for (unsigned i = 0; i < 32; ++i)
    {
        DeviceRequest *r = &registry.requests[i];
        if (r->state != REQUEST_POSTED || r->operation != operation)
        {
            continue;
        }
        uint8_t late = r->cancelled || (int64_t)(hal_time_us() - r->deadline) >= 0;
        if (late)
        {
            values[0] = 0;
        }
        else
        {
            values[0] = (uint32_t)r->result;
        }
        if (late)
        {
            if (r->remote)
            {
                values[1] = DEV_UNREACHABLE;
            }
            else
            {
                values[1] = IO_TIMEOUT;
            }
        }
        else
        {
            values[1] = r->status;
        }
        retire(r->token);
        memset(r, 0, sizeof *r);
        found = 1;
        break;
    }
    hal_unlock(registry.lock);
    return found;
}

void registry_cancel_all_locked(void)
{
    registry_remote_reset_locked();
    if (++registry.epoch == 0)
    {
        ++registry.epoch;
    }
    registry_health_stop_locked();

    for (unsigned i = 0; i < 32; ++i)
    {
        DeviceRequest *r = &registry.requests[i];
        if (r->state == REQUEST_POSTED)
        {
            r->cancelled = 1;
        }
        else
        {
            memset(r, 0, sizeof *r);
        }
    }

    for (unsigned i = 0; i < registry.count; ++i)
    {
        memset(registry.entries[i].commands, 0, sizeof registry.entries[i].commands);
    }
    memset(registry.raw, 0, 128u * sizeof registry.raw[0]);
    memset(registry.queued, 0, sizeof registry.queued);
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
    if (registry.tokenUsed)
    {
        memset(REGISTRY_TOKENS, 0, REGISTRY_TOKEN_BYTES);
    }
    registry.tokenUsed = 0;
#else
    memset(REGISTRY_TOKENS, 0, REGISTRY_TOKEN_BYTES);
#endif
    registry.wakePending = 0;
}

void device_registry_cancel_all(void)
{
    if (!registry.lock)
    {
        return;
    }
    hal_lock(registry.lock);
    registry_cancel_all_locked();
    hal_unlock(registry.lock);
}

uint8_t registry_quiet_locked(void)
{
    for (unsigned i = 0; i < 32; ++i)
    {
        if (registry.requests[i].state || registry.queued[i])
        {
            return 0;
        }
    }
#if defined(SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM) && SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM
    if (registry.tokenUsed)
    {
        return 0;
    }
#else
    for (unsigned i = 0; i < REGISTRY_TOKEN_BYTES; ++i)
    {
        if (REGISTRY_TOKENS[i])
        {
            return 0;
        }
    }
#endif
    return 1;
}

ErrorCode device_registry_quiescent(void)
{
    if (!registry.lock)
    {
        return ERR_OK; /* standalone scheduler may have no registry */
    }
    hal_lock(registry.lock);
    uint8_t quiet = registry_quiet_locked();
    hal_unlock(registry.lock);
    if (quiet)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_BUSY;
    }
}

ErrorCode device_registry_round(void)
{
    if (!registry.lock)
    {
        return SYS_INVALID_VALUE;
    }
    /* Consult the synchronized hint before the expensive authoritative scan.
     * Producers publish work before waking; only a locked quiet scan clears it. */
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_B) && SBB_EXPERIMENT_R2_EVENT_SERVICES_B
    extern atomic_uint registryWorkNeeded;
    if (!atomic_load_explicit(&registryWorkNeeded, memory_order_acquire))
    {
        return ERR_OK;
    }
#endif
#if defined(SBB_EXPERIMENT_REGISTRY_QUIET_GUARD) && SBB_EXPERIMENT_REGISTRY_QUIET_GUARD
    /* No derived hint: all authoritative fields are checked under their lock.
     * Producers retain their ordinary wake; active maintenance is unchanged. */
    hal_lock(registry.lock);
    uint8_t quiet = !registry.count && !registry.wakePending && registry_remote_idle_locked() &&
                    registry_quiet_locked();
    hal_unlock(registry.lock);
    if (quiet)
    {
        return ERR_OK;
    }
#endif
    registry_reachability_round();
    registry_health_round();
    registry_remote_round();
    hal_lock(registry.lock);
    uint8_t first = registry.postCursor;

    for (unsigned n = 0; n < 32; ++n)
    {
        unsigned i = (first + n) % 32;
        DeviceRequest *r = &registry.requests[i];
        if (r->state != REQUEST_READY)
        {
            continue;
        }
        post(r);
        if (r->state == REQUEST_POSTED)
        {
            registry.postCursor = (uint8_t)((i + 1) % 32);
        }
    }
    if (registry.wakePending)
    {
        wake();
    }
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_B) && SBB_EXPERIMENT_R2_EVENT_SERVICES_B
    /* A producer arriving after this release re-publishes work under this
     * same mutex, then retains the original Runtime wake. */
    if (!registry.count && !registry.wakePending && registry_remote_idle_locked() &&
        registry_quiet_locked())
    {
        atomic_store_explicit(&registryWorkNeeded, 0, memory_order_release);
    }
#endif
    hal_unlock(registry.lock);
    return ERR_OK;
}

ErrorCode registry_enqueue_retry_locked(unsigned index)
{
    if (index >= registry.count || !registry.entries[index].local ||
        registry.entries[index].instance == 0xff)
    {
        return DEV_UNKNOWN;
    }
    if (registry.queued[index] >= 4)
    {
        return HAL_BUSY;
    }
    DeviceEntry *e = &registry.entries[index];
    memmove(e->commands + 1, e->commands, registry.queued[index] * sizeof(Command));
    e->commands[0] = (Command){.command = 0xffff};
    ++registry.queued[index];
    wake();
    return ERR_OK;
}

void registry_remove_retries_locked(unsigned index)
{
    DeviceEntry *e = &registry.entries[index];

    for (unsigned n = 0; n < registry.queued[index];)
    {
        if (e->commands[n].command == 0xffff && !e->commands[n].token)
        {
            --registry.queued[index];
            memmove(e->commands + n,
                    e->commands + n + 1,
                    (registry.queued[index] - n) * sizeof(Command));
            memset(e->commands + registry.queued[index], 0, sizeof(Command));
        }
        else
        {
            ++n;
        }
    }
}

uint32_t registry_remote_generation_locked(uint16_t token)
{
    DeviceRequest *r = byToken(token);
    if (r && r->remote && r->state == REQUEST_WAITING)
    {
        return r->remoteGeneration;
    }

    for (unsigned i = 0; i < 128; i++)
    {
        if (registry.raw[i].token == token && registry.raw[i].remote)
        {
            return registry.raw[i].remoteGeneration;
        }
    }
    return 0;
}

void registry_remote_complete_locked(uint16_t token, uint32_t generation, int32_t value,
                                     ErrorCode status)
{
    if (!generation || registry_remote_generation_locked(token) != generation)
    {
        return;
    }
    DeviceRequest *r = byToken(token);
    if (r)
    {
        registryCompleteLocked(r, value, status);
        return;
    }

    for (unsigned i = 0; i < 128; i++)
    {
        if (registry.raw[i].token == token)
        {
            memset(&registry.raw[i], 0, sizeof registry.raw[i]);
            retire(token);
            break;
        }
    }
}

ErrorCode device_registry_timeout_status(uint16_t operation)
{
    if (!registry.lock)
    {
        return IO_TIMEOUT;
    }
    hal_lock(registry.lock);
    ErrorCode status = IO_TIMEOUT;

    for (unsigned i = 0; i < 32; i++)
    {
        if (registry.requests[i].state && registry.requests[i].operation == operation &&
            registry.requests[i].remote)
        {
            status = DEV_UNREACHABLE;
            break;
        }
    }
    hal_unlock(registry.lock);
    return status;
}

ErrorCode registry_remote_admit_locked(uint16_t id, uint16_t command, int32_t argument,
                                       uint64_t deadline, uint16_t *out)
{
    DeviceEntry *entry;
    ErrorCode err = registry_target_locked(id, command, &entry);
    if (err != ERR_OK)
    {
        return err;
    }
    if (!entry->local)
    {
        return DEV_UNREACHABLE; /* Never forward an incoming RPC again. */
    }
    RawCommandToken *slot = NULL;

    for (unsigned i = 0; i < 128; i++)
    {
        if (!registry.raw[i].token)
        {
            slot = &registry.raw[i];
            break;
        }
    }
    if (!slot)
    {
        return DEV_COMMAND_REJECTED;
    }
    uint16_t token = 0;

    for (unsigned i = 0; i < 2047; i++)
    {
        uint16_t generation = (uint16_t)(registry.generation[entry->instance] + 1);
        if (generation > 2047)
        {
            generation = 1;
        }
        registry.generation[entry->instance] = generation;
        uint16_t candidate = (uint16_t)((generation << 5) | entry->instance);
        if (!used(candidate))
        {
            token = candidate;
            reserve(token);
            break;
        }
    }
    if (!token)
    {
        return DEV_COMMAND_REJECTED;
    }
    *slot = (RawCommandToken){.token = token, .driver = entry->instance, .deadline = deadline};
    enqueue(entry, command, argument, token, deadline);
    *out = token;
    return ERR_OK;
}

void registry_remote_retire_locked(uint16_t token)
{
    for (unsigned i = 0; i < registry.count; i++)
    {
        for (unsigned q = 0; q < registry.queued[i];)
        {
            if (registry.entries[i].commands[q].token == token)
            {
                --registry.queued[i];
                memmove(registry.entries[i].commands + q,
                        registry.entries[i].commands + q + 1,
                        (registry.queued[i] - q) * sizeof(Command));
                memset(registry.entries[i].commands + registry.queued[i], 0, sizeof(Command));
            }
            else
            {
                ++q;
            }
        }
    }

    for (unsigned i = 0; i < 128; i++)
    {
        if (registry.raw[i].token == token)
        {
            /* A dispatched driver retains a generation tombstone until its late reply. */
            if (!registry.raw[i].dispatched)
            {
                retire(token);
            }
            memset(&registry.raw[i], 0, sizeof registry.raw[i]);
            break;
        }
    }
}

uint64_t registry_remote_deadline_locked(uint16_t token)
{
    DeviceRequest *r = byToken(token);
    if (r && r->remote && r->state == REQUEST_WAITING)
    {
        return r->deadline;
    }

    for (unsigned i = 0; i < 128; i++)
    {
        if (registry.raw[i].token == token && registry.raw[i].remote)
        {
            return registry.raw[i].deadline;
        }
    }
    return 0;
}

uint8_t device_registry_runtime_idle(void)
{
    if (!registry.lock)
    {
        return 0;
    }
    hal_lock(registry.lock);
    uint8_t idle = !registry.count && !registry.wakePending;

    for (unsigned i = 0; idle && i < 32; ++i)
    {
        if (registry.requests[i].state || registry.queued[i])
        {
            idle = 0;
        }
    }

    for (unsigned i = 0; idle && i < 128; ++i)
    {
        if (registry.raw[i].token)
        {
            idle = 0;
        }
    }
    if (idle)
    {
        idle = registry_remote_idle_locked();
    }
    hal_unlock(registry.lock);
    return idle;
}
