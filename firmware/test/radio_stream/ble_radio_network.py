"""Production Client/BleTransport and actual three-firmware CAN network.

Only Bleak OS GATT and simulated physical BLE HAL are boundaries. Notifications,
write admission and disconnect use actual radio/Flow handlers. No MAC, route,
owner, discovery, application or OTA result is fabricated. A lock serializes the
model's process pipes; it does not claim native firmware concurrency or RF/SMP.
"""

import asyncio
import importlib
import sys
import threading
import types
from unittest import mock


class GattError(Exception):
    def __init__(self, code):
        self.code = code


def create_network(base, binary, Board, fault=None):
    class BleNetwork(base):
        def __init__(self):
            self.io = threading.RLock()
            self.radio_owner = False
            self.client = None
            self.code = None
            self.central = None
            super().__init__(binary, Board, fault)

        def command(self, b, command):
            with self.io:
                super().command(b, command)

        def tick(self):
            with self.io:
                super().tick()

        def collect(self, b):
            super().collect(b)
            if self.radio_owner and b is self.boards[0]:
                assert not b.usb, "BLE reply leaked to unplugged USB"

        def disconnect_gateway(self):
            self.command(self.boards[0], "BLE_DETACH")

        def exchange(self, command):
            with self.io:
                self.command(self.a, command)
                error = self.a.ble_status[0]
                # One millisecond virtual polling, preserving every100us network
                # delivery/context step. Wall time is not MCU/RF timing evidence.
                for _ in range(10):
                    self.tick()
                _, connected, _ = self.a.ble_status
                packets = self.a.ble[:]
                self.a.ble.clear()
                return error, connected, packets

        async def find(self, address, **kwargs):
            return object()

        def factory(self, device, **kwargs):
            network = self
            bt = importlib.import_module("ble_transport")

            class Central:
                def __init__(self):
                    self.mtu_size = 247
                    self.is_connected = False
                    self.callback = None
                    self.poll = None
                    self.lock = asyncio.Lock()
                    chars = [
                        types.SimpleNamespace(uuid=bt.RX, properties=["write"]),
                        types.SimpleNamespace(uuid=bt.TX, properties=["notify"]),
                    ]
                    self.services = types.SimpleNamespace(
                        get_service=lambda uuid: types.SimpleNamespace(characteristics=chars)
                    )

                async def command(self, line):
                    async with self.lock:
                        error, connected, packets = await asyncio.to_thread(network.exchange, line)
                        for packet in packets:
                            if self.callback:
                                self.callback(None, bytearray(packet))
                        if error:
                            raise GattError(0x11 if error == 0x0F02 else 0x0E)
                        if self.is_connected and not connected:
                            self.is_connected = False
                            kwargs["disconnected_callback"](self)

                async def connect(self):
                    await self.command("BLE_ATTACH")
                    self.is_connected = True

                async def polling(self):
                    while self.is_connected:
                        await self.command("BLE_POLL")
                        await asyncio.sleep(0.001)

                async def start_notify(self, char, callback):
                    self.callback = callback
                    self.poll = asyncio.create_task(self.polling())

                async def write_gatt_char(self, char, data, *, response):
                    if not response or char.uuid != bt.RX or not 0 < len(data) <= 244:
                        raise AssertionError("invalid central GATT write")
                    await self.command("BLE_WRITE " + bytes(data).hex())

                async def disconnect(self):
                    self.is_connected = False
                    if self.poll:
                        self.poll.cancel()
                        try:
                            await self.poll
                        except asyncio.CancelledError:
                            pass
                    await self.command("BLE_DETACH")
                    kwargs["disconnected_callback"](self)

            self.central = Central()
            return self.central

        def open_radio(self, cli, proto, board=0, notify=lambda _: None):
            if self.code is None:
                peer = importlib.import_module("test_network_peer")
                usb = cli.Client(peer.Serial(self), proto, clock=self.clock, notify=lambda _: None)
                assert usb.hello(gateway_only=True).unique_id == self.a.uid
                self.run_for(3200000, usb)
                usb.radio_control("ble")
                self.code = usb.radio_control("pair")["pairing_code"]
                usb.close()
                self.command(self.a, "USB_LINK 0")
                self.run_for(1000)
                self.a.usb.clear()
                self.radio_owner = True
            if self.client:
                self.client.close()
            modules = {
                "bleak": types.SimpleNamespace(
                    BleakClient=self.factory,
                    BleakScanner=types.SimpleNamespace(find_device_by_address=self.find),
                ),
                "bleak.exc": types.SimpleNamespace(BleakGATTProtocolError=GattError),
            }
            with mock.patch.dict(sys.modules, modules):
                client = cli.Client.connect_ble(
                    "modeled-gatt-address",
                    proto,
                    self.a.uid,
                    self.code,
                    timeout=12,
                    board=board,
                    notify=notify,
                )
            client.clock = self.clock
            client.last_ping = self.clock()
            self.client = client
            return client

        def close(self):
            if self.client:
                self.client.close()
            super().close()

    return BleNetwork()
