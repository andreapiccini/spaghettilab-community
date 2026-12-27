"""Exercise production threaded transport at the async Bleak API boundary.

No Bluetooth adapter is opened. Link security is enforced separately by the
actual ESP backend tests; this suite proves stream/lifetime behavior, not RF.
"""

import asyncio
import sys
import threading
import types
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import ble_transport as bt


class GattError(Exception):
    def __init__(self, code):
        self.code = code


class Model:
    def __init__(self):
        self.parts = []
        self.calls = []
        self.mtu = 23
        self.client = None
        self.fail = 0
        self.overflow = False
        self.slow = False
        self.missing = False
        self.not_found = False
        self.disconnects = 0

    async def find(self, address, **kwargs):
        self.calls.append(("find", address, kwargs))
        if self.slow:
            await asyncio.sleep(10)
        return None if self.not_found else object()

    def factory(self, device, **kwargs):
        model = self

        class Client:
            def __init__(self):
                self.kwargs = kwargs
                self.mtu_size = model.mtu
                self.is_connected = False
                chars = [
                    types.SimpleNamespace(uuid=bt.RX, properties=["write"]),
                    types.SimpleNamespace(uuid=bt.TX, properties=["notify"]),
                ]
                self.services = types.SimpleNamespace(
                    get_service=lambda uuid: (
                        None if model.missing else types.SimpleNamespace(characteristics=chars)
                    )
                )

            async def connect(self):
                self.is_connected = True

            async def start_notify(self, char, callback):
                model.calls.append(("notify", char.uuid))
                self.callback = callback

            async def write_gatt_char(self, char, data, *, response):
                model.calls.append(("write", char.uuid, bytes(data), response))
                if model.fail:
                    raise GattError(model.fail)
                model.parts.append(bytes(data))
                if data != b"\0":
                    if model.overflow:
                        for _ in range(40):
                            self.callback(None, bytearray(244))
                    else:
                        self.callback(None, bytearray(data))

            async def disconnect(self):
                model.disconnects += 1
                self.is_connected = False
                kwargs["disconnected_callback"](self)

        self.client = Client()
        return self.client

    def modules(self):
        return {
            "bleak": types.SimpleNamespace(
                BleakClient=self.factory,
                BleakScanner=types.SimpleNamespace(find_device_by_address=self.find),
            ),
            "bleak.exc": types.SimpleNamespace(BleakGATTProtocolError=GattError),
        }


class TransportTests(unittest.TestCase):
    def open(self, model, **kwargs):
        with mock.patch.dict(sys.modules, model.modules()):
            transport = bt.BleTransport.open("mac-uuid", **kwargs)
        self.addCleanup(transport.close)
        return transport

    def drain(self, transport, n):
        out = bytearray()
        for _ in range(100):
            if len(out) == n:
                break
            out.extend(transport.read(n - len(out)))
        self.assertEqual(len(out), n)
        return bytes(out)

    def test_exact_stream_write_with_response_at_minimum_mtu(self):
        model = Model()
        transport = self.open(model)
        data = bytes(range(256)) * 2 + b"123"
        self.assertEqual(transport.write(data), len(data))
        self.assertEqual(self.drain(transport, len(data)), data)
        self.assertEqual(model.parts[0], b"\0")
        self.assertEqual(b"".join(model.parts[1:]), data)
        self.assertTrue(all(c[3] and len(c[2]) <= 20 for c in model.calls if c[0] == "write"))
        self.assertTrue(model.client.kwargs["pair"])
        self.assertEqual(model.client.kwargs["services"], [bt.SERVICE])
        transport.close()
        self.assertEqual(model.disconnects, 1)
        self.assertFalse(transport._thread.is_alive())

    def test_large_mtu_clamps_fragment_to_firmware_244_and_preserves_partial_reads(self):
        model = Model()
        model.mtu = 517
        transport = self.open(model)
        data = bytes(range(256)) * 2
        transport.write(data)
        self.assertEqual([len(x) for x in model.parts[1:]], [244, 244, 24])
        self.assertEqual(transport.read(1) + self.drain(transport, 511), data)

    def test_atomic_resource_refusal_retries_only_rejected_fragment(self):
        model = Model()
        transport = self.open(model)
        original = model.client.write_gatt_char
        once = True

        async def write(char, data, **kwargs):
            nonlocal once
            if once and len(model.parts) == 2:
                once = False
                raise GattError(0x11)
            await original(char, data, **kwargs)

        model.client.write_gatt_char = write
        data = b"abc" * 30
        transport.write(data)
        self.assertEqual(b"".join(model.parts[1:]), data)
        self.assertEqual(self.drain(transport, len(data)), data)

    def test_nonresource_att_error_closes_without_replay(self):
        model = Model()
        transport = self.open(model)
        model.fail = 5
        with self.assertRaises(ConnectionError):
            transport.write(b"never retry")
        self.assertEqual(model.parts, [b"\0"])
        self.assertFalse(transport._thread.is_alive())
        with self.assertRaises(ConnectionError):
            transport.read(1)

    def test_resource_deadline_closes_session(self):
        model = Model()
        transport = self.open(model)
        model.fail = 0x11
        transport.write_timeout = 0.03
        with self.assertRaises(ConnectionError):
            transport.write(b"bounded")
        self.assertTrue(transport.closed)
        self.assertFalse(transport._thread.is_alive())

    def test_notification_overflow_retires_instead_of_truncating_stream(self):
        model = Model()
        transport = self.open(model)
        model.overflow = True
        with self.assertRaises(ConnectionError):
            transport.write(b"overflow")
        with self.assertRaises(ConnectionError):
            transport.read(1)
        self.assertEqual(len(transport._incoming), 0)
        self.assertFalse(transport._thread.is_alive())

    def test_disconnect_wakes_reader_and_ignores_late_notifications(self):
        model = Model()
        transport = self.open(model)
        result = []

        def read():
            try:
                transport.read(1)
            except ConnectionError:
                result.append("closed")

        reader = threading.Thread(target=read)
        reader.start()
        transport._loop.call_soon_threadsafe(
            model.client.kwargs["disconnected_callback"], model.client
        )
        reader.join(1)
        transport.close()
        model.client.callback(None, b"late")
        self.assertEqual(result, ["closed"])
        self.assertEqual(len(transport._incoming), 0)

    def test_connection_and_profile_failures_cleanup(self):
        for field in ("not_found", "missing", "slow"):
            with self.subTest(field=field):
                model = Model()
                setattr(model, field, True)
                before = {t.ident for t in threading.enumerate() if t.name == "flow_ble"}
                with (
                    mock.patch.dict(sys.modules, model.modules()),
                    self.assertRaises((ConnectionError, TimeoutError)),
                ):
                    bt.BleTransport.open("mac-uuid", timeout=0.04)
                self.assertEqual(
                    {t.ident for t in threading.enumerate() if t.name == "flow_ble"}, before
                )

    def test_validation_and_optional_import_have_no_adapter_side_effect(self):
        for address, timeout in [("", 1), ("x", True), ("x", float("nan")), ("x", 0), ("x\0", 1)]:
            with self.assertRaises(ValueError):
                bt.BleTransport.open(address, timeout=timeout)
        with (
            mock.patch.dict(sys.modules, {"bleak": None}),
            self.assertRaisesRegex(RuntimeError, "requirements-ble"),
        ):
            bt.BleTransport.open("x")


if __name__ == "__main__":
    unittest.main()
