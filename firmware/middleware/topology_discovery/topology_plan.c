/** TOP-02: validation precedes any registry, CAN or storage mutation. */
#include <string.h>
#include "topology_plan.h"
#include "error_codes.h"
_Static_assert(sizeof(TopologyDevice) == 16, "compact device record");
_Static_assert(sizeof(TopologyPlan) <= 4200, "topology RAM budget");

static int board_index(const TopologyPlan *p, uint64_t uid)
{
    if (!uid)
    {
        return -1;
    }

    for (unsigned i = 0; i < p->board_count; i++)
    {
        if (p->boards[i].uid == uid)
        {
            return (int)i;
        }
    }
    return -1;
}

/* Reject invalid UTF-8 rather than persisting a label that cannot be returned
 * over protobuf. Labels are at most 24 UTF-8 bytes, not 24 code points. */
static int validName(const char name[25])
{
    unsigned i = 0;

    while (i < 25 && name[i])
    {
        unsigned a = (uint8_t)name[i++];
        unsigned n;
        uint32_t value;
        uint32_t min;
        if (a < 0x80)
        {
            continue;
        }
        if (a >= 0xc2 && a <= 0xdf)
        {
            n = 1;
            value = a & 31;
            min = 0x80;
        }
        else if (a >= 0xe0 && a <= 0xef)
        {
            n = 2;
            value = a & 15;
            min = 0x800;
        }
        else if (a >= 0xf0 && a <= 0xf4)
        {
            n = 3;
            value = a & 7;
            min = 0x10000;
        }
        else
        {
            return 0;
        }

        while (n--)
        {
            if (i >= 25)
            {
                return 0;
            }
            unsigned b = (uint8_t)name[i++];
            if ((b & 0xc0) != 0x80)
            {
                return 0;
            }
            value = (value << 6) | (b & 63);
        }
        if (value < min || value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff))
        {
            return 0;
        }
    }
    return i < 25;
}

void topology_plan_begin(TopologyPlan *p, uint32_t version)
{
    if (p)
    {
        memset(p, 0, sizeof *p);
        p->version = version;
    }
}

ErrorCode topology_plan_board(TopologyPlan *p, const sbb_BoardEntry *b)
{
    if (!p || !b || p->board_count >= TOPOLOGY_PLAN_BOARDS || !b->unique_id ||
        board_index(p, b->unique_id) >= 0 || !validName(b->name))
    {
        return SYS_INVALID_VALUE;
    }
    TopologyBoard *out = &p->boards[p->board_count++];
    memset(out, 0, sizeof *out);
    out->uid = b->unique_id;
    memcpy(out->name, b->name, strlen(b->name));
    return ERR_OK;
}

static ErrorCode validDevice(const TopologyPlan *p, const TopologyDevice *d)
{
    if (d->id == 0xffff || d->board >= p->board_count ||
        (d->bus != 0xff && (d->bus < BUS_I2C_USER || d->bus > BUS_UART_EXP)) ||
        (d->bus == BUS_I2C_USER && (d->address < 8 || d->address > 0x77)))
    {
        return SYS_INVALID_VALUE;
    }

    for (unsigned r = 0; r < 3; r++)
    {
        if (d->rows[r] != 0xff && d->rows[r] >= 16)
        {
            return SYS_INVALID_VALUE;
        }
    }
    int conditionMatches;
    if (d->topic_count)
    {
        conditionMatches = (d->first_topic < 256) != 0;
        if (!conditionMatches)
        {
            conditionMatches = ((uint32_t)d->first_topic + d->topic_count > 65536u) != 0;
        }
    }
    else
    {
        conditionMatches = (d->first_topic != 0) != 0;
    }
    if (conditionMatches)
    {
        return SYS_INVALID_VALUE;
    }
    return ERR_OK;
}

static ErrorCode appendDevice(TopologyPlan *p, const sbb_DeviceEntryMsg *d, uint32_t first,
                              uint32_t count)
{
    if (!p || !d || p->device_count >= TOPOLOGY_PLAN_DEVICES ||
        p->board_count > TOPOLOGY_PLAN_BOARDS || d->device_id >= 65535 || d->class_id > 65535 ||
        d->driver_chapter > 65535 || d->address > 65535 || d->bus > 255 || d->rows_count > 3 ||
        first > 65535 || count > 255)
    {
        return SYS_INVALID_VALUE;
    }
    int board = board_index(p, d->board);
    if (board < 0)
    {
        return SYS_INVALID_VALUE;
    }
    TopologyDevice item = {.id = (uint16_t)d->device_id,
                           .class_id = (uint16_t)d->class_id,
                           .chapter = (uint16_t)d->driver_chapter,
                           .address = (uint16_t)d->address,
                           .first_topic = (uint16_t)first,
                           .board = (uint8_t)board,
                           .bus = (uint8_t)d->bus,
                           .rows = {0xff, 0xff, 0xff},
                           .topic_count = (uint8_t)count};

    for (unsigned r = 0; r < d->rows_count; r++)
    {
        if (d->rows[r] > 255)
        {
            return SYS_INVALID_VALUE;
        }
        item.rows[r] = (uint8_t)d->rows[r];
    }
    ErrorCode err = validDevice(p, &item);
    if (err != ERR_OK)
    {
        return err;
    }

    for (unsigned i = 0; i < p->device_count; i++)
    {
        const TopologyDevice *other = &p->devices[i];
        if (other->id == item.id || (other->topic_count && count &&
                                     first < (uint32_t)other->first_topic + other->topic_count &&
                                     other->first_topic < first + count))
        {
            return SYS_INVALID_VALUE;
        }
    }
    p->devices[p->device_count++] = item;
    return ERR_OK;
}

ErrorCode topology_plan_device_range(TopologyPlan *p, const sbb_DeviceEntryMsg *d, uint32_t first,
                                     uint32_t count)
{
    if (!d || d->topics_count)
    {
        return SYS_INVALID_VALUE;
    }
    return appendDevice(p, d, first, count);
}

ErrorCode topology_plan_device(TopologyPlan *p, const sbb_DeviceEntryMsg *d)
{
    if (!d || d->topics_count > 8)
    {
        return SYS_INVALID_VALUE;
    }
    uint32_t first;
    if (d->topics_count)
    {
        first = d->topics[0];
    }
    else
    {
        first = 0;
    }

    for (unsigned i = 0; i < d->topics_count; i++)
    {
        if (d->topics[i] != (uint64_t)first + i)
        {
            return SYS_INVALID_VALUE;
        }
    }
    return appendDevice(p, d, first, d->topics_count);
}

static ErrorCode subscriberMask(const TopologyPlan *p, uint32_t previous, const uint64_t *uids,
                                uint8_t count, uint32_t *mask)
{
    if (count > TOPOLOGY_PLAN_BOARDS || (count && !uids))
    {
        return SYS_INVALID_VALUE;
    }
    uint32_t result = previous;

    for (unsigned i = 0; i < count; i++)
    {
        int board = board_index(p, uids[i]);
        if (board < 0 || (result & (UINT32_C(1) << board)))
        {
            return SYS_INVALID_VALUE;
        }
        result |= UINT32_C(1) << board;
    }
    *mask = result;
    return ERR_OK;
}

ErrorCode topology_plan_shared(TopologyPlan *p, const sbb_SharedTopic *s)
{
    if (!p || !s || p->board_count > TOPOLOGY_PLAN_BOARDS ||
        p->shared_count >= TOPOLOGY_PLAN_SHARED || s->network < 256 || s->network > 65535 ||
        s->can_channel > 999 || s->can_channel == 990 || s->subscribers_count > 8)
    {
        return SYS_INVALID_VALUE;
    }
    int owner = board_index(p, s->owner_board);
    if (owner < 0)
    {
        return SYS_INVALID_VALUE;
    }

    for (unsigned i = 0; i < p->shared_count; i++)
    {
        if (p->shared[i].network == s->network || p->shared[i].channel == s->can_channel)
        {
            return SYS_INVALID_VALUE;
        }
    }
    uint32_t mask;
    ErrorCode err = subscriberMask(p, 0, s->subscribers, (uint8_t)s->subscribers_count, &mask);
    if (err != ERR_OK)
    {
        return err;
    }
    p->shared[p->shared_count++] = (TopologyShared){.subscribers = mask,
                                                    .network = (uint16_t)s->network,
                                                    .channel = (uint16_t)s->can_channel,
                                                    .owner = (uint8_t)owner};
    return ERR_OK;
}

ErrorCode topology_plan_subscribers(TopologyPlan *p, uint32_t network, const uint64_t *uids,
                                    uint8_t count)
{
    if (!p || p->board_count > TOPOLOGY_PLAN_BOARDS || p->shared_count > TOPOLOGY_PLAN_SHARED)
    {
        return SYS_INVALID_VALUE;
    }

    for (unsigned i = 0; i < p->shared_count; i++)
    {
        if (p->shared[i].network == network)
        {
            uint32_t mask;
            ErrorCode err = subscriberMask(p, p->shared[i].subscribers, uids, count, &mask);
            if (err == ERR_OK)
            {
                p->shared[i].subscribers = mask;
            }
            return err;
        }
    }
    return SYS_INVALID_VALUE;
}

ErrorCode topology_plan_validate(const TopologyPlan *p)
{
    if (!p || p->board_count > TOPOLOGY_PLAN_BOARDS || p->device_count > TOPOLOGY_PLAN_DEVICES ||
        p->shared_count > TOPOLOGY_PLAN_SHARED)
    {
        return SYS_INVALID_VALUE;
    }

    for (unsigned i = 0; i < p->board_count; i++)
    {
        if (!p->boards[i].uid || !validName(p->boards[i].name))
        {
            return SYS_INVALID_VALUE;
        }

        for (unsigned j = 0; j < i; j++)
        {
            if (p->boards[i].uid == p->boards[j].uid)
            {
                return SYS_INVALID_VALUE;
            }
        }
    }

    for (unsigned i = 0; i < p->device_count; i++)
    {
        const TopologyDevice *d = &p->devices[i];
        ErrorCode err = validDevice(p, d);
        if (err != ERR_OK)
        {
            return err;
        }

        for (unsigned j = 0; j < i; j++)
        {
            const TopologyDevice *other = &p->devices[j];
            if (d->id == other->id ||
                (d->topic_count && other->topic_count &&
                 d->first_topic < (uint32_t)other->first_topic + other->topic_count &&
                 other->first_topic < (uint32_t)d->first_topic + d->topic_count))
            {
                return SYS_INVALID_VALUE;
            }
        }
    }
    uint32_t boardMask;
    if (p->board_count == 32)
    {
        boardMask = UINT32_MAX;
    }
    else
    {
        boardMask = (UINT32_C(1) << p->board_count) - 1;
    }

    for (unsigned i = 0; i < p->shared_count; i++)
    {
        const TopologyShared *s = &p->shared[i];
        if (s->network < 256 || s->channel > 999 || s->channel == 990 ||
            s->owner >= p->board_count || (s->subscribers & ~boardMask))
        {
            return SYS_INVALID_VALUE;
        }

        for (unsigned j = 0; j < i; j++)
        {
            if (s->network == p->shared[j].network || s->channel == p->shared[j].channel)
            {
                return SYS_INVALID_VALUE;
            }
        }

        for (unsigned j = 0; j < p->device_count; j++)
        {
            const TopologyDevice *d = &p->devices[j];
            if (s->network >= d->first_topic &&
                s->network < (uint32_t)d->first_topic + d->topic_count && s->owner != d->board)
            {
                return SYS_INVALID_VALUE;
            }
        }
    }
    return ERR_OK;
}

ErrorCode topology_plan_from_flow(TopologyPlan *p, const sbb_Topology *t)
{
    if (!p || !t || t->boards_count > 8 || t->devices_count > 16 || t->shared_count > 32)
    {
        return SYS_INVALID_VALUE;
    }
    topology_plan_begin(p, t->version);
    ErrorCode err = ERR_OK;

    for (unsigned i = 0; err == ERR_OK && i < t->boards_count; i++)
    {
        err = topology_plan_board(p, &t->boards[i]);
    }

    for (unsigned i = 0; err == ERR_OK && i < t->devices_count; i++)
    {
        err = topology_plan_device(p, &t->devices[i]);
    }

    for (unsigned i = 0; err == ERR_OK && i < t->shared_count; i++)
    {
        err = topology_plan_shared(p, &t->shared[i]);
    }
    if (err == ERR_OK)
    {
        return topology_plan_validate(p);
    }
    else
    {
        return err;
    }
}

static void put(uint8_t **at, uint64_t value, unsigned n)
{
    while (n--)
    {
        *(*at)++ = (uint8_t)value;
        value >>= 8;
    }
}

static uint64_t get(const uint8_t **at, unsigned n)
{
    uint64_t value = 0;

    for (unsigned i = 0; i < n; i++)
    {
        value |= (uint64_t)*(*at)++ << (8 * i);
    }
    return value;
}

ErrorCode topology_plan_encode(const TopologyPlan *p, uint8_t *bytes, uint32_t capacity,
                               uint32_t *length)
{
    if (!bytes || !length)
    {
        return SYS_INVALID_VALUE;
    }
    *length = 0;
    ErrorCode err = topology_plan_validate(p);
    if (err != ERR_OK)
    {
        return err;
    }
    uint32_t size = 12u + 33u * p->board_count + 16u * p->device_count + 9u * p->shared_count;
    if (size > capacity)
    {
        return SYS_INVALID_VALUE;
    }
    uint8_t *at = bytes;
    memcpy(at, "TPL1", 4);
    at += 4;
    put(&at, p->version, 4);
    put(&at, p->board_count, 1);
    put(&at, p->device_count, 1);
    put(&at, p->shared_count, 2);

    for (unsigned i = 0; i < p->board_count; i++)
    {
        put(&at, p->boards[i].uid, 8);
        memset(at, 0, 25);
        memcpy(at, p->boards[i].name, strlen(p->boards[i].name));
        at += 25;
    }

    for (unsigned i = 0; i < p->device_count; i++)
    {
        const TopologyDevice *d = &p->devices[i];
        put(&at, d->id, 2);
        put(&at, d->class_id, 2);
        put(&at, d->chapter, 2);
        put(&at, d->address, 2);
        put(&at, d->first_topic, 2);
        put(&at, d->board, 1);
        put(&at, d->bus, 1);

        for (unsigned r = 0; r < 3; r++)
        {
            put(&at, d->rows[r], 1);
        }
        put(&at, d->topic_count, 1);
    }

    for (unsigned i = 0; i < p->shared_count; i++)
    {
        const TopologyShared *s = &p->shared[i];
        put(&at, s->subscribers, 4);
        put(&at, s->network, 2);
        put(&at, s->channel, 2);
        put(&at, s->owner, 1);
    }
    *length = size;
    return ERR_OK;
}

ErrorCode topology_plan_decode(TopologyPlan *p, const uint8_t *bytes, uint32_t length)
{
    if (!p || !bytes || length < 12 || memcmp(bytes, "TPL1", 4))
    {
        return PRG_INTEGRITY;
    }
    const uint8_t *at = bytes + 4;
    uint32_t version = (uint32_t)get(&at, 4);
    uint8_t nb = (uint8_t)get(&at, 1);
    uint8_t nd = (uint8_t)get(&at, 1);
    uint16_t ns = (uint16_t)get(&at, 2);
    if (nb > TOPOLOGY_PLAN_BOARDS || nd > TOPOLOGY_PLAN_DEVICES || ns > TOPOLOGY_PLAN_SHARED ||
        length != 12u + 33u * nb + 16u * nd + 9u * ns)
    {
        return PRG_INTEGRITY;
    }
    topology_plan_begin(p, version);
    p->board_count = nb;
    p->device_count = nd;
    p->shared_count = ns;

    for (unsigned i = 0; i < nb; i++)
    {
        p->boards[i].uid = get(&at, 8);
        memcpy(p->boards[i].name, at, 25);
        at += 25;
    }

    for (unsigned i = 0; i < nd; i++)
    {
        TopologyDevice *d = &p->devices[i];
        d->id = (uint16_t)get(&at, 2);
        d->class_id = (uint16_t)get(&at, 2);
        d->chapter = (uint16_t)get(&at, 2);
        d->address = (uint16_t)get(&at, 2);
        d->first_topic = (uint16_t)get(&at, 2);
        d->board = (uint8_t)get(&at, 1);
        d->bus = (uint8_t)get(&at, 1);

        for (unsigned r = 0; r < 3; r++)
        {
            d->rows[r] = (uint8_t)get(&at, 1);
        }
        d->topic_count = (uint8_t)get(&at, 1);
    }

    for (unsigned i = 0; i < ns; i++)
    {
        TopologyShared *s = &p->shared[i];
        s->subscribers = (uint32_t)get(&at, 4);
        s->network = (uint16_t)get(&at, 2);
        s->channel = (uint16_t)get(&at, 2);
        s->owner = (uint8_t)get(&at, 1);
    }
    if (topology_plan_validate(p) == ERR_OK)
    {
        return ERR_OK;
    }
    else
    {
        return PRG_INTEGRITY;
    }
}

ErrorCode topology_plan_description(const TopologyPlan *p, uint8_t index, DeviceDescription *out)
{
    if (!p || !out || p->device_count > TOPOLOGY_PLAN_DEVICES ||
        p->board_count > TOPOLOGY_PLAN_BOARDS || index >= p->device_count ||
        p->devices[index].board >= p->board_count)
    {
        return SYS_INVALID_VALUE;
    }
    const TopologyDevice *d = &p->devices[index];
    *out = (DeviceDescription){.device_id = d->id,
                               .class_id = d->class_id,
                               .board = p->boards[d->board].uid,
                               .driver_chapter = d->chapter,
                               .bus = d->bus,
                               .address = d->address,
                               .rows = {d->rows[0], d->rows[1], d->rows[2]},
                               .first_topic_network = d->first_topic,
                               .topic_count = d->topic_count};
    return ERR_OK;
}

ErrorCode topology_plan_canonicalize(TopologyPlan *p)
{
    ErrorCode err = topology_plan_validate(p);
    if (err != ERR_OK)
    {
        return err;
    }
    uint8_t order[32];
    uint8_t map[32];
    TopologyBoard boards[32];

    for (unsigned i = 0; i < p->board_count; i++)
    {
        order[i] = (uint8_t)i;
    }

    for (unsigned i = 1; i < p->board_count; i++)
    {
        uint8_t index = order[i];
        unsigned j = i;

        while (j && p->boards[order[j - 1]].uid > p->boards[index].uid)
        {
            order[j] = order[j - 1];
            j--;
        }
        order[j] = index;
    }

    for (unsigned i = 0; i < p->board_count; i++)
    {
        boards[i] = p->boards[order[i]];
        map[order[i]] = (uint8_t)i;
    }
    memcpy(p->boards, boards, p->board_count * sizeof *boards);

    for (unsigned i = 0; i < p->device_count; i++)
    {
        p->devices[i].board = map[p->devices[i].board];
    }

    for (unsigned i = 0; i < p->shared_count; i++)
    {
        TopologyShared *s = &p->shared[i];
        uint32_t subscribers = 0;

        for (unsigned old = 0; old < p->board_count; old++)
        {
            if (s->subscribers & (UINT32_C(1) << old))
            {
                subscribers |= UINT32_C(1) << map[old];
            }
        }
        s->subscribers = subscribers;
        s->owner = map[s->owner];
    }

    for (unsigned i = 1; i < p->device_count; i++)
    {
        TopologyDevice d = p->devices[i];
        unsigned j = i;

        while (j && p->devices[j - 1].id > d.id)
        {
            p->devices[j] = p->devices[j - 1];
            j--;
        }
        p->devices[j] = d;
    }

    for (unsigned i = 1; i < p->shared_count; i++)
    {
        TopologyShared s = p->shared[i];
        unsigned j = i;

        while (j && p->shared[j - 1].network > s.network)
        {
            p->shared[j] = p->shared[j - 1];
            j--;
        }
        p->shared[j] = s;
    }
    return ERR_OK;
}

uint8_t topology_plan_equal(const TopologyPlan *a, const TopologyPlan *b)
{
    if (!a || !b || a->version != b->version || a->board_count != b->board_count ||
        a->device_count != b->device_count || a->shared_count != b->shared_count)
    {
        return 0;
    }

    for (unsigned i = 0; i < a->board_count; i++)
    {
        if (a->boards[i].uid != b->boards[i].uid || strcmp(a->boards[i].name, b->boards[i].name))
        {
            return 0;
        }
    }
    /* TopologyDevice has exactly 16 explicitly initialized field bytes. */
    if (memcmp(a->devices, b->devices, a->device_count * sizeof *a->devices))
    {
        return 0;
    }

    for (unsigned i = 0; i < a->shared_count; i++)
    {
        const TopologyShared *x = &a->shared[i];
        const TopologyShared *y = &b->shared[i];
        if (x->network != y->network || x->channel != y->channel || x->owner != y->owner ||
            x->subscribers != y->subscribers)
        {
            return 0;
        }
    }
    return 1;
}
