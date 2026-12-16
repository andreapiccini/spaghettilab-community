# Common radio byte-stream core (RAD-02/03)

The core is platform-only, SDK-free and independent of Flow handlers. It uses
one lazily allocated HAL PSRAM state, short HAL locks, 16 RX events (14 data,
two reserved control slots) and 1024 TX bytes per transport. Radio off reserves
no state. The 2 MiB simulator byte budget remains unchanged.

Each asynchronous start has an operation token. Every accepted peer has a new
connection generation. Old ready/error/data/disconnect callbacks cannot change
a later operation or peer. Disconnection discards that transport's queued bytes;
new CONNECTED supersedes prior events. Other transport bytes survive. Disable
invalidates both transports without resetting the token serial. Serial wrap
fails closed. Lifecycle/configuration calls are owned by Comm.

The RX admission is atomic across 64-byte fragments; a full queue accepts no
prefix. Backends must respect HAL_BUSY: keep TCP bytes until admitted, or refuse
BLE writes/disconnect if no protocol-level backpressure is possible. Control
transitions retain reserved space even with the data quota full.

TX accepts only available capacity and reports the exact count. Backends peek,
write a bounded suffix, then consume only accepted bytes for that same peer.
They must never reuse a local buffer or socket for a later connection. Bytes
already admitted to an old physical link may be in flight when it closes;
they must not reach a new link. No callback dispatches Flow or touches flash.

The SIM backend provides explicit peer/input/output controls. radio_socket.c
is the actual nonblocking POSIX/lwIP pump; the ESP32-S3 Wi-Fi SDK lifecycle is
implemented separately in platform/esp32s3/hal_radio_esp32s3.c. The core itself
has no SDK or Flow dispatcher. Production BLE GATT and Flow authentication are implemented in their existing
backends and Comm integration; see ../../tools/RADIO_BLE.md and
../../middleware/flow_channel/RADIO_FLOW.md. Radio remains OFF at boot and is
managed by the trusted USB owner. Pairing and authenticated counters guard
wireless dispatch. Core tests alone do not prove physical RF/GATT interoperability
or close RAD-02/RAD-03; see ../../docs/backlog/STATUS.md.
