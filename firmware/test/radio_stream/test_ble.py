"""Production Client/BleTransport -> Bleak boundary -> real firmware BLE HAL.

The fixture executes all firmware contexts, real pairing, MAC, ownership and
application handlers. Only the OS GATT/physical HAL boundary is modeled. Actual
ESP backend security/ownership tests remain separate; no RF claim is made.
"""

import asyncio
import subprocess
import sys
import types
import threading
import unittest
from pathlib import Path
from unittest import mock

PEER = sys.argv.pop(1)
sys.path.insert(0, sys.argv.pop(1))
PACKAGE = sys.argv.pop(1)
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import flow_cli as cli
import flow_pb2 as pb
import ble_transport as bt


class GattError(Exception):
    def __init__(self, code):
        self.code = code


class FirmwareBoundary:
    def __init__(self):
        self.io_lock = threading.Lock()
        self.proc = subprocess.Popen(
            [PEER], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True
        )
        while True:
            line = self.proc.stdout.readline()
            if line.startswith("USB_STATUS "):
                self.usb_status = pb.Frame.FromString(bytes.fromhex(line[11:].strip())).status
            if line.startswith("READY "):
                break
            if not line:
                raise RuntimeError("BLE fixture setup failed: " + self.proc.stderr.read())
        _, uid, code = line.split()
        self.uid = int(uid, 16)
        self.code = bytes.fromhex(code)
        self.clients = []

    def exchange(self, command):
        with self.io_lock:
            return self._exchange(command)

    def _exchange(self, command):
        self.proc.stdin.write(command + "\n")
        self.proc.stdin.flush()
        packets = []
        while True:
            line = self.proc.stdout.readline()
            if not line:
                raise ConnectionError("BLE fixture exited")
            if line.startswith("DATA "):
                packets.append(bytes.fromhex(line[5:].strip()))
            elif line.startswith("RESULT "):
                _, error, connected = line.split()
                return int(error), bool(int(connected)), packets
            else:
                raise RuntimeError("unexpected BLE boundary output: " + line)

    async def find(self, address, **kwargs):
        return object()

    def factory(self, device, **kwargs):
        boundary = self

        class Central:
            def __init__(self):
                self.mtu_size = 247
                self.is_connected = False
                self.callback = None
                self.poll = None
                self.lock = asyncio.Lock()
                self.parts = []
                chars = [
                    types.SimpleNamespace(uuid=bt.RX, properties=["write"]),
                    types.SimpleNamespace(uuid=bt.TX, properties=["notify"]),
                ]
                self.services = types.SimpleNamespace(
                    get_service=lambda uuid: types.SimpleNamespace(characteristics=chars)
                )

            async def command(self, line):
                async with self.lock:
                    error, connected, packets = await asyncio.to_thread(boundary.exchange, line)
                    for packet in packets:
                        if self.callback:
                            self.callback(None, bytearray(packet))
                    if error:
                        raise GattError(0x11 if error == 0x0F02 else 0x0E)
                    if self.is_connected and not connected:
                        self.is_connected = False
                        kwargs["disconnected_callback"](self)

            async def connect(self):
                await self.command("ATTACH")
                self.is_connected = True

            async def polling(self):
                while self.is_connected:
                    await self.command("POLL")
                    await asyncio.sleep(0.001)

            async def start_notify(self, char, callback):
                self.callback = callback
                self.poll = asyncio.create_task(self.polling())

            async def write_gatt_char(self, char, data, *, response):
                if not response or char.uuid != bt.RX or len(data) > 244:
                    raise AssertionError("invalid central GATT write")
                self.parts.append(bytes(data))
                await self.command("WRITE " + bytes(data).hex())

            async def disconnect(self):
                self.is_connected = False
                if self.poll:
                    self.poll.cancel()
                    try:
                        await self.poll
                    except asyncio.CancelledError:
                        pass
                await self.command("DETACH")
                kwargs["disconnected_callback"](self)

        central = Central()
        self.clients.append(central)
        return central

    def modules(self):
        return {
            "bleak": types.SimpleNamespace(
                BleakClient=self.factory,
                BleakScanner=types.SimpleNamespace(find_device_by_address=self.find),
            ),
            "bleak.exc": types.SimpleNamespace(BleakGATTProtocolError=GattError),
        }

    def close(self):
        if self.proc.poll() is None:
            self.proc.stdin.write("QUIT\n")
            self.proc.stdin.flush()
        try:
            out, err = self.proc.communicate(timeout=3)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            self.proc.communicate()
            raise
        if self.proc.returncode:
            raise AssertionError(f"BLE firmware failed: {self.proc.returncode}: {err}")


class BleFlowTests(unittest.TestCase):
    def setUp(self):
        self.boundary = FirmwareBoundary()
        self.addCleanup(self.boundary.close)

    def connect(self, **kwargs):
        uid = kwargs.pop("uid", self.boundary.uid)
        code = kwargs.pop("code", self.boundary.code)
        with mock.patch.dict(sys.modules, self.boundary.modules()):
            return cli.Client.connect_ble(
                "mac-uuid", pb, uid, code, notify=lambda m: None, **kwargs
            )

    def test_real_mutual_ble_proof_rows_capture_and_cached_result(self):
        with self.connect() as client:
            self.assertEqual(client.hello().unique_id, self.boundary.uid)
            self.assertEqual(len(client.read_rows()), 16)
            client.set_rows([(2, "input")])
            request = client._last_request
            counter = client.auth.rx
            client._write_message(request)
            for _ in range(1000):
                message = client.receive()
                if message and message.request_id == request.request_id:
                    break
            else:
                self.fail("no cached signed Result")
            self.assertTrue(message.result.ok)
            self.assertGreater(client.auth.rx, counter)
            record = client.capture(4, False, 1000, 256, timeout=10)
            self.assertEqual(record["samples"], 256)
            self.assertEqual(client.read_rows()[2]["mode"], 3)
        self.assertIsNone(client.auth.keys)

    def test_ble_status_matches_actual_usb_handler_snapshot(self):
        with self.connect() as client:
            client.hello()
            status = client.request("status", expected="status")
            self.assertEqual(
                status.SerializeToString(deterministic=True),
                self.boundary.usb_status.SerializeToString(deterministic=True),
            )
            self.assertEqual(client.status()["program_state"], status.program_state)

    def test_actual_multichunk_loader_and_reconnect_have_new_keys(self):
        with self.connect() as client:
            client.hello()
            client.load(PACKAGE)
            old = client.auth.session
        with self.connect() as client:
            client.hello()
            self.assertNotEqual(client.auth.session, old)
            self.assertEqual(len(client.read_rows()), 16)

    def test_wrong_code_and_uid_never_open_flow_or_fall_back(self):
        for kwargs in ({"uid": self.boundary.uid + 1}, {"code": bytes(16)}):
            with self.subTest(kwargs=list(kwargs)):
                with self.assertRaises((ValueError, ConnectionError, TimeoutError)):
                    self.connect(timeout=1, **kwargs)
        with self.connect() as client:
            client.hello()
            self.assertEqual(len(client.read_rows()), 16)

    def test_all_commands_remain_authenticated_and_radio_control_is_denied(self):
        with self.connect() as client:
            client.hello()
            count = len(self.boundary.clients[0].parts)
            with self.assertRaises(ValueError):
                client.send("radio_control", action=0)
            self.assertEqual(len(self.boundary.clients[0].parts), count)
            client.close()
            with self.assertRaises(ConnectionError):
                client.read_rows()
            self.assertIsNone(client.auth.keys)

    def test_invalid_inputs_rejected_before_ble_open(self):
        with mock.patch.object(bt.BleTransport, "open") as connect:
            for kwargs in ({"uid": 0}, {"code": b""}, {"timeout": float("nan")}, {"board": True}):
                with self.assertRaises(ValueError):
                    self.connect(**kwargs)
            connect.assert_not_called()


if __name__ == "__main__":
    unittest.main()
