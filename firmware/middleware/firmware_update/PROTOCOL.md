# Firmware over USB and Cyphal/CAN (FW-03/04)

Flow uploads the image to the USB gateway's inactive firmware partition. The
optional additive `FirmwareBegin.boards` field is the complete explicit list
of destination uint64 UIDs: 1..32 distinct nonzero UIDs, at most 31 remote.
An empty list uses the outer Frame target (zero/local UID means the gateway).
A foreign outer target cannot be combined with a list. No implicit broadcast.
The gateway moves its own UID to the end and preserves the other order.

Firmware Begin/Chunk/End on physical USB are dispatched locally even with a
foreign target. Other foreign Flow messages keep their existing CAN tunnel.
The gateway validates a fresh management route for every remote UID before
its erase. CAN-tunneled Flow firmware commands remain local-only; no second hop.
All current boards use the generated `backbone` hardware identity. A firmware
for another hardware is refused before erase on either board.

The gateway obtains the completed Runtime stop/Hi-Z barrier, streams the USB
image to the inactive slot, checks SHA-256 and rereads all stored bytes. Only
then may it start remote updates. It never selects its own slot merely because
it staged an image. An existing trial cannot overwrite its rollback slot.

## Standard wire profile

Service 435 is `uavcan.node.ExecuteCommand.1.3`, command 65533. Its parameter
is an ordinary ASCII `uavcan.file.Path.2.0` filename (no binary extension):

```
sbb-fw1/HARDWARE/VERSIONHEX-or--/SIZE6HEX/SHA64HEX.bin
```

Hex is lowercase; hardware is 1..23 `[a-z0-9_-]` bytes, version is 0..15 bytes
encoded as hex (`-` for empty), size is 1..1536 KiB in six hex digits, and SHA
is all 32 bytes. Maximum filename length is 138 bytes. Only canonical names
are accepted. Both sides use this exact filename for file.Read, with no
filesystem access or arbitrary partition exposure.

Service 408 is standard `uavcan.file.Read.1.1`: 40-bit offset, at most 256 data
bytes. The receiver pulls one request at a time, priority 7, 500 ms timeout,
three admitted attempts per offset. A short block is EOF and must finish the
declared size exactly. A size divisible by 256 requires a final empty read.
Premature EOF, overflow, malformed/error replies, changed source UID/lifetime,
SHA mismatch and flash errors abort the candidate. A 15-minute per-target
bound also covers transport backpressure. No firmware operation runs in a CAN
callback: bounded mailboxes hand work to Comm. The receiver uses the existing
Runtime stop/Hi-Z barrier and does not require USB or a Flow Hello.

The gateway authorizes reads only from the current target's confirmed UID,
node and management lifetime, for the immutable verified image and exact
filename/offset. Repeated requests may replay an encoded immutable result;
replays do not read flash or execute an update twice. Permits/generations
fence stale deferred work. An accepted repeated start from the same controller
and same image does not erase or restart the transfer; a competing controller
is refused.

## Confirmation and durable identity

A successful command-65533 response admits a transfer; it does not prove a
new boot. The gateway polls service 435 with vendor command **0x5B01** (within
the standard vendor range <=32767), passing the same canonical filename.

- BAD_STATE: still receiving, verifying, in trial, checking flash, or waiting
  for post-reboot discovery to establish the controller identity.
- SUCCESS with exactly 36 output bytes: size LE32 followed by the full SHA-256.
- FAILURE with two output bytes: an FW error code LE16 when known.

SUCCESS without the exact size/SHA proof fails closed. Heartbeat/GetInfo or
version metadata alone never advance the plan. A target's fresh management
identity is rechecked after reboot; pre-reboot lifetimes cannot supply proof.

Private NVS key **0x0053** belongs to firmware_update, is not a Flow setting,
and stores 48 bytes: `FWC1` (4), slot (1), reserved zero (3), size LE32 (4),
SHA-256 (32), CRC-32 of the first 44 bytes LE32 (4). It is written only after
candidate readback verification and **before** selecting the trial slot.
A failed record write prevents slot selection. Key 0x0070 stays reserved for
radio credentials. Factory reset may erase this record; absence or malformed
records cannot produce proof. They do not prevent normal boot confirmation.

The target hashes the recorded running slot, at most 4096 bytes per Comm
round using a 256-byte buffer, only after completed healthy startup and trial
confirmation. Query success requires matching record, actual running slot,
no active trial, full stored-image SHA and exact requested size/SHA. Rollback
cannot certify a prefix of an older image even if those bytes happen to match.
A long hash never holds a one-second RPC permit: polling returns BAD_STATE
until ready. Corrupt flash, rollback and a failed transfer never produce a
successful proof.

All remotes must provide proof before the gateway selects its own trial slot.
A USB disconnect finishes the current admitted remote, pauses the rest, and
never starts another board or commits the gateway. A later Hello does not
resume that plan implicitly. Failed targets stop the plan and leave later
boards untouched. An interrupted gateway upload discards the candidate.

## Software evidence and remaining physical work

`firmware_manifest`, `firmware_plan`, `firmware_master`, `firmware_target` and
`firmware_proof` cover bounded parsing, admission, fake RPC delivery, real flash,
NVS, retry/EOF/corruption and boot identity. `firmware_usb` uses actual Flow and
Runtime barriers. The isolated master/target unit tests do not themselves
prove CAN framing or physical execution.

`firmware_network*` runs three separate full firmware processes, actual HAL
USB and CAN frames, actual discovery, all five contexts, 2 MiB PSRAM byte
budget, persistent simulated flash/NVS and unequal clocks after reboot. It
proves target order 200,300,100 even for list [200,100,300], remote healthy
confirmation, master last, CAN cable loss, a valid-CRC corrupt file, and a
30-second stalled trial followed by rollback that stops the plan.

The fake 10 KiB image proves the software/slot lifecycle, not execution of an
ESP binary. Flash, real power-loss recovery, real CAN/USB timing and electrical
isolation remain final hardware work. Existing native can_tunnel_threads timing
failure and ASan environment limitations are tracked in IMPLEMENTATION_STATUS;
these firmware checks do not claim that broader audit is complete.
