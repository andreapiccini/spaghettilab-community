/**
 * @file sbb_types.h
 * @brief Enums shared by several modules (manual 7.5 "Enum comuni").
 *
 * Backlog: BUS-01. Values are fixed: they travel to Flow and over CAN.
 * Enums of the state machines (manual 11 "macchine_a_stati") are added here
 * by the tickets that use them.
 */
#pragma once

#include <stdint.h>

typedef enum
{
    TOPIC_KIND_VALUE = 0,
    TOPIC_KIND_EVENT = 1
} TopicKind;

/** BYTES carries at most 8 bytes (D29). */
typedef enum
{
    TOPIC_FORMAT_INT = 0,
    TOPIC_FORMAT_REAL = 1,
    TOPIC_FORMAT_BYTES = 2
} TopicFormat;

typedef enum
{
    TOPIC_ROLE_LOCAL = 0,
    TOPIC_ROLE_PUBLISHED = 1, /**< goes out on CAN */
    TOPIC_ROLE_RECEIVED = 2   /**< comes from CAN */
} TopicRole;

typedef enum
{
    QUALITY_GOOD = 0,
    QUALITY_STALE = 1,
    QUALITY_UNREACHABLE = 2
} Quality;

typedef enum
{
    SUBSCRIBER_PROTOTHREAD = 0,
    SUBSCRIBER_DRIVER = 1,
    SUBSCRIBER_SYSTEM_ACTION = 2,
    SUBSCRIBER_FLOW = 3,
    SUBSCRIBER_CAN = 4
} SubscriberKind;

/** Gates per mode: POWER = VCC, GROUND = GND, all others Hi-Z. */
typedef enum
{
    ROW_MODE_FREE = 0, /**< Hi-Z */
    ROW_MODE_POWER = 1,
    ROW_MODE_GROUND = 2,
    ROW_MODE_INPUT = 3,
    ROW_MODE_OUTPUT = 4,
    ROW_MODE_NET = 5 /**< in a net through the matrix */
} RowMode;

typedef enum
{
    WAIT_NONE = 0,
    WAIT_TIME = 1,
    WAIT_TOPIC = 2,
    WAIT_OPERATION = 3,
    WAIT_COMMAND = 4
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    ,
    WAIT_PUBLICATION = 5 /* Runtime continuation, no HAL operation or timer. */
#endif
} WaitReason;

/** Who owns a topic or subscribes: a log source (0-31, system_tables.h),
 *  Flow, the CAN bridge or a protothread. */
typedef uint8_t OwnerId;
#define OWNER_FLOW ((OwnerId)0x20)
#define OWNER_CAN ((OwnerId)0x21)
#define OWNER_PROTOTHREAD(n) ((OwnerId)(0x80u + (n)))

/** Protothread state (manual 11 "macchine_a_stati", Protothread).
 *  Backlog: VM-01. */
typedef enum
{
    PT_READY = 0,
    PT_RUNNING = 1,
    PT_WAITING = 2,
    PT_PAUSED = 3,
    PT_ERROR = 4,
    PT_DONE = 5
} ProtothreadState;

/** Program lifecycle, PRG-01..05. READY is verified, awaiting Start. */
typedef enum
{
    PACKAGE_EMPTY,
    PACKAGE_RECEIVING,
    PACKAGE_VERIFYING,
    PACKAGE_TRIAL,
    PACKAGE_ACTIVE,
    PACKAGE_STOPPED,
    PACKAGE_REJECTED,
    PACKAGE_READY
} PackageState;

/** LED-02/SYS-01: shared board modes, ordered as the architecture state machine. */
typedef enum
{
    BOARD_MODE_BOOT = 0,
    BOARD_MODE_IDLE,
    BOARD_MODE_NORMAL,
    BOARD_MODE_STANDBY,
    BOARD_MODE_SAFE,
    BOARD_MODE_RECOVERY,
    BOARD_MODE_UPDATING
} BoardMode;

/** DEV-01/03: canonical state-machine order; class ids remain opaque. */
typedef enum
{
    DEVICE_STARTING = 0,
    DEVICE_READY,
    DEVICE_RETRYING,
    DEVICE_ERROR,
    DEVICE_UNREACHABLE,
    DEVICE_ABSENT
} DeviceState;

/** TOP-01: remote-board state order fixed by the architecture state machine. */
typedef enum
{
    REMOTE_BOARD_UNKNOWN = 0,
    REMOTE_BOARD_PRESENT,
    REMOTE_BOARD_SILENT,
    REMOTE_BOARD_LOST
} RemoteBoardState;
