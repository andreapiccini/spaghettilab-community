/** TOP-02: Comm writes durable data; outward lifecycle callbacks install it
 * in Runtime. CAN can resolve a missing producer but never changes the VM. */
#include <string.h>
#include "topology_apply.h"
#include "topology_store.h"
#include "discovery_private.h"
#include "can_bridge.h"
#include "internal_bus.h"
#include "hal_platform_services.h"
#include "error_codes.h"

enum
{
    APPLY_IDLE,
    APPLY_INSTALLING,
    APPLY_RESOLVING,
    APPLY_FINISHING,
    APPLY_DONE
};

static struct
{
    HalLock *lock;
    TopologyPlan *plans[2];
    TopologyPlan *active;
    TopologyPlan *previous;
    TopologyPlan *candidate;
    TopologyPlan *published;
    TopologyLifecycle lifecycle;
    TopologyStoreTicket ticket;
    uint32_t revision;
    uint32_t publishedVersion;
    uint32_t epoch;
    uint32_t request_id;
    FlowChannel channel;
    uint8_t phase;
    uint8_t replyPending;
    uint8_t storageCorrupt;
    uint8_t staged;
    uint8_t publishedValid;
    uint8_t referenceReady;
    ErrorCode result;
    ErrorCode commitError;
    uint64_t resolveDeadline;
    uint32_t canEpoch;
    uint32_t canRevision;
    uint32_t canDiscovery;
    uint64_t canNext;
} topology;

/* Encoding is temporary Comm-owned scratch in internal RAM, not an extra
 * PSRAM allocation competing with verification of a maximum-size package. */
static uint8_t encoded[TOPOLOGY_PLAN_MAX_ENCODED];

static uint8_t canReady(void)
{
    return discovery.canReady;
}

uint32_t topology_discovery_version(void)
{
    if (!topology.lock)
    {
        return 0;
    }
    hal_lock(topology.lock);
    uint32_t version = topology.publishedVersion;
    hal_unlock(topology.lock);
    return version;
}

uint8_t topology_discovery_has_saved(void)
{
    if (!topology.lock)
    {
        return 0;
    }
    hal_lock(topology.lock);
    uint8_t present = topology.publishedValid;
    hal_unlock(topology.lock);
    return present;
}

void topology_discovery_bind_lifecycle(const TopologyLifecycle *hooks)
{
    if (hooks)
    {
        topology.lifecycle = *hooks;
    }
}

static ErrorCode installPlan(TopologyPlan *plan)
{
    DeviceDescription devices[TOPOLOGY_PLAN_DEVICES];
    uint8_t count;
    if (plan)
    {
        count = plan->device_count;
    }
    else
    {
        count = 0;
    }

    for (unsigned i = 0; i < count; i++)
    {
        ErrorCode err = topology_plan_description(plan, (uint8_t)i, &devices[i]);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    ErrorCode err = device_registry_build(devices, count, discovery.local_uid);
    if (err != ERR_OK)
    {
        return err;
    }
    if (canReady())
    {
        err = can_bridge_forget_all();
        if (err != ERR_OK)
        {
            return err;
        }
    }
    hal_lock(topology.lock);
    topology.active = plan;
    if (++topology.revision == 0)
    {
        ++topology.revision;
    }
    hal_unlock(topology.lock);
    return ERR_OK;
}

static ErrorCode install(void *context)
{
    (void)context;
    return installPlan(topology.candidate);
}

static ErrorCode rollback(void *context)
{
    (void)context;
    return installPlan(topology.previous);
}

static int localIndex(const TopologyPlan *plan)
{
    for (unsigned i = 0; i < plan->board_count; i++)
    {
        if (plan->boards[i].uid == discovery.local_uid)
        {
            return (int)i;
        }
    }
    return -1;
}

static ErrorCode resolve(const TopologyShared *shared, uint64_t uid, uint32_t revision)
{
    Topic topic;
    uint32_t epoch;
    uint32_t version;
    ErrorCode err = internal_bus_sharing_state(shared->network, &topic, &epoch, &version);
    if (err == BUS_UNKNOWN_TOPIC)
    {
        return ERR_OK;
    }
    if (err != ERR_OK)
    {
        return err;
    }
    if (topic.owner != OWNER_CAN || topic.role != TOPIC_ROLE_RECEIVED ||
        topic.can_channel != shared->channel)
    {
        return ERR_OK;
    }
    hal_lock(topology.lock);
    uint8_t current = topology.revision == revision;
    hal_unlock(topology.lock);
    if (!current)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    hal_lock(topology.lock);
    uint32_t expectedVersion;
    if (topology.active)
    {
        expectedVersion = topology.active->version;
    }
    else
    {
        expectedVersion = 0;
    }
    hal_unlock(topology.lock);
    if (!discovery_source_compatible(uid, expectedVersion))
    {
        return ERR_OK;
    }
    RemoteBoard board;
    err = topology_discovery_find(uid, &board);
    if (err == DEV_UNKNOWN)
    {
        return ERR_OK;
    }
    if (err != ERR_OK)
    {
        return err;
    }
    if (topic.source_board == 0xff)
    {
        ReceivedTopic expected = {.program_epoch = epoch,
                                  .sharing_version = version,
                                  .can_channel = topic.can_channel,
                                  .source_board = 0xff};
        err = internal_bus_resolve_received(shared->network, &expected, board.source_index);
        if (err == PRG_STATE_NOT_ALLOWED)
        {
            Topic actual;
            uint32_t actualEpoch;
            uint32_t actualVersion;
            if (internal_bus_sharing_state(
                    shared->network, &actual, &actualEpoch, &actualVersion) == ERR_OK &&
                actualEpoch == epoch && actual.owner == OWNER_CAN &&
                actual.role == TOPIC_ROLE_RECEIVED && actual.can_channel == shared->channel &&
                actual.source_board == board.source_index)
            {
                hal_lock(topology.lock);
                current = topology.revision == revision;
                hal_unlock(topology.lock);
                if (current)
                {
                    err = ERR_OK;
                }
            }
        }
        if (err != ERR_OK)
        {
            return err;
        }
    }
    else if (topic.source_board != board.source_index)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    err = can_bridge_listen(shared->channel, shared->network);
    if (err == CAN_BOARD_LOST)
    {
        return ERR_OK;
    }
    else
    {
        return err;
    }
}

ErrorCode topology_discovery_topics_ready(void)
{
    if (!topology.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(topology.lock);
    TopologyPlan *plan = topology.active;
    uint32_t revision = topology.revision;
    int local;
    if (plan)
    {
        local = localIndex(plan);
    }
    else
    {
        local = -1;
    }
    hal_unlock(topology.lock);
    if (!plan)
    {
        return ERR_OK;
    }
    /* Runtime owns active-plan replacement and this hook, so this immutable
     * pointer cannot be recycled by Comm until the lifecycle completes. */
    if (canReady())
    {
        ErrorCode err = can_bridge_forget_all();
        if (err != ERR_OK)
        {
            return err;
        }
    }

    for (unsigned i = 0; i < plan->shared_count; i++)
    {
        const TopologyShared *s = &plan->shared[i];
        uint8_t produce = local >= 0 && s->owner == (unsigned)local;
        uint8_t receive = local >= 0 && !produce && (s->subscribers & (UINT32_C(1) << local));
        if (!produce && !receive)
        {
            continue;
        }
        TopicInfo info;
        ErrorCode err = internal_bus_info(s->network, &info);
        if (err == BUS_UNKNOWN_TOPIC)
        {
            continue;
        }
        if (err != ERR_OK)
        {
            return err;
        }
        if (produce && info.owner == OWNER_CAN)
        {
            return BUS_NOT_OWNER;
        }
        if (receive && info.owner != OWNER_CAN)
        {
            return BUS_NOT_OWNER;
        }
        if (receive)
        {
            err = internal_bus_set_received(s->network, 0xff);
            if (err != ERR_OK)
            {
                return err;
            }
        }
        TopicRole selectedRole;
        if (produce)
        {
            selectedRole = TOPIC_ROLE_PUBLISHED;
        }
        else
        {
            selectedRole = TOPIC_ROLE_RECEIVED;
        }
        err = internal_bus_set_sharing(s->network, selectedRole, s->channel);
        if (err != ERR_OK)
        {
            return err;
        }
        if (receive && canReady())
        {
            err = resolve(s, plan->boards[s->owner].uid, revision);
            if (err != ERR_OK)
            {
                return err;
            }
        }
    }
    return ERR_OK;
}

void topology_apply_can_round(void)
{
    if (!topology.lock || !canReady())
    {
        return;
    }
    uint32_t epoch;
    uint32_t sharing;
    internal_bus_sharing_generation(&epoch, &sharing);
    (void)sharing;
    hal_lock(discovery.lock);
    uint32_t generation = discovery.generation;
    hal_unlock(discovery.lock);
    hal_lock(topology.lock);
    uint32_t revision = topology.revision;
    hal_unlock(topology.lock);
    uint64_t now = hal_time_us();
    if (epoch == topology.canEpoch && generation == topology.canDiscovery &&
        revision == topology.canRevision && now < topology.canNext)
    {
        return;
    }
    topology.canEpoch = epoch;
    topology.canDiscovery = generation;
    topology.canRevision = revision;
    topology.canNext = now + 100000;

    for (unsigned i = 0; i < TOPOLOGY_PLAN_SHARED; i++)
    {
        TopologyShared shared;
        uint64_t uid = 0;
        uint8_t interested = 0;
        hal_lock(topology.lock);
        const TopologyPlan *plan = topology.active;
        if (!plan || i >= plan->shared_count)
        {
            hal_unlock(topology.lock);
            break;
        }
        int local = localIndex(plan);
        shared = plan->shared[i];
        if (local >= 0 && shared.owner != (unsigned)local &&
            (shared.subscribers & (UINT32_C(1) << local)))
        {
            uid = plan->boards[shared.owner].uid;
            interested = 1;
        }
        revision = topology.revision;
        hal_unlock(topology.lock);
        if (interested)
        {
            (void)resolve(&shared, uid, revision);
        }
    }
}

/* Preserve a fixture/RAM registry if no persisted topology preceded it. This
 * is a rollback snapshot only: it is not silently made durable. */
static ErrorCode snapshotInitialRegistry(TopologyPlan *plan)
{
    topology_plan_begin(plan, 0);
    uint8_t count;
    ErrorCode err = device_registry_count(&count);
    if (err != ERR_OK)
    {
        return err;
    }

    for (unsigned i = 0; i < count; i++)
    {
        DeviceEntry d;
        err = device_registry_entry((uint8_t)i, &d);
        if (err != ERR_OK)
        {
            return err;
        }
        uint64_t uid;
        if (d.board)
        {
            uid = d.board;
        }
        else
        {
            uid = discovery.local_uid;
        }
        unsigned board = 0;

        for (; board < plan->board_count; board++)
        {
            if (plan->boards[board].uid == uid)
            {
                break;
            }
        }
        if (board == plan->board_count)
        {
            sbb_BoardEntry b = {.unique_id = uid};
            err = topology_plan_board(plan, &b);
            if (err != ERR_OK)
            {
                return err;
            }
        }
        sbb_DeviceEntryMsg item = {
            .device_id = d.device_id,
            .class_id = d.class_id,
            .board = uid,
            .driver_chapter = d.driver_chapter,
            .bus = d.binding.bus,
            .address = d.binding.address,
            .rows_count = 3,
            .rows = {d.binding.rows[0], d.binding.rows[1], d.binding.rows[2]}};
        uint32_t selectedFirst;
        if (d.topic_count)
        {
            selectedFirst = d.first_topic_network;
        }
        else
        {
            selectedFirst = 0;
        }
        err = topology_plan_device_range(plan, &item, selectedFirst, d.topic_count);
        if (err != ERR_OK)
        {
            return err;
        }
    }
    return topology_plan_validate(plan);
}

ErrorCode topology_apply_stage(TopologyPlan **plan)
{
    if (!topology.lock || !plan)
    {
        return SYS_INVALID_VALUE;
    }
    if ((topology.phase != APPLY_IDLE && topology.phase != APPLY_DONE) || topology.replyPending ||
        topology.staged)
    {
        return HAL_BUSY;
    }
    if (topology.active == topology.plans[0])
    {
        topology.candidate = topology.plans[1];
    }
    else
    {
        topology.candidate = topology.plans[0];
    }
    topology.staged = 1;
    *plan = topology.candidate;
    return ERR_OK;
}

void topology_apply_discard(void)
{
    topology.staged = 0;
}

ErrorCode topology_apply_submit(void)
{
    if (!topology.staged)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    TopologyLifecycle *l = &topology.lifecycle;
    if (!l->reserve || !l->cancel || !l->begin || !l->poll || !l->finish || !l->done)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    TopologyPlan *previous = topology.active;
    TopologyPlan *candidate = topology.candidate;
    ErrorCode err = topology_plan_canonicalize(candidate);
    if (err != ERR_OK)
    {
        return err;
    }
    if (topology.publishedValid && candidate->version == topology.publishedVersion)
    {
        if (!topology_plan_equal(candidate, topology.active))
        {
            return CAN_TOPOLOGY_MISMATCH;
        }
        topology.staged = 0;
        topology.result = ERR_OK;
        topology.phase = APPLY_DONE;
        return ERR_OK;
    }
    err = l->reserve();
    if (err != ERR_OK)
    {
        return err;
    }
    if (!previous)
    {
        if (candidate == topology.plans[0])
        {
            previous = topology.plans[1];
        }
        else
        {
            previous = topology.plans[0];
        }
        err = snapshotInitialRegistry(previous);
    }
    if (err == ERR_OK && l->validate_devices)
    {
        uint16_t ids[32];

        for (unsigned i = 0; i < candidate->device_count; i++)
        {
            ids[i] = candidate->devices[i].id;
        }
        err = l->validate_devices(ids, candidate->device_count);
    }
    uint32_t length;
    if (err == ERR_OK)
    {
        err = topology_plan_encode(candidate, encoded, sizeof encoded, &length);
    }
    if (err == ERR_OK)
    {
        if (topology.storageCorrupt)
        {
            err = topology_store_prepare_repair(
                encoded, length, candidate->version, &topology.ticket);
        }
        else
        {
            err = topology_store_prepare(encoded, length, candidate->version, &topology.ticket);
        }
    }
    if (err != ERR_OK)
    {
        (void)l->cancel();
        return err;
    }
    topology.previous = previous;
    topology.result = ERR_OK;
    topology.commitError = ERR_OK;
    err = l->begin(install, rollback, NULL);
    if (err != ERR_OK)
    {
        (void)l->cancel();
        return err;
    }
    topology.staged = 0;
    topology.phase = APPLY_INSTALLING;
    return ERR_OK;
}

ErrorCode topology_discovery_apply(const sbb_Topology *wire)
{
    if (!wire)
    {
        return SYS_INVALID_VALUE;
    }
    TopologyPlan *candidate;
    ErrorCode err = topology_apply_stage(&candidate);
    if (err != ERR_OK)
    {
        return err;
    }
    err = topology_plan_from_flow(candidate, wire);
    if (err == ERR_OK)
    {
        err = topology_apply_submit();
    }
    if (err != ERR_OK)
    {
        topology_apply_discard();
    }
    return err;
}

ErrorCode topology_discovery_apply_result(void)
{
    if (topology.phase == APPLY_DONE)
    {
        return topology.result;
    }
    else
    {
        if (topology.phase == APPLY_IDLE)
        {
            return PRG_STATE_NOT_ALLOWED;
        }
        else
        {
            return HAL_BUSY;
        }
    }
}

static void publish(void)
{
    topology.storageCorrupt = 0;
    hal_lock(topology.lock);
    topology.publishedValid = 1;
    topology.referenceReady = 1;
    topology.published = topology.candidate;
    topology.publishedVersion = topology.candidate->version;
    hal_unlock(topology.lock);
    discovery_publish_topology(topology.candidate);
}

static uint8_t sameTicket(const TopologyStoreTicket *a, const TopologyStoreTicket *b)
{
    return a->bank == b->bank && a->generation == b->generation && a->version == b->version &&
           a->length == b->length && a->checksum == b->checksum;
}

static void decide(uint8_t commit)
{
    if (commit)
    {
        publish();
    }
    ErrorCode err = topology.lifecycle.finish(commit);
    if (err == ERR_OK)
    {
        topology.phase = APPLY_FINISHING;
    }
    else if (topology.lifecycle.fatal)
    {
        topology.lifecycle.fatal(err);
    }
}

ErrorCode topology_apply_comm_round(void)
{
    if (!topology.lock)
    {
        return ERR_OK;
    }
    if (topology.phase == APPLY_INSTALLING)
    {
        ErrorCode err = topology.lifecycle.poll();
        if (err != HAL_BUSY)
        {
            if (err != ERR_OK)
            {
                topology.result = err;
                decide(0);
            }
            else
            {
                err = topology_store_commit(&topology.ticket);
                if (err == ERR_OK)
                {
                    decide(1);
                }
                else
                {
                    topology.commitError = err;
                    topology.resolveDeadline = hal_time_us() + 200000;
                    topology.phase = APPLY_RESOLVING;
                }
            }
        }
    }
    if (topology.phase == APPLY_RESOLVING)
    {
        const uint8_t *bytes;
        TopologyStoreTicket actual;
        ErrorCode err = topology_store_load(&bytes, &actual);
        if (err == ERR_OK || err == HAL_EMPTY)
        {
            uint8_t committed = err == ERR_OK && sameTicket(&actual, &topology.ticket);
            if (committed)
            {
                topology.result = ERR_OK;
            }
            else
            {
                topology.result = topology.commitError;
            }
            decide(committed);
        }
        else if (hal_time_us() >= topology.resolveDeadline && topology.lifecycle.fatal)
        {
            topology.lifecycle.fatal(err);
        }
    }
    if (topology.phase == APPLY_FINISHING)
    {
        ErrorCode err = topology.lifecycle.done();
        if (err != HAL_BUSY)
        {
            if (topology.result == ERR_OK)
            {
                topology.result = err;
            }
            topology.phase = APPLY_DONE;
        }
    }
    if (topology.replyPending && topology.phase == APPLY_DONE)
    {
        if (topology.epoch != flow_channel_epoch() ||
            flow_channel_reply_result(topology.channel,
                                      topology.request_id,
                                      topology.result,
                                      topology_discovery_version()) == ERR_OK)
        {
            topology.replyPending = 0;
        }
    }
    topology_transfer_round();
    return ERR_OK;
}

static void receive(FlowChannel channel, const sbb_Frame *frame)
{
    ErrorCode err = topology_discovery_apply(&frame->body.topology);
    if (err != ERR_OK)
    {
        (void)flow_channel_reply_result(channel, frame->request_id, err, 0);
        return;
    }
    topology.channel = channel;
    topology.request_id = frame->request_id;
    topology.epoch = flow_channel_epoch();
    topology.replyPending = 1;
}

ErrorCode topology_apply_init(void)
{
    memset(&topology, 0, sizeof topology);
    ErrorCode err = hal_lock_create(&topology.lock);

    for (unsigned i = 0; err == ERR_OK && i < 2; i++)
    {
        err = hal_big_alloc(sizeof(TopologyPlan), (void **)&topology.plans[i]);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_topology_tag, receive);
    }
    if (err == ERR_OK)
    {
        err = topology_transfer_init();
    }
    return err;
}

ErrorCode topology_discovery_load_saved(void)
{
    if (!topology.lock)
    {
        return HAL_INVALID_PARAM;
    }
    const uint8_t *bytes;
    TopologyStoreTicket ticket;
    ErrorCode err = topology_store_load(&bytes, &ticket);
    if (err == HAL_EMPTY)
    {
        hal_lock(topology.lock);
        topology.referenceReady = 1;
        hal_unlock(topology.lock);
        return ERR_OK;
    }
    if (err != ERR_OK)
    {
        topology.storageCorrupt = err == PRG_INTEGRITY;
        return err;
    }
    TopologyPlan *plan = topology.plans[0];
    err = topology_plan_decode(plan, bytes, ticket.length);
    if (err == ERR_OK && plan->version != ticket.version)
    {
        err = PRG_INTEGRITY;
    }
    if (err == ERR_OK)
    {
        err = topology_plan_canonicalize(plan);
    }
    if (err == PRG_INTEGRITY)
    {
        topology.storageCorrupt = 1;
    }
    if (err == ERR_OK)
    {
        err = installPlan(plan);
    }
    if (err == ERR_OK)
    {
        hal_lock(topology.lock);
        topology.publishedValid = 1;
        topology.referenceReady = 1;
        topology.published = plan;
        topology.publishedVersion = plan->version;
        hal_unlock(topology.lock);
        discovery_publish_topology(plan);
    }
    return err;
}

ErrorCode topology_discovery_expected(TopologyExpected *expected)
{
    if (!expected || !topology.lock)
    {
        return SYS_INVALID_VALUE;
    }
    /* Comm only: do not compare a held candidate's registry with the old plan. */
    if (topology.phase != APPLY_IDLE && topology.phase != APPLY_DONE)
    {
        return HAL_BUSY;
    }
    memset(expected, 0, sizeof *expected);
    hal_lock(topology.lock);
    const TopologyPlan *plan = topology.published;
    expected->valid = topology.publishedValid;
    expected->version = topology.publishedVersion;
    expected->generation = topology.revision;
    if (plan)
    {
        expected->count = plan->board_count;

        for (unsigned i = 0; i < plan->board_count; i++)
        {
            expected->boards[i] = plan->boards[i].uid;
        }
    }
    hal_unlock(topology.lock);
    return ERR_OK;
}

ErrorCode topology_discovery_applied_reference(TopologyAppliedReference *reference)
{
    if (!reference || !topology.lock)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(topology.lock);
    reference->version = topology.publishedVersion;
    reference->revision = topology.revision;
    reference->valid = topology.publishedValid;
    reference->transitioning = topology.phase != APPLY_IDLE && topology.phase != APPLY_DONE;
    reference->known =
        topology.referenceReady && !topology.storageCorrupt && !reference->transitioning;
    hal_unlock(topology.lock);
    return ERR_OK;
}
