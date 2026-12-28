#!/usr/bin/env python3
"""Flow client over USB, authenticated Wi-Fi TCP or BLE. See tools/FLOW_CLI.md for setup and examples."""
import argparse
import contextlib
import socket
import queue
import shlex
import threading
import hashlib
import importlib
import json
import math
import pathlib
import re
import secrets
import struct
import sys
import time
import zlib
from google.protobuf.message import DecodeError


def optional_hardware(info):
    """Flow picker contract: legacy/unknown is not permission to offer features.

    The buffered source uses matrix Y7. It is unavailable without that routing,
    even if an inconsistent peer advertises its reference flag alone.
    """
    known = bool(getattr(info, "optional_hardware_known", False))
    matrix = known and bool(getattr(info, "matrix_available", False))
    return dict(
        known=known,
        matrix_connections=matrix,
        buffered_reference=matrix and bool(getattr(info, "buffered_reference_available", False)),
    )


def frame(payload):
    raw = payload + struct.pack("<I", zlib.crc32(payload))
    out = bytearray([0])
    code_at = 0
    code = 1
    for byte in raw:
        if byte == 0:
            out[code_at] = code
            code_at = len(out)
            out.append(0)
            code = 1
        else:
            out.append(byte)
            code += 1
            if code == 255:
                out[code_at] = code
                code_at = len(out)
                out.append(0)
                code = 1
    out[code_at] = code
    out.append(0)
    if len(out) > 600:
        raise ValueError("Flow packet exceeds transport limit")
    return bytes(out)


def unframe(packet):
    raw = bytearray()
    at = 0
    while at < len(packet):
        code = packet[at]
        at += 1
        if not code or at + code - 1 > len(packet):
            raise ValueError("invalid COBS packet")
        part = packet[at : at + code - 1]
        if 0 in part:
            raise ValueError("zero inside COBS block")
        raw.extend(part)
        at += code - 1
        if code != 255 and at < len(packet):
            raw.append(0)
    if len(raw) < 4 or zlib.crc32(raw[:-4]) != struct.unpack("<I", raw[-4:])[0]:
        raise ValueError("Flow CRC mismatch")
    return bytes(raw[:-4])


def normalize_topology(value):
    """Validate the entire user plan before the first transaction is sent."""

    def fields(item, allowed, required=()):
        if not isinstance(item, dict) or set(item) - set(allowed) or set(required) - set(item):
            raise ValueError("invalid or unknown topology fields")

    def uint(value, maximum=0xFFFFFFFF):
        if isinstance(value, str):
            try:
                value = int(value, 0)
            except ValueError:
                raise ValueError("invalid topology integer") from None
        if type(value) is not int or not 0 <= value <= maximum:
            raise ValueError("topology integer is out of range")
        return value

    def items(key, limit):
        result = value.get(key, [])
        if not isinstance(result, list) or len(result) > limit:
            raise ValueError(f"invalid topology {key}")
        return result

    fields(value, ("version", "boards", "devices", "shared"), ("version",))
    result = dict(version=uint(value["version"]), boards=[], devices=[], shared=[])
    uids = set()
    for b in items("boards", 32):
        fields(b, ("unique_id", "name"), ("unique_id",))
        uid = uint(b["unique_id"], 0xFFFFFFFFFFFFFFFF)
        name = b.get("name", "")
        if (
            not uid
            or uid in uids
            or not isinstance(name, str)
            or "\x00" in name
            or len(name.encode("utf-8")) > 24
        ):
            raise ValueError("invalid or duplicate board identity/name")
        uids.add(uid)
        result["boards"].append(dict(unique_id=uid, name=name))
    ids = set()
    ranges = []
    for d in items("devices", 32):
        fields(
            d,
            (
                "device_id",
                "class_id",
                "board",
                "driver_chapter",
                "bus",
                "address",
                "rows",
                "topics",
                "first_topic",
                "topic_count",
            ),
            ("device_id", "class_id", "board", "driver_chapter", "bus", "address"),
        )
        item = {
            k: uint(
                d[k],
                0xFFFFFFFFFFFFFFFF if k == "board" else 255 if k == "bus" else 65535,
            )
            for k in (
                "device_id",
                "class_id",
                "board",
                "driver_chapter",
                "bus",
                "address",
            )
        }
        if (
            item["device_id"] == 65535
            or item["device_id"] in ids
            or item["board"] not in uids
            or item["bus"] not in (1, 2, 3, 255)
        ):
            raise ValueError("invalid or duplicate device")
        if item["bus"] == 1 and not 8 <= item["address"] <= 0x77:
            raise ValueError("invalid user I2C address")
        rows = d.get("rows", [])
        if not isinstance(rows, list) or len(rows) > 3:
            raise ValueError("invalid device rows")
        item["rows"] = [uint(r, 255) for r in rows]
        if any(r != 255 and r >= 16 for r in item["rows"]):
            raise ValueError("invalid device row")
        if "topics" in d:
            if "first_topic" in d or "topic_count" in d:
                raise ValueError("use topic list or range")
            topics = d["topics"]
            if not isinstance(topics, list) or len(topics) > 255:
                raise ValueError("invalid device topics")
            topics = [uint(t, 65535) for t in topics]
            first = topics[0] if topics else 0
            count = len(topics)
            if topics != list(range(first, first + count)):
                raise ValueError("device topics must be contiguous")
        else:
            first = uint(d.get("first_topic", 0), 65535)
            count = uint(d.get("topic_count", 0), 255)
        if (count and (first < 256 or first + count > 65536)) or (not count and first):
            raise ValueError("invalid device topic range")
        if count and any(first < end and begin < first + count for begin, end, _ in ranges):
            raise ValueError("overlapping device topic ranges")
        if count:
            ranges.append((first, first + count, item["board"]))
        ids.add(item["device_id"])
        item.update(first_topic=first, topic_count=count)
        result["devices"].append(item)
    networks = set()
    channels = set()
    for entry in items("shared", 192):
        fields(
            entry,
            ("network", "owner_board", "subscribers", "can_channel"),
            ("network", "owner_board", "can_channel"),
        )
        network = uint(entry["network"], 65535)
        owner = uint(entry["owner_board"], 0xFFFFFFFFFFFFFFFF)
        channel = uint(entry["can_channel"], 999)
        subscribers = entry.get("subscribers", [])
        if not isinstance(subscribers, list) or len(subscribers) > 32:
            raise ValueError("invalid subscribers")
        subscribers = [uint(uid, 0xFFFFFFFFFFFFFFFF) for uid in subscribers]
        if (
            network < 256
            or network in networks
            or channel == 990
            or channel in channels
            or owner not in uids
            or len(set(subscribers)) != len(subscribers)
            or any(uid not in uids for uid in subscribers)
        ):
            raise ValueError("invalid shared signal or identity reference")
        if any(begin <= network < end and owner != board for begin, end, board in ranges):
            raise ValueError("shared signal contradicts its device owner")
        networks.add(network)
        channels.add(channel)
        result["shared"].append(
            dict(
                network=network,
                owner_board=owner,
                can_channel=channel,
                subscribers=sorted(subscribers),
            )
        )
    result["boards"].sort(key=lambda b: b["unique_id"])
    result["devices"].sort(key=lambda d: d["device_id"])
    result["shared"].sort(key=lambda t: t["network"])
    return result


def print_values(message):
    origin = {"board": f"0x{message.target_board:016x}"} if message.target_board else {}
    kind = message.WhichOneof("body")
    if (
        message.request_id == 0
        and kind in ("result", "samples")
        and 16 <= getattr(message, kind).watchpoint < 24
        and getattr(message, kind).watch_generation
    ):
        event = getattr(message, kind)
        data = dict(watchpoint=event.watchpoint, generation=event.watch_generation)
        if kind == "result":
            data.update(ok=event.ok, error=event.error)
        else:
            data.update(
                capture_id=event.capture_id,
                index=event.index,
                trigger_sample=event.trigger_sample,
                last=event.last,
                data=event.data.hex(),
            )
        print(json.dumps({"watch_capture": data, **origin}), flush=True)
        return
    if kind == "stopped_at":
        event = message.stopped_at
        print(
            json.dumps(
                {
                    "stopped_at": {
                        "protothread": event.protothread,
                        "position": event.position,
                        "reason": event.reason,
                        "sequence": event.sequence,
                    },
                    **origin,
                }
            ),
            flush=True,
        )
        return
    if kind == "log":
        if len(message.log.records) % 16:
            return
        records = []
        for time_ms, message_id, source, level_boot, arg0, arg1 in struct.iter_unpack(
            "<IHBBii", message.log.records
        ):
            records.append(
                dict(
                    time_ms=time_ms,
                    message_id=message_id,
                    source=source,
                    level=level_boot & 3,
                    boot=level_boot >> 2,
                    arg0=arg0,
                    arg1=arg1,
                )
            )
        print(json.dumps({"log": records, "lost": message.log.lost, **origin}), flush=True)
        return
    items = message.values.items if kind == "values" else [message.event] if kind == "event" else []
    for value in items:
        field = value.WhichOneof("data")
        data = getattr(value, field) if field else None
        if isinstance(data, bytes):
            data = data.hex()
        print(
            json.dumps(
                {
                    "network": value.network,
                    "value": data,
                    "time_us": value.time_us,
                    "quality": value.quality,
                    **origin,
                }
            ),
            flush=True,
        )


class TcpTransport:
    """Serial-like bounded socket I/O; no plaintext Client may use this."""

    def __init__(self, connection):
        self.connection = connection
        self.closed = False
        self.write_timeout = 3
        connection.settimeout(0.05)

    def read(self, size):
        if self.closed:
            raise ConnectionError("radio connection is closed")
        try:
            data = self.connection.recv(size)
        except socket.timeout:
            return b""
        if not data:
            self.close()
            raise ConnectionError("radio connection closed by board")
        return data

    def write(self, packet):
        if self.closed:
            raise ConnectionError("radio connection is closed")
        try:
            self.connection.settimeout(self.write_timeout)
            self.connection.sendall(packet)
        except OSError:
            self.close()
            raise
        finally:
            if not self.closed:
                self.connection.settimeout(0.05)
        return len(packet)

    def close(self):
        if not self.closed:
            self.closed = True
            self.connection.close()


def _handshake_packet(transport, proto, deadline, clock):
    from radio_pairing import canonical_handshake

    pending = bytearray()
    while clock() < deadline:
        byte = transport.read(1)
        if not byte:
            continue
        if byte == b"\0":
            if pending:
                return canonical_handshake(proto.Frame, unframe(bytes(pending)))
        else:
            pending.extend(byte)
            if len(pending) >= 600:
                raise ValueError("oversized radio handshake")
    raise TimeoutError("radio handshake deadline expired")


def validate_program_identity(identity, uid, boot_id, nonce):
    """Reject stale/cross-board replies before exposing any reconciliation evidence."""
    if identity.identity_version != 1 or identity.backbone_uid != uid:
        raise ValueError("program identity board/version mismatch")
    if not nonce or identity.request_nonce != nonce:
        raise ValueError("program identity nonce mismatch")
    if identity.boot_availability == 2:
        if (
            len(boot_id) != 16
            or bytes(identity.boot_id) != bytes(boot_id)
            or identity.boot_mismatch
        ):
            raise ValueError(
                "program identity belongs to another or unconfirmed boot; repeat Hello"
            )
    elif identity.boot_id or identity.boot_mismatch or boot_id:
        raise ValueError("program boot identity became unavailable; repeat Hello")
    if identity.active.availability == 2 and len(identity.active.sha256) != 32:
        raise ValueError("invalid active image digest length")
    if identity.staging.availability == 2 and (
        not identity.staging.attempt
        or len(identity.staging.expected_sha256) != 32
        or identity.staging.received_prefix > identity.staging.total_size
    ):
        raise ValueError("invalid staging evidence")


def program_identity_matches(identity, expected_digest):
    """Positive execution evidence only; never authorizes or initiates a deployment."""
    return (
        len(expected_digest) == 32
        and identity.boot_availability == 2
        and len(identity.boot_id) == 16
        and not identity.boot_mismatch
        and identity.generation_availability == 2
        and identity.vm_state == 3
        and identity.transition == 1
        and identity.active.availability == 2
        and bytes(identity.active.sha256) == bytes(expected_digest)
    )


class Client:
    """One outstanding request; unrelated notifications are delivered immediately."""

    def __init__(
        self,
        serial,
        proto,
        notify=print_values,
        clock=time.monotonic,
        board=0,
        *,
        auth=None,
        expected_uid=0,
    ):
        if (isinstance(serial, TcpTransport) or getattr(serial, "requires_radio_auth", False)) and (
            auth is None
            or type(expected_uid) is not int
            or not 0 < expected_uid <= 0xFFFFFFFFFFFFFFFF
        ):
            raise ValueError("radio transport requires an authenticated, identified session")
        if auth is not None and (
            type(expected_uid) is not int
            or not 0 < expected_uid <= 0xFFFFFFFFFFFFFFFF
            or auth.uid != expected_uid
        ):
            raise ValueError("radio session identity mismatch")
        self.radio = auth is not None
        self.auth = auth
        self.expected_uid = expected_uid
        self.closed = False
        self.loader_safety_capability = 0
        self.loader_safety_bench = False
        self.program_identity_capability = 0
        self.program_identity_boot = b""
        self.program_identity_uid = 0
        self.optional_features = dict(
            known=False, matrix_connections=False, buffered_reference=False
        )
        self.serial, self.proto, self.notify, self.clock = serial, proto, notify, clock
        self.request_id = secrets.randbelow(0xFFFF0000) + 1
        self.pending = bytearray()
        self.last_ping = clock()
        self.discard = False
        self.local_uid = 0
        self._board = 0
        self.board = board

    @classmethod
    def connect_tcp(cls, host, port, proto, uid, code, *, timeout=8, board=0, notify=print_values):
        """Fresh authenticated connection; no automatic reconnect of commands.

        A board still owned by USB may close pre-auth TCP peers until D47.
        Retry only connection/begin I/O, with fresh OS nonces. Any invalid
        authenticated identity/proof/role fails immediately, never downgrades.
        """
        from radio_pairing import ClientHandshake, pairing_psk

        if (
            not isinstance(host, str)
            or not host
            or "\x00" in host
            or type(port) is not int
            or not 1 <= port <= 65535
            or type(uid) is not int
            or not 0 < uid <= 0xFFFFFFFFFFFFFFFF
            or not isinstance(code, (bytes, bytearray))
            or len(code) != 16
            or not isinstance(timeout, (int, float))
            or isinstance(timeout, bool)
            or not math.isfinite(timeout)
            or timeout <= 0
            or type(board) is not int
            or not 0 <= board <= 0xFFFFFFFFFFFFFFFF
        ):
            raise ValueError("invalid TCP host, port, expected UID, pairing code or timeout")
        clock = time.monotonic
        deadline = clock() + timeout
        psk = pairing_psk(code, uid)
        while clock() < deadline:
            transport = handshake = connection = None
            authenticated_board = False
            try:
                connection = socket.create_connection(
                    (host, port), timeout=min(1, deadline - clock())
                )
                transport = TcpTransport(connection)
                handshake = ClientHandshake(proto.Frame, psk, uid, 0, clock=clock)
                limit = min(deadline, handshake.deadline)
                begin = secrets.randbelow(0xFFFFFFFE) + 1
                auth_id = begin + 1
                if clock() >= limit:
                    raise TimeoutError("radio handshake deadline expired")
                transport.write_timeout = min(3, limit - clock())
                packet = frame(handshake.begin_frame(begin).SerializeToString(deterministic=True))
                if transport.write(packet) != len(packet):
                    raise OSError("incomplete radio handshake write")
                challenge = _handshake_packet(transport, proto, limit, clock)
                answer = handshake.answer_frame(challenge, auth_id)
                authenticated_board = True
                if clock() >= limit:
                    raise TimeoutError("radio handshake deadline expired")
                transport.write_timeout = min(3, limit - clock())
                packet = frame(answer.SerializeToString(deterministic=True))
                if transport.write(packet) != len(packet):
                    raise OSError("incomplete radio handshake write")
                acceptance = _handshake_packet(transport, proto, limit, clock)
                auth = handshake.accept_frame(acceptance)
                transport.write_timeout = 3
                return cls(
                    transport,
                    proto,
                    notify=notify,
                    clock=clock,
                    board=board,
                    auth=auth,
                    expected_uid=uid,
                )
            except OSError as error:
                if transport is not None:
                    transport.close()
                elif connection is not None:
                    connection.close()
                if handshake is not None:
                    handshake.close()
                if authenticated_board:
                    raise ConnectionError(
                        "radio acceptance interrupted; no command sent"
                    ) from error
                remaining = deadline - clock()
                if remaining <= 0:
                    raise TimeoutError("radio connection/handshake deadline expired") from error
                time.sleep(min(0.1, remaining))
            except BaseException:
                if transport is not None:
                    transport.close()
                elif connection is not None:
                    connection.close()
                if handshake is not None:
                    handshake.close()
                raise
        raise TimeoutError("radio connection/handshake deadline expired")

    @classmethod
    def connect_ble(cls, address, proto, uid, code, *, timeout=30, board=0, notify=print_values):
        """One physical GATT link, mutual BLE-domain proofs, then signed Flow.

        OS pairing completes before the five-second Flow handshake begins.
        No automatic reconnect or application replay occurs on any error.
        """
        from ble_transport import BleTransport
        from radio_pairing import ClientHandshake, pairing_psk

        if (
            not isinstance(address, str)
            or not address.strip()
            or "\x00" in address
            or len(address) > 128
            or type(uid) is not int
            or not 0 < uid <= 0xFFFFFFFFFFFFFFFF
            or not isinstance(code, (bytes, bytearray))
            or len(code) != 16
            or isinstance(timeout, bool)
            or not isinstance(timeout, (int, float))
            or not math.isfinite(timeout)
            or timeout <= 0
            or type(board) is not int
            or not 0 <= board <= 0xFFFFFFFFFFFFFFFF
        ):
            raise ValueError("invalid BLE address, expected UID, pairing code or timeout")
        deadline = time.monotonic() + timeout
        transport = handshake = None
        try:
            transport = BleTransport.open(address, timeout=timeout)
            handshake = ClientHandshake(proto.Frame, pairing_psk(code, uid), uid, 1)
            limit = min(deadline, handshake.deadline)
            begin = secrets.randbelow(0xFFFFFFFE) + 1
            auth_id = begin + 1

            def send(message):
                remaining = limit - time.monotonic()
                if remaining <= 0:
                    raise TimeoutError("BLE Flow handshake deadline expired")
                transport.write_timeout = min(3, remaining)
                packet = frame(message.SerializeToString(deterministic=True))
                if transport.write(packet) != len(packet):
                    raise OSError("incomplete BLE handshake write")

            send(handshake.begin_frame(begin))
            challenge = _handshake_packet(transport, proto, limit, time.monotonic)
            send(handshake.answer_frame(challenge, auth_id))
            acceptance = _handshake_packet(transport, proto, limit, time.monotonic)
            auth = handshake.accept_frame(acceptance)
            transport.write_timeout = 3
            return cls(
                transport,
                proto,
                notify=notify,
                board=board,
                auth=auth,
                expected_uid=uid,
            )
        except BaseException:
            if handshake is not None:
                handshake.close()
            if transport is not None:
                transport.close()
            raise

    def close(self):
        self.optional_features = dict(
            known=False, matrix_connections=False, buffered_reference=False
        )
        if self.closed:
            return
        self.closed = True
        if self.auth is not None:
            self.auth.close()
        close = getattr(self.serial, "close", None)
        if close is not None:
            close()

    def __enter__(self):
        return self

    def __exit__(self, *args):
        self.close()

    def _write_message(self, message):
        if self.closed:
            raise ConnectionError("Flow client is closed")
        raw = self.auth.seal(message) if self.radio else message.SerializeToString()
        packet = frame(raw)
        try:
            if self.serial.write(packet) != len(packet):
                raise OSError("incomplete Flow write")
        except OSError:
            self.close()
            raise
        self._last_packet = packet

    @property
    def board(self):
        return self._board

    @board.setter
    def board(self, value):
        if (
            isinstance(value, bool)
            or not isinstance(value, int)
            or not 0 <= value <= 0xFFFFFFFFFFFFFFFF
        ):
            raise ValueError("board must be an unsigned 64-bit UID")
        selected = 0 if value == self.local_uid else value
        if selected != self._board:
            self.loader_safety_capability = 0
            self.loader_safety_bench = False
            self.program_identity_capability = 0
            self.program_identity_boot = b""
            self.program_identity_uid = 0
            self.stops = {}
            self.optional_features = dict(
                known=False, matrix_connections=False, buffered_reference=False
            )
        self._board = selected

    def send(self, body, target_board=None, **fields):
        if self.radio and body == "radio_control":
            raise ValueError("radio control requires the local physical USB owner")
        self.request_id = self.request_id % 0xFFFFFFFF + 1
        target = self.board if target_board is None else target_board
        if body == "hello" and target_board is None:
            target = 0  # USB gateway handshake first.
        if (
            isinstance(target, bool)
            or not isinstance(target, int)
            or not 0 <= target <= 0xFFFFFFFFFFFFFFFF
        ):
            raise ValueError("board must be an unsigned 64-bit UID")
        message = self.proto.Frame(request_id=self.request_id, target_board=target)
        getattr(message, body).CopyFrom(
            getattr(
                self.proto,
                {
                    "hello": "Hello",
                    "status": "Status",
                    "read_program_identity": "ReadProgramIdentity",
                    "read_loader_safety": "ReadLoaderSafety",
                    "loader_safety_control": "LoaderSafetyControl",
                    "load_begin": "LoadBegin",
                    "load_chunk": "LoadChunk",
                    "load_end": "LoadEnd",
                    "firmware_begin": "FirmwareBegin",
                    "firmware_chunk": "FirmwareChunk",
                    "firmware_end": "FirmwareEnd",
                    "start": "Start",
                    "stop": "Stop",
                    "delete": "Delete",
                    "subscribe": "Subscribe",
                    "ping": "Ping",
                    "read_rows": "ReadRows",
                    "capture": "Capture",
                    "read_setting": "ReadSetting",
                    "write_setting": "WriteSetting",
                    "factory_reset": "FactoryReset",
                    "exit_safe_mode": "ExitSafeMode",
                    "read_black_box": "ReadBlackBox",
                    "boards": "Boards",
                    "topology_diff": "TopologyDiff",
                    "topology_transfer": "TopologyTransfer",
                    "watchpoint": "Watchpoint",
                    "set_log_levels": "SetLogLevels",
                    "breakpoint": "Breakpoint",
                    "remove_breakpoint": "RemoveBreakpoint",
                    "step": "Step",
                    "resume": "Resume",
                    "pause": "Pause",
                    "read_variables": "ReadVariables",
                    "recorder": "Recorder",
                    "read_recorder": "ReadRecorder",
                    "radio_control": "RadioControl",
                    "set_rows": "SetRows",
                }[body],
            )(**fields)
        )
        self._write_message(message)
        self._last_request = message
        return self.request_id

    def receive(self):
        if self.closed:
            raise ConnectionError("Flow client is closed")
        try:
            byte = self.serial.read(1)
        except OSError:
            self.close()
            raise
        if not byte:
            return None
        if byte != b"\0":
            if not self.discard:
                self.pending.extend(byte)
                if len(self.pending) >= 600:
                    self.pending.clear()
                    self.discard = True
            return None
        packet = bytes(self.pending)
        self.pending.clear()
        if self.discard:
            self.discard = False
            return None
        if not packet:
            return None
        try:
            raw = unframe(packet)
            message = self.auth.open(raw) if self.radio else self.proto.Frame.FromString(raw)
        except (ValueError, DecodeError):
            return None
        kind = message.WhichOneof("body")
        if (not message.request_id or kind == "samples") and message.target_board != self.board:
            return None
        if kind == "stopped_at":
            if not hasattr(self, "stops"):
                self.stops = {}
            stop = message.stopped_at
            previous = self.stops.get(stop.protothread)
            if (
                previous is None
                or 0 < ((stop.sequence - previous.sequence) & 0xFFFFFFFF) < 0x80000000
            ):
                self.stops[stop.protothread] = stop
        self.notify(message)
        return message

    def keepalive(self):
        if self.clock() - self.last_ping >= 1:
            self.send("ping", target_board=0)
            self.last_ping = self.clock()

    def request(self, body, expected="result", timeout=None, **fields):
        target = fields.get("target_board", self.board)
        if timeout is None:
            timeout = 6 if target else 3
        if not math.isfinite(timeout) or timeout <= 0:
            raise ValueError("invalid request timeout")
        request = self.send(body, **fields)
        logical = self._last_request
        attempts = 1
        deadline = self.clock() + timeout
        while self.clock() < deadline:
            self.keepalive()
            message = self.receive()
            if message is None or message.request_id != request:
                continue
            kind = message.WhichOneof("body")
            if kind == "error":
                # Reuse the logical request/id. Radio must seal it again with
                # a fresh counter, including after keepalive changed _last_packet.
                if (
                    target
                    and message.error.code == 0x0502
                    and attempts < 3
                    and self.clock() < deadline
                ):
                    attempts += 1
                    self._write_message(logical)
                    continue
                raise RuntimeError(
                    f"{body}: error 0x{message.error.code:04x}: {message.error.text}"
                )
            if kind == "result" and (not message.result.ok or message.result.error):
                raise RuntimeError(
                    f"{body}: error 0x{message.result.error:04x} "
                    f"at {message.result.position}: {message.result.detail}"
                )
            if kind != expected:
                raise RuntimeError(f"{body}: expected {expected}, received {kind}")
            self.last_reply_id = request
            return getattr(message, kind)
        raise TimeoutError(f"{body}: no reply; board state must be checked before retrying")

    def status(self):
        reply = self.request("status", expected="status")
        return dict(
            program_state=reply.program_state,
            board_mode=reply.board_mode,
            running=list(reply.running),
            cpu_load=reply.cpu_load,
            slowest_turn_us=reply.slowest_turn_us,
        )

    def radio_control(self, action="status", *, ssid="", password="", station=False, port=3333):
        if self.radio or self.board:
            raise ValueError("radio control requires the local physical USB owner")
        actions = {"status": 0, "wifi": 1, "ble": 2, "stop": 3, "pair": 4, "revoke": 5}
        if action not in actions:
            raise ValueError("invalid radio action")
        fields = {"action": actions[action]}
        if action == "wifi":
            if (
                not isinstance(ssid, str)
                or not isinstance(password, str)
                or "\x00" in ssid
                or "\x00" in password
                or not 1 <= len(ssid.encode("utf-8")) <= 32
                or not 8 <= len(password.encode("utf-8")) <= 63
                or type(port) is not int
                or not 1 <= port <= 65535
                or type(station) is not bool
            ):
                raise ValueError("invalid Wi-Fi configuration")
            fields.update(ssid=ssid, password=password, station=station, port=port)
        elif ssid or password or station or port != 3333:
            raise ValueError("configuration is only valid for Wi-Fi start")
        response = self.request("radio_control", expected="radio_control", target_board=0, **fields)
        if (
            response.action != actions[action]
            or not response.board
            or (self.local_uid and response.board != self.local_uid)
            or response.ssid
            or response.password
            or response.station
            or response.port
            or response.wifi_state not in range(5)
            or response.ble_state not in range(5)
            or response.error > 0xFFFF
        ):
            raise RuntimeError("invalid radio control response")
        if response.error:
            if response.pairing_code:
                raise RuntimeError("failed radio action exposed a pairing code")
            raise RuntimeError(f"radio control: error 0x{response.error:04x}")
        if len(response.pairing_code) != (16 if action == "pair" else 0):
            raise RuntimeError("invalid pairing code response")
        result = dict(
            board=response.board,
            enabled=response.enabled,
            paired=response.paired,
            wifi_state=response.wifi_state,
            ble_state=response.ble_state,
        )
        if action == "pair":
            from radio_pairing import ble_passkey

            result["pairing_code"] = bytes(response.pairing_code)
            result["ble_passkey"] = ble_passkey(result["pairing_code"], response.board)
        return result

    def hello(self, gateway_only=False):
        self.loader_safety_capability = 0
        self.loader_safety_bench = False
        self.program_identity_capability = 0
        self.program_identity_boot = b""
        self.program_identity_uid = 0
        # A failed/new handshake cannot retain another board/session's menu.
        self.optional_features = dict(
            known=False, matrix_connections=False, buffered_reference=False
        )
        info = self.request("hello", expected="info", protocol_version=1)
        if info.protocol_version != 1 or (self.radio and info.unique_id != self.expected_uid):
            if self.radio:
                self.close()
            raise RuntimeError("gateway identity/protocol mismatch")
        self.local_uid = info.unique_id
        self.board = self.board
        self.stops = {}
        if self.board and not gateway_only:
            info = self.request(
                "hello", expected="info", target_board=self.board, protocol_version=1
            )
            if info.protocol_version != 1 or info.unique_id != self.board:
                raise RuntimeError("remote board identity/protocol mismatch")
        # A gateway-only handshake has not confirmed a remote target's hardware.
        if not self.board or not gateway_only:
            self.optional_features = optional_hardware(info)
            self.loader_safety_capability = getattr(info, "loader_safety_version", 0)
            self.loader_safety_bench = bool(getattr(info, "loader_safety_test_control", False))
            self.program_identity_capability = getattr(info, "program_identity_version", 0)
            self.program_identity_boot = bytes(getattr(info, "boot_id", b""))
            self.program_identity_uid = info.unique_id
        return info

    def program_identity(self):
        """Read only: no deployment, reset, subscription or automatic VM Start."""
        if self.program_identity_capability != 1:
            raise NotImplementedError("program identity version 1 was not announced by Hello")
        nonce = secrets.randbelow(0xFFFFFFFFFFFFFFFF) + 1
        identity = self.request(
            "read_program_identity",
            expected="program_identity",
            request_nonce=nonce,
            expected_boot_id=self.program_identity_boot,
        )
        validate_program_identity(
            identity, self.program_identity_uid, self.program_identity_boot, nonce
        )
        return identity

    def loader_safety(self):
        """Authoritative readback only; never rearms or resumes a transfer."""
        if self.loader_safety_capability != 1:
            raise NotImplementedError("loader Safety version 1 was not announced by Hello")
        nonce = secrets.randbelow(0xFFFFFFFFFFFFFFFF) + 1
        reply = self.request(
            "read_loader_safety",
            expected="loader_safety_status",
            request_nonce=nonce,
            expected_boot_id=self.program_identity_boot,
        )
        if (
            reply.safety_version != 1
            or reply.backbone_uid != self.program_identity_uid
            or reply.request_nonce != nonce
            or reply.boot_availability != 2
            or len(reply.boot_id) != 16
            or bytes(reply.boot_id) != self.program_identity_boot
            or reply.boot_mismatch
        ):
            raise ValueError("stale or uncorrelated loader Safety readback")
        permit = bytes(reply.safety_permit_id)
        if reply.permit_availability == 2:
            if (
                len(permit) != 28
                or permit[:16] != self.program_identity_boot
                or not int.from_bytes(permit[16:24], "little")
                or int.from_bytes(permit[24:], "little") != reply.controller_epoch
            ):
                raise ValueError("invalid loader Safety permit identity")
        elif permit:
            raise ValueError("unattested loader Safety permit")
        if reply.decision not in (0, 1, 2) or reply.attempt_decision not in (0, 1, 2):
            raise ValueError("unknown loader Safety decision")
        if reply.decision == 1 and (
            reply.reason != 1
            or reply.permit_availability != 2
            or reply.controller_availability != 2
            or reply.configuration.transitioning
            or reply.configuration.availability == 0
        ):
            raise ValueError("incomplete loader Safety grant")
        staging = reply.staging
        if (
            len(reply.admitted_permit_id) not in (0, 28)
            or staging.received_prefix > staging.total_size
            or (staging.availability == 2 and not staging.attempt)
        ):
            raise ValueError("invalid loader attempt evidence")
        return reply

    def loader_safety_control(self, revoke):
        """Explicit, development-build-only negative interlock; no hardware reset."""
        if self.radio or self.board or not self.loader_safety_bench:
            raise ValueError("loader Safety bench control requires the local USB bench build")
        if type(revoke) is not bool:
            raise ValueError("supply an explicit revoke/rearm choice")
        return self.request(
            "loader_safety_control",
            action=1 if revoke else 2,
            confirm=True,
            expected_boot_id=self.program_identity_boot,
        )

    def set_rows(self, rows):
        """Change 1..16 distinct rows in Idle/Standby; wait for readback."""
        modes = {"free": 0, "power": 1, "ground": 2, "input": 3, "output": 4, "net": 5}
        if not isinstance(rows, (list, tuple)) or not 1 <= len(rows) <= 16:
            raise ValueError("supply 1..16 distinct row/mode pairs")
        fields = []
        seen = set()
        for item in rows:
            if not isinstance(item, (list, tuple)) or len(item) != 2:
                raise ValueError("each change must be a row/mode pair")
            row, mode = item
            if isinstance(mode, str):
                mode = modes.get(mode.lower())
            if (
                type(row) is not int
                or not 0 <= row < 16
                or row in seen
                or type(mode) is not int
                or not 0 <= mode <= 5
            ):
                raise ValueError("invalid or duplicate row/mode")
            if mode == 5 and not getattr(self, "optional_features", {}).get(
                "matrix_connections", False
            ):
                raise ValueError(
                    "matrix connections unavailable or capability unknown; refresh Hello"
                )
            seen.add(row)
            fields.append(dict(row=row, mode=mode))
        return self.request("set_rows", rows=fields)

    def read_rows(self):
        reply = self.request("read_rows", expected="rows_state")
        if len(reply.rows) != 16 or [row.row for row in reply.rows] != list(range(16)):
            raise RuntimeError("invalid row inventory")
        return [
            dict(
                row=row.row,
                mode=row.mode,
                state=row.state,
                net=row.net,
                last_error=row.last_error,
                volts=row.volts if math.isfinite(row.volts) else None,
            )
            for row in reply.rows
        ]

    def load(self, path):
        path = pathlib.Path(path)
        data = path.read_bytes()
        if len(data) < 80 or data[:4] != b"SBBP":
            raise ValueError("not an SBBP package")
        major, minor, api, size, crc = struct.unpack_from("<BBHII", data, 4)
        if size != len(data) or size > 131072 or zlib.crc32(data[16:]) != crc:
            raise ValueError("invalid package length or CRC")
        binding = {}
        if self.loader_safety_capability == 1:
            safety = self.loader_safety()
            if safety.decision != 1:
                raise RuntimeError(f"loader Safety denies upload: reason {safety.reason}")
            binding["safety_permit_id"] = bytes(safety.safety_permit_id)
        receipt = self.request(
            "load_begin",
            total_size=size,
            sha256=hashlib.sha256(data).digest(),
            isa_major=major,
            isa_minor=minor,
            api_level=api,
            name=path.stem[:31],
            **binding,
        )
        attempt = {}
        if binding:
            if (
                not receipt.load_attempt
                or bytes(receipt.safety_permit_id) != binding["safety_permit_id"]
                or receipt.confirmed_prefix != 0
            ):
                raise RuntimeError("uncorrelated Begin receipt; upload stopped")
            attempt["load_attempt"] = receipt.load_attempt
        for index, offset in enumerate(range(0, size, 512)):
            block = data[offset : offset + 512]
            ack = self.request(
                "load_chunk",
                expected="ack",
                index=index,
                data=block,
                crc32=zlib.crc32(block),
                **attempt,
            )
            if binding and (
                ack.load_attempt != attempt["load_attempt"]
                or bytes(ack.safety_permit_id) != binding["safety_permit_id"]
                or ack.confirmed_prefix != offset + len(block)
            ):
                raise RuntimeError("uncorrelated Chunk receipt; upload stopped")
            if ack.next_index != index + 1:
                raise RuntimeError("unexpected chunk acknowledgment; upload stopped")
        receipt = self.request("load_end", timeout=10, **attempt, **binding)
        if binding and (
            receipt.load_attempt != attempt["load_attempt"]
            or bytes(receipt.safety_permit_id) != binding["safety_permit_id"]
            or receipt.confirmed_prefix != size
        ):
            raise RuntimeError("uncorrelated End receipt; upload stopped")

    def firmware(self, path, hardware, version="", boards=None):
        data = pathlib.Path(path).read_bytes()
        if not data or len(data) > 1536 * 1024:
            raise ValueError("firmware must contain 1..1572864 bytes")
        if not isinstance(hardware, str) or not re.fullmatch(r"[a-z0-9_-]{1,23}", hardware):
            raise ValueError("invalid firmware hardware identity")
        if not isinstance(version, str) or len(version.encode("utf-8")) > 15 or "\x00" in version:
            raise ValueError("firmware version must fit 15 UTF-8 bytes")
        if boards is not None and not isinstance(boards, (list, tuple)):
            raise ValueError("firmware boards must be a complete UID list")
        targets = list(boards or [])
        if (
            len(targets) > 32
            or any(
                isinstance(uid, bool)
                or not isinstance(uid, int)
                or not 0 < uid <= 0xFFFFFFFFFFFFFFFF
                for uid in targets
            )
            or len(set(targets)) != len(targets)
        ):
            raise ValueError("firmware boards must contain at most 32 distinct nonzero UIDs")
        if targets and self.board:
            raise ValueError("use either the selected board or an explicit firmware board plan")
        remotes = (
            sum(uid != self.local_uid for uid in targets)
            if targets
            else int(bool(self.board) and self.board != self.local_uid)
        )
        if remotes > 31:
            raise ValueError("firmware plan supports at most 31 remote boards")
        self.request(
            "firmware_begin",
            timeout=60,
            total_size=len(data),
            sha256=hashlib.sha256(data).digest(),
            hardware=hardware,
            version=version,
            boards=targets,
        )
        for index, offset in enumerate(range(0, len(data), 512)):
            block = data[offset : offset + 512]
            ack = self.request(
                "firmware_chunk",
                expected="ack",
                index=index,
                data=block,
                crc32=zlib.crc32(block),
            )
            if ack.next_index != index + 1:
                raise RuntimeError("unexpected firmware chunk acknowledgment; upload stopped")
        self.request("firmware_end", timeout=max(30, 960 * remotes + 30))
        return {
            "remote_confirmed": remotes,
            "gateway_trial_selected": (
                self.local_uid in targets if targets else self.board in (0, self.local_uid)
            ),
        }

    def _topology_request(self, transaction, timeout=5, **fields):
        reply = self.request(
            "topology_transfer",
            expected="topology_transfer",
            timeout=timeout,
            transaction=transaction,
            **fields,
        )
        if (
            reply.transaction != transaction
            or reply.action != self.proto.TopologyTransfer.STATUS
            or reply.WhichOneof("item") is not None
            or reply.index
            or reply.board_count
            or reply.device_count
            or reply.shared_count
            or reply.item_count
            or reply.state not in range(6)
        ):
            raise RuntimeError("invalid topology transaction response")
        if reply.error:
            raise RuntimeError(f"topology transaction {transaction}: error 0x{reply.error:04x}")
        return reply

    def topology_status(self, transaction, timeout=5):
        if (
            type(transaction) is not int
            or not 0 < transaction <= 0xFFFFFFFF
            or not math.isfinite(timeout)
            or timeout <= 0
        ):
            raise ValueError("invalid topology transaction or timeout")
        return self._topology_request(
            transaction, timeout, action=self.proto.TopologyTransfer.STATUS
        )

    def apply_topology(self, value, timeout=5, transaction=None):
        value = normalize_topology(value)
        if not math.isfinite(timeout) or timeout <= 0:
            raise ValueError("invalid topology timeout")
        transaction = secrets.randbelow(0xFFFFFFFF) + 1 if transaction is None else transaction
        if type(transaction) is not int or not 0 < transaction <= 0xFFFFFFFF:
            raise ValueError("invalid topology transaction")
        p = self.proto
        parts = []

        def part(**fields):
            parts.append(
                p.TopologyTransfer(
                    action=p.TopologyTransfer.DATA,
                    transaction=transaction,
                    index=len(parts),
                    **fields,
                )
            )

        for board in value["boards"]:
            part(board=p.BoardEntry(**board))
        for device in value["devices"]:
            device = dict(device)
            first = device.pop("first_topic")
            count = device.pop("topic_count")
            part(
                device=p.TopologyDeviceRange(
                    device=p.DeviceEntryMsg(**device),
                    first_topic=first,
                    topic_count=count,
                )
            )
        for signal in value["shared"]:
            signal = dict(signal)
            subscribers = signal.pop("subscribers")
            part(shared=p.SharedTopic(**signal, subscribers=subscribers[:8]))
            for start in range(8, len(subscribers), 8):
                part(
                    subscribers=p.TopologySubscription(
                        network=signal["network"], boards=subscribers[start : start + 8]
                    )
                )
        checksums = [0]
        for message in parts:
            payload = message.SerializeToString(deterministic=True)
            checksums.append(zlib.crc32(struct.pack("<H", len(payload)) + payload, checksums[-1]))
            # Check the final transport size, including a maximum request id.
            frame(p.Frame(request_id=0xFFFFFFFF, topology_transfer=message).SerializeToString())
        opened = False
        commit_sent = False
        try:
            reply = self._topology_request(
                transaction,
                timeout,
                action=p.TopologyTransfer.OPEN,
                version=value["version"],
                board_count=len(value["boards"]),
                device_count=len(value["devices"]),
                shared_count=len(value["shared"]),
                item_count=len(parts),
            )
            opened = True
            if (
                reply.version != value["version"]
                or reply.next_index > len(parts)
                or reply.checksum != checksums[reply.next_index]
            ):
                raise RuntimeError("topology resume cursor/checksum does not match this plan")
            if reply.state != p.TopologyTransfer.COMMITTED:
                if reply.state != p.TopologyTransfer.RECEIVING:
                    raise RuntimeError("topology transaction cannot receive data")
                for index in range(reply.next_index, len(parts)):
                    message = parts[index]
                    kind = message.WhichOneof("item")
                    reply = self._topology_request(
                        transaction,
                        timeout,
                        action=p.TopologyTransfer.DATA,
                        index=index,
                        **{kind: getattr(message, kind)},
                    )
                    if (
                        reply.state != p.TopologyTransfer.RECEIVING
                        or reply.next_index != index + 1
                        or reply.checksum != checksums[index + 1]
                        or reply.version != value["version"]
                    ):
                        raise RuntimeError("unexpected topology acknowledgment; transfer stopped")
                commit_sent = True
                reply = self._topology_request(
                    transaction,
                    timeout,
                    action=p.TopologyTransfer.COMMIT,
                    checksum=checksums[-1],
                )
            if (
                reply.state != p.TopologyTransfer.COMMITTED
                or reply.next_index != len(parts)
                or reply.checksum != checksums[-1]
                or reply.version != value["version"]
            ):
                raise RuntimeError("topology commit was not confirmed")
            return dict(
                transaction=transaction,
                version=reply.version,
                items=len(parts),
                checksum=checksums[-1],
            )
        except Exception as error:
            if opened and not commit_sent:
                try:
                    self._topology_request(
                        transaction, min(timeout, 0.5), action=p.TopologyTransfer.ABORT
                    )
                except (RuntimeError, TimeoutError, OSError):
                    pass
            if commit_sent and isinstance(error, TimeoutError):
                raise TimeoutError(
                    f"topology transaction {transaction}: commit outcome unknown; "
                    "query topology_status in the same Flow session"
                ) from error
            raise

    def capture(
        self,
        rows,
        analog,
        rate_hz,
        duration_ms,
        trigger_kind=0,
        trigger_row=0,
        trigger_level=0,
        pre_percent=20,
        timeout=None,
    ):
        if (
            not 0 < rows <= 65535
            or not 0 < rate_hz <= (10000 if analog else 1000000)
            or duration_ms <= 0
            or not 0 <= trigger_kind <= 4
            or not 0 <= pre_percent <= 100
        ):
            raise ValueError("invalid capture parameters")
        if analog and rows & (rows - 1):
            raise ValueError("analog capture requires one row")
        if trigger_kind and (
            not 0 <= trigger_row < 16
            or (
                analog
                and (
                    rows != 1 << trigger_row
                    or not math.isfinite(trigger_level)
                    or not 0 <= trigger_level <= 3.1
                )
            )
        ):
            raise ValueError("invalid trigger row or threshold")
        samples = rate_hz * duration_ms // 1000
        if not 0 < samples <= 262144:
            raise ValueError("capture must fit 1..262144 samples")
        if timeout is None:
            timeout = max(
                60,
                duration_ms / 1000 + 5 + (math.ceil(samples / 256) * 0.3 if self.board else 0),
            )
        if not math.isfinite(timeout) or timeout <= 0:
            raise ValueError("invalid capture timeout")
        self.request(
            "capture",
            rows=rows,
            analog=analog,
            rate_hz=rate_hz,
            duration_ms=duration_ms,
            trigger_kind=trigger_kind,
            trigger_row=trigger_row,
            trigger_level=trigger_level,
            pre_percent=pre_percent,
        )
        request = self.last_reply_id
        deadline = self.clock() + timeout
        data = bytearray()
        index = 0
        capture_id = None
        seen = {}
        expected_trigger = samples * pre_percent // 100 if trigger_kind else 0
        while self.clock() < deadline:
            self.keepalive()
            message = self.receive()
            if message is None or message.request_id != request:
                continue
            kind = message.WhichOneof("body")
            if kind == "result" and (not message.result.ok or message.result.error):
                raise RuntimeError(f"capture aborted: 0x{message.result.error:04x}")
            if kind == "error":
                raise RuntimeError(f"capture error: 0x{message.error.code:04x}")
            if kind != "samples":
                continue
            block = message.samples
            signature = block.SerializeToString(deterministic=True)
            if block.index < index:
                if seen.get(block.index) == signature:
                    continue
                raise RuntimeError("conflicting duplicate capture block; record discarded")
            if capture_id is None:
                capture_id = block.capture_id
            if (
                block.watchpoint
                or block.watch_generation
                or not capture_id
                or block.capture_id != capture_id
                or block.index != index
                or block.trigger_sample != expected_trigger
                or not block.data
                or len(block.data) > 512
                or len(block.data) % 2
                or (not block.last and len(block.data) != 512)
            ):
                raise RuntimeError("invalid or out-of-order capture block; record discarded")
            seen[index] = signature
            data.extend(block.data)
            index += 1
            if len(data) > samples * 2 or (len(data) == samples * 2 and not block.last):
                raise RuntimeError("capture length/final flag mismatch; record discarded")
            if block.last:
                if len(data) != samples * 2:
                    raise RuntimeError("incomplete capture; record discarded")
                return {
                    "capture_id": capture_id,
                    "trigger_sample": expected_trigger,
                    "rows": rows,
                    "analog": bool(analog),
                    "rate_hz": rate_hz,
                    "samples": samples,
                    "data": bytes(data),
                }
        raise TimeoutError("capture timed out; partial record discarded")

    def topology_diff(self, timeout=3):
        if not math.isfinite(timeout) or timeout <= 0:
            raise ValueError("invalid topology-diff timeout")
        snapshot = offset = 0
        identity = None
        groups = {key: [] for key in ("missing", "incompatible", "extra")}
        seen = set()
        while True:
            page = self.request(
                "topology_diff",
                expected="topology_diff",
                timeout=timeout,
                snapshot=snapshot,
                offset=offset,
            )
            counts = (page.missing_total, page.incompatible_total, page.extra_total)
            meta = (
                page.snapshot,
                page.version,
                page.generation,
                page.total,
                *counts,
                page.versions_verified,
            )
            values = [list(getattr(page, key)) for key in groups]
            size = sum(map(len, values))
            end = offset + size
            if (
                not page.snapshot
                or not page.generation
                or any(n > 32 for n in counts)
                or sum(counts) != page.total
                or sum(counts[:2]) > 32
                or page.total > 64
                or page.offset != offset
                or end > page.total
                or page.next_offset != end
                or page.last != (end == page.total)
                or (not size and not page.last)
                or (identity is not None and meta != identity)
            ):
                raise RuntimeError(
                    "invalid or changed topology comparison; partial result discarded"
                )
            if identity is None:
                identity = meta
                snapshot = page.snapshot
            position = offset
            start = 0
            for (key, rows), items, count in zip(groups.items(), values, counts):
                if len(items) > 8 or len(rows) + len(items) > count:
                    raise RuntimeError("invalid topology comparison group")
                for uid in items:
                    if (
                        not uid
                        or uid in seen
                        or (rows and uid <= rows[-1])
                        or not start <= position < start + count
                    ):
                        raise RuntimeError("invalid topology comparison identity or ordering")
                    seen.add(uid)
                    rows.append(uid)
                    position += 1
                start += count
            offset = end
            if page.last:
                if tuple(map(len, groups.values())) != counts:
                    raise RuntimeError("incomplete topology comparison")
                return dict(
                    snapshot=snapshot,
                    version=page.version,
                    generation=page.generation,
                    versions_verified=page.versions_verified,
                    **groups,
                )

    def boards(self, timeout=3):
        if not math.isfinite(timeout) or timeout <= 0:
            raise ValueError("invalid board-list timeout")
        snapshot = 0
        offset = 0
        identity = None
        rows = []
        indices = set()
        uids = set()
        previous = -1
        while True:
            page = self.request(
                "boards",
                expected="board_list",
                timeout=timeout,
                snapshot=snapshot,
                offset=offset,
                count=8,
            )
            meta = (page.snapshot, page.total, page.generation)
            items = list(page.boards)
            end = offset + len(items)
            if (
                not page.snapshot
                or not page.generation
                or not 1 <= page.total <= 32
                or page.offset != offset
                or not 1 <= len(items) <= 8
                or end > page.total
                or page.next_offset != end
                or page.last != (end == page.total)
                or (identity is not None and meta != identity)
            ):
                raise RuntimeError("invalid or changed board snapshot; partial roster discarded")
            if identity is None:
                identity = meta
                snapshot = page.snapshot
            for board in items:
                if (
                    board.source_index in indices
                    or not previous < board.source_index < 32
                    or (board.unique_id and board.unique_id in uids)
                    or (not 1 <= board.node <= 125 and board.node != 255)
                    or board.state > 3
                    or board.isa_major > 255
                    or board.isa_minor > 255
                    or board.api_level > 65535
                    or board.quota_ma > 65535
                    or board.topology_version > 255
                    or len(board.name.encode("utf-8")) > 24
                    or len(board.firmware.encode("utf-8")) > 15
                    or "\x00" in board.name
                    or "\x00" in board.firmware
                ):
                    raise RuntimeError("invalid board row; partial roster discarded")
                previous = board.source_index
                indices.add(previous)
                if board.unique_id:
                    uids.add(board.unique_id)
                rows.append(
                    {
                        name: getattr(board, name)
                        for name in (
                            "unique_id",
                            "node",
                            "name",
                            "firmware",
                            "isa_major",
                            "isa_minor",
                            "api_level",
                            "state",
                            "quota_ma",
                            "topology_version",
                            "last_seen_us",
                            "source_index",
                        )
                    }
                )
            offset = end
            if page.last:
                break
        if not rows[0]["unique_id"] or rows[0]["source_index"] != 0:
            raise RuntimeError("missing local board; partial roster discarded")
        return dict(snapshot=snapshot, generation=identity[2], boards=rows)

    def read_setting(self, key):
        if not 0 <= key <= 65535:
            raise ValueError("setting key must be 0..65535")
        reply = self.request("read_setting", expected="read_setting", key=key)
        if reply.key != key:
            raise RuntimeError("setting reply key mismatch")
        return bytes(reply.value)

    def write_setting(self, key, value):
        if not 0 <= key <= 65535 or len(value) > 32:
            raise ValueError("setting key must be 0..65535 and payload at most 32 bytes")
        self.request("write_setting", key=key, value=bytes(value), timeout=12)

    def breakpoint(self, protothread, position, condition=b"", count=0, log_only=False):
        if (
            not isinstance(protothread, int)
            or not 0 <= protothread < 32
            or not isinstance(position, int)
            or not 0 <= position <= 0xFFFFFFFF
        ):
            raise ValueError("invalid breakpoint position")
        if not isinstance(condition, (bytes, bytearray, memoryview)):
            raise ValueError("invalid breakpoint condition/count")
        condition = bytes(condition)
        if (
            len(condition) > 64
            or not isinstance(count, int)
            or not 0 <= count <= 65535
            or not isinstance(log_only, bool)
        ):
            raise ValueError("invalid breakpoint condition/count")
        return self.request(
            "breakpoint",
            protothread=protothread,
            position=position,
            condition=bytes(condition),
            count=count,
            log_only=log_only,
        ).position

    def watchpoint(self, network, compare=0, value=0, action=1, capture=None):
        if (
            not isinstance(network, int)
            or not 0 <= network <= 65535
            or not isinstance(compare, int)
            or not 0 <= compare <= 3
            or not isinstance(action, int)
            or not 0 <= action <= 2
            or not isinstance(value, (int, float))
            or (compare and math.isnan(value))
        ):
            raise ValueError("invalid watchpoint")
        fields = dict(network=network, compare=compare, value=value, action=action)
        if action == 2:
            if not isinstance(capture, dict):
                raise ValueError("capture action requires capture parameters")
            # Use the same wire contract as Capture; firmware validates row readiness at the hit.
            params = dict(
                rows=0,
                analog=False,
                rate_hz=0,
                duration_ms=0,
                trigger_kind=0,
                trigger_row=0,
                trigger_level=0,
                pre_percent=20,
            )
            if set(capture) - set(params):
                raise ValueError("unknown capture parameter")
            params.update(capture)
            rows = params["rows"]
            rate = params["rate_hz"]
            duration = params["duration_ms"]
            analog = params["analog"]
            if (
                not isinstance(rows, int)
                or not 0 < rows <= 65535
                or not isinstance(rate, int)
                or not 0 < rate <= (10000 if analog else 1000000)
                or not isinstance(duration, int)
                or not 0 < duration <= 0xFFFFFFFF
                or not 0 < rate * duration // 1000 <= 262144
                or not 0 <= params["trigger_kind"] <= 4
                or not 0 <= params["pre_percent"] <= 100
                or (analog and rows & (rows - 1))
                or (
                    params["trigger_kind"]
                    and (
                        not 0 <= params["trigger_row"] < 16
                        or (
                            analog
                            and (
                                rows != 1 << params["trigger_row"]
                                or not math.isfinite(params["trigger_level"])
                                or not 0 <= params["trigger_level"] <= 3.1
                            )
                        )
                    )
                )
            ):
                raise ValueError("invalid watch capture parameters")
            fields["capture"] = params
        elif capture is not None:
            raise ValueError("capture parameters require capture action")
        reply = self.request("watchpoint", **fields)
        if (
            not 16 <= reply.watchpoint < 24
            or not reply.watch_generation
            or reply.position != reply.watchpoint
        ):
            raise RuntimeError("invalid watchpoint handle")
        return dict(watchpoint=reply.watchpoint, generation=reply.watch_generation)

    def remove_breakpoint(self, point_id):
        if not isinstance(point_id, int) or not 0 <= point_id < 24:
            raise ValueError("invalid debug point id")
        self.request("remove_breakpoint", id=point_id)

    def debug_control(self, command, protothread):
        if (
            command not in ("step", "resume", "pause")
            or not isinstance(protothread, int)
            or not 0 <= protothread < 32
        ):
            raise ValueError("invalid debug command/protothread")
        if hasattr(self, "stops"):
            self.stops.pop(protothread, None)
        return self.request(command, protothread=protothread)

    def wait_stopped(self, protothread, after, timeout=60, reason=None):
        if (
            not isinstance(protothread, int)
            or not 0 <= protothread < 32
            or not math.isfinite(timeout)
            or timeout <= 0
        ):
            raise ValueError("invalid stop wait")
        deadline = self.clock() + timeout
        while self.clock() < deadline:
            stop = getattr(self, "stops", {}).get(protothread)
            if (
                stop is not None
                and 0 < ((stop.sequence - after) & 0xFFFFFFFF) < 0x80000000
                and (reason is None or stop.reason == reason)
            ):
                return dict(
                    protothread=stop.protothread,
                    position=stop.position,
                    reason=stop.reason,
                    sequence=stop.sequence,
                )
            self.keepalive()
            self.receive()
        raise TimeoutError("no new stop event; program state must be checked before retrying")

    def read_variables(self, protothread, timeout=3):
        if (
            not isinstance(protothread, int)
            or not 0 <= protothread < 32
            or not math.isfinite(timeout)
            or timeout <= 0
        ):
            raise ValueError("invalid variable request")
        snapshot = 0
        offset = 0
        values = []
        identity = None
        result = None
        while offset < 256:
            page = self.request(
                "read_variables",
                expected="variables",
                timeout=timeout,
                protothread=protothread,
                snapshot=snapshot,
                offset=offset,
                count=32,
            )
            stack = list(page.stack)
            locals_ = list(page.locals)
            chunk = list(page.globals)
            meta = (
                page.snapshot,
                page.protothread,
                page.position,
                page.state,
                page.error_code,
                page.error_position,
                page.debug_flags,
                tuple(stack),
                tuple(locals_),
            )
            end = offset + min(32, 256 - offset)
            if (
                not page.snapshot
                or page.protothread != protothread
                or page.total_globals != 256
                or page.offset != offset
                or page.next_offset != end
                or len(chunk) != end - offset
                or page.last != (end == 256)
                or len(stack) > 32
                or len(locals_) != 16
                or (identity is not None and meta != identity)
            ):
                raise RuntimeError("invalid or changed variable snapshot; partial data discarded")
            if identity is None:
                identity = meta
                snapshot = page.snapshot
                result = dict(
                    snapshot=snapshot,
                    protothread=protothread,
                    position=page.position,
                    state=page.state,
                    error_code=page.error_code,
                    error_position=page.error_position,
                    debug_flags=page.debug_flags,
                    stack=stack,
                    locals=locals_,
                )
            values.extend(chunk)
            offset = end
        result["globals"] = values
        return result

    def recorder(self, networks=(), duration_s=0, start=True):
        if not start:
            return self.request("recorder", start=False, timeout=12)
        networks = tuple(networks)
        if (
            not 1 <= len(networks) <= 16
            or len(set(networks)) != len(networks)
            or any(not isinstance(n, int) or not 0 <= n <= 65535 for n in networks)
            or not isinstance(duration_s, int)
            or not 0 <= duration_s <= 0xFFFFFFFF
        ):
            raise ValueError("recorder needs 1..16 distinct network ids and a valid duration")
        return self.request(
            "recorder", networks=networks, duration_s=duration_s, start=True, timeout=12
        )

    def read_recorder(self, from_index=0, timeout=None):
        if timeout is None:
            timeout = 360 if self.board else 60
        if (
            not isinstance(from_index, int)
            or not 0 <= from_index <= 0xFFFFFFFF
            or not math.isfinite(timeout)
            or timeout <= 0
        ):
            raise ValueError("invalid recorder cursor or timeout")
        self.request("read_recorder", from_index=from_index)
        request = self.last_reply_id
        deadline = self.clock() + timeout
        data = bytearray()
        index = 0
        first = None
        seen = {}
        while self.clock() < deadline:
            self.keepalive()
            message = self.receive()
            if message is None or message.request_id != request:
                continue
            kind = message.WhichOneof("body")
            if kind == "result":
                if message.result.error:
                    raise RuntimeError(f"recorder aborted: 0x{message.result.error:04x}")
                continue
            if kind != "samples":
                raise RuntimeError("unexpected recorder reply; discard partial trace")
            block = message.samples
            signature = block.SerializeToString(deterministic=True)
            if block.index < index:
                if seen.get(block.index) == signature:
                    continue
                raise RuntimeError("conflicting duplicate recorder block; discard partial trace")
            if (
                block.watchpoint
                or block.watch_generation
                or block.capture_id != 0xFFFF
                or block.index != index
                or len(block.data) > 512
                or (not block.last and len(block.data) != 512)
                or (first is not None and block.trigger_sample != first)
            ):
                raise RuntimeError("invalid recorder block; discard partial trace")
            first = block.trigger_sample
            seen[index] = signature
            data.extend(block.data)
            index += 1
            if len(data) > 524288 // 12 * 12:
                raise RuntimeError("recorder exceeds ring capacity")
            if block.last:
                if len(data) % 12:
                    raise RuntimeError("incomplete recorder record")
                networks = set()
                for _, network, reserved, _ in struct.iter_unpack("<IHHI", data):
                    if reserved:
                        raise RuntimeError("invalid recorder record flags")
                    networks.add(network)
                return dict(
                    capture_id=0xFFFF,
                    first_index=first,
                    records=len(data) // 12,
                    record_bytes=12,
                    networks=sorted(networks),
                    data=bytes(data),
                )
        raise TimeoutError("recorder download timed out; partial trace discarded")

    def set_log_levels(self, levels):
        if len(levels) != 32 or any(level < 0 or level > 3 for level in levels):
            raise ValueError("log level table needs 32 values in 0..3")
        self.request("set_log_levels", levels=bytes(levels), timeout=12)

    def black_box(self):
        data = bytearray()
        offset = 0
        identity = None
        while True:
            page = self.request("read_black_box", expected="black_box", offset=offset, count=32)
            current = (
                page.generation,
                page.boot_count,
                page.reset_reason,
                page.cause,
                page.detail,
                page.isolation_confirmed,
                page.cleanup_error,
                page.total_records,
            )
            if identity is not None and current != identity:
                raise RuntimeError("black box changed while reading; discard partial snapshot")
            identity = current
            n = len(page.records) // 16
            if (
                len(page.records) % 16
                or len(page.records) > 512
                or page.total_records > 200
                or page.offset != offset
                or page.next_offset != offset + n
                or page.next_offset > page.total_records
                or (not n and offset < page.total_records)
            ):
                raise RuntimeError("invalid black-box page; discard partial snapshot")
            data.extend(page.records)
            offset = page.next_offset
            if offset == page.total_records:
                break
        names = (
            "generation",
            "boot_count",
            "reset_reason",
            "cause",
            "detail",
            "isolation_confirmed",
            "cleanup_error",
            "total_records",
        )
        result = dict(zip(names, identity))
        result["data"] = bytes(data)
        return result


def debug_command(client, line):
    """One command on an existing session; writes only a complete snapshot."""
    parser = argparse.ArgumentParser(prog="debug")
    commands = parser.add_subparsers(dest="command", required=True)
    bp = commands.add_parser("break")
    bp.add_argument("protothread", type=lambda x: int(x, 0))
    bp.add_argument("position", type=lambda x: int(x, 0))
    bp.add_argument("--condition-hex", default="")
    bp.add_argument("--count", type=int, default=0)
    bp.add_argument("--log-only", action="store_true")
    watch = commands.add_parser("watch")
    watch.add_argument("network", type=lambda x: int(x, 0))
    watch.add_argument("compare", choices=("changed", "gt", "lt", "eq"))
    watch.add_argument("value", type=float)
    watch.add_argument("action", choices=("pause", "log", "capture"))
    watch.add_argument("--rows", type=lambda x: int(x, 0))
    watch.add_argument("--analog", action="store_true")
    watch.add_argument("--rate-hz", type=int)
    watch.add_argument("--duration-ms", type=int)
    watch.add_argument("--trigger-kind", type=int, default=0)
    watch.add_argument("--trigger-row", type=int, default=0)
    watch.add_argument("--trigger-level", type=float, default=0)
    watch.add_argument("--pre-percent", type=int, default=20)
    commands.add_parser("remove").add_argument("id", type=lambda x: int(x, 0))
    for name in ("step", "resume", "pause"):
        command = commands.add_parser(name)
        command.add_argument("protothread", type=lambda x: int(x, 0))
        if name == "step":
            command.add_argument("--timeout", type=float, default=60)
    variables = commands.add_parser("vars")
    variables.add_argument("protothread", type=lambda x: int(x, 0))
    variables.add_argument("--output")
    for name in ("help", "quit", "exit"):
        commands.add_parser(name)
    args = parser.parse_args(shlex.split(line))
    if args.command in ("quit", "exit"):
        return False
    if args.command == "help":
        parser.print_help()
        return None
    if args.command == "break":
        return {
            "breakpoint_id": client.breakpoint(
                args.protothread,
                args.position,
                bytes.fromhex(args.condition_hex),
                args.count,
                args.log_only,
            )
        }
    if args.command == "watch":
        capture = None
        if args.action == "capture":
            capture = dict(
                rows=args.rows,
                analog=args.analog,
                rate_hz=args.rate_hz,
                duration_ms=args.duration_ms,
                trigger_kind=args.trigger_kind,
                trigger_row=args.trigger_row,
                trigger_level=args.trigger_level,
                pre_percent=args.pre_percent,
            )
        return client.watchpoint(
            args.network,
            ("changed", "gt", "lt", "eq").index(args.compare),
            args.value,
            ("pause", "log", "capture").index(args.action),
            capture,
        )
    if args.command == "remove":
        client.remove_breakpoint(args.id)
        return {"removed": args.id}
    if args.command in ("step", "resume", "pause"):
        if args.command == "step" and (not math.isfinite(args.timeout) or args.timeout <= 0):
            raise ValueError("invalid step timeout")
        reply = client.debug_control(args.command, args.protothread)
        if args.command == "step":
            return {
                "stopped_at": client.wait_stopped(args.protothread, reply.position, args.timeout)
            }
        return {args.command: args.protothread, "accepted": True}
    result = client.read_variables(args.protothread)
    if args.output:
        pathlib.Path(args.output).write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    return result


def debug_console(client, source=None):
    source = sys.stdin if source is None else source
    pending = queue.Queue(maxsize=16)

    def read_input():
        while True:
            line = source.readline()
            if not line:
                pending.put(None)
                return
            pending.put(line)
            if line.strip() in ("quit", "exit"):
                return

    threading.Thread(target=read_input, daemon=True).start()
    print(
        "Debug connected. Commands: break, remove, step, resume, pause, vars, help, quit.",
        flush=True,
    )
    while True:
        client.keepalive()
        client.receive()
        try:
            line = pending.get_nowait()
        except queue.Empty:
            continue
        if line is None:
            return
        if not line.strip():
            continue
        try:
            result = debug_command(client, line)
            if result is False:
                return
            if result is not None:
                print(json.dumps(result), flush=True)
        except SystemExit:
            pass  # argparse already prints help/usage; retain the session
        except (OSError, ValueError, RuntimeError) as error:
            print(str(error), file=sys.stderr, flush=True)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    connection = parser.add_mutually_exclusive_group(required=True)
    connection.add_argument("--port", help="physical USB serial port")
    connection.add_argument("--tcp", metavar="HOST", help="authenticated Wi-Fi Flow endpoint")
    connection.add_argument(
        "--ble", metavar="ADDRESS", help="BLE address, or macOS peripheral UUID"
    )
    parser.add_argument("--tcp-port", dest="connect_port", type=int, default=3333)
    parser.add_argument(
        "--gateway-uid",
        type=lambda text: int(text, 0),
        help="expected physical radio gateway UID",
    )
    parser.add_argument(
        "--pairing-stdin",
        action="store_true",
        help="read the32-hex pairing code from stdin instead of a hidden prompt",
    )
    parser.add_argument(
        "--connect-timeout",
        type=float,
        default=None,
        help="connection deadline: TCP8s, BLE30s",
    )
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument(
        "--board",
        type=lambda text: int(text, 0),
        default=0,
        help="remote board UID (decimal or 0x...), 0 selects the gateway",
    )
    parser.add_argument("--proto-dir", default="build/flow-python")
    sub = parser.add_subparsers(dest="command", required=True)
    load = sub.add_parser("load")
    load.add_argument("package")
    load.add_argument(
        "--start",
        action="store_true",
        help="activate the verified upload before closing this Flow session",
    )
    firmware = sub.add_parser(
        "firmware", help="upload a firmware image and reboot into a trial slot"
    )
    firmware.add_argument("image")
    firmware.add_argument("--hardware", default="backbone")
    firmware.add_argument("--version", default="")
    firmware.add_argument(
        "--targets",
        type=lambda text: int(text, 0),
        nargs="+",
        help="complete explicit UID plan; USB gateway is updated last when included",
    )
    sub.add_parser("start")
    sub.add_parser("stop", help="stop the selected board’s active program")
    delete = sub.add_parser("delete", help="remove programs from the selected board")
    delete.add_argument("--confirm", action="store_true", required=True)
    sub.add_parser("status", help="read program, board and runtime state")
    sub.add_parser(
        "program-identity",
        help="read the actual VM image and separate staging evidence",
    )
    sub.add_parser("loader-safety", help="read loader permission and confirmed transfer prefix")
    bench = sub.add_parser("loader-safety-control", help="explicit USB bench interlock only")
    bench.add_argument("action", choices=("revoke", "rearm"))
    bench.add_argument("--confirm", action="store_true", required=True)
    sub.add_parser("info", help="read identity and detected optional matrix/reference capabilities")
    sub.add_parser("radio-status")
    radio_wifi = sub.add_parser("radio-wifi", help="start Wi-Fi via the physical USB owner")
    radio_wifi.add_argument("--ssid", required=True)
    radio_wifi.add_argument("--station", action="store_true")
    radio_wifi.add_argument("--tcp-port", type=int, default=3333)
    radio_wifi.add_argument(
        "--password-stdin",
        action="store_true",
        help="read password from standard input instead of a hidden prompt",
    )
    sub.add_parser("radio-ble")
    sub.add_parser("radio-stop")
    sub.add_parser("radio-pair")
    sub.add_parser("radio-revoke")
    sub.add_parser("rows", help="read the selected board’s sixteen rows without changing hardware")
    row_change = sub.add_parser(
        "set-rows", help="configure rows in Idle/Standby and wait for readback"
    )
    row_change.add_argument(
        "changes",
        nargs="+",
        metavar="ROW:MODE",
        help="mode: free, power, ground, input, output, net",
    )
    topology = sub.add_parser(
        "topology-apply",
        aliases=["topology"],
        help="validate and apply a complete JSON topology",
    )
    topology.add_argument("path")
    topology.add_argument("--timeout", type=float, default=5)
    topology.add_argument("--transaction", type=lambda text: int(text, 0))
    status = sub.add_parser(
        "topology-status", help="inspect a topology transaction in this Flow session"
    )
    status.add_argument("transaction", type=lambda text: int(text, 0))
    status.add_argument("--timeout", type=float, default=5)
    difference = sub.add_parser(
        "topology-diff",
        help="read a complete frozen comparison of expected and present boards",
    )
    difference.add_argument("--output")
    difference.add_argument("--timeout", type=float, default=3)
    sub.add_parser("logs")
    inventory = sub.add_parser("boards", help="read a complete frozen board inventory")
    inventory.add_argument("--output")
    inventory.add_argument("--timeout", type=float, default=3)
    sub.add_parser("debug", help="interactive debug commands in one USB session")
    breakpoint = sub.add_parser(
        "breakpoint", help="set a breakpoint and keep the debug connection open"
    )
    breakpoint.add_argument("protothread", type=int, choices=range(32))
    breakpoint.add_argument("position", type=lambda text: int(text, 0))
    breakpoint.add_argument(
        "--condition-hex",
        default="",
        help="read-only expression bytecode, at most 64 bytes",
    )
    breakpoint.add_argument(
        "--count",
        type=int,
        default=0,
        help="act on the Nth true visit and later; 0/1 means first",
    )
    breakpoint.add_argument("--log-only", action="store_true")
    recorder = sub.add_parser("recorder-start")
    recorder.add_argument("networks", nargs="+", type=lambda text: int(text, 0))
    recorder.add_argument("--duration-s", type=int, default=0)
    sub.add_parser("recorder-stop")
    read_recorder = sub.add_parser("recorder-read")
    read_recorder.add_argument("--from-index", type=lambda text: int(text, 0), default=0)
    read_recorder.add_argument(
        "--timeout", type=float, help="seconds; default 60 locally, 360 over CAN"
    )
    read_recorder.add_argument("--output", required=True)
    log_levels = sub.add_parser("log-levels")
    log_levels.add_argument("slot", type=lambda text: int(text, 0), choices=range(32))
    log_levels.add_argument("level", choices=["error", "warning", "info", "debug"])
    sub.add_parser("black-box").add_argument(
        "--output", required=True, help="raw 16-byte LogRecord file"
    )
    sub.add_parser("setting-read").add_argument("key", type=lambda text: int(text, 0))
    setting_write = sub.add_parser("setting-write")
    setting_write.add_argument("key", type=lambda text: int(text, 0))
    setting_write.add_argument("hex_value", help="little-endian bytes in hexadecimal")
    sub.add_parser("exit-safe").add_argument("--confirm", action="store_true", required=True)
    sub.add_parser("factory-reset").add_argument("--confirm", action="store_true", required=True)
    subscribe = sub.add_parser("subscribe")
    subscribe.add_argument("topic", type=lambda text: int(text, 0))
    subscribe.add_argument("--rate", type=int, default=10)
    capture = sub.add_parser("capture")
    capture.add_argument("rows", type=lambda text: int(text, 0), help="row bitmask")
    capture.add_argument("--analog", action="store_true")
    capture.add_argument("--rate", type=int, required=True)
    capture.add_argument("--duration-ms", type=int, required=True)
    capture.add_argument(
        "--trigger",
        choices=["none", "rising", "falling", "high", "low"],
        default="none",
    )
    capture.add_argument("--trigger-row", type=int, default=0)
    capture.add_argument("--level", type=float, default=0, help="analog threshold in volts")
    capture.add_argument("--pre-percent", type=int, default=20)
    capture.add_argument(
        "--timeout",
        type=float,
        help="seconds; default covers acquisition and selected transport",
    )
    capture.add_argument("--output", required=True, help="raw little-endian uint16 file")
    # Accept a board selector before or after a subcommand. Alias entries share
    # one parser, and SUPPRESS preserves a selector already supplied globally.
    for command_parser in {id(item): item for item in sub.choices.values()}.values():
        command_parser.add_argument(
            "--board",
            type=lambda text: int(text, 0),
            default=argparse.SUPPRESS,
            help="remote board UID, or 0 for the gateway",
        )
    args = parser.parse_args(argv)
    if not 0 <= args.board <= 0xFFFFFFFFFFFFFFFF:
        parser.error("--board must be an unsigned 64-bit UID")
    if args.command == "firmware" and args.targets:
        if args.board:
            parser.error("use either --board or --targets for a firmware update")
        if (
            len(args.targets) > 32
            or len(set(args.targets)) != len(args.targets)
            or any(not 0 < uid <= 0xFFFFFFFFFFFFFFFF for uid in args.targets)
        ):
            parser.error("--targets requires at most 32 distinct nonzero UIDs")
    if args.command.startswith("radio-") and args.board:
        parser.error("radio control requires the local physical USB owner")
    pairing_code = None
    if args.tcp or args.ble:
        if args.connect_timeout is None:
            args.connect_timeout = 30 if args.ble else 8
        if args.command.startswith("radio-"):
            parser.error("radio management requires physical USB")
        if args.command == "topology-status":
            parser.error("radio topology status requires the existing Client session")
        if (
            args.gateway_uid is None
            or not 0 < args.gateway_uid <= 0xFFFFFFFFFFFFFFFF
            or not 1 <= args.connect_port <= 65535
            or not math.isfinite(args.connect_timeout)
            or args.connect_timeout <= 0
        ):
            parser.error("radio requires a valid expected gateway UID, port and connection timeout")
        import getpass

        entered = (
            sys.stdin.readline().rstrip("\r\n")
            if args.pairing_stdin
            else getpass.getpass("Radio pairing code: ")
        )
        if not re.fullmatch(r"[0-9a-fA-F]{32}", entered):
            parser.error("pairing code must contain exactly32 hex digits")
        pairing_code = bytes.fromhex(entered)
        entered = None
    elif args.gateway_uid is not None or args.pairing_stdin:
        parser.error("radio credentials require --tcp or --ble")
    radio_password = None
    if args.command == "radio-wifi":
        if (
            not 1 <= args.tcp_port <= 65535
            or not 1 <= len(args.ssid.encode("utf-8")) <= 32
            or "\x00" in args.ssid
        ):
            parser.error("invalid Wi-Fi SSID or TCP port")
        import getpass

        radio_password = (
            sys.stdin.readline().rstrip("\r\n")
            if args.password_stdin
            else getpass.getpass("Wi-Fi password: ")
        )
        if "\x00" in radio_password or not 8 <= len(radio_password.encode("utf-8")) <= 63:
            parser.error("Wi-Fi password must contain 8..63 bytes")
    sys.path.insert(0, str(pathlib.Path(args.proto_dir).resolve()))
    proto = importlib.import_module("flow_pb2")
    with contextlib.ExitStack() as stack:
        if args.ble:
            from radio_pairing import ble_passkey

            print(
                "BLE pairing PIN: " + ble_passkey(pairing_code, args.gateway_uid),
                file=sys.stderr,
                flush=True,
            )
            client = stack.enter_context(
                Client.connect_ble(
                    args.ble,
                    proto,
                    args.gateway_uid,
                    pairing_code,
                    timeout=args.connect_timeout,
                    board=args.board,
                )
            )
            pairing_code = None
        elif args.tcp:
            client = stack.enter_context(
                Client.connect_tcp(
                    args.tcp,
                    args.connect_port,
                    proto,
                    args.gateway_uid,
                    pairing_code,
                    timeout=args.connect_timeout,
                    board=args.board,
                )
            )
            pairing_code = None
        else:
            import serial

            port = stack.enter_context(
                serial.Serial(args.port, args.baud, timeout=0.05, write_timeout=3)
            )
            client = Client(port, proto, board=args.board)
        # A fresh Hello invalidates session-scoped topology transactions. A
        # status query must inspect the existing session, or report its loss.
        if args.command == "firmware":
            client.hello(gateway_only=True)
        elif args.command != "topology-status":
            client.hello()
        if args.command.startswith("radio-"):
            action = args.command[6:]
            fields = (
                dict(
                    ssid=args.ssid,
                    password=radio_password,
                    station=args.station,
                    port=args.tcp_port,
                )
                if action == "wifi"
                else {}
            )
            result = client.radio_control(action, **fields)
            if action == "pair":
                result["pairing_code"] = result["pairing_code"].hex()
            result["board"] = f"0x{result['board']:016x}"
            print(json.dumps(result))
        elif args.command == "set-rows":
            changes = []
            for change in args.changes:
                try:
                    row, mode = change.split(":")
                    changes.append((int(row, 0), mode))
                except ValueError:
                    raise ValueError("use ROW:MODE for each row change") from None
            client.set_rows(changes)
            print("Rows configured and readback confirmed.")
        elif args.command == "rows":
            print(
                json.dumps(
                    {
                        "board": f"0x{client.board or client.local_uid:016x}",
                        "rows": client.read_rows(),
                    },
                    allow_nan=False,
                )
            )
        elif args.command == "info":
            print(
                json.dumps(
                    {
                        "board": f"0x{client.board or client.local_uid:016x}",
                        "optional_hardware": client.optional_features,
                    }
                ),
                flush=True,
            )
        elif args.command == "status":
            print(json.dumps({"status": client.status()}), flush=True)
        elif args.command == "loader-safety":
            from google.protobuf.json_format import MessageToDict

            print(
                json.dumps(MessageToDict(client.loader_safety(), preserving_proto_field_name=True))
            )
        elif args.command == "loader-safety-control":
            client.loader_safety_control(args.action == "revoke")
            print("Loader Safety interlock updated; no transfer resumed")
        elif args.command == "program-identity":
            from google.protobuf.json_format import MessageToDict

            print(
                json.dumps(
                    MessageToDict(client.program_identity(), preserving_proto_field_name=True)
                ),
                flush=True,
            )
        elif args.command == "load":
            client.load(args.package)
            if args.start:
                client.request("start", timeout=12)
                print("Package loaded and program started.")
            else:
                print(
                    "Package verified. Reload with load --start to activate it in one Flow session."
                )
        elif args.command == "firmware":
            outcome = client.firmware(args.image, args.hardware, args.version, boards=args.targets)
            if outcome["gateway_trial_selected"]:
                print(
                    "Remote updates confirmed; USB gateway image selected for trial boot and restart."
                    if outcome["remote_confirmed"]
                    else "Firmware verified and selected for trial boot; board is restarting."
                )
            else:
                print("Requested remote firmware updates confirmed.")
        elif args.command in ("topology-apply", "topology"):
            value = json.loads(pathlib.Path(args.path).read_text(encoding="utf-8"))
            print(json.dumps(client.apply_topology(value, args.timeout, args.transaction)))
        elif args.command == "topology-status":
            reply = client.topology_status(args.transaction, args.timeout)
            print(
                json.dumps(
                    dict(
                        transaction=reply.transaction,
                        state=reply.state,
                        version=reply.version,
                        next_index=reply.next_index,
                        checksum=reply.checksum,
                    )
                )
            )
        elif args.command == "topology-diff":
            difference = client.topology_diff(args.timeout)
            if args.output:
                pathlib.Path(args.output).write_text(
                    json.dumps(difference, indent=2) + "\n", encoding="utf-8"
                )
            print(json.dumps(difference))
        elif args.command == "boards":
            inventory = client.boards(args.timeout)
            if args.output:
                pathlib.Path(args.output).write_text(
                    json.dumps(inventory, indent=2) + "\n", encoding="utf-8"
                )
            print(json.dumps(inventory))
        elif args.command == "start":
            client.request("start", timeout=12)
            print("Program started.")
        elif args.command == "stop":
            client.request("stop", timeout=12)
            print("Program stopped.")
        elif args.command == "delete":
            client.request("delete", confirm=args.confirm, timeout=12)
            print("Programs removed.")
        elif args.command == "recorder-start":
            client.recorder(args.networks, args.duration_s)
            print("Signal recorder started.")
        elif args.command == "recorder-stop":
            client.recorder(start=False)
            print("Signal recorder stopped.")
        elif args.command == "recorder-read":
            record = client.read_recorder(args.from_index, args.timeout)
            pathlib.Path(args.output).write_bytes(record.pop("data"))
            record["output"] = args.output
            print(json.dumps(record))
        elif args.command == "debug":
            debug_console(client)
        elif args.command == "breakpoint":
            point_id = client.breakpoint(
                args.protothread,
                args.position,
                bytes.fromhex(args.condition_hex),
                args.count,
                args.log_only,
            )
            print(json.dumps({"breakpoint_id": point_id, "connected": True}), flush=True)
            while True:
                client.keepalive()
                client.receive()
        elif args.command == "logs":
            while True:
                client.keepalive()
                client.receive()
        elif args.command == "log-levels":
            levels = bytearray(client.read_setting(0x0030))
            if len(levels) != 32:
                raise RuntimeError("invalid saved log-level table")
            levels[args.slot] = ["error", "warning", "info", "debug"].index(args.level)
            client.set_log_levels(levels)
            print("Log levels saved and applied.")
        elif args.command == "black-box":
            record = client.black_box()
            pathlib.Path(args.output).write_bytes(record.pop("data"))
            record["output"] = args.output
            print(json.dumps(record))
        elif args.command == "setting-read":
            print(client.read_setting(args.key).hex())
        elif args.command == "setting-write":
            client.write_setting(args.key, bytes.fromhex(args.hex_value))
            print("Setting applied and saved.")
        elif args.command == "exit-safe":
            client.request("exit_safe_mode", confirm=args.confirm)
            print("Safe mode acknowledged; user program remains stopped.")
        elif args.command == "factory-reset":
            client.request("factory_reset", confirm=args.confirm, timeout=12)
            print("Factory reset completed; board restarting.")
        elif args.command == "capture":
            record = client.capture(
                args.rows,
                args.analog,
                args.rate,
                args.duration_ms,
                ["none", "rising", "falling", "high", "low"].index(args.trigger),
                args.trigger_row,
                args.level,
                args.pre_percent,
                args.timeout,
            )
            payload = record.pop("data")
            pathlib.Path(args.output).write_bytes(payload)
            record["output"] = args.output
            print(json.dumps(record))
        else:
            if not 0 <= args.topic <= 65535 or not 1 <= args.rate <= 1000:
                raise ValueError("topic must be 0..65535; rate must be 1..1000")
            client.request(
                "subscribe",
                network=args.topic,
                max_rate_hz=args.rate,
                threshold=float("nan"),
            )
            while True:
                client.keepalive()
                client.receive()
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except KeyboardInterrupt:
        pass
    except (OSError, ValueError, RuntimeError, ImportError) as error:
        print(str(error), file=sys.stderr)
        sys.exit(1)
