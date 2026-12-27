/** IO-01/02. All mutations belong to Runtime, before/after VM turns. */
#include "row_adc.h"
#include <string.h>
#include "io_access.h"
#include "io_private.h"
#include "row_manager.h"
#include "hal_platform_services.h"
#include "hal_pin.h"
#include "hal_analog.h"
#include "hal_system.h"
#include "hal_pulse.h"
#include "error_codes.h"
#define FREE 0xffu
#define WAITERS 8u
/* Physical resources plus the package's maximum 192 topics. */
#define SHARED_SLOTS (16u + 3u + 16u + 192u)

typedef struct
{
    uint8_t pt;
    uint16_t id;
} Waiter;

typedef struct
{
    uint8_t kind;
    uint8_t a;
    uint8_t holder;
    uint8_t n;
    uint8_t pending;
    uint16_t b;
    uint16_t grant;
    Waiter wait[WAITERS];
} Shared;

static Shared slots[SHARED_SLOTS];
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A
#define PENDING_WORDS ((SHARED_SLOTS + 31u) / 32u)
static uint32_t pendingBits[PENDING_WORDS];
static uint8_t pendingWords;

static void pending_remove(Shared *s)
{
    unsigned i = (unsigned)(s - slots);
    unsigned w = i / 32u;
    pendingBits[w] &= ~(UINT32_C(1) << (i % 32u));
    if (!pendingBits[w])
    {
        pendingWords &= (uint8_t)~(1u << w);
    }
}

static void pending_add(Shared *s)
{
    unsigned i = (unsigned)(s - slots);
    unsigned w = i / 32u;
    pendingBits[w] |= UINT32_C(1) << (i % 32u);
    pendingWords |= (uint8_t)(1u << w);
}
#else
#define pending_remove(s) ((void)0)
#define pending_add(s) ((void)0)
#endif
static const uint8_t *declarations;
static uint16_t n_declarations;
static HalQueue *runtime;

static uint16_t u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static int declared(ResourceKind kind, uint8_t a, uint16_t b, uint16_t chapter)
{
    for (unsigned i = 0; i < n_declarations; ++i)
    {
        const uint8_t *e = declarations + 8 * i;
        if (e[0] == kind && e[1] == a && u16(e + 2) == b &&
            (u16(e + 4) == chapter || u16(e + 4) == 0xffff))
        {
            return 1;
        }
    }
    return 0;
}

static int row_declared(RowId row, uint16_t chapter)
{
    for (unsigned i = 0; i < n_declarations; ++i)
    {
        const uint8_t *e = declarations + 8 * i;
        if (e[0] == RES_ROW && e[1] == row && (u16(e + 4) == chapter || u16(e + 4) == 0xffff))
        {
            return 1;
        }
    }
    return 0;
}

HalQueue *io_runtime_queue(void)
{
    return runtime;
}

ErrorCode io_access_init(HalQueue *queue)
{
/* Once at boot, before contexts run. Existing declarations may come
   from the embedded demo; no HAL transfer can have started yet. */
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    ErrorCode err = hal_pulse_storage_init();
    if (err != ERR_OK)
    {
        return err;
    }
#endif
    runtime = queue;
    io_bus_boot_reset();
    io_pulse_boot_reset();
    return ERR_OK;
}

ErrorCode io_access_load(const uint8_t *resources, uint16_t count)
{
    if (count && !resources)
    {
        return SYS_INVALID_VALUE;
    }
    /* Package validation is upstream. Replacing it is only allowed after
       the program's physical cancellation/isolation barrier. */
    io_bus_detach_all();
    io_pulse_detach_all();
    memset(slots, 0, sizeof slots);
    declarations = resources;
    n_declarations = count;
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A
    memset(pendingBits, 0, sizeof pendingBits);
    pendingWords = 0;
#endif
    return ERR_OK;
}

ErrorCode io_access_check_row(uint8_t pt, uint16_t chapter, RowId row, RowMode needed)
{
    if (pt >= 32 || row >= 16 || (unsigned)needed > ROW_MODE_NET)
    {
        return IO_NOT_DECLARED;
    }
    if (!row_declared(row, chapter))
    {
        return IO_NOT_DECLARED;
    }
    if (!declared(RES_ROW, row, (uint16_t)needed, chapter))
    {
        return IO_ROW_MODE;
    }
    RowStatus status;
    ErrorCode err = row_manager_row_state(row, &status);
    if (err != ERR_OK)
    {
        return err;
    }
    if (status.state != ROW_STATE_CONNECTED || status.mode != needed)
    {
        return IO_ROW_MODE;
    }
    return ERR_OK;
}

static Shared *find(ResourceKind kind, uint8_t a, uint16_t b, int create)
{
    /* All addresses on a physical bus share its one arbitration slot.
       Row permission modes also share one physical row. */
    if (kind == RES_BUS || kind == RES_ROW || kind == RES_PULSE)
    {
        b = 0;
    }
    Shared *empty = NULL;

    for (unsigned i = 0; i < SHARED_SLOTS; ++i)
    {
        Shared *s = &slots[i];
        if (s->kind == kind && s->a == a && s->b == b)
        {
            return s;
        }
        if (!s->kind && !empty)
        {
            empty = s;
        }
    }
    if (create && empty)
    {
        *empty = (Shared){.kind = kind, .a = a, .b = b, .holder = FREE};
        return empty;
    }
    return NULL;
}

static void notify(Shared *s)
{
    if (s->pending)
    {
        pending_add(s);
    }
    if (s->pending && runtime)
    {
        const HalCompletion c = {.operation_id = s->grant, .status = ERR_OK};
        if (hal_queue_send(runtime, &c) == ERR_OK)
        {
            s->pending = 0;
            pending_remove(s);
        }
    }
}

static void next(Shared *s)
{
    pending_remove(s);
    s->holder = FREE;
    s->grant = 0;
    s->pending = 0;
    if (s->n)
    {
        s->holder = s->wait[0].pt;
        s->grant = s->wait[0].id;
        s->pending = 1;
        --s->n;
        memmove(s->wait, s->wait + 1, s->n * sizeof s->wait[0]);
        notify(s);
    }
}

ErrorCode io_access_acquire(uint8_t pt, uint16_t chapter, ResourceKind kind, uint8_t a, uint16_t b,
                            uint16_t id)
{
    if (pt >= 32 || kind < RES_ROW || kind > RES_PULSE || !id || id >= 0x8000)
    {
        return SYS_INVALID_VALUE;
    }
    if (!declared(kind, a, b, chapter))
    {
        return IO_NOT_DECLARED;
    }
    Shared *s = find(kind, a, b, 1);
    if (!s)
    {
        return PRG_LIMITS;
    }
    if (s->holder == FREE)
    {
        s->holder = pt;
        return ERR_OK;
    }
    if (s->holder == pt)
    {
        pending_remove(s);
        s->grant = 0;
        s->pending = 0;
        return ERR_OK;
    }
    if (!runtime)
    {
        return SYS_INVALID_VALUE;
    }

    for (unsigned i = 0; i < s->n; ++i)
    {
        if (s->wait[i].pt == pt)
        {
            if (s->wait[i].id == id)
            {
                return IO_BUSY;
            }
            else
            {
                return SYS_INVALID_VALUE;
            }
        }
    }
    if (s->n == WAITERS)
    {
        return PRG_LIMITS;
    }
    s->wait[s->n++] = (Waiter){pt, id};
    return IO_BUSY;
}

ErrorCode io_access_release(uint8_t pt, ResourceKind kind, uint8_t a, uint16_t b)
{
    Shared *s = find(kind, a, b, 0);
    if (!s || s->holder != pt)
    {
        return SYS_INVALID_VALUE;
    }
    next(s);
    return ERR_OK;
}

ErrorCode io_access_round(void)
{
    io_pulse_round();
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A
    uint8_t words = pendingWords;

    for (unsigned w = 0; w < PENDING_WORDS; ++w)
    {
        if (words & (1u << w))
        {
            uint32_t bits = pendingBits[w];

            while (bits)
            {
                unsigned bit = (unsigned)__builtin_ctz(bits);
                bits &= bits - 1u;
                Shared *s = &slots[w * 32u + bit];
                if (s->pending)
                {
                    notify(s);
                }
                else
                {
                    pending_remove(s);
                }
            }
        }
    }
#else
    for (unsigned i = 0; i < SHARED_SLOTS; ++i)
    {
        if (slots[i].pending)
        {
            notify(&slots[i]);
        }
    }
#endif
    return ERR_OK;
}

uint8_t io_access_cancel_wait(uint16_t id)
{
    if (!id)
    {
        return 0;
    }

    for (unsigned i = 0; i < SHARED_SLOTS; ++i)
    {
        Shared *s = &slots[i];
        if (s->grant == id)
        {
            uint8_t result;
            if (s->pending)
            {
                result = 1;
            }
            else
            {
                result = 2;
            }
            next(s);
            return result;
        }

        for (unsigned j = 0; j < s->n; ++j)
        {
            if (s->wait[j].id == id)
            {
                --s->n;
                memmove(s->wait + j, s->wait + j + 1, (s->n - j) * sizeof s->wait[0]);
                return 1;
            }
        }
    }
    return 0;
}

ErrorCode io_access_pin_write(uint8_t pt, uint16_t chapter, RowId row, uint8_t level)
{
    ErrorCode err = io_access_check_row(pt, chapter, row, ROW_MODE_OUTPUT);
    if (err != ERR_OK)
    {
        return err;
    }
    if (level > 1)
    {
        return SYS_INVALID_VALUE;
    }
    if (hal_pulse_quiescent(row) != ERR_OK)
    {
        return HAL_BUSY;
    }
    uint8_t inhibited = 1;
    err = hal_safety_output_state(&inhibited);
    if (err != ERR_OK || inhibited)
    {
        return SAF_OVERCURRENT;
    }
    err = hal_pin_write(row, level);
    /* A concurrent alert may have changed the inhibit after validation. */
    (void)hal_safety_output_state(&inhibited);
    if (inhibited)
    {
        (void)hal_pin_mode(row, PIN_INPUT);
        return SAF_OVERCURRENT;
    }
    return err;
}

ErrorCode io_access_pin_read(uint8_t pt, uint16_t chapter, RowId row, uint8_t *level)
{
    if (!level)
    {
        return SYS_INVALID_VALUE;
    }
    RowStatus status;
    /* A declaration for either readable mode is necessary, then the actual
       mode must have its own permission, not an unrelated input grant. */
    if (pt >= 32 || row >= 16 || !row_declared(row, chapter))
    {
        return IO_NOT_DECLARED;
    }
    ErrorCode err = row_manager_row_state(row, &status);
    if (err != ERR_OK)
    {
        return err;
    }
    if (status.mode != ROW_MODE_INPUT && status.mode != ROW_MODE_OUTPUT)
    {
        return IO_ROW_MODE;
    }
    err = io_access_check_row(pt, chapter, row, status.mode);
    if (err == ERR_OK)
    {
        return hal_pin_read(row, level);
    }
    else
    {
        return err;
    }
}

ErrorCode io_access_pin_voltage(uint8_t pt, uint16_t chapter, RowId row, float *volts)
{
    if (!volts)
    {
        return SYS_INVALID_VALUE;
    }
    ErrorCode err = io_access_check_row(pt, chapter, row, ROW_MODE_INPUT);
    uint16_t mv;
    float gain;
    float corrected;
    if (err == ERR_OK)
    {
        err = row_adc_snapshot(&gain);
    }
    if (err == ERR_OK)
    {
        err = hal_analog_read(row, &mv);
    }
    if (err == ERR_OK)
    {
        err = row_adc_apply(mv, gain, 65535.0f, &corrected);
    }
    if (err == ERR_OK)
    {
        *volts = corrected / 1000.0f;
    }
    return err;
}

void io_access_cancel_pt(uint8_t pt)
{
    /* Removing each wait before releasing holdings avoids granting back to
       the stopping context. Live transfers are detached in io_bus.c. */
    for (unsigned i = 0; i < SHARED_SLOTS; ++i)
    {
        Shared *s = &slots[i];

        for (unsigned j = 0; j < s->n;)
        {
            if (s->wait[j].pt == pt)
            {
                --s->n;
                memmove(s->wait + j, s->wait + j + 1, (s->n - j) * sizeof s->wait[0]);
            }
            else
            {
                ++j;
            }
        }
        if (s->kind && s->holder == pt && !(s->kind == RES_PULSE && io_pulse_owns(s->a, pt)))
        {
            next(s);
        }
    }
    io_bus_detach_pt(pt);
    io_pulse_detach_pt(pt);
}

uint8_t io_access_on_completion(HalCompletion *c)
{
    uint8_t kind = io_bus_on_completion(c);
    if (kind)
    {
        return kind;
    }
    else
    {
        return io_pulse_on_completion(c);
    }
}

uint8_t io_access_cancel_operation(uint16_t id)
{
    uint8_t kind = io_bus_cancel_operation(id);
    if (kind)
    {
        return kind;
    }
    else
    {
        return io_pulse_cancel_operation(id);
    }
}

ErrorCode io_access_set_deadline(uint16_t id, uint64_t deadline)
{
    ErrorCode err = io_bus_set_deadline(id, deadline);
    if (err == SYS_INVALID_VALUE)
    {
        return io_pulse_set_deadline(id, deadline);
    }
    else
    {
        return err;
    }
}

ErrorCode io_access_quiescent(void)
{
    if (io_bus_quiescent() == ERR_OK)
    {
        return io_pulse_quiescent();
    }
    else
    {
        return HAL_BUSY;
    }
}

uint8_t io_access_runtime_idle(void)
{
    if (!runtime || io_access_quiescent() != ERR_OK)
    {
        return 0;
    }

    for (unsigned i = 0; i < SHARED_SLOTS; ++i)
    {
        const Shared *s = &slots[i];
        if (s->pending || s->n || (s->kind && s->holder != FREE))
        {
            return 0;
        }
    }
    return 1;
}
