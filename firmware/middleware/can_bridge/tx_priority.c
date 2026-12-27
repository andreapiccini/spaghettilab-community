/** CAN-02: pinned libcanard v4 adapter, read-only AVL traversal, public pop/free.
 * Never alter the vendor's links. Evict an entire remaining transfer, including
 * a partially HAL-accepted transfer's queued suffix; receivers discard it.
 */
#include <stddef.h>
#include "can_private.h"
_Static_assert(offsetof(struct CanardTxQueueItem, priority_base) == 0,
               "libcanard v4 queue layout changed");

static void collect(struct CanardTreeNode *root, struct CanardTxQueueItem **items, unsigned *count)
{
    if (!root)
    {
        return;
    }
    collect(root->lr[0], items, count);
    if (*count < 128)
    {
        items[(*count)++] = (struct CanardTxQueueItem *)root;
    }
    collect(root->lr[1], items, count);
}

unsigned can_evict_lower_locked(uint8_t priority)
{
    if (priority > 3)
    {
        return 0;
    }
    struct CanardTxQueueItem *items[128];
    unsigned count = 0;
    collect(bridge.tx.priority_root, items, &count);
    unsigned victim = count;
    uint8_t lowest = priority;

    for (unsigned i = 0; i < count; i++)
    {
        uint8_t level = (uint8_t)(items[i]->frame.extended_can_id >> 26);
        if (level > lowest)
        {
            victim = i;
            lowest = level;
        }
    }
    if (victim == count)
    {
        return 0;
    }
    const struct CanardMutableFrame *frame = &items[victim]->frame;
    uint32_t id = frame->extended_can_id;
    uint8_t tid = ((uint8_t *)frame->payload.data)[frame->payload.size - 1] & 31;
    unsigned dropped = 0;

    for (unsigned i = 0; i < count; i++)
    {
        struct CanardTxQueueItem *item = items[i];
        frame = &item->frame;
        if (frame->extended_can_id == id &&
            (((uint8_t *)frame->payload.data)[frame->payload.size - 1] & 31) == tid)
        {
            canardTxFree(&bridge.tx, &bridge.instance, canardTxPop(&bridge.tx, item));
            dropped++;
        }
    }
    return dropped;
}

void can_purge_signals_locked(void)
{
    struct CanardTxQueueItem *items[128];
    unsigned count = 0;
    collect(bridge.tx.priority_root, items, &count);

    for (unsigned i = 0; i < count; i++)
    {
        struct CanardTxQueueItem *item = items[i];
        uint32_t id = item->frame.extended_can_id;
        unsigned subject = (id >> 8) & 8191;
        if (!(id & (1u << 25)) && subject >= 1000 && subject <= 1999 && subject != 1990)
        {
            canardTxFree(&bridge.tx, &bridge.instance, canardTxPop(&bridge.tx, item));
        }
    }
}

/** DEV-04: cancelling an RPC also removes any unsent suffix. A cancelled
 * command must not reach a later owner of the same node address. */
void can_purge_request_locked(uint8_t node, uint16_t service)
{
    struct CanardTxQueueItem *items[128];
    unsigned count = 0;
    collect(bridge.tx.priority_root, items, &count);

    for (unsigned i = 0; i < count; i++)
    {
        struct CanardTxQueueItem *item = items[i];
        uint32_t id = item->frame.extended_can_id;
        if ((id & (1u << 25)) && (id & (1u << 24)) && ((id >> 14) & 511) == service &&
            ((id >> 7) & 127) == node)
        {
            canardTxFree(&bridge.tx, &bridge.instance, canardTxPop(&bridge.tx, item));
        }
    }
}

void can_purge_subject_locked(uint16_t subject)
{
    struct CanardTxQueueItem *items[128];
    unsigned count = 0;
    collect(bridge.tx.priority_root, items, &count);

    for (unsigned i = 0; i < count; i++)
    {
        struct CanardTxQueueItem *item = items[i];
        uint32_t id = item->frame.extended_can_id;
        if (!(id & (1u << 25)) && ((id >> 8) & 8191) == subject)
        {
            canardTxFree(&bridge.tx, &bridge.instance, canardTxPop(&bridge.tx, item));
        }
    }
}
