# Authenticated TCP Flow client

`flow_cli.Client` now supports the existing commands over Wi-Fi TCP using the
same mutual pairing profile and signed Flow packets as the firmware. Radio is
still disabled at boot. Configure/start and pair through physical USB first;
protected credentials require the hardware root described in
`platform/radio_core/CREDENTIALS.md`. This client never provisions eFuses,
writes pairing secrets to disk, supplies a default key or downgrades to plain
Flow. The separate BLE adapter is documented in RADIO_BLE.md.

## CLI

Use the gateway UID read from USB and the 128-bit code returned by successful
`radio-pair`. Join the configured network before connecting. For example,
replace the IP and UID with those of the board:

```sh
python tools/flow_cli.py --tcp 192.168.4.1 --tcp-port 3333 \
  --gateway-uid 0x12345678 --proto-dir build/sim/flow-python rows
```

The code is requested with a hidden prompt. `--pairing-stdin` reads one line of
exactly 32 hex digits instead; there is no code/password argument. TCP itself
needs the standard-library socket module and generated protobuf; pyserial is
needed only for USB. `--port` and `--tcp` are mutually exclusive. Radio
management commands remain physical-USB-only. `--board` selects a downstream
CAN board while `--gateway-uid` always identifies the physical radio gateway.

`--connect-timeout` defaults to 8 seconds. Connection/pre-auth I/O may be retried
within this window, using a fresh OS-random nonce each time: closing a USB
serial port may leave its logical owner alive until the firmware's 3-second
link timeout. Invalid identity, proof, canonical encoding or acceptance fails
immediately. A disconnected authenticated session is never silently reopened
and an application command is never automatically repeated on a new session.

A fresh TCP connection needs its own Hello and creates a new Flow lifetime.
Standalone `topology-status` cannot inspect the preceding connection's
transaction, so TCP rejects that invocation before connecting. Use
`Client.topology_status` on the same live Client that owns the transaction.
Separate CLI invocations also release previously prepared manual rows.

## Persistent Python session

Authentication and Flow ownership are separate: `connect_tcp` authenticates;
`hello` acquires/verifies the gateway session. Keep one connection for manual
row preparation and capture:

```python
import getpass
import flow_pb2
from flow_cli import Client

code = bytes.fromhex(getpass.getpass('Radio pairing code: '))
with Client.connect_tcp('192.168.4.1',3333,flow_pb2,0x12345678,code) as client:
    client.hello()
    client.set_rows([(2,'input')])
    record = client.capture(4,False,1000,256,timeout=10)
```

Every application frame is MAC-verified before request matching, notification
filtering or callbacks. Plaintext, malformed, bad-MAC and replayed packets are
not delivered. Hello Info must match the independently expected gateway UID.
For a retriable remote transport error, the unsigned logical request/id is
retained and sealed with a fresh counter, including when a keepalive was sent
in between. A cached reply likewise has a fresh outbound counter. USB retains
its existing protobuf/CRC/COBS semantics. Closing/EOF drops session-key
references; Python immutable objects do not promise physical memory wiping.

## Repeatable software evidence

`test/radio_stream/tcp_peer.c` runs all five cooperative firmware contexts and
the actual shared POSIX/lwIP socket pump. Test pairing is issued through the
real USB Flow handler; only the HAL hardware boundary is simulated. The
SIM-only `sim_radio_operation` snapshot gives the fixture the platform-owned
token used by that pump. It is not a wire field or an authentication bypass.
The fixture listens only on loopback and prints its generated test code to
its controlling test process. It is not an alternate application dispatcher.

Nine real TCP cases cover rows, a 512-byte capture, fresh cached reply counters,
a 797-byte two-chunk program load, reconnect/new keys, the USB-owner wait,
incorrect code/UID rejection, CLI stdin-code operation, disconnect/key close,
factory reset including revocation failure, and local OTA final ACK/restart.
OTA uses a small model image to verify software hashing/readback, Runtime
isolation and simulated trial-slot selection; it does not prove execution of
an ESP image, physical flash integrity, power-loss recovery or boot validation.

The Python/C codec client suite has 86 cases including handshake failures,
canonical checks, replay/MAC rejection, no plaintext fallback, same-id/fresh
counter retry after Ping and early argument validation. Loopback cases pass
against SIM and UBSan builds. Native client/queue checks are separate from
these cooperative-time tests. Real 802.11/BLE performance, protected hardware
credentials, ADC2 interaction, maximal combined memory and physical delivery
remain final board gates. The full TCP-to-CAN application/OTA software path is now covered by six
three-board process cases; see test/radio_stream/RADIO_CAN.md. Other goal audits
and the physical acceptance gates remain required.
