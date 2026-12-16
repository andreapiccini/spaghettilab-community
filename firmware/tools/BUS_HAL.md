# HAL-05 target worker initialization and terminal results

Each bus still has one four-request queue and one4096-byte platform task,
priority4 on core0. A caller first reads the published queue atomically. If
absent, it must win a per-bus atomic reservation before allocating anything.
Other callers return HAL_BUSY while startup is unresolved; there is no waiting
lock around SDK allocation or task creation.

The new task receives a persistent private {bus,queue} context, not a stack
address or an unpublished global queue. It may safely start/preempt its creator
immediately. The request queue is published only after task creation succeeds.
On queue allocation failure the reservation is released. On task creation failure
the private queue is deleted before releasing the reservation; a later explicit
call can retry instead of admitting work into a queue with no worker.

A successful reservation stays held for the life of that worker. This matters
when another caller loaded NULL before publication but attempts its reservation
after publication: it still cannot create a second worker. The atomic queue fast
path serves established buses normally. There is no new runtime restart/deinit
API, capacity reduction, polling deadline or task-priority change.

UART now initializes its received count to0 before setup/write can fail. A
successfully installed private driver is deleted if parameter/pin configuration
fails; failed installation does not delete a driver it did not acquire. Short
or negative writes return HAL_IO without retrying unknown prefixes. Negative or
oversized read counts return HAL_IO; a short valid read returns HAL_TIMEOUT with
its actual byte count, and a complete read reports its actual count. Pins and
baud rate are unchanged. The provisional UART/SPI/console GPIO43/44 assignment
still requires the actual board mapping; these software tests do not approve it.

Seven cases compile the actual ESP bus source against modeled SDK effects:
failed task creation and retry (the original source reproduced acceptance with
no worker), reentrant first admission plus immediate child preemption, all four
queue slots and completion backpressure/order, I2C NACK/timeout counts, independent
SPI worker/padded TX/DMA failure/transfer failure cleanup, UART install/config/pin
failure cleanup and short/negative/oversized I/O results, invalid parameters.
The model retains actual queued request descriptors and executes the actual
worker/driver-dispatch path. It is not a real multicore/FreeRTOS scheduler,
physical bus, SPI/UART wiring or throughput certification.

Actual32-bit target ELF metadata: BusRequest remains28B; the published queue
array stays16B; four8B private contexts add32B and reservation bytes add4B, for
36B additional internal static state. Queue/task counts, payload sizes and DMA
staging limits are unchanged. This is not a measurement of runtime SDK heap,
fragmentation, stack peaks or available hardware margin. Those and the <50us
admission criterion remain final physical acceptance gates.


The16handle cache is now transparent to logical address count: idle-handle
replacement supports32 devices and further addresses over time without raising
that handle bound. See I2C_CACHE.md for the reproduced cap, exact source/model
scope, failure ownership and target sizes. The SDK model now has10 cases plus
an independent cold-cache run; previous seven-case results are historical.


## SPI/UART simulator semantics

The shared register abstraction represents an explicitly configured peer, not
SPI full-duplex framing or a UART wire protocol. UART ignores the address in
setup, transfer and removal; only one UART peer may be configured at a time.
A second setup returns HAL_BUSY. Setup/removal are quiescent test controls.
Absent UART input completes after the modeled 50ms receive timeout with zero
received bytes and unchanged RX storage; TX-only still succeeds. The existing
latency override remains available for fault scenarios.

Only SPI chip select0 exists. Other selects are admitted and complete with
HAL_INVALID_PARAM asynchronously, matching the target worker boundary. Without
a configured peer, select0 completes successfully and reads modeled idle-high
0xff bytes. This chosen input level does not detect or certify physical chip
presence or MISO pull resistors. Neither SPI nor UART invents an I2C NACK.
I2C missing-address behavior remains HAL_NO_ACK.

Two cooperative regressions reproduce the old setup/address errors and check
terminal status, exact lengths, timeout boundary and untouched guard bytes.
The native bench fixture also uses the actual completion engine (no injected
notices or fast-forward), static borrowed buffers and correlated operation IDs
for UART ignored-address, absent RX/TX and SPI invalid/idle cases. No ESP target
source, hardware mapping, target memory capacity or firmware image changes in
this simulator-only correction. GPIO43/44 mapping remains unresolved.
