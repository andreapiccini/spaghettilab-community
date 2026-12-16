# Audit a compiled ESP image through Flow

This explicit audit takes a compiled ESP32-S3 .bin rather than the10KiB model
payload used by the existing firmware tests. It does not flash, execute or boot
the binary. The host runner executes actual Flow framing/dispatch, Comm/Runtime
barrier, firmware writer, hash verification, restart request and boot selection
against SIM USB/storage. No HAL result or completion is injected.

Build the board image with the pinned SDK first, then validate its format with
the SDK Python environment (current esptool4.14.0):

```sh
cmake --preset sim
cmake --build --preset sim --target firmware_image_artifact
python tools/check_firmware_artifact.py build/sim/test/firmware_image_artifact build/board/backbone.bin --validate-image --output build/firmware-image-audit.json
```

With --validate-image the wrapper invokes the read-only esptool image_info
operation and requires both valid checksum and valid appended hash, rather than
assuming an informational command exit code certifies them. A bit-corrupted copy
is rejected before the Flow runner starts. This is not a serial-port operation.
Without that option, the report marks SDK image validation as not performed.
The C runner's small ESP32-S3 header check is not a substitute for esptool image
validation. It accepts24..1572864 bytes, hashes/reads the file with512-byte scratch
and sends firmware chunks of at most512 bytes. Its optional client version label
is empty; the runner never claims to execute the image's embedded version.
Replies use a bounded current-request record rather than a per-packet array.
Device time/context rounds progress between chunks, without asserting a real
USB bitrate or CPU throughput. Runtime must acknowledge isolation before receive;
all16 gates are checked Hi-Z. Final stored bytes are independently reread in
512-byte blocks. The writer itself retains its normal256-byte readback scratch
and4096-byte verification budget; no firmware capacity or production code changed.

Three cases run on the supplied artifact:

- Full transfer/readback, deferred simulated restart and pending trial selection.
- Wrong declared hardware rejected before erasing a preexisting candidate marker.
- Disconnect after half the chunks aborts and preserves the original boot slot.

The Python wrapper independently hashes the input with hashlib, requires all
three cases and exact size/chunk/request/readback evidence, checks the input did
not change, and optionally writes a report bound to input and runner hashes.
The report explicitly says physical_boot_proven=false and new_version_executed=false.
A stream/readback proof is not an ESP instruction/ROM/bootloader proof.

The runner is compiled in cooperative host builds but is not an unconditional
CTest requiring a nonexistent SDK image. The board CI job now validates and
runs it after producing its own build/board/backbone.bin, and publishes the JSON separately.
The original backbone.bin artifact name/path stays unchanged. Hosted CI was
not run in this local session; the configuration parses and corresponding local
commands pass. A fresh host-only checkout can still build/test without an ESP
artifact. The existing named CTests remain independent.

For this source, the actual board artifact is1436432 bytes. esptool reports six
segments, valid checksum and valid internal hash. Flow sends2806 chunks (last
272 bytes),2809 requests; full readback SHA-256 is
683013c83ca006bb3bc038f359e2f329a0829d186e5bac8f8663f58e02989be5,
matching independent Python hashing. All3artifact cases pass normal and
ASan/UBSan. The38 existing USB/boot/writer cases also pass:3/3 CTest groups,
normal0.34s and ASan/UB0.54s. No full simulator/native or multiboard-radio rerun
is claimed. Last verified SDK images are unchanged by this host-only addition.

SIM flash is external-device modeling, not allocation of the firmware image in
MCU RAM. This run does not prove worst-load PSRAM/SDK heap/stack margin, hardware
USB timing, real flash programming, remote CAN distribution of this artifact,
image execution, new-version observation, power loss or physical rollback.
Those remain final hardware/integration acceptance gates.


## New artifact after SYS-03 Safe exit correction — 16 December 2026

The later SDK board image is1437072B with SHA-256
77f4a62ea63f5731ec08c1c6a849bd88ba404f436c1daf7097c22b4a50d546d6. Strict
esptool checksum/hash validation passes, followed by2807chunks/2810Flowrequests
and exact full stored readback on actual host modules/SIM USB/flash. All three
original artifact cases pass normally and with ASan/UBSan. Prior1436432B/SHA
683013... evidence above is historical, not the current board artifact. Both
new reports still explicitly set physical_boot_proven/new_version_executedfalse.
Details/source scope and SDK before/after fingerprints:SAFE_EXIT.md.
