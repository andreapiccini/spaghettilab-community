# I2C address capacity and bounded device-handle cache

DEV-01 specifies32 registry entries and the HAL accepts7-bit I2C addresses. The
old ESP backend permanently cached sixteen addresses per bus and returned
HAL_BUSY on a seventeenth distinct address. Even probes of absent chips could
fill this cache. The original source reproduced this failure; the address-space
capacity must not be confused with the number of cached SDK handles.

The cache still has sixteen entries per I2C bus. A hit reuses its handle. A miss
uses an empty slot or a round-robin victim. Each bus has one platform worker;
its SDK I2C calls are synchronous, and it delivers the previous completion before
processing the next request. No client receives the private SDK device handle.
Only then may the worker ask the SDK to remove an old handle. Failed removal
returns HAL_IO without clearing/overwriting the old entry or allocating another
handle. Successful removal clears the slot before a new handle is allocated.
If that allocation fails, the empty slot remains reusable for a later request.
A new handle/address is published in the cache only after successful creation.

Thus more addresses, including32 devices on the user bus, can be serviced over
time while at most sixteen handles per bus are live. This does not raise the
registry limit, SDK handle bound, queue size or task count. The internal Safety
bus has an independent cache; user-bus churn does not evict its fixed devices.
The hot admission path still only queues descriptors. Neither firmware I/O
rates nor the50ms driver transaction timeout were relaxed. Eviction/recreation
costs and actual worst-case hardware timings still need physical measurement.

The actual-source SDK model tests two passes over32 distinct addresses with
exact selected-handle routing, reopening evicted entries, preservation after
failed removal, reusable slots after failed allocation, and32 missing-device
probes plus7-bit boundary addresses. They assert the sixteen-live-handle peak
and no internal-bus cache churn. The existing worker/startup, SPI and UART cases
remain registered; an additional clean-process run tests the cache cold.
The model does not certify real chip presence or the electrical suitability of
reserved I2C addresses. The SDK's real remove-device failure paths were inspected
in the pinned local IDF5.5.4 source before choosing to retain a refused victim.

The SIM backend also had an eight-device-per-bus model limit. It now has128
bounded external-device model slots per bus, so tests can populate the full
7-bit I2C domain. I2C address128+ and empty transactions are rejected consistently
with the target. A cooperative test routes unique register data from all128
model addresses. Actual native SIM/engine integration reads32 distinct user-bus
models through the real bench command and retains its delayed-RX ownership test.
These are external hardware models in host memory, not128 physical devices,
firmware registry entries or extra MCU handles; they are outside the target
PSRAM allocation model. SPI/UART register-model behavior is otherwise unchanged.

Actual32-bit ELF metadata keeps I2cDevice8B, the two cache tables256B,
BusRequest28B and worker contexts unchanged. Two round-robin cursor bytes are
added internally. This is object-size evidence, not net linker-padding growth,
runtime SDK heap/stack/fragmentation or measured free-memory margin. No flash,
eFuse writes, physical bus experiment or UART pin-map confirmation was performed.
