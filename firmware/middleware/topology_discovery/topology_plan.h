/** TOP-02 private immutable topology, independent of bounded Flow pages.
 * Board references are indices and subscribers a bit set: all 32 boards and
 * 192 shared signals fit without growing the Frame union or allocating a
 * 32-element UID array for every signal. Build only an unpublished candidate. */
#pragma once
#include "flow.pb.h"
#include "device_registry.h"
#define TOPOLOGY_PLAN_BOARDS 32u
#define TOPOLOGY_PLAN_DEVICES 32u
#define TOPOLOGY_PLAN_SHARED 192u
#define TOPOLOGY_PLAN_MAX_ENCODED (12u + 33u * 32u + 16u * 32u + 9u * 192u)

typedef struct
{
    uint64_t uid;
    char name[25];
} TopologyBoard;

typedef struct
{
    uint16_t id;
    uint16_t class_id;
    uint16_t chapter;
    uint16_t address;
    uint16_t first_topic;
    uint8_t board;
    uint8_t bus;
    uint8_t rows[3];
    uint8_t topic_count;
} TopologyDevice;

typedef struct
{
    uint32_t subscribers;
    uint16_t network;
    uint16_t channel;
    uint8_t owner;
} TopologyShared;

typedef struct
{
    uint32_t version;
    uint16_t shared_count;
    uint8_t board_count;
    uint8_t device_count;
    TopologyBoard boards[TOPOLOGY_PLAN_BOARDS];
    TopologyDevice devices[TOPOLOGY_PLAN_DEVICES];
    TopologyShared shared[TOPOLOGY_PLAN_SHARED];
} TopologyPlan;

void topology_plan_begin(TopologyPlan *plan, uint32_t version);
ErrorCode topology_plan_board(TopologyPlan *plan, const sbb_BoardEntry *board);
ErrorCode topology_plan_device(TopologyPlan *plan, const sbb_DeviceEntryMsg *device);
/** Range form for chunked topologies with more than eight device topics. The
 * original device.topics must be empty; numbers remain contiguous. */
ErrorCode topology_plan_device_range(TopologyPlan *plan, const sbb_DeviceEntryMsg *device,
                                     uint32_t first_topic, uint32_t count);
ErrorCode topology_plan_shared(TopologyPlan *plan, const sbb_SharedTopic *shared);
ErrorCode topology_plan_subscribers(TopologyPlan *plan, uint32_t network, const uint64_t *uids,
                                    uint8_t count);
ErrorCode topology_plan_validate(const TopologyPlan *plan);
ErrorCode topology_plan_from_flow(TopologyPlan *plan, const sbb_Topology *topology);
/** Explicit LE schema, no padding/compiler ABI in persistent data. */
ErrorCode topology_plan_encode(const TopologyPlan *plan, uint8_t *bytes, uint32_t capacity,
                               uint32_t *length);
ErrorCode topology_plan_decode(TopologyPlan *plan, const uint8_t *bytes, uint32_t length);
ErrorCode topology_plan_description(const TopologyPlan *plan, uint8_t index,
                                    DeviceDescription *device);

/** Normalize unordered identity/device/signal lists before persistence and
 * version equality. Subscriber bits and every board reference follow UIDs. */
ErrorCode topology_plan_canonicalize(TopologyPlan *plan);
uint8_t topology_plan_equal(const TopologyPlan *a, const TopologyPlan *b);
