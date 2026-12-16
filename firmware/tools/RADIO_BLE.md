# BLE Flow peripheral (implementation checkpoint)

The ESP32-S3 backend uses ESP-IDF 5.5.4 NimBLE, one peripheral connection,
LE Secure Connections only, authenticated encryption and 128-bit link keys.
Legacy pairing, static/default PIN, debug keys and bond persistence are disabled.
Radio remains off at boot. Enable/connect/pair/revoke is restricted to the
existing trusted USB owner. No flash or hardware test has been performed.

## GATT profile

| Item | UUID | Operation |
| --- | --- | --- |
| Service | 8f6e0001-52d3-4f4a-9e43-535042424c45 | Flow byte stream |
| RX | 8f6e0002-52d3-4f4a-9e43-535042424c45 | Write with response, authenticated encryption |
| TX | 8f6e0003-52d3-4f4a-9e43-535042424c45 | Notify, authenticated encryption |

Advertisement name is SBB- followed by the 16-digit hexadecimal hardware UID.
The name/address are discovery hints, not identity proof. A central must verify
the pinned UID with the existing mutual Flow handshake (transport BLE=1), then
send a MAC-protected Hello to claim a free controller. USB retains priority.
No Flow bytes are admitted until the actual SDK reports authenticated encryption,
a 16-byte key and a TX subscription. The peripheral initiates link security;
unauthenticated or incomplete security expires after 15 seconds.

Writes and notifications are bounded by min(ATT_MTU-3,244). A full RX write is
accepted atomically or refused with ATT insufficient resources. A central must
retry refused writes without losing/duplicating accepted bytes. Notification
admission consumes the SDK mbuf even on an error; the HAL ring is advanced only
on success. Host notification admission is not proof of central delivery.
Existing Flow CRC/COBS framing, MAC counters, retry and dedup remain necessary.

## Pairing credential

After USB PAIR, the CLI result includes the existing private 128-bit pairing
code and a six-digit ble_passkey for the operating system pairing dialog.
The passkey is LE32(first four bytes of HMAC-SHA256(PSK,
ASCII SBB-RADIO-BLE-PASSKEY-v1 || UID_LE64)) modulo 1000000, zero-padded.
Python radio_pairing.ble_passkey(code,uid) derives the same value independently.
It is separate from the full-strength Flow PSK and never replaces Flow proofs.
The passkey is valid only for the current credential. Re-pair/revoke invalidates
old callbacks before asynchronous disconnect; no PIN is persisted separately.
An unpaired enabled BLE controller can supply entropy for USB PAIR but does not
advertise a usable service. Unknown PSK permits that state; storage failures do
not silently become an unpaired link. No NVS erase or eFuse burn is performed.

## Execution and memory

A private lifecycle worker and host task both run at priority 3, core 0, with
4096-byte stacks; callbacks never run the Flow dispatcher. A 10ms host callout
handles bounded transfers and generation checks. SDK reset/stop failures leave
the operation in ERROR, retry teardown and require an explicit new operation;
they do not restart an errored epoch. Deinitialization follows host exit.
BLE entropy uses the controller lifetime fence and wipes an interrupted read;
no SAR/ADC entropy setup is used. Physical ADC2 coexistence remains unverified.

Three duplicate 4752-byte Frame buffers now use the existing shared reply lock.
Program status snapshots its manager state before that lock to preserve lock
order. The bridge retains only its already enforced eight-value batch, while
the protobuf schema and all subscription capacities remain unchanged.
Successful static linking is not a runtime heap/stack or 2MiB PSRAM proof.

## Desktop Client and CLI

Use Python3.11+ with the generated protobuf and optional Bleak3.x dependency:

```sh
python -m pip install -r tools/requirements-ble.txt
python tools/flow_cli.py --ble PERIPHERAL_ADDRESS --gateway-uid 0x12345678 \
  --proto-dir build/sim/flow-python status
```

First start BLE and pair through trusted USB; keep the returned128-bit code and
hardware UID private. Close the USB session and allow its3-second owner timeout
before connecting from BLE. Use the OS device list or a Bleak scan to obtain the
peripheral address (a local UUID on macOS). Its SBB-UID name is only a discovery
hint. The client scans that exact address with the service filter, connects with
pair=True, validates RX/TX under the service, subscribes TX and performs a
protected one-byte empty COBS delimiter write. That harmless write lets macOS
trigger/wait for OS authentication before the five-second Flow proof deadline.
Bleak cannot programmatically supply a PIN on macOS; enter the CLI's printed
six-digit PIN in the OS dialog. Do not select Just Works or a weaker fallback.
The server independently refuses unauthenticated encryption/short link keys.
Bleak reference: https://bleak.readthedocs.io/en/latest/api/client.html and
https://bleak.readthedocs.io/en/latest/backends/macos.html (3.x API).

The full code uses a hidden prompt, or one line of32hex digits with
--pairing-stdin. There is no code/PIN argument or automatic secret file.
Default connect deadline is30seconds; --connect-timeout changes the total
setup+handshake budget. Firmware link authentication still has a15-second
security deadline; prepare the PIN before connecting. A missing dependency,
service/profile error, PIN/identity/proof failure or disconnect closes the
session. No application command is replayed across a new physical connection.
BLE intentionally does not auto-reconnect; create a fresh Client/CLI session.
USB retains priority, and all radio management remains physical-USB-only.

For an ongoing session, `Client.connect_ble(address,proto,uid,code)` returns the
same Client API as connect_tcp. Call hello() to claim the free controller, then
status(), load(), set_rows(), capture(), firmware(), subscriptions or other
existing commands. Keep one Client for session-scoped operations. Each new
physical session performs fresh mutual BLE-domain proofs and derives new keys.
The constructor rejects a bare BLE transport without authenticated identity.

A dedicated loop/thread owns discovery, pairing, notifications and GATT writes.
Notifications enter a bounded8192-byte stream; overflow/malformed length retires
the entire session instead of dropping a suffix. Every packet is fragmented at
min(ATT_MTU-3,244), always response=True. BlueZ's reported23-byte MTU safely uses
20-byte fragments. Only the server's atomic ATT0x11 resource refusal retries the
same fragment within the original write deadline; accepted prefixes are never
resent. Other errors/timeouts retire the physical session and wake readers.
No Flow parsing, callbacks or credential operations execute in GATT callbacks.
Closing retires the stream and stops the private loop. Python keys are released
by Client.close/EOF; immutable objects cannot promise physical memory wiping.

## Verification limits and remaining work

Tests compile the actual production BLE source against restricted SDK-boundary
models, covering security admission, MTU fragmentation, backpressure, stale
callbacks, revocation, entropy races, teardown/reset errors and an independent
C passkey golden. Full ESP SDK builds independently check the API/configuration.
These models do not simulate radio delivery or prove task timing. The three-board TCP/BLE-to-CAN application/OTA software cases are documented in
test/radio_stream/RADIO_CAN.md; they do not prove physical BLE delivery. Combined memory
and CPU audit, and physical SMP/GATT/reconnect/coexistence tests remain open.
The CLI now exposes USB/TCP/BLE. Nine transport-boundary cases cover MTU20/244,
atomic retry after an accepted prefix, fatal ATT errors/deadlines, overflow,
disconnect, setup cleanup and optional dependency handling. Six full-firmware
BLE byte-stream cases run the production Client/BleTransport against all five
firmware contexts through a modeled OS GATT boundary: realUSB-vs-BLE Status,
mutual BLE proofs, rows/capture512/cache, loader797/reconnect, wrongUID/code,
USB-control denial and argument validation. SMP security is separately exercised
by the actual ESP source against SDK models. These do not prove physical GATT.
Client/CLI codec tests cover transport confusion, bad proofs/canonical encoding,
EOF key retirement, required identity, USB-only controls and secret input.
No Bluetooth hardware is accessed by these tests.
