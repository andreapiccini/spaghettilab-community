# Actual CAN completion HAL checkpoint

`hal_can_send` remains a copied, untracked admission API. The new
`hal_can_send_until(id,data,len,deadline,token)` carries the caller's original
local monotonic deadline. token0 is untracked; nonzero tokens must be unique
until `hal_can_tx_result` consumes their result. Admission is never transmission.
Result polling returns HAL_BUSY while pending, HAL_UNKNOWN_ID when absent, and
ERR_OK with the actual operation status/time when consuming a completed result.
Only matching successful completion has a nonzero timestamp; failure time is0.
A real successful TX at local time0 is permitted by the API, not synthesized.

## Production ESP backend

`platform/esp32s3/hal_can_esp32s3.c` uses pinned ESP-IDF5.5.4 esp_driver_twai.
The worker creates the driver/interrupt and submits frames on core0, priority3,
4096-byte stack. Public callers on other contexts only copy into a bounded pool
and notify it.17 descriptors preserve the old16 waiting slots plus one hardware
in-flight frame. Up to16 tracked results retain ownership until consumed.
Each descriptor includes its owned8-byte payload. Caller stack memory is never
retained. A target DWARF check reports72bytes per slot,1224bytes total in one
fixed internal8-bit-capable heap allocation; no IRQ data moves to PSRAM.

Only one descriptor is ever handed to the SDK. It is not reused until its
matching completion callback, or until standard bus-off recovery has completed
and the core0 worker resumes after the ISR. The SDK's mounting queue remains
empty: its recovery logic cannot replay a queued stale frame. Recovery is the
SDK's128x11 recessive-bit process, not deleting/recreating the node to bypass it.
A completion during recovery cannot be reported as a successful transmission.

RX stamps esp_timer_get_time in the receive callback and immediately posts a
copied CanFrame to the existing receiver queue with xQueueSendFromISR. TX samples
the same local clock at the actual completion callback, matching the retained
frame pointer. These are **software interrupt observations**, not bit-accurate
hardware timestamps. FIFO/interrupt latency may degrade accuracy. No Flow or
application handler runs in the interrupt. The worker's same-core submission is
a lifetime fence: SDK code following a callback completes before a new hardware
transaction can reuse its descriptor.

Callbacks follow CONFIG_TWAI_ISR_CACHE_SAFE. Current configurations disable it;
cache-off CAN operation is not claimed. Startup uses a yielding readiness check
instead of a permanent semaphore. Allocation/setup failure is latched. If SDK
teardown fails, potentially IRQ-visible storage and its worker notification
target are retained rather than freed beneath an interrupt.

## Deadlines and remaining safety work

The Canard TX poll passes its original deadline to this HAL. Expired waiting
frames are discarded before SDK submission; the worker rechecks immediately
before admission. Waiting frames are not retained inside the SDK across bus-off.

When the core0 worker observes that its hardware-owned frame has expired, it
marks the descriptor cancelled and requests TWAI abort once. This uses the
pinned S3 HAL/LL operation on the sole controller, inside the same critical
section that protects descriptor state and excludes the core0 SDK interrupt.
It does not stop/reset the node, interrupt standard bus-off recovery or shorten
any queue. In bus-off it waits for standard recovery rather than issuing abort.
The descriptor remains ACTIVE until the matching SDK TX callback or completed
recovery. Repeated worker polls cannot reissue abort or retire a live pointer.
Cancellation survives recovery and is cleared only for a new copied admission.

The controller can abort a pending request, but cannot recall a frame already
on the wire. The [S3 TRM31.5.3.2](https://documentation.espressif.com/esp32-s3_technical_reference_manual_en.pdf#page=1201)
and [its continuation](https://documentation.espressif.com/esp32-s3_technical_reference_manual_en.pdf#page=1202)
identify abort as a TX interrupt source. The SDK's `hal/twai_ll.h` documents that
abort also sets TCS; `twai_hal_v1.c` maps TCS to TX_SUCCESS. Consequently an
aborted request must **never** trust `is_tx_success`: its retained cancellation
flag forces IO_TIMEOUT/time0, even if the SDK reports success. No aborted
completion can become a successful clock timestamp.

These are software lifecycle guarantees, not a physical hard deadline. The
worker observes expiration when scheduled (one-tick idle poll, with current
CONFIG_FREERTOS_HZ=1000); flash/cache-off time, higher-priority execution and
interrupt latency are not bounded by the unit fixture. The narrow deadline
check-to-admission window and a frame already on the wire remain relevant.
IO_TIMEOUT does not prove that the frame was absent from the bus. D36 end-to-end
age/receiver execution and actual abort timing under arbitration/ACK failure
must still be checked in the complete audit and final physical session.
No SDK pointer retirement or reset-based bus-off shortcut replaces that work.

## SIM and verification boundaries

The SIM keeps its existing64-frame capture ring and16 bounded tracked results.
Legacy sim_can_take is the model's completed-TX boundary; a tracked timestamp
comes from that take, not enqueue. This models neither arbitration nor an ACK
from a real peer. sim_can_set_state(BUS_OFF) fails/discards queued model frames;
recovery cannot replay them. Original deadlines discard expired model frames.

Fourteen tests compile and execute the **actual production ESP source** against a
small deterministic SDK boundary: copied buffers, completion-only timestamps,
16+1 legacy capacity, bounded result ownership, expiration, failure/wrong-frame
callbacks, bus-off/recovery fencing, interrupt RX filtering/stamps, invalid
inputs and latched internal/SDK allocation failures. The four added abort cases
hold a deferred completion, inject SDK success after abort, preserve cancellation
through recovery, avoid register writes in bus-off and cover untracked requests.
Five separate tests exercise the SIM HAL API. These19 cases pass on SIM and
UndefinedBehaviorSanitizer.
Scoped CAN regression groups and four actual three-board process cases pass:
CAN example, firmware update, authenticated TCP-to-CAN application and firmware
update. None of these tests executes a real interrupt, SDK concurrency, bus
arbitration, flash/cache-off recovery or physical transceiver.

At the preceding completion-driver checkpoint the complete cooperative SIM
suite passed104/104 (127.21s). The subsequent ESP-only abort change passes the
clock/core/driver group3/3 on SIM and UBSan:14 driver cases,5 SIM HAL cases and
14 clock-core cases. It does not certify native/ASan, maximal workloads or RF.
Board/bench/demo build with the real local SDK; image sizes at the abort
checkpoint are0x15a8e0/0x64d80/0x1594f0. The ELF audit
hashes the inputs and accounts for the fixed pool. Dynamic SDK/radio/internal
heap, stack margins, fragmentation, ISR timing and throughput remain final
hardware gates. Other mandatory audits and maximum workload diversity remain
open. Whole-ticket count remains102/106. No flash/eFuse, commit or push.

Clock publication/subscription7168, physical Flow authority and common Value/Event
times are wired. Subject2000 now supplies bounded full-time source compatibility
leases, with3.2s boot/phase/address fences and stale RX/Bus lifetime rejection.
Process clock and native CAN cases pass; this is not a physical timing/ACK or
complete asymmetric-data matrix certificate. See CLOCK.md for protocol, current
verification and remaining gates.
