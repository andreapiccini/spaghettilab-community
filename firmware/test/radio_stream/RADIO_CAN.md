# Authenticated TCP/BLE to CAN integration evidence

Six cooperative multi-process cases now exercise the production TCP Client,
mutual pairing/MAC, actual shared POSIX/lwIP socket pump and all five firmware
contexts on three independent boards. Discovery, identity routes, topology,
loaders, VM, RPC, OTA writer/proofs and boot metadata are the production source.
No alternate Flow dispatcher, pre-filled inventory or manually accepted proof
is used. Radio provisioning goes through the actual USB Hello/start/PAIR path;
only then is USB disconnected. Unexpected replies on unplugged USB fail tests.

## Boundary and clocks

The existing can_example/board.c fixture is built with SBB_FIRMWARE_TEST and
SBB_RADIO_TEST. Extra commands only open the actual kernel loopback listener or
cut a HAL peer; each STEP pumps the real radio socket around firmware rounds.
Every reboot closes sockets before the SIM resets memory. The underlying
process model still supplies physical I2C words, flash/NVS, CAN bytes and clocks.

radio_network.py creates a real loopback socket before wrapping the Client's
socket factory. DrivenSocket neither generates nor rewrites protocol bytes:
recv merely advances the existing CAN network when the actual socket is not
readable. All data travels through the kernel connection. The production
connect_tcp performs the mutual handshake with the independently pinned UID
and code returned by trusted USB; after authentication, its clock is the
fixture's world clock. This avoids a fake/second radio dispatcher while making
cooperative time progress during synchronous requests. It is not a real-time
socket, MCU or RF timing measurement. A new physical Client always authenticates
again with fresh keys; commands are not replayed across connections.

Boards have different power-on times and local clocks; reboots reset only the
rebooted board's local clock. CAN arbitration uses the existing conservative
400us frame model. Clock-domain/isolation/lifetime evidence is recorded
separately in middleware/can_bridge/CLOCK.md; these radio cases do not measure
RF interference/ADC2 interaction.

## Cases

| CTest name | Actual behavior checked |
| --- | --- |
| radio_can_application | Topology on gateway/remote, program upload/start on both, temperature-to-remote-LED, signed CAN notifications, authenticated remote Status; bad-MAC Stop has no effect, valid signed Stop isolates the row, explicit restart succeeds, source loss makes LED off |
| radio_can_firmware_normal |10KiB model image across two remote boards, SHA proof after healthy reboot, gateway explicitly listed in the middle but committed/rebooted last; final signed response before gateway retirement |
| radio_can_firmware_cut | CAN outage during transfer fails the plan and preserves later target/gateway |
| radio_can_firmware_corrupt | Corrupted staged image is rejected; later target/gateway remain untouched |
| radio_can_firmware_hang | Target boot hangs, guard/rollback selects old slot; gateway does not report successful plan or update next board |
| radio_can_firmware_disconnect | Radio HAL peer is actually cut while the current target reads; it finishes that target, then leaves next board/gateway untouched |

Every process enforces the2MiB raw allocation model. The image is intentionally
a software fixture, not an executable ESP image; healthy/failed simulated boots
prove lifecycle metadata and hashing, not physical flash integrity, power-loss
recovery or real bootloader validation. Application temperature changes are
register-boundary inputs, not TMP102 conversion/thermal observations.

The application case also deliberately changes physical sessions between
operations. Remote Hello must return the correct target UID under the gateway's
radio signature. Received notifications must pass the production Client MAC
before callbacks. Negative Stop has a positive control: the same body correctly
signed really stops that VM and frees its row, then the explicit Start restores
its application. The final source-loss assertion inspects the actual remote GPIO
and device state, not just a success response from the PC.

## Running and limits

```sh
ctest --test-dir build/sim -R '^radio_can_' --output-on-failure
ctest --test-dir build/ubsan -R '^radio_can_' --output-on-failure
```

The six cases pass on SIM and UBSan; refinements to the Stop positive control
also pass separately. The original USB CAN application and USB OTA normal/
disconnect scenarios are rerun because they share the process fixture. No
production C change was required for these cases. No flash/eFuse or physical
Bluetooth/Wi-Fi/CAN test is performed. BLE's local production Client and SDK
backend have separate tests. The original cases above use TCP; the BLE
extension below executes the same application and OTA contracts through the
production Bluetooth Client. Physical timing/allocator/RF gates remain open.

## BLE multiboard extension, 2026-12-15

Six additional ble_can_* cases execute the same application and five OTA
contracts, through production Client.connect_ble and BleTransport. USB alone
starts BLE and retrieves PAIR; the cable is then disconnected. Every session
performs actual mutual proof, derives fresh keys and signs/verifies actual
frames before CAN forwarding or PC callbacks. Actual remote Hello/Status,
topology, program loading/start, signed notifications, bad-MAC Stop rejection,
positive Stop/row isolation/restart and source-loss LED behavior are preserved.
OTA includes both remote targets, healthy SHA proof, gateway-last commit and
final signed reply, plus cut/corrupt/hang/disconnect plan containment.

ble_radio_network.py supplies only the OS Bleak GATT boundary. It reports the
production service/characteristics, writes with response in MTU247/244-byte
pieces, and delivers actual HAL TX bytes as notifications. BLE_ATTACH/WRITE/
POLL/DETACH commands in the shared test process call sim_radio_peer/inject/take;
there is no alternate Frame handler, secret injection or fabricated reply.
Actual HAL errors map atomic HAL_BUSY to ATT0x11; other errors retire the stream.
The disconnect scenario cuts the actual simulated BLE peer, not the TCP socket.
The existing SDK-boundary and small-MTU/backpressure tests remain separate.

A reentrant lock serializes the model's process pipes between the production
BleTransport event-loop thread and the synchronous network coordinator. Polls
advance1ms through all ten existing100us CAN/context steps; no frames or rounds
are skipped. All three firmware processes retain their2MiB raw allocation limit,
unequal boots, real discovery/routes and independent reboot state. This is
software integration, not native firmware concurrency, OS Bluetooth/SMP/secure
connection negotiation, physical GATT/RF/notification timing or ESP boot proof.

```sh
ctest --test-dir build/sim -R '^ble_can_' --output-on-failure
ctest --test-dir build/ubsan -R '^ble_can_' --output-on-failure
```

Only test fixtures/registration and documents changed; production firmware
code, target binaries and allocation are unchanged. Physical heap/CPU/ADC2,
cache/IRQ/ACK/stack/fragmentation, full native/ASan acceptance and other final
hardware gates remain open. No flash, eFuse write, commit or push.

Final verification: full cooperative SIM126/126 (394.82s), terminal0, including
all original USB/TCP cases and new BLE application/OTA cases. Logs
/tmp/ble-can-final-full-{build,tests}.log; preserved LastTest in
work/firmware-ble-can-final-full-lasttest.log. New BLE six-case UBSan6/6
(126.51s), /tmp/ble-can-ubsan-tests.log and
work/firmware-ble-can-ubsan-lasttest.log. Initial scoped SIM application1/1
35.40s plus OTA5/5111.54s also passed. All changes are test/documentation only;
production source comparison against the prior immutable baseline is exact.
Prior ESP builds/memory audit still correspond to unchanged production; no new
physical or SDK runtime evidence is claimed. Whole-ticket count102/106 remains.
