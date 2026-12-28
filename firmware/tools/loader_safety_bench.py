#!/usr/bin/env python3
"""Explicit stopped/isolated USB bench for FLOW-REC-01-SAF.

Uses one connection. It writes ONLY its candidate package and removes it after
success. It never starts/stops the VM, updates firmware or clears real Safety.
The optional interlock build must already be installed and SDK-confirmed.
"""

import argparse
import hashlib
import importlib
import json
from pathlib import Path
import sys
import time
import zlib

from google.protobuf.json_format import MessageToDict


def run(client, package, output, uid):
    report = {
        "completed": False,
        "scope": "physical Backbone USB; bench loader interlock; no physical fault injection",
        "queries": [],
        "expected_denials": [],
        "package_bytes": len(package),
        "package_sha256": hashlib.sha256(package).hexdigest(),
    }
    output = Path(output)
    output.parent.mkdir(parents=True, exist_ok=True)

    def save():
        output.write_text(json.dumps(report, indent=2) + "\n")

    def query(label):
        evidence = client.loader_safety()
        report["queries"].append(
            {"case": label, "value": MessageToDict(evidence, preserving_proto_field_name=True)}
        )
        save()
        return evidence

    def begin(permit=None):
        evidence = query("before-explicit-begin")
        if permit is None:
            permit = bytes(evidence.safety_permit_id)
        result = client.request(
            "load_begin",
            total_size=len(package),
            sha256=hashlib.sha256(package).digest(),
            isa_major=1,
            api_level=1,
            name="loader-safety-bench",
            safety_permit_id=permit,
        )
        assert result.load_attempt and result.confirmed_prefix == 0
        assert bytes(result.safety_permit_id) == permit
        return result.load_attempt, permit

    def chunk(attempt, index):
        block = package[index * 512 : (index + 1) * 512]
        return client.request(
            "load_chunk",
            expected="ack",
            load_attempt=attempt,
            index=index,
            data=block,
            crc32=zlib.crc32(block),
        )

    def denied(label, operation):
        try:
            operation()
        except RuntimeError as error:
            assert "error 0x0f06" in str(error), str(error)
            report["expected_denials"].append({"case": label, "error": str(error)})
            save()
        else:
            raise AssertionError(f"revoked write accepted: {label}")

    inhibited = False
    try:
        info = client.hello()
        assert info.unique_id == uid
        assert client.loader_safety_capability == 1 and client.loader_safety_bench
        report["info"] = MessageToDict(info, preserving_proto_field_name=True)
        status = client.status()
        assert status["program_state"] == 0 and not status["running"]
        assert all(
            row["mode"] == 0 and row["state"] == 0 and row["last_error"] == 0
            for row in client.read_rows()
        )
        assert package[:4] == b"SBBP" and 512 < len(package) <= 1024
        before = client.program_identity()
        first = query("initial")
        second = query("repeat-read-only")
        after = client.program_identity()
        assert bytes(first.safety_permit_id) == bytes(second.safety_permit_id)
        # Each read has a different correlation nonce; compare the actual state.
        before.request_nonce = 0
        after.request_nonce = 0
        assert before == after, "query changed VM/program identity"
        assert first.decision == 1

        attempt, permit = begin()
        client.loader_safety_control(True)
        inhibited = True
        revoked = query("revoked-after-begin")
        assert revoked.decision == 2 and revoked.reason == 8
        assert revoked.staging.attempt == attempt and revoked.staging.received_prefix == 0
        client.loader_safety_control(False)
        inhibited = False
        rearmed = query("immediate-rearm-after-begin")
        assert rearmed.decision == 1 and rearmed.attempt_decision == 2
        assert bytes(rearmed.safety_permit_id) != permit
        denied("old-chunk-after-immediate-rearm", lambda: chunk(attempt, 0))
        denied("old-begin-id-after-rearm", lambda: begin(permit))
        denied(
            "old-end-after-rearm",
            lambda: client.request("load_end", load_attempt=attempt, safety_permit_id=permit),
        )
        assert query("old-attempt-still-zero").staging.received_prefix == 0

        fresh_attempt, fresh_permit = begin()
        assert fresh_attempt != attempt and fresh_permit != permit
        ack = chunk(fresh_attempt, 0)
        assert ack.confirmed_prefix == 512 and ack.load_attempt == fresh_attempt
        assert bytes(ack.safety_permit_id) == fresh_permit
        client.loader_safety_control(True)
        inhibited = True
        denied("next-chunk-while-revoked", lambda: chunk(fresh_attempt, 1))
        revoked = query("revoked-between-chunks")
        assert revoked.staging.received_prefix == 512
        assert bytes(revoked.admitted_permit_id) == fresh_permit
        client.loader_safety_control(False)
        inhibited = False
        assert query("rearmed-between-chunks").attempt_decision == 2
        denied("next-chunk-after-rearm", lambda: chunk(fresh_attempt, 1))
        assert query("prefix-preserved-after-denial").staging.received_prefix == 512

        final_attempt, final_permit = begin()
        assert final_attempt != fresh_attempt
        for index in range((len(package) + 511) // 512):
            ack = chunk(final_attempt, index)
            assert ack.confirmed_prefix == min(len(package), (index + 1) * 512)
        result = client.request(
            "load_end", load_attempt=final_attempt, safety_permit_id=final_permit
        )
        assert result.confirmed_prefix == len(package)
        ready = query("verified-not-started")
        assert ready.staging.verification == 2 and ready.staging.received_prefix == len(package)
        assert client.program_identity().active == before.active
        assert not client.status()["running"]
        client.request("delete", confirm=True)
        report["final_status"] = client.status()
        assert report["final_status"]["program_state"] == 0
        report["completed"] = True
        save()
        return report
    except BaseException as error:
        report["error"] = repr(error)
        save()
        raise
    finally:
        if inhibited:
            try:
                client.loader_safety_control(False)
                report["bench_interlock_cleared_on_exit"] = True
            except Exception as error:
                report["bench_interlock_cleanup_error"] = repr(error)
        save()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True)
    parser.add_argument("--proto-dir", required=True)
    parser.add_argument("--uid", type=lambda text: int(text, 0), required=True)
    parser.add_argument("--package", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--confirm-candidate-write", action="store_true", required=True)
    args = parser.parse_args()
    sys.path.insert(0, args.proto_dir)
    import serial
    from flow_cli import Client

    proto = importlib.import_module("flow_pb2")
    port = serial.Serial()
    port.port = args.port
    port.baudrate = 115200
    port.timeout = 0.02
    port.write_timeout = 3
    port.dtr = True
    port.rts = False
    try:
        port.open()
        client = Client(port, proto, notify=lambda _: None)
        until = time.monotonic() + 1
        while time.monotonic() < until:
            port.read(4096)
        run(client, Path(args.package).read_bytes(), args.output, args.uid)
    finally:
        port.close()


if __name__ == "__main__":
    main()
