/** V1..V7 bytecode verifier. Backlog: PRG-02.
 * Typed states are interned at basic-block entries. A strict merge checks
 * all active stack cells and all locals. CALL/RET use procedure summaries:
 * a RET feeds only call sites whose callee can structurally reach that RET
 * without entering another CALL. This supports shared locals, recursion and
 * different functions without conflating unrelated return continuations.
 * Work is bounded; scratch is freed after every verification. */
#include <stddef.h>
#include <string.h>
#include "program_manager.h"
#include "verify_devices.h"
#include "device_registry.h"
#include "package_view.h"
#include "crc32.h"
#include "hal_platform_services.h"
#include "hal_types.h"
#include "hal_system.h"
#include "health_supervisor.h"
#include "internal_bus.h"
#include "interpreter.h"
#include "isa.h"
#include "services.h"
#include "system_tables.h"
#include "error_codes.h"
#define CHECK_BUDGET 20000000u

enum
{
    T_INT,
    T_REAL,
    T_BUF,
    T_NUMBER
};

typedef struct
{
    uint8_t types[12];
    uint8_t sp;
} Types;

typedef struct
{
    uint16_t first;
    uint16_t last;
    uint16_t id;
} StateRun;

typedef struct
{
    const uint8_t *s[8];
    uint16_t n[8];
    uint8_t *anchors;
    uint8_t *targets;
    uint8_t *leaders;
    uint8_t *reach;
    uint8_t *search;
    uint8_t *pending;
    Types *types;
    uint16_t *ids;
    uint16_t *rank;
    uint16_t *hash;
    uint8_t *smallIds;
    StateRun *runs;
    uint32_t runCount;
    uint32_t runCapacity;
    uint8_t compact;
    uint8_t hasCalls;
    uint32_t typeCount;
    uint32_t typeCapacity;
    uint32_t hash_size;
    uint32_t cursor;
    uint32_t begin;
    uint32_t end;
    uint32_t position;
    uint32_t budget;
    uint8_t globals[256];
    uint16_t chapter;
    ErrorCode error;
    uint16_t api;
    const uint16_t *deviceIds;
    uint8_t device_count;
    uint8_t explicitDevices;
} Verify;

/* PRG-02. */
static int fail(Verify *v, uint32_t at, ErrorCode error)
{
    /* A nested boundary proof must not turn exhausted work/watchdog into a
     * semantic error (or let a caller treat an unknown literal as unchecked). */
    if (v->error != PRG_LIMITS && v->error != SYS_WATCHDOG)
    {
        v->position = at;
        v->error = error;
    }
    return 0;
}

static int bit(const uint8_t *set, uint32_t at)
{
    return (set[at >> 3] >> (at & 7)) & 1;
}

static void mark(uint8_t *set, uint32_t at)
{
    set[at >> 3] |= (uint8_t)(1u << (at & 7));
}

static uint8_t typeAt(const Types *s, unsigned at)
{
    return (s->types[at / 4] >> (2 * (at % 4))) & 3u;
}

static void putType(Types *s, unsigned at, uint8_t type)
{
    unsigned shift = 2 * (at % 4);
    s->types[at / 4] = (uint8_t)((s->types[at / 4] & ~(3u << shift)) | (type << shift));
}

static int spend(Verify *v)
{
    if (++v->budget > CHECK_BUDGET)
    {
        return fail(v, v->position, PRG_LIMITS);
    }
    /* Real bounded progress, not a timer that conceals a blocked verifier.
     * Delay one platform tick so lower-priority System can check/feed WDT. */
    if ((v->budget & 32767u) == 0)
    {
        if (health_supervisor_is_stopping())
        {
            return fail(v, v->position, SYS_WATCHDOG);
        }
        health_supervisor_heartbeat(PART_COMM);
        hal_context_cooperate();
    }
    return 1;
}

static unsigned population(uint8_t n)
{
    n = (uint8_t)(n - ((n >> 1) & 0x55));
    n = (uint8_t)((n & 0x33) + ((n >> 2) & 0x33));
    return (n + (n >> 4)) & 15;
}

/* Exact instruction boundary proof from the first instruction in each256
 * byte segment. Sequential decode is bounded to256bytes and charged to the
 * same work budget. This losslessly replaces one bit per byte with one anchor
 * byte per segment; targets inside operands remain rejected. */
static int instructionStart(Verify *v, uint32_t target)
{
    if (target >= v->n[7])
    {
        return 0;
    }
    uint8_t offset = v->anchors[target >> 8];
    if (offset == 255)
    {
        return 0;
    }
    uint32_t pc = (target & ~255u) + offset;

    while (pc < target)
    {
        if (!spend(v))
        {
            return 0;
        }
        pc += 1u + opcode_table[v->s[7][pc]].operand_bytes;
    }
    return pc == target;
}

/* Compact bit work lists: every position is inserted at most once per walk. */
static void enqueue(uint8_t *set, uint32_t pc, uint32_t *cursor)
{
    mark(set, pc);
    if (pc < *cursor)
    {
        *cursor = pc;
    }
}

static int popTo(Verify *v, uint8_t *set, uint32_t *cursor, uint32_t *pc, uint32_t n)
{
    while (*cursor < n)
    {
        if (!spend(v))
        {
            return 0;
        }
        uint32_t at = *cursor;
        if (!set[at >> 3])
        {
            *cursor = (at & ~7u) + 8;
            continue;
        }
        ++*cursor;
        if (bit(set, at))
        {
            set[at >> 3] &= (uint8_t)~(1u << (at & 7));
            *pc = at;
            return 1;
        }
    }
    return 0;
}

static int pop(Verify *v, uint8_t *set, uint32_t *cursor, uint32_t *pc)
{
    return popTo(v, set, cursor, pc, v->n[7]);
}

static uint32_t blockIndex(Verify *v, uint32_t pc)
{
    uint32_t index = v->rank[pc >> 8];
    uint32_t byte = pc >> 3;

    for (uint32_t i = (pc >> 8) * 32; i < byte; i++)
    {
        index += population(v->leaders[i]);
    }
    return index + population((uint8_t)(v->leaders[byte] & ((1u << (pc & 7)) - 1u)));
}

/* Inverse of block_index: rank selects a256-byte segment, then at most32
 * leader bytes/eight bits. Pending work therefore needs one bit per leader,
 * rather than one bit per byte of code. All search steps share CHECK_BUDGET. */
static uint32_t blockPc(Verify *v, uint32_t index)
{
    uint32_t first = 0;
    uint32_t last = (v->n[7] + 255u) / 256u;

    while (first < last)
    {
        if (!spend(v))
        {
            return UINT32_MAX;
        }
        uint32_t middle = first + (last - first) / 2;
        if (v->rank[middle] <= index)
        {
            first = middle + 1;
        }
        else
        {
            last = middle;
        }
    }
    if (!first)
    {
        fail(v, v->position, PRG_VERIFY_FAILED);
        return UINT32_MAX;
    }
    uint32_t segment = first - 1;
    uint32_t skip = index - v->rank[segment];
    uint32_t bytes = (v->n[7] + 7u) / 8u;

    for (uint32_t byte = segment * 32; byte < (segment + 1) * 32 && byte < bytes; byte++)
    {
        if (!spend(v))
        {
            return UINT32_MAX;
        }
        uint8_t mask = v->leaders[byte];
        unsigned count = population(mask);
        if (skip >= count)
        {
            skip -= count;
            continue;
        }

        for (unsigned bit = 0; bit < 8; bit++)
        {
            if (mask & (1u << bit))
            {
                if (!skip)
                {
                    return byte * 8 + bit;
                }
                skip--;
            }
        }
    }
    fail(v, v->position, PRG_VERIFY_FAILED);
    return UINT32_MAX;
}

/* Dense 16-bit IDs remain the normal path. When that table cannot fit even
 * one type state plus the existing8KiB reserve, use byte IDs with lossless
 * run-compressed16-bit escapes. No255-state cap or semantic CFG folding. */
static uint16_t blockState(Verify *v, uint32_t index)
{
    if (!v->compact)
    {
        return v->ids[index];
    }
    uint16_t id = v->smallIds[index];
    if (id != 255)
    {
        return id;
    }
    uint32_t low = 0;
    uint32_t high = v->runCount;

    while (low < high)
    {
        if (!spend(v))
        {
            return 0;
        }
        uint32_t mid = low + (high - low) / 2;
        const StateRun *r = &v->runs[mid];
        if (index < r->first)
        {
            high = mid;
        }
        else if (index > r->last)
        {
            low = mid + 1;
        }
        else
        {
            return r->id;
        }
    }
    fail(v, v->position, PRG_VERIFY_FAILED);
    return 0;
}

static int moveRuns(Verify *v, uint32_t destination, uint32_t source, uint32_t count)
{
    for (uint32_t i = 0; i < count; i++)
    {
        if (!spend(v))
        {
            return 0;
        }
    }
    memmove(v->runs + destination, v->runs + source, count * sizeof *v->runs);
    return 1;
}

static int reserveRun(Verify *v)
{
    if (v->runCount < v->runCapacity)
    {
        return 1;
    }
    uint32_t capacity;
    if (v->runCapacity)
    {
        capacity = v->runCapacity * 2u;
    }
    else
    {
        capacity = 16u;
    }
    uint32_t internal;
    uint32_t available;
    ErrorCode err = hal_memory_free(&internal, &available);
    uint32_t bytes = capacity * sizeof *v->runs;
    if (err != ERR_OK)
    {
        return fail(v, v->position, err);
    }
    if (available < 8192u || bytes > available - 8192u)
    {
        return fail(v, v->position, SYS_OUT_OF_MEMORY);
    }
    StateRun *next = NULL;
    err = hal_big_alloc(bytes, (void **)&next);
    if (err != ERR_OK)
    {
        return fail(v, v->position, err);
    }
    if (v->runCount)
    {
        memcpy(next, v->runs, v->runCount * sizeof *next);
    }
    if (v->runs)
    {
        (void)hal_big_free(v->runs);
    }
    v->runs = next;
    v->runCapacity = capacity;
    return 1;
}

static int assignState(Verify *v, uint32_t index, uint16_t id)
{
    if (!v->compact)
    {
        v->ids[index] = id;
        return 1;
    }
    if (id < 255)
    {
        v->smallIds[index] = (uint8_t)id;
        return 1;
    }
    uint32_t at = 0;

    while (at < v->runCount && v->runs[at].first < index)
    {
        if (!spend(v))
        {
            return 0;
        }
        at++;
    }
    if (at && v->runs[at - 1].last + 1u == index && v->runs[at - 1].id == id)
    {
        v->runs[at - 1].last = (uint16_t)index;
        if (at < v->runCount && v->runs[at].first == index + 1u && v->runs[at].id == id)
        {
            v->runs[at - 1].last = v->runs[at].last;
            if (!moveRuns(v, at, at + 1, v->runCount - at - 1))
            {
                return 0;
            }
            v->runCount--;
        }
    }
    else if (at < v->runCount && v->runs[at].first == index + 1u && v->runs[at].id == id)
    {
        v->runs[at].first = (uint16_t)index;
    }
    else
    {
        if (!reserveRun(v) || !moveRuns(v, at + 1, at, v->runCount - at))
        {
            return 0;
        }
        v->runs[at] = (StateRun){.first = (uint16_t)index, .last = (uint16_t)index, .id = id};
        v->runCount++;
    }
    v->smallIds[index] = 255;
    return 1;
}

static const Types *stateAt(Verify *v, uint32_t pc)
{
    if (!bit(v->leaders, pc))
    {
        return NULL;
    }
    uint16_t id = blockState(v, blockIndex(v, pc));
    if (id)
    {
        return &v->types[id - 1u];
    }
    else
    {
        return NULL;
    }
}

/* Immutable full states are shared; collisions always compare all 13 bytes. */
static uint16_t intern(Verify *v, const Types *state)
{
    const uint8_t *bytes = (const uint8_t *)state;
    uint32_t hash = 2166136261u;

    for (unsigned i = 0; i < sizeof *state; i++)
    {
        hash = (hash ^ bytes[i]) * 16777619u;
    }

    for (uint32_t slot = hash & (v->hash_size - 1);; slot = (slot + 1) & (v->hash_size - 1))
    {
        if (!spend(v))
        {
            return 0;
        }
        uint16_t id = v->hash[slot];
        if (id)
        {
            if (!memcmp(&v->types[id - 1u], state, sizeof *state))
            {
                return id;
            }
        }
        else
        {
            if (v->typeCount == v->typeCapacity)
            {
                fail(v, v->position, SYS_OUT_OF_MEMORY);
                return 0;
            }
            v->types[v->typeCount] = *state;
            id = (uint16_t)++v->typeCount;
            v->hash[slot] = id;
            return id;
        }
    }
}

/* PRG-02 V1: exact size, independent sections, versions and CRC. */
static int header(Verify *v, const uint8_t *p, uint32_t size)
{
    static const uint16_t widths[8] = {
        16,
        8,
        8,
        8,
        12,
        8,
        4,
        1,
    };
    if (!p || size < 80 || size > 131072 || memcmp(p, "SBBP", 4) || pkgU32(p + 8) != size)
    {
        return fail(v, 0, PRG_VERIFY_FAILED);
    }
    if (p[4] != ISA_MAJOR || p[5] > ISA_MINOR || pkgU16(p + 6) > ISA_API_LEVEL)
    {
        return fail(v, 4, PRG_INCOMPATIBLE);
    }
    v->api = pkgU16(p + 6);
    if (crc32_update(0, p + 16, size - 16) != pkgU32(p + 12))
    {
        return fail(v, 12, PRG_INTEGRITY);
    }
    uint32_t offsets[8];
    uint32_t ends[8];

    for (unsigned i = 0; i < 8; i++)
    {
        const uint8_t *e = p + 16 + 8 * i;
        uint32_t off = pkgU32(e);
        uint16_t n = pkgU16(e + 4);
        uint64_t end = (uint64_t)off + (uint64_t)n * widths[i];
        if (pkgU16(e + 6) != widths[i] || (n && off < 80) || end > size)
        {
            return fail(v, 16 + 8 * i, PRG_VERIFY_FAILED);
        }
        offsets[i] = off;
        ends[i] = (uint32_t)end;
        v->s[i] = p + off;
        v->n[i] = n;
    }

    for (unsigned i = 0; i < 8; i++)
    {
        for (unsigned j = i + 1; j < 8; j++)
        {
            if (ends[i] > offsets[i] && ends[j] > offsets[j] && offsets[i] < ends[j] &&
                offsets[j] < ends[i])
            {
                return fail(v, 16 + 8 * j, PRG_VERIFY_FAILED);
            }
        }
    }
    return 1;
}

/* PRG-02 V2. */
static int limits(Verify *v)
{
    if (v->n[0] > MAX_PROTOTHREADS || v->n[3] > VM_MAX_BUFFERS || v->n[4] > VM_MAX_TOPICS ||
        !v->n[7] || !v->n[0])
    {
        return fail(v, 0, PRG_LIMITS);
    }
    uint64_t small = 0;
    uint64_t big = 0;

    for (unsigned i = 0; i < v->n[3]; i++)
    {
        const uint8_t *b = v->s[3] + 8 * i;
        if (b[4] & ~1u)
        {
            return fail(v, 0, PRG_VERIFY_FAILED);
        }
        if (b[4] & 1)
        {
            big += pkgU32(b);
        }
        else
        {
            small += pkgU32(b);
        }
    }
    if (small > VM_FAST_BUFFER_BYTES || big > VM_BIG_BUFFER_BYTES)
    {
        return fail(v, 0, PRG_LIMITS);
    }
    uint32_t next = 0;

    for (unsigned c = 0; c < v->n[0]; c++)
    {
        const uint8_t *e = v->s[0] + 16 * c;
        uint32_t start = pkgU32(e + 4);
        uint32_t len = pkgU32(e + 8);
        if (e[0] > 1 || (e[1] & ~1u) || start != next || !len || (uint64_t)start + len > v->n[7])
        {
            return fail(v, start, PRG_VERIFY_FAILED);
        }
        next = start + len;
        unsigned first = pkgU16(e + 12);
        unsigned count = pkgU16(e + 14);
        if (first + count > v->n[1])
        {
            return fail(v, start, PRG_VERIFY_FAILED);
        }

        for (unsigned f = first; f < first + count; f++)
        {
            if (pkgU16(v->s[1] + 8 * f) != c)
            {
                return fail(v, start, PRG_VERIFY_FAILED);
            }
        }
    }
    if (next != v->n[7])
    {
        return fail(v, next, PRG_VERIFY_FAILED);
    }
    return 1;
}

/* PRG-02: declared topics, including generated system topics. */
static int topicFormat(Verify *v, uint16_t network)
{
    for (unsigned i = 0; i < v->n[4]; i++)
    {
        if (pkgU16(v->s[4] + 12 * i) == network)
        {
            return v->s[4][12 * i + 3];
        }
    }

    for (unsigned i = 0; i < system_topic_count; i++)
    {
        if (system_topic_table[i].network == network)
        {
            return system_topic_table[i].format;
        }
    }
    return -1;
}

/* PRG-02 V7 and section metadata. Internal I2C is reserved for safety. */
static int resources(Verify *v)
{
    for (unsigned i = 0; i < v->n[2]; i++)
    {
        if (v->s[2][8 * i] > 1)
        {
            return fail(v, 0, PRG_VERIFY_FAILED);
        }
    }

    for (unsigned i = 0; i < v->n[4]; i++)
    {
        const uint8_t *t = v->s[4] + 12 * i;
        uint16_t owner = pkgU16(t + 6);
        if (pkgU16(t) < 256 || t[2] > 1 || t[3] > 2 || (owner != UINT16_MAX && owner >= v->n[0]) ||
            (t[10] & ~3u) || t[11])
        {
            return fail(v, 0, PRG_VERIFY_FAILED);
        }

        for (unsigned j = 0; j < i; j++)
        {
            if (pkgU16(v->s[4] + 12 * j) == pkgU16(t))
            {
                return fail(v, 0, PRG_VERIFY_FAILED);
            }
        }
    }

    for (unsigned i = 0; i < v->n[5]; i++)
    {
        if (!spend(v))
        {
            return 0;
        }
        const uint8_t *e = v->s[5] + 8 * i;
        uint16_t b = pkgU16(e + 2);
        uint16_t c = pkgU16(e + 4);
        if (c != UINT16_MAX && c >= v->n[0])
        {
            return fail(v, 0, PRG_VERIFY_FAILED);
        }
        switch (e[0])
        {
            case 1:
                if (e[1] >= 16 || b > ROW_MODE_NET)
                {
                    return fail(v, 0, PRG_VERIFY_FAILED);
                }
                break;
            case 2:
                if (e[1] < BUS_I2C_USER || e[1] > BUS_UART_EXP ||
                    (e[1] == BUS_I2C_USER && (b < 8 || b > 0x77)))
                {
                    return fail(v, 0, PRG_VERIFY_FAILED);
                }
                break;
            case 3:
                if (topicFormat(v, b) < 0)
                {
                    return fail(v, 0, PRG_VERIFY_FAILED);
                }
                break;
            case 4:
                if (e[1] >= 16)
                {
                    return fail(v, 0, PRG_VERIFY_FAILED);
                }
                break;
            default:
                return fail(v, 0, PRG_VERIFY_FAILED);
        }
    }

    for (unsigned i = 0; i < v->n[6]; i++)
    {
        uint16_t c = pkgU16(v->s[6] + 4 * i);
        if (c >= v->n[0] || v->s[0][16 * c] != 1)
        {
            return fail(v, 0, PRG_VERIFY_FAILED);
        }

        for (unsigned j = 0; j < i; j++)
        {
            if (!spend(v))
            {
                return 0;
            }
            if (!memcmp(v->s[6] + 4 * i, v->s[6] + 4 * j, 4))
            {
                return fail(v, 0, PRG_VERIFY_FAILED);
            }
        }
    }
    return 1;
}

static const ServiceInfo *service(uint16_t id)
{
#ifdef SBB_DEMO_TEST_SERVICES
    static const ServiceInfo block = {0xfff0, 0, 0, 0, RESOURCE_NONE, "", ""};
    if (id == block.id)
    {
        return &block;
    }
#endif
    for (unsigned i = 0; i < service_count; i++)
    {
        if (service_table[i].id == id)
        {
            return &service_table[i];
        }
    }
    return NULL;
}

/* PRG-02 V3: every byte belongs to a complete known instruction. */
static int instructions(Verify *v)
{
    memset(v->anchors, 255, (v->n[7] + 255u) / 256u);

    for (unsigned c = 0; c < v->n[0]; c++)
    {
        const uint8_t *e = v->s[0] + 16 * c;
        uint32_t start = pkgU32(e + 4);
        uint32_t end = start + pkgU32(e + 8);
        mark(v->targets, start);

        for (uint32_t pc = start; pc < end;)
        {
            v->position = pc;
            if (!spend(v))
            {
                return 0;
            }
            uint8_t n = opcode_table[v->s[7][pc]].operand_bytes;
            if (n == OPCODE_INVALID || pc + 1u + n > end)
            {
                return fail(v, pc, PRG_VERIFY_FAILED);
            }
            if (v->s[7][pc] == OP_CALL)
            {
                v->hasCalls = 1;
            }
            if (v->anchors[pc >> 8] == 255)
            {
                v->anchors[pc >> 8] = (uint8_t)pc;
            }
            pc += 1u + n;
        }
    }

    for (unsigned f = 0; f < v->n[1]; f++)
    {
        if (!spend(v))
        {
            return 0;
        }
        const uint8_t *e = v->s[1] + 8 * f;
        uint16_t c = pkgU16(e);
        if (c >= v->n[0])
        {
            return fail(v, 0, PRG_VERIFY_FAILED);
        }
        const uint8_t *chapter = v->s[0] + 16 * c;
        uint32_t off = pkgU32(e + 4);
        uint32_t start = pkgU32(chapter + 4);
        if (off >= pkgU32(chapter + 8) || !instructionStart(v, start + off))
        {
            return fail(v, start, PRG_VERIFY_FAILED);
        }
        unsigned first = pkgU16(chapter + 12);
        unsigned n = pkgU16(chapter + 14);
        if (f < first || f >= first + n)
        {
            return fail(v, start, PRG_VERIFY_FAILED);
        }
        mark(v->targets, start + off);
    }
    return 1;
}

/* PRG-02 V4/V5: operands and branch destinations even in unreachable code. */
static int indexes(Verify *v)
{
    for (unsigned c = 0; c < v->n[0]; c++)
    {
        const uint8_t *e = v->s[0] + 16 * c;
        uint32_t start = pkgU32(e + 4);
        uint32_t end = start + pkgU32(e + 8);

        for (uint32_t pc = start; pc < end;)
        {
            v->position = pc;
            if (!spend(v))
            {
                return 0;
            }
            uint8_t op = v->s[7][pc];
            uint32_t operandPc = pc;
            if (pc + 1 < end)
            {
                operandPc = pc + 1;
            }
            uint8_t a = v->s[7][operandPc];
            uint32_t next = pc + 1 + opcode_table[op].operand_bytes;
            const uint8_t *arg = v->s[7] + pc + 1;
            if (op == OP_JMP || op == OP_JZ || op == OP_JNZ)
            {
                int64_t target = (int64_t)next + (int16_t)pkgU16(arg);
                if (target < start || target >= end || !instructionStart(v, (uint32_t)target))
                {
                    return fail(v, pc, PRG_VERIFY_FAILED);
                }
                mark(v->targets, (uint32_t)target);
            }
            if ((op == OP_LOAD_L || op == OP_STORE_L) && a >= 16)
            {
                return fail(v, pc, PRG_VERIFY_FAILED);
            }
            if ((op == OP_PUSH_K && pkgU16(arg) >= v->n[2]) ||
                (op == OP_PUSH_B && pkgU16(arg) >= v->n[3]))
            {
                return fail(v, pc, PRG_VERIFY_FAILED);
            }
            if (op == OP_CALL && (pkgU16(arg) >= v->n[1] || pkgU16(v->s[1] + 8 * pkgU16(arg)) != c))
            {
                return fail(v, pc, PRG_VERIFY_FAILED);
            }
            if (op == OP_SYSCALL)
            {
                const ServiceInfo *s = service(pkgU16(arg));
                if (v->api < 1)
                {
                    return fail(v, pc, PRG_INCOMPATIBLE);
                }
                if (!s || (s->resource == RESOURCE_DRIVER_ONLY && e[0] != 1))
                {
                    return fail(v, pc, PRG_VERIFY_FAILED);
                }
            }
            pc = next;
        }
    }
    return 1;
}

/* Structural reachability sizes the block table without charging dead code
 * one full state per byte. CALL includes its return continuation here only
 * for allocation; typed flow below still requires an actual matching RET. */
static int prepareBlocks(Verify *v)
{
    uint32_t cursor = v->n[7];
    uint32_t pc;

    for (unsigned c = 0; c < v->n[0]; c++)
    {
        uint32_t start = pkgU32(v->s[0] + 16 * c + 4);
        mark(v->reach, start);
        enqueue(v->search, start, &cursor);
    }

    while (pop(v, v->search, &cursor, &pc))
    {
        uint8_t op = v->s[7][pc];
        uint32_t next = pc + 1 + opcode_table[op].operand_bytes;
        uint32_t end = 0;
        uint32_t begin = 0;

        for (unsigned c = 0; c < v->n[0]; c++)
        {
            begin = pkgU32(v->s[0] + 16 * c + 4);
            end = begin + pkgU32(v->s[0] + 16 * c + 8);
            if (pc >= begin && pc < end)
            {
                break;
            }
        }
        uint32_t edges[2] = {
            next,
            0,
        };
        unsigned count = 1;
        if (op == OP_RET || op == OP_HALT)
        {
            count = 0;
        }
        if (op == OP_JMP || op == OP_JZ || op == OP_JNZ)
        {
            uint32_t jump = (uint32_t)((int64_t)next + (int16_t)pkgU16(v->s[7] + pc + 1));
            if (op == OP_JMP)
            {
                edges[0] = jump;
            }
            else
            {
                edges[count++] = jump;
            }
        }
        else if (op == OP_CALL)
        {
            edges[count++] = begin + pkgU32(v->s[1] + 8 * pkgU16(v->s[7] + pc + 1) + 4);
        }

        for (unsigned i = 0; i < count; i++)
        {
            if (edges[i] < end && edges[i] >= begin && !bit(v->reach, edges[i]))
            {
                mark(v->reach, edges[i]);
                enqueue(v->search, edges[i], &cursor);
            }
        }
    }
    if (v->error != ERR_OK)
    {
        return 0;
    }

    for (uint32_t pc = 0; pc < v->n[7]; pc += 1 + opcode_table[v->s[7][pc]].operand_bytes)
    {
        if (!spend(v))
        {
            return 0;
        }
        if (!bit(v->reach, pc))
        {
            continue;
        }
        uint8_t op = v->s[7][pc];
        uint32_t next = pc + 1 + opcode_table[op].operand_bytes;
        if (bit(v->targets, pc) || op == OP_CALL || op == OP_RET)
        {
            mark(v->leaders, pc);
        }
        if ((op == OP_CALL || op == OP_JZ || op == OP_JNZ) && next < v->n[7] && bit(v->reach, next))
        {
            mark(v->leaders, next);
        }
    }
    return 1;
}

/* V6: strict block-entry joins, then a straight-line walk within the block. */
static int merge(Verify *v, uint32_t pc, const Types *state)
{
    if (pc < v->begin || pc >= v->end || !bit(v->leaders, pc))
    {
        return fail(v, v->position, PRG_VERIFY_FAILED);
    }
    uint32_t index = blockIndex(v, pc);
    uint16_t id = blockState(v, index);
    if (v->error != ERR_OK)
    {
        return 0;
    }
    if (id)
    {
        if (memcmp(&v->types[id - 1u], state, sizeof *state))
        {
            return fail(v, pc, PRG_VERIFY_FAILED);
        }
        return 1;
    }
    id = intern(v, state);
    if (!id)
    {
        return 0;
    }
    if (!assignState(v, index, id))
    {
        return 0;
    }
    enqueue(v->pending, index, &v->cursor);
    return 1;
}

/* Structural procedure return reachability. CALL falls through, never enters
 * its callee; this is the same conservative procedure summary as before. */
static int reaches(Verify *v, uint32_t from, uint32_t target)
{
    uint32_t bits = (v->n[7] + 7u) / 8u;
    uint32_t cursor = from;
    uint32_t pc;
    memset(v->reach, 0, bits);
    memset(v->search, 0, bits);
    enqueue(v->search, from, &cursor);
    mark(v->reach, from);

    while (pop(v, v->search, &cursor, &pc))
    {
        if (pc == target)
        {
            return 1;
        }
        uint8_t op = v->s[7][pc];
        uint32_t next = pc + 1 + opcode_table[op].operand_bytes;
        if (op == OP_RET || op == OP_HALT)
        {
            continue;
        }
        uint32_t edges[2] = {
            next,
            0,
        };
        unsigned count = 1;
        if (op == OP_JMP || op == OP_JZ || op == OP_JNZ)
        {
            uint32_t jump = (uint32_t)((int64_t)next + (int16_t)pkgU16(v->s[7] + pc + 1));
            if (op == OP_JMP)
            {
                edges[0] = jump;
            }
            else
            {
                edges[count++] = jump;
            }
        }

        for (unsigned i = 0; i < count; i++)
        {
            if (edges[i] < v->end && edges[i] >= v->begin && !bit(v->reach, edges[i]))
            {
                mark(v->reach, edges[i]);
                enqueue(v->search, edges[i], &cursor);
            }
        }
    }
    return 0;
}

static int connectReturn(Verify *v, uint32_t call, uint32_t ret)
{
    uint16_t f = pkgU16(v->s[7] + call + 1);
    uint32_t target = v->begin + pkgU32(v->s[1] + 8 * f + 4);
    if (reaches(v, target, ret))
    {
        const Types *state = stateAt(v, ret);
        if (v->error != ERR_OK)
        {
            return 0;
        }
        if (!state)
        {
            return fail(v, ret, PRG_VERIFY_FAILED);
        }
        return merge(v, call + 3, state);
    }
    return v->error == ERR_OK;
}

/* PRG-02: literal topic proof for straight-line PUSH arguments. Jump/function
 * entries within that suffix invalidate the proof. Other reads conservatively
 * return a numeric union, which cannot enter typed arithmetic unproven. */
static int literalArgument(Verify *v, uint32_t pc, unsigned argc, uint16_t *topic, uint8_t reads)
{
    uint32_t at = pc;
    int64_t value = 0;

    for (unsigned arg = 0; arg < argc; arg++)
    {
        if (bit(v->targets, at))
        {
            return 0;
        }
        uint32_t prev = UINT32_MAX;

        for (unsigned d = 1; d <= 5 && d <= at - v->begin; d++)
        {
            if (instructionStart(v, at - d) &&
                at - d + 1 + opcode_table[v->s[7][at - d]].operand_bytes == at)
            {
                prev = at - d;
                break;
            }
        }
        if (v->error != ERR_OK)
        {
            return -1;
        }
        if (prev == UINT32_MAX)
        {
            return 0;
        }
        const uint8_t *p = v->s[7] + prev;
        uint8_t op = p[0];
        if (op == OP_PUSH_I8)
        {
            value = (int8_t)p[1];
        }
        else if (op == OP_PUSH_I32)
        {
            value = (int32_t)pkgU32(p + 1);
        }
        else if (op == OP_PUSH_K && v->s[2][8 * pkgU16(p + 1)] == 0)
        {
            value = (int32_t)pkgU32(v->s[2] + 8 * pkgU16(p + 1) + 4);
        }
        else if (arg + 1 < argc && ((op == OP_PUSH_F32 || op == OP_PUSH_B) ||
                                    (reads && op != OP_SYSCALL && opcode_table[op].pops == 0 &&
                                     opcode_table[op].pushes == 1)))
        {
            value = 0;
        }
        else
        {
            return 0;
        }
        at = prev;
    }
    if (value < 0 || value > UINT16_MAX)
    {
        return -1;
    }
    *topic = (uint16_t)value;
    return 1;
}

static int literalTopic(Verify *v, uint32_t pc, unsigned argc, uint16_t *topic)
{
    return literalArgument(v, pc, argc, topic, 0);
}

/* TOP-02: the same straight-line constant proof used for topics. Calls with
 * data-dependent IDs keep the VM's mandatory DEV_UNKNOWN check; neither this
 * pass nor the type verifier guesses a value through a branch/function entry. */
static int deviceReferences(Verify *v)
{
    for (unsigned c = 0; c < v->n[0]; c++)
    {
        const uint8_t *chapter = v->s[0] + 16 * c;
        v->begin = pkgU32(chapter + 4);
        v->end = v->begin + pkgU32(chapter + 8);

        for (uint32_t pc = v->begin; pc < v->end;)
        {
            v->position = pc;
            if (!spend(v))
            {
                return 0;
            }
            uint8_t op = v->s[7][pc];
            if (op == OP_SYSCALL)
            {
                const ServiceInfo *svc = service(pkgU16(v->s[7] + pc + 1));
                if (svc && svc->resource == RESOURCE_DEVICE)
                {
                    uint16_t id;
                    int known = literalArgument(v, pc, svc->arg_count, &id, 1);
                    if (known < 0)
                    {
                        return fail(v, pc, DEV_UNKNOWN);
                    }
                    if (known)
                    {
                        uint8_t present = 0;
                        if (v->explicitDevices)
                        {
                            for (unsigned i = 0; i < v->device_count; i++)
                            {
                                if (v->deviceIds[i] == id)
                                {
                                    present = 1;
                                    break;
                                }
                            }
                        }
                        else
                        {
                            uint64_t board;
                            uint8_t instance;
                            present = device_registry_locate(id, &board, &instance) == ERR_OK;
                        }
                        if (!present)
                        {
                            return fail(v, pc, DEV_UNKNOWN);
                        }
                    }
                }
            }
            pc += 1u + opcode_table[op].operand_bytes;
        }
    }
    return 1;
}

ErrorCode program_package_check_devices(const uint8_t *package, uint32_t size, const uint16_t *ids,
                                        uint8_t count, uint32_t *position)
{
    if (!position || count > 32 || (count && !ids))
    {
        return SYS_INVALID_VALUE;
    }
    Verify v = {0};
    v.explicitDevices = 1;
    v.deviceIds = ids;
    v.device_count = count;
    if (!header(&v, package, size) || !limits(&v) || !resources(&v))
    {
        *position = v.position;
        return v.error;
    }
    uint32_t bits = (v.n[7] + 7u) / 8u;
    uint32_t anchors = (v.n[7] + 255u) / 256u;
    uint8_t *scratch = NULL;
    ErrorCode err = hal_big_alloc(bits + anchors, (void **)&scratch);
    if (err != ERR_OK)
    {
        *position = 0;
        return err;
    }
    memset(scratch, 0, bits + anchors);
    v.targets = scratch;
    v.anchors = scratch + bits;
    if (!instructions(&v) || !indexes(&v) || !deviceReferences(&v))
    {
        err = v.error;
    }
    hal_big_free(scratch);
    if (err == ERR_OK)
    {
        *position = 0;
    }
    else
    {
        *position = v.position;
    }
    return err;
}

/* PRG-02 V6: apply a non-control instruction's precise type effects. */
static int apply(Verify *v, uint32_t pc, Types *s)
{
    uint8_t op = v->s[7][pc];
    const uint8_t *arg = v->s[7] + pc + 1;
    unsigned pops = opcode_table[op].pops;
    unsigned pushes = opcode_table[op].pushes;
    const ServiceInfo *selectedSvc;
    if (op == OP_SYSCALL)
    {
        selectedSvc = service(pkgU16(arg));
    }
    else
    {
        selectedSvc = NULL;
    }
    const ServiceInfo *svc = selectedSvc;
    if (svc)
    {
        pops = svc->arg_count;
        pushes = svc->result_count;
    }
    if (s->sp < pops || s->sp - pops + pushes > 32)
    {
        return fail(v, pc, PRG_VERIFY_FAILED);
    }
    uint8_t a;
    if (pops)
    {
        a = typeAt(s, s->sp - pops);
    }
    else
    {
        a = T_INT;
    }
    uint8_t b;
    if (pops > 1)
    {
        b = typeAt(s, s->sp - pops + 1);
    }
    else
    {
        b = T_INT;
    }
    uint8_t out = T_INT;
    unsigned base = s->sp - pops;
    if (svc)
    {
        if (svc->resource == RESOURCE_TOPIC_OWNER || svc->resource == RESOURCE_TOPIC_DECLARED ||
            svc->resource == RESOURCE_SUBSCRIPTION)
        {
            uint16_t network;
            int known = literalTopic(v, pc, pops, &network);
            if (known < 0)
            {
                return fail(v, pc, PRG_VERIFY_FAILED);
            }
            if (known)
            {
                const uint8_t *topic = NULL;
                int subscribed = 0;

                for (unsigned i = 0; i < v->n[4]; i++)
                {
                    if (pkgU16(v->s[4] + 12 * i) == network)
                    {
                        topic = v->s[4] + 12 * i;
                    }
                }

                for (unsigned i = 0; i < v->n[5]; i++)
                {
                    if (!spend(v))
                    {
                        return 0;
                    }
                    const uint8_t *r = v->s[5] + 8 * i;
                    uint16_t who = pkgU16(r + 4);
                    if (r[0] == 3 && pkgU16(r + 2) == network &&
                        (who == v->chapter || who == UINT16_MAX))
                    {
                        subscribed = 1;
                    }
                }
                if (topicFormat(v, network) < 0 ||
                    (svc->resource == RESOURCE_TOPIC_OWNER &&
                     (!topic || pkgU16(topic + 6) != v->chapter)) ||
                    (svc->resource == RESOURCE_SUBSCRIPTION && !subscribed) ||
                    (svc->resource == RESOURCE_TOPIC_DECLARED && !topic && !subscribed))
                {
                    return fail(v, pc, PRG_VERIFY_FAILED);
                }
                int conditionMatches;
                conditionMatches = (svc->id == SERVICE_PUBLISH) != 0;
                if (conditionMatches)
                {
                    conditionMatches = (topic) != 0;
                }
                if (conditionMatches)
                {
                    conditionMatches = (topic[3] == TOPIC_FORMAT_BYTES) != 0;
                    if (!conditionMatches)
                    {
                        if (topic[3] == TOPIC_FORMAT_REAL)
                        {
                            conditionMatches = (b != (T_REAL)) != 0;
                        }
                        else
                        {
                            conditionMatches = (b != (T_INT)) != 0;
                        }
                    }
                }
                if (conditionMatches)
                {
                    return fail(v, pc, PRG_VERIFY_FAILED);
                }
                if (svc->id == SERVICE_PUBLISH_BYTES && topic && topic[3] != TOPIC_FORMAT_BYTES)
                {
                    return fail(v, pc, PRG_VERIFY_FAILED);
                }
            }
        }

        for (unsigned i = 0; i < pops; i++)
        {
            uint8_t t = typeAt(s, base + i);
            char want = svc->args[i];
            if ((want == 'i' && t != T_INT) || (want == 'f' && t != T_REAL) ||
                (want == 'b' && t != T_BUF) || (want == 'v' && t == T_BUF))
            {
                return fail(v, pc, PRG_VERIFY_FAILED);
            }
        }
    }
    else if ((op >= OP_ADD_I && op <= OP_NEG_I) || (op >= OP_EQ_I && op <= OP_LE_I) ||
             (op >= OP_AND && op <= OP_SHR) || op == OP_I2F || op == OP_JZ || op == OP_JNZ)
    {
        if (a != T_INT || (pops > 1 && b != T_INT))
        {
            return fail(v, pc, PRG_VERIFY_FAILED);
        }
    }
    else if ((op >= OP_ADD_F && op <= OP_F2I) || (op >= OP_EQ_F && op <= OP_LE_F))
    {
        if (a != T_REAL || (pops > 1 && b != T_REAL))
        {
            return fail(v, pc, PRG_VERIFY_FAILED);
        }
    }
    else if (op >= OP_BUF_GET && op <= OP_BUF_LEN)
    {
        if (a != T_BUF || (pops > 1 && b != T_INT) ||
            (op == OP_BUF_SET && typeAt(s, base + 2) != T_INT))
        {
            return fail(v, pc, PRG_VERIFY_FAILED);
        }
    }
    if (op == OP_STORE_L)
    {
        putType(s, 32 + arg[0], a);
    }
    if (op == OP_STORE_G)
    {
        if (v->globals[arg[0]] != 255 && v->globals[arg[0]] != a)
        {
            return fail(v, pc, PRG_VERIFY_FAILED);
        }
        v->globals[arg[0]] = a;
    }
    if (op == OP_PUSH_F32 || op == OP_I2F || (op >= OP_ADD_F && op <= OP_NEG_F))
    {
        out = T_REAL;
    }
    if (op == OP_PUSH_B)
    {
        out = T_BUF;
    }
    if (op == OP_PUSH_K)
    {
        out = v->s[2][8 * pkgU16(arg)];
    }
    if (op == OP_LOAD_L)
    {
        out = typeAt(s, 32 + arg[0]);
    }
    if (op == OP_LOAD_G)
    {
        if (v->globals[arg[0]] == 255)
        {
            out = T_INT;
        }
        else
        {
            out = v->globals[arg[0]];
        }
    }
    if (op == OP_DUP || op == OP_SWAP)
    {
        out = a;
    }

    for (unsigned i = base; i < s->sp; i++)
    {
        putType(s, i, T_INT);
    }
    s->sp = (uint8_t)(base + pushes);
    if (svc)
    {
        for (unsigned i = 0; i < pushes; i++)
        {
            char t = svc->results[i];
            uint8_t result;
            if (t == 'f')
            {
                result = T_REAL;
            }
            else
            {
                if (t == 'b')
                {
                    result = T_BUF;
                }
                else
                {
                    if (t == 'v')
                    {
                        result = T_NUMBER;
                    }
                    else
                    {
                        result = T_INT;
                    }
                }
            }
            if (t == 'v')
            {
                uint16_t network;
                int known = literalTopic(v, pc, pops, &network);
                if (known < 0)
                {
                    return fail(v, pc, PRG_VERIFY_FAILED);
                }
                if (known)
                {
                    int format = topicFormat(v, network);
                    if (format < 0)
                    {
                        return fail(v, pc, PRG_VERIFY_FAILED);
                    }
                    if (format == TOPIC_FORMAT_REAL)
                    {
                        result = T_REAL;
                    }
                    else
                    {
                        result = T_INT;
                    }
                }
            }
            putType(s, base + i, result);
        }
    }
    else
    {
        for (unsigned i = 0; i < pushes; i++)
        {
            putType(s, base + i, out);
        }
        if (op == OP_SWAP)
        {
            putType(s, base, b);
            putType(s, base + 1, a);
        }
    }
    return 1;
}

/* PRG-02: global typing is a fixed point across chapters. A LOAD before the
 * first STORE is recorded as int, so a later incompatible STORE is rejected
 * on a second pass instead of depending on work-list traversal order. */
static int flow(Verify *v, uint32_t blocks)
{
    uint32_t bits = (blocks + 7u) / 8u;

    for (unsigned pass = 0; pass < 2; pass++)
    {
        if (v->compact)
        {
            memset(v->smallIds, 0, blocks);
        }
        else
        {
            memset(v->ids, 0, blocks * sizeof *v->ids);
        }
        v->runCount = 0;
        memset(v->hash, 0, v->hash_size * sizeof *v->hash);
        v->typeCount = 0;
        memset(v->pending, 0, bits);

        for (unsigned c = 0; c < v->n[0]; c++)
        {
            const uint8_t *e = v->s[0] + 16 * c;
            v->chapter = (uint16_t)c;
            v->begin = pkgU32(e + 4);
            v->end = v->begin + pkgU32(e + 8);
            v->cursor = blocks;
            Types initial = {{0}, 0};
            if (!merge(v, v->begin, &initial))
            {
                return 0;
            }
            uint32_t index;

            while (popTo(v, v->pending, &v->cursor, &index, blocks))
            {
                uint32_t pc = blockPc(v, index);
                if (v->error != ERR_OK)
                {
                    return 0;
                }
                const Types *entry = stateAt(v, pc);
                if (!entry)
                {
                    return fail(v, pc, PRG_VERIFY_FAILED);
                }
                Types state = *entry;

                for (;;)
                {
                    v->position = pc;
                    if (!spend(v))
                    {
                        return 0;
                    }
                    uint8_t op = v->s[7][pc];
                    uint32_t next = pc + 1 + opcode_table[op].operand_bytes;
                    if (!apply(v, pc, &state))
                    {
                        return 0;
                    }
                    if (op == OP_CALL)
                    {
                        uint32_t target =
                            v->begin + pkgU32(v->s[1] + 8 * pkgU16(v->s[7] + pc + 1) + 4);
                        if (!merge(v, target, &state))
                        {
                            return 0;
                        }

                        for (uint32_t at = v->begin; at < v->end;
                             at += 1 + opcode_table[v->s[7][at]].operand_bytes)
                        {
                            if (!spend(v))
                            {
                                return 0;
                            }
                            if (v->s[7][at] == OP_RET && stateAt(v, at) &&
                                !connectReturn(v, pc, at))
                            {
                                return 0;
                            }
                        }
                        break;
                    }
                    if (op == OP_RET)
                    {
                        for (uint32_t at = v->begin; at < v->end;
                             at += 1 + opcode_table[v->s[7][at]].operand_bytes)
                        {
                            if (!spend(v))
                            {
                                return 0;
                            }
                            if (v->s[7][at] == OP_CALL && stateAt(v, at) &&
                                !connectReturn(v, at, pc))
                            {
                                return 0;
                            }
                        }
                        break;
                    }
                    if (op == OP_HALT)
                    {
                        break;
                    }
                    if (op == OP_JMP || op == OP_JZ || op == OP_JNZ)
                    {
                        uint32_t target =
                            (uint32_t)((int64_t)next + (int16_t)pkgU16(v->s[7] + pc + 1));
                        if (!merge(v, target, &state) || (op != OP_JMP && !merge(v, next, &state)))
                        {
                            return 0;
                        }
                        break;
                    }
                    if (next >= v->end || bit(v->leaders, next))
                    {
                        if (!merge(v, next, &state))
                        {
                            return 0;
                        }
                        break;
                    }
                    pc = next;
                }
            }
            if (v->error != ERR_OK)
            {
                return 0;
            }
        }
    }
    return 1;
}

/* Public verification. The type pool uses only available PSRAM, leaving 8 KiB
 * for concurrent small jobs. Resource exhaustion fails closed, never weakens
 * joins or accepts an unchecked instruction. All transient allocations unwind. */
static ErrorCode verifyMode(const uint8_t *package, uint32_t size, uint32_t *position,
                            uint8_t forceCompact, uint8_t *usedCompact, uint32_t *budget)
{
    if (!position)
    {
        return SYS_INVALID_VALUE;
    }
    Verify v = {0};
    v.budget = *budget;
    memset(v.globals, 255, sizeof v.globals);
    if (!header(&v, package, size) || !limits(&v) || !resources(&v))
    {
        *position = v.position;
        *budget = v.budget;
        return v.error;
    }
    uint32_t n = v.n[7];
    uint32_t bits = (n + 7u) / 8u;
    uint32_t anchors = (n + 255u) / 256u;
    uint32_t scratchBytes = 4u * bits + anchors;
    uint8_t *scratch = NULL;
    uint8_t *traversal = NULL;
    uint8_t *table = NULL;
    uint8_t *pool = NULL;
    uint32_t internal;
    uint32_t available;
    ErrorCode err = hal_memory_free(&internal, &available);
    if (err == ERR_OK && (available < 8192u || scratchBytes > available - 8192u))
    {
        err = SYS_OUT_OF_MEMORY;
    }
    if (err == ERR_OK)
    {
        err = hal_big_alloc(2u * bits + anchors, (void **)&scratch);
    }
    if (err == ERR_OK)
    {
        err = hal_big_alloc(2u * bits, (void **)&traversal);
    }
    if (err != ERR_OK)
    {
        if (scratch)
        {
            (void)hal_big_free(scratch);
        }
        *position = 0;
        *budget = v.budget;
        return err;
    }
    memset(scratch, 0, 2u * bits + anchors);
    memset(traversal, 0, 2u * bits);
    v.targets = scratch;
    v.leaders = v.targets + bits;
    v.anchors = v.leaders + bits;
    v.reach = traversal;
    v.search = traversal + bits;
    if (!instructions(&v) || !indexes(&v) || !deviceReferences(&v) || !prepareBlocks(&v))
    {
        err = v.error;
        goto done;
    }
    /* Structural reachability is finished. Only CALL/RET summaries can use
     * these two maps during typed flow; release them for call-free programs.
     * Detection walks validated instructions, never operand bytes. */
    if (!v.hasCalls)
    {
        (void)hal_big_free(traversal);
        traversal = NULL;
        v.reach = v.search = NULL;
    }
    uint32_t blocks = 0;

    for (uint32_t i = 0; i < bits; i++)
    {
        blocks += population(v.leaders[i]);
    }
    uint32_t ranks = (n + 255u) / 256u;
    err = hal_memory_free(&internal, &available);
    if (err != ERR_OK)
    {
        goto done;
    }
    uint32_t pendingBytes = (blocks + 7u) / 8u;
    uint32_t wide = 2u * blocks + 2u * ranks + pendingBytes;
    v.compact = forceCompact || available < wide + 8192u + sizeof(Types) + 4u;
    *usedCompact = v.compact;
    uint32_t idBytes;
    if (v.compact)
    {
        idBytes = ((blocks + 1u) & ~1u);
    }
    else
    {
        idBytes = 2u * blocks;
    }
    uint32_t tableBytes = idBytes + 2u * ranks + pendingBytes;
    if (available < 8192u || tableBytes > available - 8192u)
    {
        err = SYS_OUT_OF_MEMORY;
        goto done;
    }
    err = hal_big_alloc(tableBytes, (void **)&table);
    if (err != ERR_OK)
    {
        goto done;
    }
    memset(table, 0, tableBytes);
    v.ids = (uint16_t *)table;
    v.smallIds = table;
    v.rank = (uint16_t *)(table + idBytes);
    v.pending = (uint8_t *)(v.rank + ranks);
    uint32_t total = 0;

    for (uint32_t i = 0; i < ranks; i++)
    {
        v.rank[i] = (uint16_t)total;

        for (uint32_t j = i * 32; j < (i + 1) * 32 && j < bits; j++)
        {
            total += population(v.leaders[j]);
        }
    }
    err = hal_memory_free(&internal, &available);
    if (err != ERR_OK)
    {
        goto done;
    }
    if (available > 8192)
    {
        available = available - 8192;
    }
    else
    {
        available = 0;
    }
    v.typeCapacity = blocks;

    while (v.typeCapacity)
    {
        v.hash_size = 2;

        while (v.hash_size < 2u * v.typeCapacity)
        {
            v.hash_size *= 2;
        }
        uint32_t escapes;
        if (v.compact && v.typeCapacity >= 255)
        {
            escapes = 4096u;
        }
        else
        {
            escapes = 0;
        }
        if (v.typeCapacity * sizeof(Types) + 2u * v.hash_size + escapes <= available)
        {
            break;
        }
        v.typeCapacity /= 2;
    }
    if (!v.typeCapacity)
    {
        err = SYS_OUT_OF_MEMORY;
        goto done;
    }
    err = hal_big_alloc(v.typeCapacity * sizeof(Types) + 2u * v.hash_size, (void **)&pool);
    if (err != ERR_OK)
    {
        goto done;
    }
    v.hash = (uint16_t *)pool;
    v.types = (Types *)(v.hash + v.hash_size);
    if (!flow(&v, blocks))
    {
        err = v.error;
    }
done:
    if (traversal)
    {
        (void)hal_big_free(traversal);
    }
    if (v.runs)
    {
        (void)hal_big_free(v.runs);
    }
    if (pool)
    {
        (void)hal_big_free(pool);
    }
    if (table)
    {
        (void)hal_big_free(table);
    }
    (void)hal_big_free(scratch);
    if (err == ERR_OK)
    {
        *position = 0;
    }
    else
    {
        *position = v.position;
    }
    *budget = v.budget;
    return err;
}

/* More free memory must not select a dense table that leaves too few distinct
 * type states. Retry only memory exhaustion, after freeing every first-pass
 * block, with lossless compact IDs. Both passes share the original work budget.
 * Invalid graphs/joins and PRG_LIMITS are never retried or weakened. */
ErrorCode program_manager_verify(const uint8_t *package, uint32_t size, uint32_t *position)
{
    uint8_t compact = 0;
    uint32_t budget = 0;
    ErrorCode err = verifyMode(package, size, position, 0, &compact, &budget);
    if (err == SYS_OUT_OF_MEMORY && !compact)
    {
        err = verifyMode(package, size, position, 1, &compact, &budget);
    }
    return err;
}
