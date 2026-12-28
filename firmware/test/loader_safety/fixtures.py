"""Synthetic Safety states, encoded by the firmware nanopb/COBS/CRC codec.

Usage: python fixtures.py BUILD/flow-python BUILD/test/flow_cli_codec_peer OUTPUT
These are decoder fixtures, not captures or physical qualification evidence.
"""

import copy
import hashlib
import json
import pathlib
import re
import subprocess
import sys

sys.path.insert(0, sys.argv[1])
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / "tools"))
import flow_pb2 as pb
import flow_cli as cli
from google.protobuf.json_format import MessageToDict

peer = sys.argv[2]
out = pathlib.Path(sys.argv[3])
out.mkdir(parents=True, exist_ok=True)
headers = pathlib.Path(sys.argv[1]).parent / "test" / "programs"
packages = {}
for name, header in (("A", "counter_sbp.h"), ("B", "loader_large_sbp.h")):
    text = (headers / header).read_text()
    body = text[text.index("{") + 1 : text.index("}")]
    data = bytes(int(value, 16) for value in re.findall(r"0x([0-9a-fA-F]{2})\b", body))
    filename = f"package-{name}.sbbp"
    (out / filename).write_bytes(data)
    packages[name] = dict(file=filename, length=len(data), sha256=hashlib.sha256(data).hexdigest())

boot = bytes(range(1, 17))
uid = 30962499065124
nonce = 0x1122334455667788
permit = boot + (7).to_bytes(8, "little") + (2).to_bytes(4, "little")
states = {}
hello = pb.Frame(request_id=1)
hello.hello.protocol_version = 1
states["hello"] = hello
info = pb.Frame(request_id=1)
info.info.unique_id = uid
info.info.protocol_version = 1
info.info.firmware_version = "1.0.0"
info.info.hardware = "backbone"
info.info.isa_major = info.info.api_level = 1
info.info.program_identity_version = info.info.loader_safety_version = 1
info.info.boot_id = boot
states["info-normal"] = info
bench = copy.deepcopy(info)
bench.info.loader_safety_test_control = True
states["info-bench"] = bench
legacy = copy.deepcopy(info)
legacy.info.loader_safety_version = 0
states["info-no-safety-capability"] = legacy
query = pb.Frame(request_id=2)
query.read_loader_safety.request_nonce = nonce
query.read_loader_safety.expected_boot_id = boot
states["query"] = query
base = pb.Frame(request_id=2)
r = base.loader_safety_status
r.safety_version = 1
r.backbone_uid = uid
r.boot_id = boot
r.boot_availability = pb.IDENTITY_KNOWN
r.request_nonce = nonce
r.decision = pb.LOADER_WRITE_ALLOWED
r.reason = pb.LOADER_REASON_READY
r.safety_permit_id = permit
r.permit_availability = pb.IDENTITY_KNOWN
r.controller_transport = 0
r.controller_epoch = 2
r.controller_uid = uid
r.controller_availability = pb.IDENTITY_KNOWN
r.configuration.availability = pb.IDENTITY_ABSENT
r.staging.availability = pb.IDENTITY_ABSENT
states["allowed-no-attempt"] = base
begun = copy.deepcopy(base)
staging = begun.loader_safety_status.staging
staging.availability = pb.IDENTITY_KNOWN
staging.attempt = 1
staging.expected_sha256 = bytes.fromhex(packages["B"]["sha256"])
staging.total_size = packages["B"]["length"]
staging.phase = pb.ProgramStagingIdentity.STAGING_RECEIVING
staging.verification = pb.ProgramStagingIdentity.VERIFICATION_PENDING
begun.loader_safety_status.admitted_permit_id = permit
begun.loader_safety_status.admitted_controller_epoch = 2
begun.loader_safety_status.attempt_decision = pb.LOADER_WRITE_ALLOWED
begun.loader_safety_status.attempt_reason = pb.LOADER_REASON_READY
states["after-begin"] = begun
partial = copy.deepcopy(begun)
partial.loader_safety_status.staging.received_prefix = 512
states["after-first-chunk"] = partial
revoked = copy.deepcopy(partial)
r = revoked.loader_safety_status
r.safety_permit_id = boot + (8).to_bytes(8, "little") + (2).to_bytes(4, "little")
r.decision = r.attempt_decision = pb.LOADER_WRITE_DENIED
r.reason = pb.LOADER_REASON_BENCH_INTERLOCK
r.attempt_reason = pb.LOADER_REASON_STALE_PERMIT
r.staging.phase = pb.ProgramStagingIdentity.STAGING_INTERRUPTED
states["revoked-between-chunks"] = revoked
no_chunks = copy.deepcopy(revoked)
no_chunks.loader_safety_status.staging.received_prefix = 0
states["revoked-after-begin"] = no_chunks
rearmed = copy.deepcopy(revoked)
r = rearmed.loader_safety_status
r.safety_permit_id = boot + (9).to_bytes(8, "little") + (2).to_bytes(4, "little")
r.decision = pb.LOADER_WRITE_ALLOWED
r.reason = pb.LOADER_REASON_READY
states["immediate-rearm-old-attempt-denied"] = rearmed
inflight = copy.deepcopy(revoked)
inflight.loader_safety_status.operation_in_flight = True
states["revoked-operation-already-admitted"] = inflight
ready = copy.deepcopy(partial)
ready.loader_safety_status.staging.received_prefix = packages["B"]["length"]
ready.loader_safety_status.staging.phase = pb.ProgramStagingIdentity.STAGING_READY
ready.loader_safety_status.staging.verification = pb.ProgramStagingIdentity.VERIFICATION_VERIFIED
states["end-verified-candidate"] = ready
unknown = copy.deepcopy(base)
r = unknown.loader_safety_status
r.decision = pb.LOADER_WRITE_UNKNOWN
r.reason = pb.LOADER_REASON_POWER_UNKNOWN
states["power-unknown-not-granted"] = unknown
configuring = copy.deepcopy(unknown)
configuring.loader_safety_status.reason = pb.LOADER_REASON_CONFIGURATION
configuring.loader_safety_status.configuration.transitioning = True
configuring.loader_safety_status.configuration.availability = pb.IDENTITY_UNKNOWN
states["configuration-transition"] = configuring
stale = copy.deepcopy(base)
stale.loader_safety_status.boot_id = bytes(range(17, 33))
stale.loader_safety_status.boot_mismatch = True
stale.loader_safety_status.decision = pb.LOADER_WRITE_UNKNOWN
stale.loader_safety_status.reason = pb.LOADER_REASON_BOOT
states["stale-boot-response"] = stale
wrong_nonce = copy.deepcopy(base)
wrong_nonce.loader_safety_status.request_nonce += 1
states["wrong-nonce-response"] = wrong_nonce
begin = pb.Frame(request_id=3)
b = begin.load_begin
b.total_size = packages["B"]["length"]
b.sha256 = bytes.fromhex(packages["B"]["sha256"])
b.isa_major = b.api_level = 1
b.safety_permit_id = permit
states["strict-begin"] = begin
chunk = pb.Frame(request_id=4)
chunk.load_chunk.index = 0
chunk.load_chunk.load_attempt = 1
chunk.load_chunk.data = (out / packages["B"]["file"]).read_bytes()[:512]
import zlib

chunk.load_chunk.crc32 = zlib.crc32(chunk.load_chunk.data)
states["strict-chunk"] = chunk
end = pb.Frame(request_id=5)
end.load_end.load_attempt = 1
end.load_end.safety_permit_id = permit
states["strict-end"] = end
for name, action in (("bench-revoke", 1), ("bench-rearm", 2)):
    control = pb.Frame(request_id=6)
    control.loader_safety_control.action = action
    control.loader_safety_control.confirm = True
    control.loader_safety_control.expected_boot_id = boot
    states[name] = control
maximum = copy.deepcopy(chunk)
maximum.request_id = 0xFFFFFFFF
maximum.target_board = maximum.load_chunk.load_attempt = 0xFFFFFFFFFFFFFFFF
maximum.load_chunk.index = 255
maximum.load_chunk.data = bytes([255]) * 512
maximum.load_chunk.crc32 = zlib.crc32(maximum.load_chunk.data)
unsigned_bytes = len(maximum.SerializeToString())
assert unsigned_bytes <= 558, unsigned_bytes
maximum.security = bytes(range(32))
states["maximum-valid-chunk"] = maximum
maximum_status = copy.deepcopy(ready)
maximum_status.request_id = 0xFFFFFFFF
maximum_status.target_board = 0xFFFFFFFFFFFFFFFF
maximum_status.security = bytes(range(32))
r = maximum_status.loader_safety_status
r.backbone_uid = r.request_nonce = r.controller_uid = 0xFFFFFFFFFFFFFFFF
r.controller_epoch = r.admitted_controller_epoch = 0xFFFFFFFF
r.controller_node = 125
r.safety_permit_id = boot + bytes([255]) * 12
r.admitted_permit_id = r.safety_permit_id
r.configuration.availability = pb.IDENTITY_KNOWN
r.configuration.version = r.configuration.revision = 0xFFFFFFFF
r.staging.attempt = 0xFFFFFFFFFFFFFFFF
r.staging.total_size = r.staging.received_prefix = 131072
r.staging.error = 0xFFFFFFFF
states["maximum-status-fields"] = maximum_status
records = []
for name, message in states.items():
    encoded = subprocess.run(
        [peer],
        input=cli.frame(message.SerializeToString(deterministic=True)),
        capture_output=True,
        check=True,
    ).stdout
    raw = cli.unframe(encoded[:-1])
    decoded = pb.Frame.FromString(raw)
    assert decoded == message, name
    assert len(encoded) <= 600, (name, len(encoded))
    (out / f"{name}.protobuf.bin").write_bytes(raw)
    (out / f"{name}.cobs-crc.bin").write_bytes(encoded)
    records.append(
        dict(
            name=name,
            producer="firmware message_codec nanopb + COBS + CRC",
            protobuf_file=f"{name}.protobuf.bin",
            frame_file=f"{name}.cobs-crc.bin",
            protobuf_bytes=len(raw),
            frame_bytes=len(encoded),
            frame_sha256=hashlib.sha256(encoded).hexdigest(),
            expected=MessageToDict(
                decoded,
                preserving_proto_field_name=True,
                always_print_fields_with_no_presence=True,
            ),
        )
    )
good = (out / "after-first-chunk.cobs-crc.bin").read_bytes()
bad_crc = bytearray(good)
bad_crc[-3] ^= 0x40
negative = []
for name, wire in (("truncated", good[:-4]), ("bad-crc", bytes(bad_crc))):
    result = subprocess.run([peer], input=wire, capture_output=True)
    assert result.returncode != 0, name
    filename = f"{name}.cobs-crc.bin"
    (out / filename).write_bytes(wire)
    negative.append(
        dict(
            name=name,
            file=filename,
            expected="reject before delivery",
            firmware_codec_exit=result.returncode,
        )
    )
manifest = dict(
    evidence="synthetic states encoded by real firmware codec; not hardware captures",
    capability="Info.loader_safety_version == 1",
    protocol_version=1,
    base_commit="1653b7241eb559b24b0c4efaf954ec3c4e5b1e83",
    regenerate="python firmware/test/loader_safety/fixtures.py BUILD/flow-python BUILD/test/flow_cli_codec_peer OUTPUT",
    packages=packages,
    frame_order=[record["name"] for record in records],
    frames=records,
    negative_frames=negative,
    maximum_unsigned_chunk_bytes=unsigned_bytes,
    transport_packet_limit=600,
    integers="64-bit expected values are JSON strings",
)
(out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
print(f"Generated {len(records)} firmware-codec frames and {len(negative)} rejection samples")
