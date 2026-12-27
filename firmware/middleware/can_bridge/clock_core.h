/** Pure CAN common-clock protocol core. No HAL clock, transport or Flow calls.
 * Binding publication/authority and actual TX completion is a separate layer.
 * The production binding is implemented by clock_network.c. */
#pragma once
#include <stdint.h>
#include "error_code.h"
/* Maximum phase uncertainty of the bounded bootstrap RPC snapshot. Standard
 * synchronization cannot silently replace a mapped clock by a much older epoch. */
#define CAN_CLOCK_SNAPSHOT_US UINT64_C(100000)
#define CAN_CLOCK_PERIOD_US UINT64_C(1000000)
#define CAN_CLOCK_WIRE_MAX UINT64_C(0x00ffffffffffffff)

typedef struct
{
    int64_t phase;
    uint64_t previousRx;
    uint64_t interval;
    uint64_t goodAt;
    uint64_t previousTx;
    uint64_t previousTxCommon;
    uint64_t pendingAt;
    uint32_t serial;
    uint32_t pending;
    uint8_t local;
    uint8_t master;
    uint8_t last_tid;
    uint8_t previousTxTid;
    uint8_t pendingTid;
    uint8_t masterValid : 1;
    uint8_t pairValid : 1;
    uint8_t mapped : 1;
    uint8_t goodValid : 1;
    uint8_t publisher : 1;
    uint8_t previousTxValid : 1;
} CanClock;

void can_clock_init(CanClock *clock, uint8_t localNode);
/** Explicit initial epoch only. The authority layer must first prove that no
 * running network epoch exists. Never call this as a master reboot fallback.
 * Refuses to replace an established mapping or an observed master. */
ErrorCode can_clock_establish_epoch(CanClock *clock, uint64_t local, uint64_t common);
/** Seed an uninitialized mapping from a validated existing network witness.
 * Does not replace a mapping or claim a precise synchronization observation. */
ErrorCode can_clock_inherit_epoch(CanClock *clock, uint64_t local, uint64_t common);
/** Enabling requires an existing epoch (received or explicitly established).
 * Disabling preserves that mapping and cancels any pending completion ticket. */
/** Reconcile a mapped clock with a validated witness strictly ahead of it.
 * Never moves common time backward; cancels old publication correlation. */
ErrorCode can_clock_advance_epoch(CanClock *clock, uint64_t local, uint64_t common);
ErrorCode can_clock_publisher(CanClock *clock, uint8_t enabled);
ErrorCode can_clock_common(const CanClock *clock, uint64_t local, uint64_t *common);
ErrorCode can_clock_local(const CanClock *clock, uint64_t common, uint64_t *local);
ErrorCode can_clock_receive(CanClock *clock, uint8_t source, uint8_t tid, const uint8_t bytes[7],
                            uint64_t rxAt, uint64_t now);
uint8_t can_clock_fresh(const CanClock *clock, uint64_t now);
ErrorCode can_clock_decode_ms(const CanClock *clock, uint16_t wire, uint64_t now, uint64_t *local);
/** One pending admission. busy/rejected does not consume wire TID or a prior
 * completion. Ticket is never reused. Caller polls completion in CAN context,
 * after HAL admission; an IRQ must only snapshot the matching actual outcome. */
ErrorCode can_clock_prepare_tx(CanClock *clock, uint64_t now, uint8_t tid, uint8_t bytes[7],
                               uint32_t *ticket);
ErrorCode can_clock_reject_tx(CanClock *clock, uint32_t ticket);
ErrorCode can_clock_complete_tx(CanClock *clock, uint32_t ticket, uint64_t at, uint64_t now,
                                ErrorCode status);
