"""Generate bounded decoder fixtures and verify them with the real C codec.

Usage: python fixtures.py build/sim/flow-python build/sim/test/flow_cli_codec_peer OUTPUT
The fixtures are synthetic states, not physical board test results.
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
root = pathlib.Path(sys.argv[1]).parent / "test" / "programs"
artifacts = {}
for name, header in (("A", "counter_sbp.h"), ("B", "loader_large_sbp.h")):
    text = (root / header).read_text()
    body = text[text.index("{") + 1 : text.index("}")]
    data = bytes(int(value, 16) for value in re.findall(r"0x([0-9a-fA-F]{2})\b", body))
    (out / f"package-{name}.sbbp").write_bytes(data)
    artifacts[name] = dict(size=len(data), sha256=hashlib.sha256(data).hexdigest())

boot = bytes(range(1, 17))
base = pb.Frame(request_id=7)
r = base.program_identity
r.identity_version = 1
r.backbone_uid = 30962499065124
r.boot_id = boot
r.boot_availability = pb.IDENTITY_KNOWN
r.request_nonce = 0x1122334455667788
r.program_generation = 1
r.generation_availability = pb.IDENTITY_KNOWN
r.vm_state = pb.ProgramIdentity.VM_EXECUTION_ENABLED
r.transition = pb.ProgramIdentity.TRANSITION_STABLE
r.active.availability = pb.IDENTITY_KNOWN
r.active.sha256 = bytes.fromhex(artifacts["A"]["sha256"])
r.active.size = artifacts["A"]["size"]
r.staging.availability = pb.IDENTITY_KNOWN
r.staging.attempt = 2
r.staging.expected_sha256 = bytes.fromhex(artifacts["B"]["sha256"])
r.staging.total_size = artifacts["B"]["size"]
r.staging.received_prefix = r.staging.total_size
r.staging.phase = pb.ProgramStagingIdentity.STAGING_READY
r.staging.verification = pb.ProgramStagingIdentity.VERIFICATION_VERIFIED
r.configuration.availability = pb.IDENTITY_ABSENT
states = {"a-active-b-ready": base}
b = copy.deepcopy(base)
b.program_identity.active.sha256 = bytes.fromhex(artifacts["B"]["sha256"])
b.program_identity.active.size = artifacts["B"]["size"]
b.program_identity.program_generation = 3
b.program_identity.transition = pb.ProgramIdentity.TRANSITION_TRIAL
b.program_identity.staging.phase = pb.ProgramStagingIdentity.STAGING_TRIAL
states["b-trial"] = b
committed = copy.deepcopy(b)
committed.program_identity.transition = pb.ProgramIdentity.TRANSITION_STABLE
committed.program_identity.staging.phase = pb.ProgramStagingIdentity.STAGING_PROMOTED
states["b-active"] = committed
rollback = copy.deepcopy(base)
rollback.program_identity.program_generation = 5
rollback.program_identity.staging.phase = pb.ProgramStagingIdentity.STAGING_TRIAL_FAILED
states["rollback-a"] = rollback
stopped = copy.deepcopy(base)
stopped.program_identity.vm_state = pb.ProgramIdentity.VM_LOADED_STOPPED
states["vm-stopped"] = stopped
partial = copy.deepcopy(base)
partial.program_identity.staging.received_prefix = 512
partial.program_identity.staging.phase = pb.ProgramStagingIdentity.STAGING_INTERRUPTED
partial.program_identity.staging.verification = pb.ProgramStagingIdentity.VERIFICATION_PENDING
states["transfer-interrupted"] = partial
transient = copy.deepcopy(base)
transient.program_identity.active.Clear()
transient.program_identity.vm_state = pb.ProgramIdentity.VM_UNKNOWN
transient.program_identity.transition = pb.ProgramIdentity.TRANSITION_STARTING
states["binding-transient"] = transient
stale = copy.deepcopy(base)
stale.program_identity.boot_id = bytes(range(17, 33))
parent_nonce = stale.program_identity.request_nonce
states["stale-boot"] = stale
unknown = copy.deepcopy(base)
unknown.program_identity.boot_id = b""
unknown.program_identity.boot_availability = pb.IDENTITY_UNKNOWN
unknown.program_identity.staging.Clear()
states["unknown-boot-staging"] = unknown
absent = copy.deepcopy(base)
absent.program_identity.active.Clear()
absent.program_identity.active.availability = pb.IDENTITY_ABSENT
absent.program_identity.vm_state = pb.ProgramIdentity.VM_ABSENT
absent.program_identity.staging.Clear()
states["image-absent"] = absent
unattested = copy.deepcopy(base)
unattested.program_identity.active.Clear()
unattested.program_identity.staging.Clear()
states["image-unknown"] = unattested
configuring = copy.deepcopy(base)
configuring.program_identity.configuration.Clear()
configuring.program_identity.configuration.transitioning = True
states["configuration-transition"] = configuring
wrong_nonce = copy.deepcopy(base)
wrong_nonce.program_identity.request_nonce += 1
states["wrong-nonce"] = wrong_nonce
hello = pb.Frame(request_id=1)
hello.hello.protocol_version = 1
info = pb.Frame(request_id=1)
info.info.unique_id = r.backbone_uid
info.info.protocol_version = 1
info.info.firmware_version = "1.0.0"
info.info.hardware = "backbone"
info.info.isa_major = info.info.api_level = 1
info.info.program_identity_version = 1
info.info.boot_id = boot
legacy = copy.deepcopy(info)
legacy.info.program_identity_version = 0
legacy.info.boot_id = b""
request = pb.Frame(request_id=7)
request.read_program_identity.request_nonce = r.request_nonce
request.read_program_identity.expected_boot_id = boot
states["hello"] = hello
states["info"] = info
states["info-legacy-no-capability"] = legacy
states["request"] = request
maximum = copy.deepcopy(base)
maximum.request_id = 0xFFFFFFFF
maximum.target_board = 0xFFFFFFFFFFFFFFFF
maximum.security = bytes(range(32))
m = maximum.program_identity
m.backbone_uid = m.request_nonce = m.program_generation = 0xFFFFFFFFFFFFFFFF
m.active.size = 0xFFFFFFFF
m.staging.attempt = 0xFFFFFFFFFFFFFFFF
m.staging.total_size = m.staging.received_prefix = m.staging.error = 0xFFFFFFFF
m.configuration.availability = pb.IDENTITY_KNOWN
m.configuration.version = m.configuration.revision = 0xFFFFFFFF
m.configuration.transitioning = m.boot_mismatch = True
states["maximum-valid-fields"] = maximum

records = []
for name, message in states.items():
    raw = message.SerializeToString(deterministic=True)
    wire = cli.frame(raw)
    encoded = subprocess.run([peer], input=wire, capture_output=True, check=True).stdout
    decoded = pb.Frame.FromString(cli.unframe(encoded[:-1]))
    assert decoded == message, name
    assert len(raw) <= 384 and len(wire) <= 392, name
    # Deliver the bytes emitted by nanopb/COBS in the firmware codec executable.
    raw = cli.unframe(encoded[:-1])
    wire = encoded
    (out / f"{name}.protobuf.bin").write_bytes(raw)
    (out / f"{name}.cobs-crc.bin").write_bytes(wire)
    records.append(
        dict(
            name=name,
            producer="firmware message_codec (nanopb + COBS + CRC)",
            protobuf_file=f"{name}.protobuf.bin",
            frame_file=f"{name}.cobs-crc.bin",
            expected=MessageToDict(
                decoded, preserving_proto_field_name=True, always_print_fields_with_no_presence=True
            ),
            protobuf_bytes=len(raw),
            wire_bytes=len(wire),
            sha256=hashlib.sha256(wire).hexdigest(),
        )
    )
cli.validate_program_identity(base.program_identity, r.backbone_uid, boot, r.request_nonce)
assert cli.program_identity_matches(base.program_identity, bytes.fromhex(artifacts["A"]["sha256"]))
assert not cli.program_identity_matches(b.program_identity, b.program_identity.active.sha256)
assert not cli.program_identity_matches(stopped.program_identity, r.active.sha256)
assert not cli.program_identity_matches(unknown.program_identity, r.active.sha256)
for bad_boot, bad_uid, bad_nonce, evidence in (
    (boot, r.backbone_uid, parent_nonce, stale.program_identity),
    (boot, r.backbone_uid + 1, r.request_nonce, r),
    (boot, r.backbone_uid, r.request_nonce + 1, r),
):
    try:
        cli.validate_program_identity(evidence, bad_uid, bad_boot, bad_nonce)
    except ValueError:
        pass
    else:
        raise AssertionError("stale/cross-board reply accepted")
# These negative cases are deliberate mutations of a firmware-produced frame.
good_wire = (out / "a-active-b-ready.cobs-crc.bin").read_bytes()
truncated = good_wire[:-4]
bad_crc = bytearray(good_wire)
bad_crc[-3] ^= 0x40
try:
    cli.unframe(bytes(bad_crc[:-1]))
except ValueError as error:
    assert str(error) == "Flow CRC mismatch", str(error)
else:
    raise AssertionError("corrupted CRC accepted by Python")
negative = []
for name, wire in (("frame-truncated", truncated), ("frame-bad-crc", bytes(bad_crc))):
    result = subprocess.run([peer], input=wire, capture_output=True)
    assert result.returncode != 0, name
    (out / f"{name}.cobs-crc.bin").write_bytes(wire)
    negative.append(
        dict(
            name=name,
            frame_file=f"{name}.cobs-crc.bin",
            expected="reject before protobuf delivery",
            firmware_codec_exit=result.returncode,
            origin="deliberate mutation of a-active-b-ready firmware frame",
        )
    )
try:
    cli.validate_program_identity(
        wrong_nonce.program_identity, r.backbone_uid, boot, r.request_nonce
    )
except ValueError:
    pass
else:
    raise AssertionError("wrong nonce accepted")


# Exercise actual Client.send serialization, not only a mocked request helper.
class SendTransport:
    def __init__(self):
        self.packet = b""

    def write(self, packet):
        self.packet = bytes(packet)
        return len(packet)


sender = SendTransport()
wire_client = cli.Client(sender, pb, notify=lambda message: None)
sent_id = wire_client.send(
    "read_program_identity", request_nonce=r.request_nonce, expected_boot_id=boot
)
sent = pb.Frame.FromString(cli.unframe(sender.packet[:-1]))
assert sent.request_id == sent_id and sent.WhichOneof("body") == "read_program_identity"
assert sent.read_program_identity.request_nonce == r.request_nonce
assert sent.read_program_identity.expected_boot_id == boot

# Legacy and target changes must not retain an earlier board's capability.
client = cli.Client(object(), pb, notify=lambda message: None)
try:
    client.program_identity()
except NotImplementedError:
    pass
else:
    raise AssertionError("legacy capability accepted")
client.program_identity_capability = 1
client.program_identity_uid = r.backbone_uid
client.program_identity_boot = boot
seen_nonces = []


def answer_identity(body, **fields):
    assert body == "read_program_identity"
    assert fields["expected"] == "program_identity"
    assert fields["expected_boot_id"] == boot
    result = copy.deepcopy(r)
    result.request_nonce = fields["request_nonce"]
    seen_nonces.append(result.request_nonce)
    return result


client.request = answer_identity
client.program_identity()
client.program_identity()
assert len(set(seen_nonces)) == 2 and all(seen_nonces)
client.board = r.backbone_uid + 1
assert client.program_identity_capability == 0 and not client.program_identity_boot

(out / "manifest.json").write_text(
    json.dumps(
        dict(
            protocol=1,
            identity_version=1,
            request_tag=66,
            response_tag=67,
            synthetic=True,
            generated_by="firmware C codec executable; inputs are synthetic state cases",
            regenerate="python test/flow_identity/fixtures.py build/sim/flow-python "
            "build/sim/test/flow_cli_codec_peer docs/protocol/fixtures/flow-rec-01-v1",
            artifacts={
                name: dict(value, file=f"package-{name}.sbbp") for name, value in artifacts.items()
            },
            fixtures=records,
            negative_frames=negative,
            exchanges=[
                dict(
                    case=name,
                    frame_order=["hello", "info", "request", name],
                    expectation={
                        "stale-boot": "reject_boot: repeat Hello, no actions",
                        "wrong-nonce": "reject_nonce: discard response, no actions",
                        "unknown-boot-staging": "diagnostic_only: no authoritative reconciliation",
                        "image-absent": "no_image: no automatic Start/deploy",
                        "image-unknown": "image_unknown: no inferred slot/digest",
                        "binding-transient": "transient_unknown: retry a fresh read, no actions",
                        "configuration-transition": "program evidence only; configuration unknown, no observation resume",
                        "b-trial": "B bound but not confirmed: no deploy success conclusion",
                        "a-active-b-ready": "A active, B verified candidate only",
                        "transfer-interrupted": "A active, B prefix512 confirmed for same attempt; no automatic resume",
                        "vm-stopped": "A loaded stopped: no automatic Start",
                        "b-active": "B confirmed stable",
                        "rollback-a": "A restored with a newer association generation",
                    }.get(name, "bounded decoder fixture; not a replayable semantic exchange"),
                )
                for name in states
                if name
                not in (
                    "hello",
                    "info",
                    "request",
                    "info-legacy-no-capability",
                    "maximum-valid-fields",
                )
            ],
            legacy_exchange=dict(
                frame_order=["hello", "info-legacy-no-capability"],
                expectation="UNSUPPORTED; do not send identity request",
            ),
        ),
        indent=2,
    )
    + "\n"
)
print(f"{len(records)} fixture states: C/Python round-trip PASS; stale response gates PASS")
