"""DRV-01: Python/C codec interoperability and upload request sequencing."""

import array
import collections
import contextlib
import io
import json
import pathlib
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest import mock
import types
import zlib

PEER = sys.argv.pop(1)
sys.path.insert(0, sys.argv.pop(1))
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / "tools"))
import flow_pb2 as pb
import flow_cli as cli


class Transport:
    def __init__(self):
        self.incoming = collections.deque()
        self.messages = []
        self.bad_ack = False
        self.setting_key_offset = 0

    def write(self, packet):
        # Every outgoing Python request is decoded and re-encoded by actual C.
        packet = subprocess.check_output([PEER], input=packet)
        message = pb.Frame.FromString(cli.unframe(packet[:-1]))
        self.messages.append(message)
        kind = message.WhichOneof("body")
        reply = pb.Frame(request_id=message.request_id)
        if kind == "hello":
            reply.info.protocol_version = 1
        elif kind in ("load_chunk", "firmware_chunk"):
            chunk = getattr(message, kind)
            assert zlib.crc32(chunk.data) == chunk.crc32
            reply.ack.next_index = chunk.index + (2 if self.bad_ack else 1)
        elif kind == "status":
            reply.status.program_state = 2
            reply.status.board_mode = 1
            reply.status.running.extend([4, 7])
            reply.status.cpu_load = 0.25
        elif kind == "radio_control":
            reply.radio_control.action = message.radio_control.action
            reply.radio_control.board = 7
            reply.radio_control.enabled = message.radio_control.action in (1, 2)
            if message.radio_control.action == 4:
                reply.radio_control.paired = True
                reply.radio_control.pairing_code = bytes(range(16))
        elif kind == "read_setting":
            reply.read_setting.key = message.read_setting.key + self.setting_key_offset
            reply.read_setting.value = b"\x0a"
        elif kind == "ping":
            reply.pong.time_us = 42
        else:
            reply.result.ok = True
        if kind == "step":
            reply.result.position = 17
        self.incoming.extend(cli.frame(reply.SerializeToString()))
        if kind == "step":
            stop = pb.Frame()
            stop.stopped_at.protothread = message.step.protothread
            stop.stopped_at.position = 5
            stop.stopped_at.reason = 1
            stop.stopped_at.sequence = 18
            self.incoming.extend(cli.frame(stop.SerializeToString()))
        return len(packet)

    def read(self, size):
        return bytes([self.incoming.popleft()]) if self.incoming else b""


class FirmwareTests(unittest.TestCase):
    def test_firmware_chunks_metadata_and_hash_cross_c_codec(self):
        import hashlib

        data = bytes(range(256)) * 4 + b"x"
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp) / "firmware.bin"
            path.write_bytes(data)
            transport = Transport()
            cli.Client(transport, pb).firmware(path, "backbone", "1.2.3")
        self.assertEqual(
            ["firmware_begin"] + ["firmware_chunk"] * 3 + ["firmware_end"],
            [m.WhichOneof("body") for m in transport.messages],
        )
        begin = transport.messages[0].firmware_begin
        self.assertEqual(len(data), begin.total_size)
        self.assertEqual(hashlib.sha256(data).digest(), begin.sha256)
        self.assertEqual("backbone", begin.hardware)
        self.assertEqual("1.2.3", begin.version)
        self.assertEqual(data, b"".join(m.firmware_chunk.data for m in transport.messages[1:-1]))

    def test_firmware_bad_ack_stops_before_end(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp) / "firmware.bin"
            path.write_bytes(b"x" * 1024)
            transport = Transport()
            transport.bad_ack = True
            with self.assertRaises(RuntimeError):
                cli.Client(transport, pb).firmware(path, "backbone")
            self.assertEqual(
                ["firmware_begin", "firmware_chunk"],
                [m.WhichOneof("body") for m in transport.messages],
            )

    def test_firmware_invalid_metadata_and_size_send_nothing(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp) / "firmware.bin"
            for data, hardware, version in (
                (b"", "backbone", ""),
                (b"x" * (1536 * 1024 + 1), "backbone", ""),
                (b"x", "bad\x00name", ""),
                (b"x", "backbone", "x" * 16),
            ):
                path.write_bytes(data)
                transport = Transport()
                with self.assertRaises(ValueError):
                    cli.Client(transport, pb).firmware(path, hardware, version)
                self.assertEqual([], transport.messages)


class FirmwarePlanTests(unittest.TestCase):
    def test_selected_gateway_uid_is_reported_as_local_trial(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp) / "new.bin"
            path.write_bytes(b"firmware")
            transport = Transport()
            client = cli.Client(transport, pb, board=100)
            client.local_uid = 100
            result = client.firmware(path, "backbone")
        self.assertEqual({"remote_confirmed": 0, "gateway_trial_selected": True}, result)
        self.assertEqual(100, transport.messages[0].target_board)

    def test_complete_plan_fits_c_codec_with_32_full_width_uids(self):
        targets = [0xFFFFFFFFFFFFFFFF - i for i in range(32)]
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp) / "new.bin"
            path.write_bytes(b"firmware")
            transport = Transport()
            client = cli.Client(transport, pb)
            client.local_uid = targets[0]
            result = client.firmware(path, "backbone", boards=targets)
        begin = transport.messages[0]
        self.assertEqual(targets, list(begin.firmware_begin.boards))
        self.assertEqual(0, begin.target_board)
        self.assertEqual({"remote_confirmed": 31, "gateway_trial_selected": True}, result)

    def test_invalid_or_ambiguous_plan_sends_no_firmware_data(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp) / "new.bin"
            path.write_bytes(b"x")
            for targets in ([0], [1, 1], [True], [1 << 64], list(range(1, 34))):
                transport = Transport()
                with self.assertRaises(ValueError):
                    cli.Client(transport, pb).firmware(path, "backbone", boards=targets)
                self.assertEqual([], transport.messages)
            transport = Transport()
            with self.assertRaises(ValueError):
                cli.Client(transport, pb, board=111).firmware(path, "backbone", boards=[111])
            self.assertEqual([], transport.messages)

    def test_gateway_only_handshake_does_not_contact_remote_flow_protocol(self):
        transport = RemoteTransport()
        client = cli.Client(transport, pb, board=111, notify=lambda m: None)
        self.assertEqual(100, client.hello(gateway_only=True).unique_id)
        self.assertEqual([0], [m.target_board for m in transport.messages])
        self.assertEqual(111, client.board)


class BlackBoxTransport(Transport):
    def __init__(self, mode="ok"):
        super().__init__()
        self.mode = mode
        self.payload = b"".join(struct.pack("<IHBBii", n, 0x8001, 1, 2, n, -n) for n in range(200))

    def write(self, packet):
        canonical = subprocess.check_output([PEER], input=packet)
        request = pb.Frame.FromString(cli.unframe(canonical[:-1]))
        if request.WhichOneof("body") != "read_black_box":
            return super().write(packet)
        self.messages.append(request)
        offset = request.read_black_box.offset
        reply = pb.Frame(request_id=request.request_id)
        b = reply.black_box
        b.records = self.payload[offset * 16 : (offset + 32) * 16]
        b.offset = offset
        b.total_records = 200
        b.next_offset = offset + len(b.records) // 16
        b.generation = 7
        b.boot_count = 123
        b.reset_reason = 1
        b.cause = 0x0D04
        b.detail = -1
        b.isolation_confirmed = True
        if self.mode == "gap":
            b.offset += 1
        if self.mode == "identity" and offset:
            b.generation += 1
        if self.mode == "short":
            b.records = b"x"
        if self.mode == "empty":
            b.records = b""
            b.next_offset = offset
        if self.mode == "total":
            b.total_records = 201
        # Both directions cross the actual C protobuf/COBS codec.
        self.incoming.extend(
            subprocess.check_output([PEER], input=cli.frame(reply.SerializeToString()))
        )
        return len(packet)


class RecorderTransport(Transport):
    def __init__(self, mode="ok"):
        super().__init__()
        self.mode = mode
        self.payload = b"".join(
            struct.pack("<IHHI", n * 10, 0x200 + n % 3, 0, n * 7) for n in range(123)
        )
        if mode == "empty":
            self.payload = b""
        if mode == "reserved":
            self.payload = self.payload[:6] + b"\x01\x00" + self.payload[8:]

    def write(self, packet):
        canonical = subprocess.check_output([PEER], input=packet)
        request = pb.Frame.FromString(cli.unframe(canonical[:-1]))
        if request.WhichOneof("body") != "read_recorder":
            return super().write(packet)
        self.messages.append(request)

        def append(reply):
            if reply.WhichOneof("body") == "samples":
                reply.target_board = request.target_board
            self.incoming.extend(
                subprocess.check_output([PEER], input=cli.frame(reply.SerializeToString()))
            )

        reply = pb.Frame(request_id=request.request_id)
        reply.result.ok = True
        append(reply)
        if self.mode == "silent":
            return len(packet)
        offsets = list(range(0, len(self.payload), 512)) or [0]
        for index, offset in enumerate(offsets):
            reply = pb.Frame(request_id=request.request_id)
            b = reply.samples
            b.capture_id = 0xFFFF
            b.index = index
            b.trigger_sample = request.read_recorder.from_index
            b.data = self.payload[offset : offset + 512]
            b.last = index == len(offsets) - 1
            if self.mode == "gap" and index:
                b.index += 1
            if self.mode == "capture":
                b.capture_id = 42
            if self.mode == "identity" and index:
                b.trigger_sample += 1
            if self.mode == "short" and not b.last:
                b.data = b.data[:-1]
            if self.mode == "tail" and b.last:
                b.data = b.data[:-1]
            append(reply)
            if index == 0 and self.mode in ("duplicate", "conflict", "metadata"):
                duplicate = pb.Frame()
                duplicate.CopyFrom(reply)
                if self.mode == "conflict":
                    duplicate.samples.data = (
                        bytes([duplicate.samples.data[0] ^ 1]) + duplicate.samples.data[1:]
                    )
                if self.mode == "metadata":
                    duplicate.samples.watch_generation = 1
                append(duplicate)
        return len(packet)


class CaptureTransport(Transport):
    def __init__(self, mode="ok"):
        super().__init__()
        self.mode = mode
        self.payload = struct.pack("<300H", *([0] * 60 + [4] * 240))

    def write(self, packet):
        size = super().write(packet)
        request = self.messages[-1]
        if request.WhichOneof("body") != "capture":
            return size

        def append(message):
            if message.WhichOneof("body") == "samples":
                message.target_board = request.target_board
            canonical = subprocess.check_output(
                [PEER], input=cli.frame(message.SerializeToString())
            )
            self.incoming.extend(canonical)

        stale = pb.Frame(request_id=request.request_id ^ 0x80000000)
        stale.samples.capture_id = 999
        stale.samples.data = b"xx"
        append(stale)
        if self.mode == "silent":
            return size
        if self.mode == "abort":
            error = pb.Frame(request_id=request.request_id)
            error.result.error = 0x0402
            append(error)
            return size
        for index, offset in enumerate(range(0, len(self.payload), 512)):
            message = pb.Frame(request_id=request.request_id)
            message.samples.capture_id = 17 if self.mode != "identity" or index == 0 else 18
            message.samples.index = index if self.mode != "gap" or index == 0 else 3
            message.samples.trigger_sample = 60 if self.mode != "trigger" else 61
            message.samples.data = self.payload[offset : offset + 512]
            message.samples.last = offset + 512 >= len(self.payload)
            if self.mode == "short" and message.samples.last:
                message.samples.data = message.samples.data[:-2]
            append(message)
            if index == 0 and self.mode in ("duplicate", "conflict", "metadata"):
                duplicate = pb.Frame()
                duplicate.CopyFrom(message)
                if self.mode == "conflict":
                    duplicate.samples.data = (
                        bytes([duplicate.samples.data[0] ^ 1]) + duplicate.samples.data[1:]
                    )
                if self.mode == "metadata":
                    duplicate.samples.watch_generation = 1
                append(duplicate)
        return size


class ClientTests(unittest.TestCase):
    def test_stop_delete_roundtrip_through_c_codec_and_preserve_target(self):
        for board in (0, 4098):
            with self.subTest(board=board):
                transport = Transport()
                client = cli.Client(transport, pb, board=board, notify=lambda m: None)
                client.request("stop")
                client.request("delete", confirm=True)
                self.assertEqual(
                    ["stop", "delete"], [m.WhichOneof("body") for m in transport.messages]
                )
                self.assertTrue(transport.messages[1].delete.confirm)
                self.assertEqual([board, board], [m.target_board for m in transport.messages])

    def test_settings_requests_roundtrip_through_c_codec(self):
        transport = Transport()
        client = cli.Client(transport, pb, notify=lambda m: None)
        self.assertEqual(client.read_setting(0x20), b"\x0a")
        client.write_setting(0x20, b"\x14")
        client.request("factory_reset", confirm=True)
        self.assertEqual(
            [m.WhichOneof("body") for m in transport.messages],
            ["read_setting", "write_setting", "factory_reset"],
        )
        self.assertEqual(transport.messages[1].write_setting.value, b"\x14")
        self.assertTrue(transport.messages[2].factory_reset.confirm)

    def test_settings_validate_boundaries_and_reply_identity(self):
        transport = Transport()
        client = cli.Client(transport, pb, notify=lambda m: None)
        with self.assertRaises(ValueError):
            client.read_setting(65536)
        with self.assertRaises(ValueError):
            client.write_setting(0x20, bytes(33))
        self.assertEqual(transport.messages, [])
        transport.setting_key_offset = 1
        with self.assertRaisesRegex(RuntimeError, "key mismatch"):
            client.read_setting(0x20)

    def test_capture_reassembles_c_encoded_frames_and_ignores_stale_request(self):
        transport = CaptureTransport()
        client = cli.Client(transport, pb, notify=lambda m: None)
        record = client.capture(4, False, 1000, 300, 1, 2, 0, 20)
        self.assertEqual(record["data"], transport.payload)
        self.assertEqual(
            (record["capture_id"], record["trigger_sample"], record["samples"]), (17, 60, 300)
        )

    def test_capture_rejects_missing_or_inconsistent_blocks(self):
        for mode in ["gap", "identity", "trigger", "short", "abort"]:
            with self.subTest(mode=mode):
                client = cli.Client(CaptureTransport(mode), pb, notify=lambda m: None)
                with self.assertRaises(RuntimeError):
                    client.capture(4, False, 1000, 300, 1, 2, 0, 20)

    def test_capture_timeout_discards_unfinished_record(self):
        client = cli.Client(CaptureTransport("silent"), pb, notify=lambda m: None)
        with self.assertRaises(TimeoutError):
            client.capture(4, False, 1000, 300, 1, 2, 0, 20, timeout=0.01)

    def test_capture_rejects_invalid_size_before_sending(self):
        transport = CaptureTransport()
        client = cli.Client(transport, pb, notify=lambda m: None)
        with self.assertRaises(ValueError):
            client.capture(4, False, 1000000, 1000)
        self.assertEqual(transport.messages, [])

    def test_multichunk_upload_and_subscribe(self):
        transport = Transport()
        client = cli.Client(transport, pb, notify=lambda m: None)
        client.hello()
        body = bytes(range(256)) * 4
        package = b"SBBP" + struct.pack("<BBHII", 1, 0, 1, 16 + len(body), zlib.crc32(body)) + body
        with tempfile.TemporaryDirectory() as d:
            path = pathlib.Path(d) / "sensor.sbp"
            path.write_bytes(package)
            client.load(path)
        client.request("start")
        client.request("subscribe", network=512, max_rate_hz=10, threshold=float("nan"))
        self.assertEqual(
            [m.WhichOneof("body") for m in transport.messages],
            [
                "hello",
                "load_begin",
                "load_chunk",
                "load_chunk",
                "load_chunk",
                "load_end",
                "start",
                "subscribe",
            ],
        )
        self.assertEqual(
            b"".join(m.load_chunk.data for m in transport.messages if m.HasField("load_chunk")),
            package,
        )

    def test_bad_ack_stops_upload(self):
        transport = Transport()
        transport.bad_ack = True
        client = cli.Client(transport, pb, notify=lambda m: None)
        with tempfile.TemporaryDirectory() as d:
            body = bytes(80)
            data = b"SBBP" + struct.pack("<BBHII", 1, 0, 1, 96, zlib.crc32(body)) + body
            path = pathlib.Path(d) / "a.sbp"
            path.write_bytes(data)
            with self.assertRaisesRegex(RuntimeError, "acknowledgment"):
                client.load(path)
        self.assertNotIn("load_end", [m.WhichOneof("body") for m in transport.messages])

    def test_malformed_crc_and_stream_resynchronization(self):
        transport = Transport()
        observed = []
        client = cli.Client(transport, pb, notify=observed.append)
        value = pb.Frame()
        value.values.items.add(network=512, real_value=-10.125, time_us=123)
        transport.incoming.extend(
            b"bad\0" + bytes([1]) * 700 + b"\0" + cli.frame(value.SerializeToString())
        )
        while transport.incoming:
            client.receive()
        self.assertEqual(len(observed), 1)
        self.assertEqual(observed[0].values.items[0].real_value, -10.125)
        with self.assertRaises(ValueError):
            cli.unframe(b"\x02\x01")

    def test_keepalive_during_async_start(self):
        now = [0.0]
        transport = Transport()
        client = cli.Client(transport, pb, clock=lambda: now[0])
        now[0] = 1.01
        client.keepalive()
        self.assertEqual(transport.messages[-1].WhichOneof("body"), "ping")
        client.keepalive()
        self.assertEqual(len(transport.messages), 1)


class RecorderClientTests(unittest.TestCase):
    def test_control_and_download_cross_the_c_codec(self):
        transport = RecorderTransport()
        client = cli.Client(transport, pb, notify=lambda m: None)
        client.recorder([0x200, 0x201, 0x202], 60)
        self.assertTrue(transport.messages[-1].recorder.start)
        client.recorder(start=False)
        self.assertFalse(transport.messages[-1].recorder.start)
        record = client.read_recorder(17)
        self.assertEqual(record["data"], transport.payload)
        self.assertEqual(
            (record["first_index"], record["records"], record["record_bytes"]), (17, 123, 12)
        )
        self.assertEqual(record["networks"], [0x200, 0x201, 0x202])

    def test_rejects_malformed_and_changed_download_blocks(self):
        for mode in ("gap", "capture", "identity", "short", "tail", "reserved"):
            with self.subTest(mode=mode):
                client = cli.Client(RecorderTransport(mode), pb, notify=lambda m: None)
                with self.assertRaises(RuntimeError):
                    client.read_recorder()

    def test_empty_and_timed_out_download(self):
        client = cli.Client(RecorderTransport("empty"), pb, notify=lambda m: None)
        self.assertEqual(client.read_recorder()["records"], 0)
        client = cli.Client(RecorderTransport("silent"), pb, notify=lambda m: None)
        with self.assertRaises(TimeoutError):
            client.read_recorder(timeout=0.01)

    def test_invalid_configuration_does_not_send(self):
        transport = RecorderTransport()
        client = cli.Client(transport, pb, notify=lambda m: None)
        for networks, duration in (
            ([], 0),
            ([0x200, 0x200], 0),
            ([65536], 0),
            ([1], -1),
            (list(range(17)), 0),
        ):
            with self.assertRaises(ValueError):
                client.recorder(networks, duration)
        with self.assertRaises(ValueError):
            client.read_recorder(-1)
        self.assertEqual(transport.messages, [])


class LogClientTests(unittest.TestCase):
    def test_log_level_table_crosses_c_codec_and_invalid_input_does_not_send(self):
        transport = Transport()
        client = cli.Client(transport, pb, notify=lambda m: None)
        levels = bytes([2] * 31 + [3])
        client.set_log_levels(levels)
        self.assertEqual(transport.messages[-1].set_log_levels.levels, levels)
        for invalid in (levels[:31], bytes([2] * 31 + [4])):
            with self.assertRaises(ValueError):
                client.set_log_levels(invalid)
        self.assertEqual(len(transport.messages), 1)

    def test_log_notification_decodes_source_boot_level_and_lost_count(self):
        message = pb.Frame()
        message.log.records = struct.pack("<IHBBii", 123, 0x8001, 0x81, (5 << 2) | 2, -2, 7)
        message.log.lost = 32
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            cli.print_values(message)
        decoded = json.loads(output.getvalue())
        self.assertEqual(decoded["lost"], 32)
        self.assertEqual(
            decoded["log"][0],
            dict(time_ms=123, message_id=0x8001, source=0x81, level=2, boot=5, arg0=-2, arg1=7),
        )


class BlackBoxClientTests(unittest.TestCase):
    def test_exit_safe_confirmation_is_encoded(self):
        transport = Transport()
        client = cli.Client(transport, pb, notify=lambda m: None)
        client.request("exit_safe_mode", confirm=True)
        self.assertTrue(transport.messages[-1].exit_safe_mode.confirm)

    def test_reads_all_seven_pages_with_identity(self):
        transport = BlackBoxTransport()
        client = cli.Client(transport, pb, notify=lambda m: None)
        result = client.black_box()
        self.assertEqual(result["data"], transport.payload)
        self.assertEqual(result["total_records"], 200)
        self.assertEqual(result["detail"], -1)
        self.assertTrue(result["isolation_confirmed"])
        self.assertEqual(
            [m.read_black_box.offset for m in transport.messages], [0, 32, 64, 96, 128, 160, 192]
        )

    def test_rejects_bad_or_changing_pages(self):
        for mode in ("gap", "identity", "short", "empty", "total"):
            with self.subTest(mode=mode):
                client = cli.Client(BlackBoxTransport(mode), pb, notify=lambda m: None)
                with self.assertRaises(RuntimeError):
                    client.black_box()


class DebugClientTests(unittest.TestCase):
    def test_breakpoint_and_remove_use_real_c_codec_in_one_session(self):
        transport = Transport()
        client = cli.Client(transport, pb, notify=lambda message: None)
        point_id = client.breakpoint(2, 0x1234)
        self.assertEqual(0, point_id)
        client.remove_breakpoint(point_id)
        self.assertEqual("breakpoint", transport.messages[0].WhichOneof("body"))
        self.assertEqual(2, transport.messages[0].breakpoint.protothread)
        self.assertEqual(0x1234, transport.messages[0].breakpoint.position)
        self.assertEqual("remove_breakpoint", transport.messages[1].WhichOneof("body"))
        for pt, pc in [(32, 0), (256, 0), (0, -1), (0, 1 << 32)]:
            with self.assertRaises(ValueError):
                client.breakpoint(pt, pc)
        with self.assertRaises(ValueError):
            client.remove_breakpoint(256)

    def test_conditional_count_and_log_only_cross_c_codec_without_truncation(self):
        transport = Transport()
        client = cli.Client(transport, pb, notify=lambda message: None)
        condition = bytes.fromhex("01 0a 10 00 32 56")
        client.breakpoint(2, 0x1234, condition, 65535, True)
        request = transport.messages[-1].breakpoint
        self.assertEqual(condition, request.condition)
        self.assertEqual(65535, request.count)
        self.assertTrue(request.log_only)
        for condition, count, log in [
            (b"x" * 65, 0, False),
            (memoryview(array.array("I", range(32))), 0, False),
            (b"", 65536, False),
            (b"", -1, False),
            (b"", 1, 1),
        ]:
            with self.assertRaises(ValueError):
                client.breakpoint(0, 0, condition, count, log)
        self.assertEqual(1, len(transport.messages))

    def test_stopped_at_notification_keeps_position_and_reason(self):
        message = pb.Frame()
        message.stopped_at.protothread = 2
        message.stopped_at.position = 0x1234
        message.stopped_at.reason = 0
        wire = subprocess.check_output([PEER], input=cli.frame(message.SerializeToString()))
        canonical = pb.Frame.FromString(cli.unframe(wire[:-1]))
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            cli.print_values(canonical)
        self.assertEqual(
            {"protothread": 2, "position": 0x1234, "reason": 0, "sequence": 0},
            json.loads(output.getvalue())["stopped_at"],
        )


class VariablesTransport(Transport):
    def __init__(self, mode="ok"):
        super().__init__()
        self.mode = mode

    def write(self, packet):
        canonical = subprocess.check_output([PEER], input=packet)
        request = pb.Frame.FromString(cli.unframe(canonical[:-1]))
        if request.WhichOneof("body") != "read_variables":
            return super().write(packet)
        self.messages.append(request)
        r = request.read_variables
        if self.mode == "silent" and r.offset:
            return len(packet)
        reply = pb.Frame(request_id=request.request_id)
        v = reply.variables
        v.snapshot = 7
        v.protothread = r.protothread
        v.position = 5
        v.state = 1
        v.debug_flags = 1
        v.stack.extend([0xFFFFFFFF] * 32)
        v.locals.extend(range(16))
        v.globals.extend(0xFFFF0000 + i for i in range(r.offset, r.offset + 32))
        v.offset = r.offset
        v.next_offset = r.offset + 32
        v.total_globals = 256
        v.last = v.next_offset == 256
        if r.offset:
            if self.mode == "identity":
                v.snapshot = 8
            if self.mode == "gap":
                v.offset += 1
            if self.mode == "stack":
                v.stack[0] = 0
            if self.mode == "metadata":
                v.position += 1
            if self.mode == "short":
                del v.globals[-1]
            if self.mode == "last":
                v.last = True
            if self.mode == "total":
                v.total_globals = 257
            if self.mode == "pt":
                v.protothread += 1
        encoded = subprocess.check_output([PEER], input=cli.frame(reply.SerializeToString()))
        self.incoming.extend(encoded)
        return len(packet)


class DebugExecutionClientTests(unittest.TestCase):
    def test_controls_share_the_connection_and_validate_full_pt(self):
        transport = Transport()
        client = cli.Client(transport, pb, notify=lambda m: None)
        for command in ("pause", "step", "resume"):
            client.debug_control(command, 2)
        self.assertEqual(
            ["pause", "step", "resume"], [m.WhichOneof("body") for m in transport.messages]
        )
        for command, pt in [("pause", 32), ("step", 256), ("resume", -1), ("restart", 0)]:
            with self.assertRaises(ValueError):
                client.debug_control(command, pt)
        self.assertEqual(3, len(transport.messages))

    def test_all_256_globals_are_reassembled_from_the_same_frozen_snapshot(self):
        transport = VariablesTransport()
        client = cli.Client(transport, pb, notify=lambda m: None)
        result = client.read_variables(2)
        self.assertEqual(7, result["snapshot"])
        self.assertEqual(2, result["protothread"])
        self.assertEqual(5, result["position"])
        self.assertEqual([0xFFFFFFFF] * 32, result["stack"])
        self.assertEqual(list(range(16)), result["locals"])
        self.assertEqual([0xFFFF0000 + i for i in range(256)], result["globals"])
        self.assertEqual(
            list(range(0, 256, 32)), [m.read_variables.offset for m in transport.messages]
        )
        self.assertEqual([0] + [7] * 7, [m.read_variables.snapshot for m in transport.messages])

    def test_changed_pages_and_timeouts_never_return_partial_variables(self):
        for mode in ("identity", "gap", "stack", "metadata", "short", "last", "total", "pt"):
            with self.subTest(mode=mode):
                client = cli.Client(VariablesTransport(mode), pb, notify=lambda m: None)
                with self.assertRaises(RuntimeError):
                    client.read_variables(0)
        client = cli.Client(VariablesTransport("silent"), pb, notify=lambda m: None)
        with self.assertRaises(TimeoutError):
            client.read_variables(0, timeout=0.05)

    def test_debug_console_commands_keep_one_session_and_save_only_complete_data(self):
        transport = VariablesTransport()
        client = cli.Client(transport, pb, notify=lambda m: None)
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            cli.debug_console(client, io.StringIO("pause 0\nvars 0\nstep 0\nresume 0\nquit\n"))
        # The real C codec can take long enough under ASan to require a
        # legitimate keepalive. Preserve the exact application sequence and
        # separately require every such control message to address the gateway.
        for message in transport.messages:
            if message.WhichOneof("body") == "ping":
                self.assertEqual(0, message.target_board)
        kinds = [m.WhichOneof("body") for m in transport.messages if m.WhichOneof("body") != "ping"]
        self.assertEqual(["pause"] + ["read_variables"] * 8 + ["step", "resume"], kinds)
        with tempfile.TemporaryDirectory() as directory:
            target = pathlib.Path(directory) / "variables.json"
            cli.debug_command(client, "vars 0 --output " + str(target))
            self.assertEqual(256, len(json.loads(target.read_text())["globals"]))
            target.unlink()
            bad = cli.Client(VariablesTransport("gap"), pb, notify=lambda m: None)
            with self.assertRaises(RuntimeError):
                cli.debug_command(bad, "vars 0 --output " + str(target))
            self.assertFalse(target.exists())

    def test_worst_variable_frame_still_fits_one_usb_packet(self):
        message = pb.Frame(request_id=0xFFFFFFFF)
        v = message.variables
        v.stack.extend([0xFFFFFFFF] * 32)
        v.locals.extend([0xFFFFFFFF] * 32)
        v.globals.extend([0xFFFFFFFF] * 32)
        for name in (
            "snapshot",
            "offset",
            "total_globals",
            "next_offset",
            "protothread",
            "position",
            "state",
            "error_code",
            "error_position",
            "debug_flags",
        ):
            setattr(v, name, 0xFFFFFFFF)
        v.last = True
        packet = cli.frame(message.SerializeToString())
        self.assertLessEqual(len(packet), 600)
        encoded = subprocess.check_output([PEER], input=packet)
        self.assertLessEqual(len(encoded), 600)
        self.assertEqual(message, pb.Frame.FromString(cli.unframe(encoded[:-1])))


class StepFenceTransport(Transport):
    def __init__(self, early=False, wrap=False):
        super().__init__()
        self.early = early
        self.wrap = wrap

    def write(self, packet):
        canonical = subprocess.check_output([PEER], input=packet)
        request = pb.Frame.FromString(cli.unframe(canonical[:-1]))
        if request.WhichOneof("body") != "step":
            return super().write(packet)
        self.messages.append(request)
        fence = 0xFFFFFFFF if self.wrap else 17
        reply = pb.Frame(request_id=request.request_id)
        reply.result.ok = True
        reply.result.position = fence
        old = pb.Frame()
        old.stopped_at.protothread = request.step.protothread
        old.stopped_at.position = 9
        old.stopped_at.reason = 1
        old.stopped_at.sequence = fence
        new = pb.Frame()
        new.stopped_at.protothread = request.step.protothread
        new.stopped_at.position = 5
        new.stopped_at.reason = 1
        new.stopped_at.sequence = 1 if self.wrap else 18
        for message in [new, reply, old] if self.early else [old, reply, new]:
            encoded = subprocess.check_output([PEER], input=cli.frame(message.SerializeToString()))
            self.incoming.extend(encoded)
        return len(packet)


class StepFenceTests(unittest.TestCase):
    def test_wait_ignores_old_events_accepts_early_new_event_and_sequence_wrap(self):
        for early, wrap in [(False, False), (True, False), (False, True)]:
            with self.subTest(early=early, wrap=wrap):
                client = cli.Client(StepFenceTransport(early, wrap), pb, notify=lambda m: None)
                old = pb.StoppedAt(protothread=0, position=99, reason=1, sequence=10)
                client.stops = {0: old}
                reply = client.debug_control("step", 0)
                event = client.wait_stopped(0, reply.position, timeout=0.1, reason=1)
                self.assertEqual(5, event["position"])
                self.assertEqual(1 if wrap else 18, event["sequence"])


class WatchTransport(Transport):
    def write(self, packet):
        canonical = subprocess.check_output([PEER], input=packet)
        request = pb.Frame.FromString(cli.unframe(canonical[:-1]))
        if request.WhichOneof("body") != "watchpoint":
            return super().write(packet)
        self.messages.append(request)
        reply = pb.Frame(request_id=request.request_id)
        reply.result.ok = True
        reply.result.position = reply.result.watchpoint = 16
        reply.result.watch_generation = 99
        self.incoming.extend(
            subprocess.check_output([PEER], input=cli.frame(reply.SerializeToString()))
        )
        return len(packet)


class WatchTests(unittest.TestCase):
    def test_watch_capture_round_trip_preserves_every_parameter_and_handle(self):
        transport = WatchTransport()
        client = cli.Client(transport, pb)
        result = cli.debug_command(
            client,
            "watch 0x200 gt 30 capture --rows 4 --rate-hz 1000000 --duration-ms 10 --trigger-kind 1 --trigger-row 3 --trigger-level 1.5 --pre-percent 20",
        )
        self.assertEqual(dict(watchpoint=16, generation=99), result)
        watch = transport.messages[-1].watchpoint
        self.assertEqual((512, 1, 30, 2), (watch.network, watch.compare, watch.value, watch.action))
        self.assertEqual(
            dict(
                rows=4,
                analog=False,
                rate_hz=1000000,
                duration_ms=10,
                trigger_kind=1,
                trigger_row=3,
                trigger_level=1.5,
                pre_percent=20,
            ),
            {
                name: getattr(watch.capture, name)
                for name in (
                    "rows",
                    "analog",
                    "rate_hz",
                    "duration_ms",
                    "trigger_kind",
                    "trigger_row",
                    "trigger_level",
                    "pre_percent",
                )
            },
        )
        client.remove_breakpoint(23)
        self.assertEqual(23, transport.messages[-1].remove_breakpoint.id)

    def test_invalid_watch_does_not_send(self):
        transport = WatchTransport()
        client = cli.Client(transport, pb)
        for fields in [
            dict(network=65536),
            dict(network=1, compare=4),
            dict(network=1, action=3),
            dict(network=1, compare=1, value=float("nan")),
            dict(network=1, action=2),
            dict(
                network=1, action=2, capture=dict(rows=3, analog=True, rate_hz=1000, duration_ms=10)
            ),
        ]:
            with self.subTest(fields=fields), self.assertRaises(ValueError):
                client.watchpoint(**fields)
        self.assertEqual([], transport.messages)

    def test_unsolicited_watch_samples_and_error_keep_generation(self):
        for kind in ("result", "samples"):
            event = pb.Frame()
            body = getattr(event, kind)
            body.watchpoint = 16
            body.watch_generation = 99
            if kind == "samples":
                body.data = b"\x04\x00"
                body.last = True
                body.capture_id = 42
            else:
                body.error = 0x100
            canonical = subprocess.check_output([PEER], input=cli.frame(event.SerializeToString()))
            with contextlib.redirect_stdout(io.StringIO()) as output:
                cli.print_values(pb.Frame.FromString(cli.unframe(canonical[:-1])))
            printed = json.loads(output.getvalue())["watch_capture"]
            self.assertEqual(99, printed["generation"])
            self.assertEqual(16, printed["watchpoint"])
            if kind == "samples":
                self.assertEqual("0400", printed["data"])
            else:
                self.assertEqual(0x100, printed["error"])


class BoardsTransport(Transport):
    def __init__(self, mode="ok"):
        super().__init__()
        self.mode = mode

    def write(self, packet):
        canonical = subprocess.check_output([PEER], input=packet)
        request = pb.Frame.FromString(cli.unframe(canonical[:-1]))
        if request.WhichOneof("body") != "boards":
            return super().write(packet)
        self.messages.append(request)
        offset = request.boards.offset
        if self.mode == "timeout" and offset:
            return len(packet)
        reply = pb.Frame(request_id=request.request_id)
        page = reply.board_list
        page.snapshot = 77
        page.generation = 9
        page.total = 32
        page.offset = offset
        for index in range(offset, min(offset + 5, 32)):
            board = page.boards.add()
            board.unique_id = 0 if index >= 29 else 0xFFFF000000000000 + index
            board.source_index = index
            board.node = index + 1
            board.name = "abcdefghijklmnopqrstuvwx"
            board.firmware = "255.255"
            board.isa_major = board.isa_minor = 255
            board.api_level = 65535
            board.state = 1
            board.quota_ma = 65535
            board.topology_version = 255
            board.last_seen_us = 0xFFFFFFFFFFFFFFFF
        page.next_offset = offset + len(page.boards)
        page.last = page.next_offset == 32
        if self.mode == "gap":
            page.offset += 1
        if self.mode == "id" and offset:
            page.snapshot += 1
        if self.mode == "generation" and offset:
            page.generation += 1
        if self.mode == "total" and offset:
            page.total -= 1
        if self.mode == "next":
            page.next_offset += 1
        if self.mode == "last":
            page.last = not page.last
        if self.mode == "duplicate_index" and offset:
            page.boards[0].source_index = 0
        if self.mode == "duplicate_uid" and offset:
            page.boards[0].unique_id = 0xFFFF000000000000
        if self.mode == "node":
            page.boards[0].node = 126
        if self.mode == "quota":
            page.boards[0].quota_ma = 65536
        if self.mode == "missing_local":
            page.boards[0].unique_id = 0
        if self.mode == "empty":
            del page.boards[:]
            page.next_offset = offset
        self.incoming.extend(
            subprocess.check_output([PEER], input=cli.frame(reply.SerializeToString()))
        )
        return len(packet)


class BoardsTests(unittest.TestCase):
    def test_all_32_rows_validate_across_adaptive_c_codec_pages(self):
        transport = BoardsTransport()
        result = cli.Client(transport, pb).boards()
        self.assertEqual(32, len(result["boards"]))
        self.assertEqual(77, result["snapshot"])
        self.assertEqual(9, result["generation"])
        self.assertEqual(31, result["boards"][-1]["source_index"])
        self.assertEqual(0, result["boards"][-1]["unique_id"])
        self.assertEqual(
            [0, 5, 10, 15, 20, 25, 30], [request.boards.offset for request in transport.messages]
        )
        self.assertTrue(all(request.boards.snapshot == 77 for request in transport.messages[1:]))

    def test_bad_pages_never_return_partial_inventory(self):
        for mode in (
            "gap",
            "id",
            "generation",
            "total",
            "next",
            "last",
            "duplicate_index",
            "duplicate_uid",
            "node",
            "quota",
            "missing_local",
            "empty",
        ):
            with self.subTest(mode=mode), self.assertRaises(RuntimeError):
                cli.Client(BoardsTransport(mode), pb).boards()

    def test_timeout_and_invalid_timeout_do_not_return_partial_inventory(self):
        with self.assertRaises(TimeoutError):
            cli.Client(BoardsTransport("timeout"), pb).boards(timeout=0.02)
        transport = BoardsTransport()
        client = cli.Client(transport, pb)
        for value in (0, -1, float("inf"), float("nan")):
            with self.assertRaises(ValueError):
                client.boards(value)
        self.assertEqual([], transport.messages)


class DiffTransport(Transport):
    def __init__(self, mode="ok"):
        super().__init__()
        self.mode = mode

    def write(self, packet):
        request = pb.Frame.FromString(
            cli.unframe(subprocess.check_output([PEER], input=packet)[:-1])
        )
        if request.WhichOneof("body") != "topology_diff":
            return super().write(packet)
        self.messages.append(request)
        offset = request.topology_diff.offset
        if self.mode == "timeout" and offset:
            return len(packet)
        reply = pb.Frame(request_id=request.request_id)
        page = reply.topology_diff
        page.snapshot = 77
        page.version = 0xFFFFFFFF
        page.generation = 9
        page.total = 64
        page.offset = offset
        page.missing_total = 16
        page.incompatible_total = 16
        page.extra_total = 32
        page.versions_verified = True
        for index in range(offset, min(offset + 5, 64)):
            key = "missing" if index < 16 else "incompatible" if index < 32 else "extra"
            getattr(page, key).append(0xFFFF000000000000 + index)
        page.next_offset = offset + sum(
            len(getattr(page, k)) for k in ("missing", "incompatible", "extra")
        )
        page.last = page.next_offset == 64
        if self.mode == "gap":
            page.offset += 1
        if self.mode == "id" and offset:
            page.snapshot += 1
        if self.mode == "version" and offset:
            page.version -= 1
        if self.mode == "generation" and offset:
            page.generation += 1
        if self.mode == "verified" and offset:
            page.versions_verified = False
        if self.mode == "counts":
            page.missing_total = 33
        if self.mode == "expected_overflow":
            page.missing_total = 32
            page.incompatible_total = 32
            page.extra_total = 0
        if self.mode == "next":
            page.next_offset += 1
        if self.mode == "last":
            page.last = not page.last
        if self.mode == "zero":
            page.missing[0] = 0
        if self.mode == "duplicate" and offset == 5:
            page.missing[0] = 0xFFFF000000000000
        if self.mode == "order" and offset == 5:
            page.missing.reverse()
        if self.mode == "group" and offset == 0:
            page.extra.extend(page.missing)
            del page.missing[:]
        if self.mode == "empty":
            page.Clear()
            page.snapshot = 77
            page.generation = 9
            page.last = True
        self.incoming.extend(
            subprocess.check_output([PEER], input=cli.frame(reply.SerializeToString()))
        )
        return len(packet)


class DiffTests(unittest.TestCase):
    def test_complete_comparison_crosses_groups_and_c_codec_pages(self):
        transport = DiffTransport()
        result = cli.Client(transport, pb).topology_diff()
        self.assertEqual(
            (16, 16, 32), tuple(len(result[k]) for k in ("missing", "incompatible", "extra"))
        )
        self.assertEqual(0xFFFFFFFF, result["version"])
        self.assertTrue(result["versions_verified"])
        self.assertTrue(
            all(r.WhichOneof("body") in ("topology_diff", "ping") for r in transport.messages)
        )
        requests = [r for r in transport.messages if r.WhichOneof("body") == "topology_diff"]
        self.assertEqual(0, requests[0].topology_diff.snapshot)
        self.assertTrue(all(r.topology_diff.snapshot == 77 for r in requests[1:]))
        self.assertTrue(
            all(r.target_board == 0 for r in transport.messages if r.WhichOneof("body") == "ping")
        )

    def test_invalid_comparison_never_returns_partial_data(self):
        for mode in (
            "gap",
            "id",
            "version",
            "generation",
            "verified",
            "counts",
            "expected_overflow",
            "next",
            "last",
            "zero",
            "duplicate",
            "order",
            "group",
        ):
            with self.subTest(mode=mode), self.assertRaises(RuntimeError):
                cli.Client(DiffTransport(mode), pb).topology_diff()

    def test_empty_comparison_timeout_and_invalid_timeout(self):
        result = cli.Client(DiffTransport("empty"), pb).topology_diff()
        self.assertEqual([], result["missing"])
        with self.assertRaises(TimeoutError):
            cli.Client(DiffTransport("timeout"), pb).topology_diff(timeout=0.02)
        for timeout in (0, -1, float("inf"), float("nan")):
            with self.assertRaises(ValueError):
                cli.Client(DiffTransport(), pb).topology_diff(timeout)


class TopologyTransport(Transport):
    def __init__(self, mode="ok"):
        super().__init__()
        self.mode = mode
        self.transaction = 0
        self.next = 0
        self.checksum = 0
        self.state = pb.TopologyTransfer.IDLE
        self.version = 0
        self.commits = 0
        self.aborts = 0

    def write(self, packet):
        canonical = subprocess.check_output([PEER, "--topology-crc"], input=packet)
        c_checksum = struct.unpack("<I", canonical[:4])[0]
        request = pb.Frame.FromString(cli.unframe(canonical[4:-1]))
        if request.WhichOneof("body") != "topology_transfer":
            return super().write(packet)
        self.messages.append(request)
        t = request.topology_transfer
        if t.action == pb.TopologyTransfer.OPEN:
            self.transaction = t.transaction
            self.version = t.version
            self.items = t.item_count
            self.state = pb.TopologyTransfer.RECEIVING
            self.next = self.checksum = 0
        elif t.action == pb.TopologyTransfer.DATA:
            assert t.transaction == self.transaction and t.index == self.next
            raw = t.SerializeToString(deterministic=True)
            block = struct.pack("<H", len(raw)) + raw
            # This CRC comes from C's actual nested-message encoder, not Python.
            assert c_checksum == zlib.crc32(block)
            self.checksum = zlib.crc32(block, self.checksum)
            self.next += 1
        elif t.action == pb.TopologyTransfer.COMMIT:
            assert self.next == self.items and t.checksum == self.checksum
            self.commits += 1
            self.state = pb.TopologyTransfer.COMMITTED
            if self.mode == "silent_commit":
                return len(packet)
        elif t.action == pb.TopologyTransfer.ABORT:
            self.aborts += 1
            self.state = pb.TopologyTransfer.ABORTED
        reply = pb.Frame(request_id=request.request_id)
        r = reply.topology_transfer
        r.action = pb.TopologyTransfer.STATUS
        r.transaction = self.transaction
        r.state = self.state
        r.version = self.version
        r.next_index = self.next
        r.checksum = self.checksum
        if t.action == pb.TopologyTransfer.DATA:
            if self.mode == "id":
                r.transaction += 1
            if self.mode == "index":
                r.next_index += 1
            if self.mode == "checksum":
                r.checksum ^= 1
            if self.mode == "version":
                r.version += 1
            if self.mode == "state":
                r.state = pb.TopologyTransfer.COMMITTED
            if self.mode == "error":
                r.error = 0x0D02
        if t.action == pb.TopologyTransfer.COMMIT and self.mode == "bad_commit":
            r.state = pb.TopologyTransfer.APPLYING
        encoded = cli.frame(reply.SerializeToString())
        # Exercise C decoding of the response shape too, including final state.
        if t.action != pb.TopologyTransfer.DATA:
            encoded = subprocess.check_output([PEER], input=encoded)
        self.incoming.extend(encoded)
        return len(packet)


class TopologyTests(unittest.TestCase):
    @staticmethod
    def plan(full=False):
        boards = [
            dict(unique_id=i + 1, name="Spaghetti è " + str(i)) for i in range(32 if full else 2)
        ]
        devices = [
            dict(
                device_id=100 + i,
                class_id=5,
                board=i + 1,
                driver_chapter=1,
                bus=255,
                address=65535,
                first_topic=0x300 + i,
                topic_count=1,
            )
            for i in range(32 if full else 1)
        ]
        shared = [
            dict(
                network=0x400 + i,
                owner_board=i % len(boards) + 1,
                can_channel=i,
                subscribers=[b["unique_id"] for b in boards],
            )
            for i in range(192 if full else 1)
        ]
        return dict(version=0x12345678, boards=boards, devices=devices, shared=shared)

    def test_complete_plan_uses_832_bounded_frames_and_c_crc_matches_python(self):
        transport = TopologyTransport()
        client = cli.Client(transport, pb)
        result = client.apply_topology(self.plan(True), transaction=99)
        self.assertEqual(832, result["items"])
        self.assertEqual(0x12345678, result["version"])
        self.assertEqual(99, result["transaction"])
        self.assertEqual(1, transport.commits)
        self.assertEqual(0, transport.aborts)
        self.assertEqual(
            834, sum(m.WhichOneof("body") == "topology_transfer" for m in transport.messages)
        )
        self.assertEqual(0x12345678, client.topology_status(99).version)

    def test_device_range_handles_more_than_eight_topics_without_enlarging_protobuf_arrays(self):
        value = self.plan()
        value["devices"][0].update(first_topic=0xFF40, topic_count=192)
        transport = TopologyTransport()
        cli.Client(transport, pb).apply_topology(value, transaction=42)
        device = next(
            m.topology_transfer.device
            for m in transport.messages
            if m.WhichOneof("body") == "topology_transfer"
            and m.topology_transfer.WhichOneof("item") == "device"
        )
        self.assertEqual(192, device.topic_count)
        self.assertEqual([], list(device.device.topics))

    def test_invalid_plans_fail_before_any_transaction_write(self):
        import copy

        base = self.plan()
        changes = [
            lambda p: p.update(version=-1),
            lambda p: p["boards"].append(dict(p["boards"][0])),
            lambda p: p["boards"][0].update(unique_id=0),
            lambda p: p["boards"][0].update(name="è" * 13),
            lambda p: p["devices"][0].update(device_id=65535),
            lambda p: p["devices"][0].update(board=99),
            lambda p: p["devices"][0].update(bus=0),
            lambda p: p["devices"][0].update(rows=[16]),
            lambda p: p["devices"][0].update(topic_count=256),
            lambda p: p["shared"][0].update(can_channel=990),
            lambda p: p["shared"][0].update(subscribers=[1, 1]),
            lambda p: p["shared"][0].update(owner_board=99),
            lambda p: p["shared"][0].update(network=0x300, owner_board=2),
            lambda p: p.update(unknown=True),
        ]
        for change in changes:
            value = copy.deepcopy(base)
            change(value)
            transport = TopologyTransport()
            with self.subTest(change=change), self.assertRaises(ValueError):
                cli.Client(transport, pb).apply_topology(value)
            self.assertEqual([], transport.messages)

    def test_invalid_acknowledgments_abort_staging_and_never_commit(self):
        for mode in ("id", "index", "checksum", "version", "state", "error"):
            transport = TopologyTransport(mode)
            with self.subTest(mode=mode), self.assertRaises(RuntimeError):
                cli.Client(transport, pb).apply_topology(self.plan(), transaction=123)
            self.assertEqual(0, transport.commits)
            self.assertEqual(1, transport.aborts)

    def test_unknown_commit_outcome_is_not_aborted_or_reported_as_success(self):
        for mode in ("bad_commit", "silent_commit"):
            transport = TopologyTransport(mode)
            client = cli.Client(transport, pb)
            with self.subTest(mode=mode), self.assertRaises((RuntimeError, TimeoutError)):
                client.apply_topology(self.plan(), transaction=700, timeout=0.02)
            self.assertEqual(1, transport.commits)
            self.assertEqual(0, transport.aborts)


class RemoteTransport(Transport):
    def __init__(self):
        super().__init__()
        self.clock_value = 0.0
        self.retry = False
        self.packets = []
        self.fail_operation = False

    def write(self, packet):
        request = pb.Frame.FromString(cli.unframe(packet[:-1]))
        kind = request.WhichOneof("body")
        self.packets.append(packet)
        self.messages.append(request)
        reply = pb.Frame(request_id=request.request_id)
        if kind == "hello":
            reply.info.protocol_version = 1
            reply.info.unique_id = request.target_board or 100
        elif kind == "read_rows":
            for i in range(16):
                row = reply.rows_state.rows.add()
                row.row = i
                row.volts = float("nan") if i == 0 else 1.2
        elif kind == "ping":
            reply.pong.time_us = 42
        elif kind == "start" and self.fail_operation:
            reply.result.error = 0x0502
        elif kind == "start" and not self.retry:
            self.retry = True
            self.clock_value = 1.1
            reply.error.code = 0x0502
        else:
            reply.result.ok = True
        canonical = subprocess.check_output([PEER], input=cli.frame(reply.SerializeToString()))
        self.incoming.extend(canonical)
        return len(packet)


class DelayedRemoteTransport(Transport):
    def __init__(self):
        super().__init__()
        self.now = 0.0
        self.reply = None

    def write(self, packet):
        request = pb.Frame.FromString(cli.unframe(packet[:-1]))
        self.messages.append(request)
        reply = pb.Frame(request_id=request.request_id)
        if request.WhichOneof("body") == "ping":
            reply.pong.time_us = 42
            self.incoming.extend(cli.frame(reply.SerializeToString()))
        else:
            for i in range(16):
                reply.rows_state.rows.add().row = i
            self.reply = cli.frame(reply.SerializeToString())
        return len(packet)

    def read(self, size):
        if not self.incoming:
            self.now += 0.05
            if self.reply is not None and self.now >= 4:
                self.incoming.extend(self.reply)
                self.reply = None
        return super().read(size)


class RemoteClientTests(unittest.TestCase):
    def test_remote_default_allows_queue_wait_but_explicit_timeout_is_preserved(self):
        transport = DelayedRemoteTransport()
        client = cli.Client(
            transport, pb, notify=lambda m: None, clock=lambda: transport.now, board=111
        )
        self.assertEqual(16, len(client.read_rows()))
        self.assertGreaterEqual(transport.now, 4)
        self.assertTrue(
            all(m.target_board == 0 for m in transport.messages if m.WhichOneof("body") == "ping")
        )
        transport = DelayedRemoteTransport()
        client = cli.Client(
            transport, pb, notify=lambda m: None, clock=lambda: transport.now, board=111
        )
        with self.assertRaises(TimeoutError):
            client.request("read_rows", expected="rows_state", timeout=1)
        self.assertLess(transport.now, 1.1)

    def test_gateway_hello_precedes_selected_board_hello_and_keepalive_stays_local(self):
        transport = RemoteTransport()
        client = cli.Client(
            transport, pb, notify=lambda m: None, clock=lambda: transport.clock_value, board=111
        )
        self.assertEqual(111, client.hello().unique_id)
        self.assertEqual([0, 111], [m.target_board for m in transport.messages])
        rows = client.read_rows()
        self.assertEqual(16, len(rows))
        self.assertIsNone(rows[0]["volts"])
        self.assertEqual(111, transport.messages[-1].target_board)
        transport.clock_value = 1.1
        client.keepalive()
        self.assertEqual(0, transport.messages[-1].target_board)
        self.assertEqual("ping", transport.messages[-1].WhichOneof("body"))

    def test_gateway_uid_alias_is_normalized_and_uid_boundaries_are_validated(self):
        transport = RemoteTransport()
        client = cli.Client(transport, pb, board=100)
        self.assertEqual(100, client.hello().unique_id)
        self.assertEqual(0, client.board)
        self.assertEqual([0], [m.target_board for m in transport.messages])
        for value in (-1, 1 << 64, True, "111"):
            with self.subTest(value=value), self.assertRaises(ValueError):
                client.board = value
        client.board = (1 << 64) - 1
        client.send("ping")
        self.assertEqual((1 << 64) - 1, transport.messages[-1].target_board)

    def test_transport_timeout_reuses_exact_request_even_after_a_keepalive(self):
        transport = RemoteTransport()
        client = cli.Client(
            transport, pb, notify=lambda m: None, clock=lambda: transport.clock_value, board=111
        )
        client.request("start")
        commands = [
            p
            for p, m in zip(transport.packets, transport.messages)
            if m.WhichOneof("body") == "start"
        ]
        self.assertEqual(2, len(commands))
        self.assertEqual(commands[0], commands[1])
        self.assertTrue(
            any(m.WhichOneof("body") == "ping" and m.target_board == 0 for m in transport.messages)
        )
        transport = RemoteTransport()
        transport.fail_operation = True
        client = cli.Client(transport, pb, board=111)
        with self.assertRaises(RuntimeError):
            client.request("start")
        self.assertEqual(1, len(transport.messages))

    def test_only_selected_board_notifications_and_samples_affect_debug_state(self):
        transport = Transport()
        notifications = []
        client = cli.Client(transport, pb, notify=notifications.append, board=111)
        for board, sequence in ((222, 99), (0, 100), (111, 3)):
            message = pb.Frame(target_board=board)
            message.stopped_at.protothread = 2
            message.stopped_at.sequence = sequence
            transport.incoming.extend(cli.frame(message.SerializeToString()))
        wrong = pb.Frame(request_id=77, target_board=222)
        wrong.samples.data = b"xx"
        transport.incoming.extend(cli.frame(wrong.SerializeToString()))
        while transport.incoming:
            client.receive()
        self.assertEqual(3, client.stops[2].sequence)
        self.assertEqual(1, len(notifications))
        client.board = 222
        self.assertEqual({}, client.stops)

    def test_identical_retransmitted_capture_and_recorder_chunks_are_accepted(self):
        for board in (0, 111):
            transport = CaptureTransport("duplicate")
            client = cli.Client(transport, pb, notify=lambda m: None, board=board)
            capture = client.capture(4, False, 1000, 300, 1, 2, 0, 20)
            self.assertEqual(transport.payload, capture["data"])
            transport = RecorderTransport("duplicate")
            client = cli.Client(transport, pb, notify=lambda m: None, board=board)
            record = client.read_recorder()
            self.assertEqual(transport.payload, record["data"])

    def test_conflicting_retransmitted_chunk_or_metadata_discards_the_trace(self):
        for mode in ("conflict", "metadata"):
            with (
                self.subTest(kind="capture", mode=mode),
                self.assertRaisesRegex(RuntimeError, "conflicting duplicate"),
            ):
                cli.Client(CaptureTransport(mode), pb, notify=lambda m: None).capture(
                    4, False, 1000, 300, 1, 2, 0, 20
                )
            with (
                self.subTest(kind="recorder", mode=mode),
                self.assertRaisesRegex(RuntimeError, "conflicting duplicate"),
            ):
                cli.Client(RecorderTransport(mode), pb, notify=lambda m: None).read_recorder()

    def test_remote_notification_output_carries_an_exact_uid(self):
        message = pb.Frame(target_board=0x9988776655443322)
        message.log.lost = 1
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            cli.print_values(message)
        self.assertEqual("0x9988776655443322", json.loads(output.getvalue())["board"])


class CommandSelectionTests(unittest.TestCase):
    def test_stop_uses_selected_board_and_async_deadline(self):
        self.assertEqual(
            [("board", 4098), ("hello",), ("request", "stop", {"timeout": 12})],
            self.run_command(["stop", "--board", "0x1002"]),
        )

    def test_delete_confirmed_uses_selected_board(self):
        self.assertEqual(
            [("board", 4098), ("hello",), ("request", "delete", {"confirm": True, "timeout": 12})],
            self.run_command(["--board", "0x1002", "delete", "--confirm"]),
        )

    def test_delete_without_confirmation_never_opens_port(self):
        fake = types.SimpleNamespace(Serial=mock.Mock())
        with (
            mock.patch.dict(sys.modules, {"serial": fake}),
            contextlib.redirect_stderr(io.StringIO()),
            self.assertRaises(SystemExit),
        ):
            cli.main(["--port", "simulated", "delete"])
        fake.Serial.assert_not_called()

    def run_command(self, arguments):
        calls = []

        class Port:
            def __init__(self, *args, **kwargs):
                pass

            def __enter__(self):
                return self

            def __exit__(self, *args):
                pass

        class SelectedClient:
            def __init__(self, serial, proto, board=0):
                calls.append(("board", board))

            def hello(self, **fields):
                calls.append(("hello", fields) if fields else ("hello",))

            def load(self, path):
                calls.append(("load", path))

            def firmware(self, path, hardware, version, boards=None):
                calls.append(("firmware", path, hardware, version, boards))
                return {"remote_confirmed": 1, "gateway_trial_selected": False}

            def request(self, body, **fields):
                calls.append(("request", body, fields))

            def topology_status(self, transaction, timeout):
                calls.append(("status", transaction, timeout))
                return pb.TopologyTransfer(
                    transaction=transaction, state=pb.TopologyTransfer.COMMITTED, version=1
                )

            def apply_topology(self, value, timeout, transaction):
                calls.append(("topology", value, timeout, transaction))
                return {"ok": True}

        with (
            mock.patch.dict(sys.modules, {"serial": types.SimpleNamespace(Serial=Port)}),
            mock.patch.object(cli, "Client", SelectedClient),
            contextlib.redirect_stdout(io.StringIO()),
        ):
            cli.main(["--port", "simulated", *arguments])
        return calls

    def test_board_selector_works_before_or_after_load_without_losing_global_value(self):
        for arguments in (
            ["--board", "0x1002", "load", "example.sbp"],
            ["load", "example.sbp", "--board", "0x1002"],
        ):
            self.assertEqual(
                [("board", 4098), ("hello",), ("load", "example.sbp")], self.run_command(arguments)
            )

    def test_firmware_command_keeps_selected_board_and_metadata(self):
        self.assertEqual(
            [
                ("board", 4098),
                ("hello", {"gateway_only": True}),
                ("firmware", "new.bin", "backbone", "1.2", None),
            ],
            self.run_command(["firmware", "new.bin", "--board", "0x1002", "--version", "1.2"]),
        )

    def test_explicit_firmware_plan_and_master_handshake(self):
        self.assertEqual(
            [
                ("board", 0),
                ("hello", {"gateway_only": True}),
                ("firmware", "new.bin", "backbone", "", [100, 200, 300]),
            ],
            self.run_command(["firmware", "new.bin", "--targets", "100", "200", "300"]),
        )

    def test_invalid_firmware_plan_never_opens_port(self):
        fake = types.SimpleNamespace(Serial=mock.Mock())
        for options in (
            ["--board", "111", "--targets", "111"],
            ["--targets", "0"],
            ["--targets", "1", "1"],
        ):
            with (
                self.subTest(options=options),
                mock.patch.dict(sys.modules, {"serial": fake}),
                contextlib.redirect_stderr(io.StringIO()),
                self.assertRaises(SystemExit),
            ):
                cli.main(["--port", "simulated", "firmware", "new.bin", *options])
        fake.Serial.assert_not_called()

    def test_load_start_activates_before_the_same_client_session_is_closed(self):
        calls = self.run_command(["load", "example.sbp", "--board", "0x1002", "--start"])
        self.assertEqual(
            [
                ("board", 4098),
                ("hello",),
                ("load", "example.sbp"),
                ("request", "start", {"timeout": 12}),
            ],
            calls,
        )

    def test_topology_alias_and_remote_selector_use_the_same_transaction_path(self):
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "plan.json"
            path.write_text('{"version":1}')
            for command in ("topology", "topology-apply"):
                calls = self.run_command([command, str(path), "--board", "0x1002"])
                self.assertEqual(("board", 4098), calls[0])
                self.assertEqual(("topology", {"version": 1}, 5, None), calls[-1])

    def test_transaction_status_does_not_invalidate_the_session_it_is_inspecting(self):
        calls = self.run_command(["topology-status", "123", "--board", "0x1002"])
        self.assertEqual([("board", 4098), ("status", 123, 5)], calls)

    def test_bad_uid_is_rejected_before_opening_a_serial_port(self):
        for value in ("-1", "0x10000000000000000"):
            serial_factory = mock.Mock()
            with (
                mock.patch.dict(
                    sys.modules, {"serial": types.SimpleNamespace(Serial=serial_factory)}
                ),
                contextlib.redirect_stderr(io.StringIO()),
                self.assertRaises(SystemExit) as result,
            ):
                cli.main(["--port", "unused", "load", "example.sbp", "--board", value])
            self.assertEqual(2, result.exception.code)
            serial_factory.assert_not_called()


class RadioControlTests(unittest.TestCase):
    def test_controls_use_local_typed_messages_and_return_code_only_for_pair(self):
        transport = Transport()
        client = cli.Client(transport, pb, notify=lambda message: None)
        status = client.radio_control("status")
        self.assertFalse(status["enabled"])
        self.assertNotIn("pairing_code", status)
        status = client.radio_control(
            "wifi", ssid="test", password="temporary-test-code", port=3333
        )
        self.assertTrue(status["enabled"])
        sent = transport.messages[-1]
        self.assertEqual(sent.target_board, 0)
        self.assertEqual(sent.radio_control.port, 3333)
        self.assertEqual(client.radio_control("pair")["pairing_code"], bytes(range(16)))

    def test_remote_and_malformed_control_fail_before_writing(self):
        transport = Transport()
        client = cli.Client(transport, pb, notify=lambda message: None, board=300)
        with self.assertRaises(ValueError):
            client.radio_control("pair")
        self.assertFalse(transport.messages)
        client.board = 0
        for fields in (
            dict(ssid="x", password="short"),
            dict(ssid="x", password="long-enough", port=65536),
            dict(ssid="x" * 33, password="long-enough"),
            dict(ssid="x", password="long-enough", port=True),
        ):
            with self.assertRaises(ValueError):
                client.radio_control("wifi", **fields)
        self.assertFalse(transport.messages)

    def test_protocol_error_reports_the_actual_error_text(self):
        class ErrorTransport(Transport):
            def write(self, packet):
                size = super().write(packet)
                reply = pb.Frame(request_id=self.messages[-1].request_id)
                reply.error.code = 0x0F06
                reply.error.text = "physical USB owner required"
                self.incoming.clear()
                encoded = subprocess.check_output(
                    [PEER], input=cli.frame(reply.SerializeToString())
                )
                self.incoming.extend(encoded)
                return size

        client = cli.Client(ErrorTransport(), pb, notify=lambda message: None)
        with self.assertRaisesRegex(RuntimeError, "physical USB owner required"):
            client.radio_control("status")

    def test_wifi_command_reads_stdin_without_echo_and_reports_exact_uid(self):
        class Port(Transport):
            def __enter__(self):
                return self

            def __exit__(self, *args):
                pass

        port = Port()
        output = io.StringIO()
        with (
            mock.patch.dict(
                sys.modules, {"serial": types.SimpleNamespace(Serial=mock.Mock(return_value=port))}
            ),
            mock.patch.object(sys, "stdin", io.StringIO("temporary-secret-input\n")),
            mock.patch("getpass.getpass") as prompt,
            contextlib.redirect_stdout(output),
        ):
            cli.main(["--port", "simulated", "radio-wifi", "--ssid", "test", "--password-stdin"])
        self.assertEqual(port.messages[-1].radio_control.password, "temporary-secret-input")
        self.assertNotIn("temporary-secret-input", output.getvalue())
        prompt.assert_not_called()
        self.assertEqual(json.loads(output.getvalue())["board"], "0x0000000000000007")

    def test_password_is_not_a_command_line_argument(self):
        output = io.StringIO()
        with contextlib.redirect_stderr(output), self.assertRaises(SystemExit) as result:
            cli.main(
                [
                    "--port",
                    "unused",
                    "radio-wifi",
                    "--ssid",
                    "x",
                    "--password",
                    "must-not-be-accepted",
                ]
            )
        self.assertEqual(result.exception.code, 2)


class ManualRowsTests(unittest.TestCase):
    def test_typed_batch_roundtrips_actual_c_codec(self):
        transport = Transport()
        client = cli.Client(transport, pb)
        client.set_rows([(0, "free"), (2, "INPUT"), (15, 4)])
        rows = transport.messages[-1].set_rows.rows
        self.assertEqual([(r.row, r.mode) for r in rows], [(0, 0), (2, 3), (15, 4)])

    def test_invalid_changes_never_reach_transport(self):
        transport = Transport()
        client = cli.Client(transport, pb)
        for changes in (
            [],
            [(2, "input"), (2, "output")],
            [(16, "input")],
            [(1, 6)],
            [(True, 3)],
            [(1, True)],
            [(1, "unknown")],
            [(1,)],
            "2:input",
            [(0, 0)] * 17,
        ):
            with self.subTest(changes=changes), self.assertRaises(ValueError):
                client.set_rows(changes)
        self.assertEqual(transport.messages, [])


class RadioSocketModel:
    def __init__(self, transport=0):
        self.transport = transport
        from radio_pairing import pairing_psk

        self.code = bytes(range(16))
        self.uid = 7
        self.psk = pairing_psk(self.code, self.uid)
        self.incoming = collections.deque()
        self.sent = []
        self.closed = False
        self.messages = []
        self.bad_challenge = False
        self.bad_accept = False
        self.duplicate_challenge = False
        self.drop_begin = False
        self.drop_auth = False
        self.info_uid = 7
        self.retry = False
        self.clock = None

    def settimeout(self, value):
        pass

    def close(self):
        self.closed = True

    def recv(self, n):
        if self.closed:
            return b""
        if not self.incoming:
            raise cli.socket.timeout()
        return bytes([self.incoming.popleft()])

    def queue(self, message, secure=True):
        raw = self.auth.seal(message) if secure else message.SerializeToString(deterministic=True)
        packet = cli.frame(raw)
        self.incoming.extend(packet)
        return packet

    def sendall(self, packet):
        from radio_pairing import Challenge, handshake_proof, session_nonce
        from radio_auth import RadioAuth

        raw = cli.unframe(packet[:-1])
        plain = pb.Frame.FromString(raw)
        self.sent.append(plain)
        if plain.WhichOneof("body") == "radio_handshake":
            wire = plain.radio_handshake
            out = pb.Frame(request_id=plain.request_id)
            out.radio_handshake.transport = self.transport
            if wire.stage == 0:
                if self.drop_begin:
                    self.closed = True
                    return
                self.challenge = Challenge(
                    self.uid, 99, self.transport, bytes(wire.client_nonce), bytes(range(32)), b""
                )
                out.radio_handshake.stage = 1
                out.radio_handshake.board = self.uid
                out.radio_handshake.session = 99
                out.radio_handshake.client_nonce = wire.client_nonce
                out.radio_handshake.nonce = self.challenge.nonce
                proof = handshake_proof(self.psk, self.challenge, 0)
                out.radio_handshake.proof = proof[:-1] + bytes([proof[-1] ^ self.bad_challenge])
            else:
                if self.drop_auth:
                    self.closed = True
                    return
                if wire.proof != handshake_proof(self.psk, self.challenge, 1):
                    raise ConnectionResetError("bad host proof")
                out.radio_handshake.stage = 3
                out.radio_handshake.board = self.uid
                out.radio_handshake.session = 99
                proof = handshake_proof(self.psk, self.challenge, 2)
                out.radio_handshake.proof = proof[:-1] + bytes([proof[-1] ^ self.bad_accept])
                self.auth = RadioAuth(
                    pb.Frame, self.psk, self.uid, 99, session_nonce(self.challenge), direction=1
                )
            if wire.stage == 0 and self.duplicate_challenge:
                duplicate = pb.Frame(request_id=out.request_id).SerializeToString(
                    deterministic=True
                )
                self.incoming.extend(
                    cli.frame(out.SerializeToString(deterministic=True) + duplicate)
                )
            else:
                self.queue(out, False)
            return
        message = self.auth.open(raw)
        self.messages.append(message)
        body = message.WhichOneof("body")
        reply = pb.Frame(request_id=message.request_id)
        if body == "hello":
            reply.info.unique_id = self.info_uid
            reply.info.protocol_version = 1
        elif body == "ping":
            reply.pong.time_us = 42
        elif self.retry:
            self.retry = False
            reply.error.code = 0x0502
            if self.clock is not None:
                self.clock.now = 2
        else:
            reply.result.ok = True
        self.queue(reply)


class RadioTcpTests(unittest.TestCase):
    def connect(self, model, **fields):
        with mock.patch.object(cli.socket, "create_connection", return_value=model):
            return cli.Client.connect_tcp(
                "test.invalid", 3333, pb, 7, model.code, notify=lambda m: None, **fields
            )

    def test_mutual_handshake_then_hello_and_close_without_plaintext_fallback(self):
        model = RadioSocketModel()
        client = self.connect(model)
        self.assertEqual(client.hello().unique_id, 7)
        self.assertEqual(
            [m.WhichOneof("body") for m in model.sent],
            ["radio_handshake", "radio_handshake", "hello"],
        )
        self.assertEqual(32, len(model.sent[-1].security))
        client.close()
        self.assertTrue(model.closed)
        self.assertIsNone(client.auth.keys)
        with self.assertRaises(ConnectionError):
            client.send("ping")

    def test_invalid_proof_fails_immediately_and_closes(self):
        model = RadioSocketModel()
        model.bad_challenge = True
        with mock.patch.object(cli.socket, "create_connection", return_value=model) as connect:
            with self.assertRaisesRegex(ValueError, "authentication failed"):
                cli.Client.connect_tcp("test.invalid", 3333, pb, 7, model.code)
        self.assertTrue(model.closed)
        self.assertEqual(connect.call_count, 1)
        self.assertEqual(len(model.sent), 1)

    def test_gateway_info_cannot_change_verified_identity(self):
        model = RadioSocketModel()
        model.info_uid = 8
        client = self.connect(model)
        with self.assertRaisesRegex(RuntimeError, "identity/protocol"):
            client.hello()
        self.assertTrue(client.closed)
        self.assertTrue(model.closed)

    def test_remote_retry_keeps_request_id_with_fresh_counter_after_ping(self):
        class Clock:
            now = 0

            def __call__(self):
                return self.now

        model = RadioSocketModel()
        client = self.connect(model, board=999)
        clock = Clock()
        model.clock = client.clock = clock
        client.last_ping = 0
        model.retry = True
        client.request("read_rows")
        messages = model.messages
        self.assertEqual(
            [m.WhichOneof("body") for m in messages], ["read_rows", "ping", "read_rows"]
        )
        self.assertEqual(messages[0].request_id, messages[2].request_id)
        self.assertEqual(messages[0].target_board, 999)
        self.assertEqual(messages[2].target_board, 999)
        counters = [struct.unpack_from("<Q", m.security, 8)[0] for m in messages]
        self.assertEqual(counters, [1, 2, 3])

    def test_plaintext_bad_mac_and_duplicate_notification_never_reach_callback(self):
        model = RadioSocketModel()
        client = self.connect(model)
        seen = []
        client.notify = seen.append
        plain = pb.Frame()
        plain.event.network = 256
        model.queue(plain, False)
        invalid = pb.Frame()
        invalid.event.network = 258
        altered = pb.Frame.FromString(model.auth.seal(invalid))
        altered.security = altered.security[:-1] + bytes([altered.security[-1] ^ 1])
        model.incoming.extend(cli.frame(altered.SerializeToString(deterministic=True)))
        signed = pb.Frame()
        signed.event.network = 257
        packet = model.queue(signed)
        model.incoming.extend(packet)
        for _ in range(600):
            client.receive()
        self.assertEqual(len(seen), 1)
        self.assertEqual(seen[0].event.network, 257)
        self.assertEqual(client.auth.rx, 2)

    def test_physical_usb_controls_fail_before_radio_write(self):
        model = RadioSocketModel()
        client = self.connect(model)
        with self.assertRaises(ValueError):
            client.radio_control("pair")
        with self.assertRaises(ValueError):
            client.request("radio_control", action=5)
        self.assertEqual(model.messages, [])

    def test_tcp_credentials_validate_before_connecting(self):
        model = RadioSocketModel()
        for fields in (
            dict(uid=0),
            dict(uid=True),
            dict(code=b"x"),
            dict(port=65536),
            dict(timeout=0),
            dict(host=""),
        ):
            args = dict(host="test.invalid", port=3333, proto=pb, uid=7, code=model.code)
            args.update(fields)
            with (
                self.subTest(fields=fields),
                mock.patch.object(cli.socket, "create_connection") as connect,
                self.assertRaises(ValueError),
            ):
                cli.Client.connect_tcp(**args)
            connect.assert_not_called()

    def test_eof_closes_keys_and_does_not_reconnect_application_commands(self):
        model = RadioSocketModel()
        client = self.connect(model)
        model.closed = True
        with (
            mock.patch.object(cli.socket, "create_connection") as connect,
            self.assertRaises(ConnectionError),
        ):
            client.receive()
        connect.assert_not_called()
        self.assertTrue(client.closed)
        self.assertIsNone(client.auth.keys)

    def test_cli_requires_uid_and_does_not_accept_secret_arguments(self):
        for args in (
            ["--tcp", "localhost", "rows"],
            ["--tcp", "localhost", "--gateway-uid", "7", "--pairing-code", "secret", "rows"],
            ["--tcp", "localhost", "--gateway-uid", "7", "radio-pair"],
            ["--tcp", "localhost", "--gateway-uid", "7", "topology-status", "123"],
        ):
            with (
                contextlib.redirect_stderr(io.StringIO()),
                mock.patch.object(cli.socket, "create_connection") as connect,
                self.assertRaises(SystemExit),
            ):
                cli.main(args)
            connect.assert_not_called()

    def test_bad_acceptance_and_noncanonical_challenge_never_send_application(self):
        for fault in ("bad_accept", "duplicate_challenge"):
            model = RadioSocketModel()
            setattr(model, fault, True)
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                self.connect(model)
            self.assertTrue(model.closed)
            self.assertEqual(model.messages, [])

    def test_pre_auth_disconnect_retries_with_fresh_nonce(self):
        first = RadioSocketModel()
        first.drop_begin = True
        second = RadioSocketModel()
        with mock.patch.object(
            cli.socket, "create_connection", side_effect=[first, second]
        ) as connect:
            client = cli.Client.connect_tcp(
                "test.invalid", 3333, pb, 7, first.code, notify=lambda m: None
            )
        self.addCleanup(client.close)
        self.assertEqual(connect.call_count, 2)
        self.assertTrue(first.closed)
        self.assertNotEqual(
            first.sent[0].radio_handshake.client_nonce, second.sent[0].radio_handshake.client_nonce
        )

    def test_authenticated_board_disconnect_is_not_reconnected(self):
        model = RadioSocketModel()
        model.drop_auth = True
        with (
            mock.patch.object(cli.socket, "create_connection", return_value=model) as connect,
            self.assertRaises(ConnectionError),
        ):
            cli.Client.connect_tcp("test.invalid", 3333, pb, 7, model.code)
        self.assertEqual(connect.call_count, 1)
        self.assertEqual(model.messages, [])
        self.assertTrue(model.closed)

    def test_connect_retry_deadline_is_bounded_without_sending_commands(self):
        now = [0]

        def clock():
            now[0] += 0.01
            return now[0]

        with (
            mock.patch.object(cli.time, "monotonic", side_effect=clock),
            mock.patch.object(cli.time, "sleep"),
            mock.patch.object(
                cli.socket, "create_connection", side_effect=ConnectionRefusedError()
            ) as connect,
            self.assertRaises(TimeoutError),
        ):
            cli.Client.connect_tcp("test.invalid", 3333, pb, 7, bytes(range(16)), timeout=0.05)
        self.assertGreater(connect.call_count, 0)
        self.assertLess(connect.call_count, 10)


class RadioCliTests(unittest.TestCase):
    def test_tcp_command_reads_code_without_echo_and_without_serial_dependency(self):
        model = RadioSocketModel()
        client = RadioTcpTests().connect(model)
        client.read_rows = lambda: []
        output = io.StringIO()
        with (
            mock.patch.object(cli.Client, "connect_tcp", return_value=client) as connect,
            mock.patch.object(sys, "stdin", io.StringIO(model.code.hex() + "\n")),
            mock.patch("getpass.getpass") as prompt,
            contextlib.redirect_stdout(output),
        ):
            cli.main(["--tcp", "localhost", "--gateway-uid", "7", "--pairing-stdin", "rows"])
        self.assertEqual(connect.call_args.args[4], model.code)
        self.assertNotIn(model.code.hex(), output.getvalue())
        prompt.assert_not_called()
        self.assertTrue(client.closed)


class BleModelStream:
    requires_radio_auth = True
    write_timeout = 3

    def __init__(self, model):
        self.model = model

    def write(self, packet):
        self.model.sendall(packet)
        return len(packet)

    def read(self, size):
        data = self.model.recv(size)
        if not data:
            raise ConnectionError("BLE EOF")
        return data

    def close(self):
        self.model.close()


class RadioBleTests(unittest.TestCase):
    def test_status_uses_same_message_and_cli_on_usb(self):
        transport = Transport()
        client = cli.Client(transport, pb, notify=lambda m: None)
        status = client.status()
        self.assertEqual(status["program_state"], 2)
        self.assertEqual(status["running"], [4, 7])
        output = io.StringIO()
        with (
            mock.patch.object(cli, "Client", return_value=client),
            mock.patch.dict(
                sys.modules,
                {
                    "serial": types.SimpleNamespace(
                        Serial=lambda *a, **k: contextlib.nullcontext(transport)
                    )
                },
            ),
            contextlib.redirect_stdout(output),
        ):
            cli.main(["--port", "usb", "status"])
        self.assertEqual(json.loads(output.getvalue())["status"]["cpu_load"], 0.25)

    def connect(self, model, **kwargs):
        from ble_transport import BleTransport

        stream = BleModelStream(model)
        with mock.patch.object(BleTransport, "open", return_value=stream):
            client = cli.Client.connect_ble(
                "mac-uuid", pb, 7, model.code, notify=lambda m: None, **kwargs
            )
        self.addCleanup(client.close)
        return client

    def test_ble_transport_domain_and_authenticated_hello(self):
        model = RadioSocketModel(1)
        client = self.connect(model)
        self.assertEqual(client.hello().unique_id, 7)
        # BEGIN has no asserted transport: firmware binds its physical link
        # into the challenge/proofs instead of trusting a client field.
        self.assertEqual(model.challenge.transport, 1)
        self.assertTrue(model.messages[0].security)

    def test_wrong_transport_and_invalid_proofs_do_not_fall_back(self):
        for transport, fault in (
            (0, None),
            (1, "bad_challenge"),
            (1, "bad_accept"),
            (1, "duplicate_challenge"),
        ):
            model = RadioSocketModel(transport)
            if fault:
                setattr(model, fault, True)
            with self.subTest(transport=transport, fault=fault), self.assertRaises(ValueError):
                self.connect(model)
            self.assertTrue(model.closed)
            self.assertEqual(model.messages, [])

    def test_ble_eof_wipes_session_reference_without_reconnect(self):
        from ble_transport import BleTransport

        model = RadioSocketModel(1)
        client = self.connect(model)
        model.closed = True
        with mock.patch.object(BleTransport, "open") as connect, self.assertRaises(ConnectionError):
            client.receive()
        connect.assert_not_called()
        self.assertIsNone(client.auth.keys)
        self.assertTrue(client.closed)

    def test_bare_ble_stream_cannot_create_plaintext_client(self):
        stream = BleModelStream(RadioSocketModel(1))
        with self.assertRaises(ValueError):
            cli.Client(stream, pb)

    def test_ble_cli_hides_code_and_prints_only_smp_pin_for_os_prompt(self):
        from radio_pairing import ble_passkey

        model = RadioSocketModel(1)
        client = self.connect(model)
        client.read_rows = lambda: []
        output = io.StringIO()
        errors = io.StringIO()
        with (
            mock.patch.object(cli.Client, "connect_ble", return_value=client) as connect,
            mock.patch.object(sys, "stdin", io.StringIO(model.code.hex() + "\n")),
            contextlib.redirect_stdout(output),
            contextlib.redirect_stderr(errors),
        ):
            cli.main(["--ble", "mac-uuid", "--gateway-uid", "7", "--pairing-stdin", "rows"])
        self.assertEqual(connect.call_args.args[3], model.code)
        self.assertEqual(connect.call_args.kwargs["timeout"], 30)
        self.assertNotIn(model.code.hex(), output.getvalue() + errors.getvalue())
        self.assertIn(ble_passkey(model.code, 7), errors.getvalue())
        self.assertTrue(client.closed)

    def test_ble_cli_rejects_ambiguous_connections_and_usb_controls_before_open(self):
        from ble_transport import BleTransport

        for args in (
            ["--ble", "x", "rows"],
            ["--ble", "x", "--tcp", "localhost", "rows"],
            ["--ble", "x", "--gateway-uid", "7", "radio-pair"],
            ["--ble", "x", "--gateway-uid", "7", "topology-status", "123"],
            ["--ble", "x", "--gateway-uid", "7", "--pairing-code", "secret", "rows"],
        ):
            with (
                contextlib.redirect_stderr(io.StringIO()),
                mock.patch.object(BleTransport, "open") as connect,
                self.assertRaises(SystemExit),
            ):
                cli.main(args)
            connect.assert_not_called()


class OptionalHardwareTests(unittest.TestCase):
    def test_selecting_another_board_discards_confirmed_matrix_capability(self):
        client = cli.Client(Transport(), pb)
        client.optional_features = dict(
            known=True, matrix_connections=True, buffered_reference=True
        )
        client.board = 200
        self.assertEqual(
            dict(known=False, matrix_connections=False, buffered_reference=False),
            client.optional_features,
        )
        with self.assertRaisesRegex(ValueError, "matrix connections unavailable"):
            client.set_rows([(0, "net")])

    def test_gateway_only_handshake_cannot_enable_remote_matrix_rows(self):
        gateway = pb.Info(
            unique_id=100,
            protocol_version=1,
            optional_hardware_known=True,
            matrix_available=True,
            buffered_reference_available=True,
        )
        for target in (0, 200):
            client = cli.Client(Transport(), pb, board=target)
            with mock.patch.object(client, "request", return_value=gateway) as request:
                self.assertEqual(100, client.hello(gateway_only=True).unique_id)
                self.assertEqual(not bool(target), client.optional_features["known"])
                self.assertEqual(not bool(target), client.optional_features["matrix_connections"])
                if target:
                    with self.assertRaisesRegex(ValueError, "matrix connections unavailable"):
                        client.set_rows([(0, "net")])
                request.assert_called_once_with("hello", expected="info", protocol_version=1)

    def test_disconnect_clears_previous_optional_feature_snapshot(self):
        client = cli.Client(Transport(), pb)
        client.optional_features = dict(
            known=True, matrix_connections=True, buffered_reference=True
        )
        client.close()
        self.assertEqual(
            dict(known=False, matrix_connections=False, buffered_reference=False),
            client.optional_features,
        )

    def test_matrix_rows_require_confirmed_capability_before_transport(self):
        transport = Transport()
        client = cli.Client(transport, pb)
        for features in [{}, dict(known=True, matrix_connections=False)]:
            client.optional_features = features
            with self.assertRaisesRegex(ValueError, "matrix connections unavailable"):
                client.set_rows([(0, "net")])
        self.assertEqual([], transport.messages)
        client.optional_features = dict(known=True, matrix_connections=True)
        client.set_rows([(0, "net")])
        self.assertEqual(5, transport.messages[-1].set_rows.rows[0].mode)

    def test_failed_hello_clears_previous_optional_feature_snapshot(self):
        client = cli.Client.__new__(cli.Client)
        client.optional_features = dict(
            known=True, matrix_connections=True, buffered_reference=True
        )
        with mock.patch.object(client, "request", side_effect=RuntimeError("link lost")):
            with self.assertRaisesRegex(RuntimeError, "link lost"):
                client.hello()
        self.assertEqual(
            dict(known=False, matrix_connections=False, buffered_reference=False),
            client.optional_features,
        )

    def test_legacy_or_unknown_never_offers_matrix_or_buffered_reference(self):
        for info in [
            types.SimpleNamespace(),
            pb.Info(),
            pb.Info(matrix_available=True, buffered_reference_available=True),
        ]:
            self.assertEqual(
                dict(known=False, matrix_connections=False, buffered_reference=False),
                cli.optional_hardware(info),
            )

    def test_absent_present_and_inconsistent_flags_roundtrip_through_c_codec(self):
        for present in [False, True]:
            message = pb.Frame(request_id=1)
            message.info.optional_hardware_known = True
            message.info.matrix_available = present
            message.info.buffered_reference_available = True
            wire = subprocess.check_output([PEER], input=cli.frame(message.SerializeToString()))
            observed = pb.Frame.FromString(cli.unframe(wire[:-1])).info
            self.assertEqual(
                dict(known=True, matrix_connections=present, buffered_reference=present),
                cli.optional_hardware(observed),
            )


class LoaderSafetyTransport(Transport):
    def __init__(self):
        super().__init__()
        self.boot = bytes(range(1, 17))
        self.uid = 30962499065124
        self.permit = self.boot + (7).to_bytes(8, "little") + (2).to_bytes(4, "little")
        self.denied = False
        self.bad_nonce = False
        self.prefix = 0

    def write(self, packet):
        packet = subprocess.check_output([PEER], input=packet)
        message = pb.Frame.FromString(cli.unframe(packet[:-1]))
        self.messages.append(message)
        reply = pb.Frame(request_id=message.request_id)
        kind = message.WhichOneof("body")
        if kind == "hello":
            reply.info.protocol_version = 1
            reply.info.unique_id = self.uid
            reply.info.boot_id = self.boot
            reply.info.program_identity_version = reply.info.loader_safety_version = 1
        elif kind == "read_loader_safety":
            evidence = reply.loader_safety_status
            evidence.safety_version = 1
            evidence.backbone_uid = self.uid
            evidence.boot_id = self.boot
            evidence.boot_availability = evidence.permit_availability = pb.IDENTITY_KNOWN
            evidence.request_nonce = message.read_loader_safety.request_nonce + self.bad_nonce
            evidence.decision = pb.LOADER_WRITE_DENIED if self.denied else pb.LOADER_WRITE_ALLOWED
            evidence.reason = (
                pb.LOADER_REASON_BENCH_INTERLOCK if self.denied else pb.LOADER_REASON_READY
            )
            evidence.safety_permit_id = self.permit
            evidence.controller_epoch = 2
            evidence.controller_availability = pb.IDENTITY_KNOWN
            evidence.configuration.availability = pb.IDENTITY_ABSENT
        elif kind == "load_begin":
            assert bytes(message.load_begin.safety_permit_id) == self.permit
            self.prefix = 0
            reply.result.ok = True
            reply.result.load_attempt = 1
            reply.result.safety_permit_id = self.permit
        elif kind == "load_chunk":
            assert message.load_chunk.load_attempt == 1
            self.prefix += len(message.load_chunk.data)
            reply.ack.next_index = message.load_chunk.index + 1
            reply.ack.load_attempt = 1
            reply.ack.safety_permit_id = self.permit
            reply.ack.confirmed_prefix = self.prefix
        elif kind == "load_end":
            assert message.load_end.load_attempt == 1
            assert bytes(message.load_end.safety_permit_id) == self.permit
            reply.result.ok = True
            reply.result.load_attempt = 1
            reply.result.safety_permit_id = self.permit
            reply.result.confirmed_prefix = self.prefix
        else:
            raise AssertionError(f"unexpected Safety side effect: {kind}")
        wire = subprocess.check_output([PEER], input=cli.frame(reply.SerializeToString()))
        self.incoming.extend(wire)
        return len(packet)


class LoaderSafetyTests(unittest.TestCase):
    def test_query_is_correlated_and_only_reads(self):
        transport = LoaderSafetyTransport()
        client = cli.Client(transport, pb)
        client.hello()
        self.assertEqual(pb.LOADER_WRITE_ALLOWED, client.loader_safety().decision)
        self.assertEqual(
            ["hello", "read_loader_safety"],
            [message.WhichOneof("body") for message in transport.messages],
        )

    def test_nonce_mismatch_is_rejected_without_retry_or_deploy(self):
        transport = LoaderSafetyTransport()
        client = cli.Client(transport, pb)
        client.hello()
        transport.bad_nonce = True
        with self.assertRaisesRegex(ValueError, "uncorrelated"):
            client.loader_safety()
        self.assertEqual(2, len(transport.messages))

    def test_unknown_capability_never_sends_query(self):
        transport = Transport()
        client = cli.Client(transport, pb)
        client.hello()
        with self.assertRaises(NotImplementedError):
            client.loader_safety()
        self.assertEqual(1, len(transport.messages))

    def test_strict_upload_binds_every_receipt_and_never_starts_vm(self):
        transport = LoaderSafetyTransport()
        client = cli.Client(transport, pb)
        client.hello()
        package = pathlib.Path(PEER).resolve().parent / "programs" / "loader_large.sbp"
        if not package.exists():
            header = package.with_name("loader_large_sbp.h").read_text()
            import re

            data = bytes(int(value, 16) for value in re.findall(r"0x([0-9a-fA-F]{2})\b", header))
            with tempfile.TemporaryDirectory() as directory:
                package = pathlib.Path(directory) / "B.sbbp"
                package.write_bytes(data)
                client.load(package)
        else:
            client.load(package)
        kinds = [message.WhichOneof("body") for message in transport.messages]
        self.assertEqual(
            [
                "hello",
                "read_loader_safety",
                "load_begin",
                "load_chunk",
                "load_chunk",
                "load_end",
            ],
            kinds,
        )


if __name__ == "__main__":
    unittest.main()
