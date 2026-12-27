"""Bounded synchronous Flow stream over Bleak 3.x's async GATT API.

One event loop owns one physical connection. No reconnection, command replay,
credential storage or Flow dispatch happens in callbacks. Importing this module
never imports Bleak or accesses Bluetooth; USB and TCP do not need it installed.
"""

import asyncio
import math
import sys
import threading

SERVICE = "8f6e0001-52d3-4f4a-9e43-535042424c45"
RX = "8f6e0002-52d3-4f4a-9e43-535042424c45"
TX = "8f6e0003-52d3-4f4a-9e43-535042424c45"
MAX_BUFFER = 8192


class BleTransport:
    requires_radio_auth = True

    @classmethod
    def open(cls, address, *, timeout=30):
        if sys.version_info < (3, 11):
            raise RuntimeError("BLE requires Python 3.11 or newer")
        if (
            not isinstance(address, str)
            or not address.strip()
            or "\x00" in address
            or len(address) > 128
            or isinstance(timeout, bool)
            or not isinstance(timeout, (int, float))
            or not math.isfinite(timeout)
            or timeout <= 0
        ):
            raise ValueError("invalid BLE address or timeout")
        try:
            from bleak import BleakClient, BleakScanner
            from bleak.exc import BleakGATTProtocolError
        except ImportError as error:
            raise RuntimeError("BLE requires tools/requirements-ble.txt (Bleak 3.x)") from error
        self = cls()
        self.closed = False
        self.write_timeout = 3
        self._condition = threading.Condition()
        self._write_lock = threading.Lock()
        self._incoming = bytearray()
        self._error = None
        self._ready = threading.Event()
        self._loop = self._task = self._client = None
        self._stopping = False
        self._gatt_error = BleakGATTProtocolError
        self._thread = threading.Thread(
            target=self._run,
            args=(address, timeout, BleakClient, BleakScanner),
            name="flow_ble",
            daemon=True,
        )
        self._thread.start()
        if not self._ready.wait(timeout):
            self.close()
            raise TimeoutError("BLE discovery/pairing deadline expired")
        with self._condition:
            error = self._error
            closed = self.closed
        if error is not None or closed:
            self.close()
            raise ConnectionError("BLE setup failed") from error
        return self

    def _fail(self, error):
        with self._condition:
            if self._error is None:
                self._error = error
            self.closed = True
            self._incoming.clear()
            self._condition.notify_all()
        self._ready.set()

    def _notify(self, sender, data):
        # Called only by the owning loop. A dropped byte breaks stream framing,
        # so overflow/invalid notification retires the whole physical session.
        with self._condition:
            if self.closed:
                return
            if not 0 < len(data) <= 244 or len(self._incoming) + len(data) > MAX_BUFFER:
                self._fail(ConnectionError("BLE notification buffer overflow or invalid length"))
                self._task.cancel()
                return
            self._incoming.extend(data)
            self._condition.notify_all()

    def _disconnected(self, client):
        self._fail(ConnectionError("BLE connection closed by board"))
        if not self._stopping and self._task is not None and not self._task.done():
            self._task.cancel()

    async def _serve(self, address, timeout, client_class, scanner):
        self._loop = asyncio.get_running_loop()
        self._task = asyncio.current_task()
        try:
            async with asyncio.timeout(timeout):
                if self.closed:
                    return
                device = await scanner.find_device_by_address(
                    address, timeout=timeout, service_uuids=[SERVICE]
                )
                if device is None:
                    raise ConnectionError("BLE peripheral not found")
                if self.closed:
                    return
                self._client = client_class(
                    device,
                    disconnected_callback=self._disconnected,
                    services=[SERVICE],
                    pair=True,
                    timeout=timeout,
                )
                await self._client.connect()
                service = self._client.services.get_service(SERVICE)
                if service is None:
                    raise ConnectionError("BLE Flow service missing")
                rx = [c for c in service.characteristics if c.uuid.lower() == RX]
                tx = [c for c in service.characteristics if c.uuid.lower() == TX]
                if (
                    len(rx) != 1
                    or len(tx) != 1
                    or "write" not in rx[0].properties
                    or "notify" not in tx[0].properties
                ):
                    raise ConnectionError("BLE Flow characteristics missing or ambiguous")
                self._rx = rx[0]
                await self._client.start_notify(tx[0], self._notify)
                # On macOS pair=True is ignored. Access to this protected
                # characteristic triggers/waits for OS authentication. An empty
                # COBS delimiter is harmless and proves write admission before
                # starting the short Flow proof deadline.
                await self._write(b"\0", timeout)
                if self.closed or not self._client.is_connected:
                    raise ConnectionError("BLE setup disconnected")
                self._ready.set()
            await asyncio.Future()  # lifetime ends through cancellation, never reconnect
        finally:
            self._stopping = True
            if self._client is not None:
                try:
                    await asyncio.wait_for(self._client.disconnect(), 3)
                except Exception:
                    pass

    def _run(self, *args):
        try:
            asyncio.run(self._serve(*args))
        except asyncio.CancelledError:
            pass
        except Exception as error:
            self._fail(error)
        finally:
            self._fail(ConnectionError("BLE connection is closed"))

    def read(self, size):
        if type(size) is not int or size <= 0:
            raise ValueError("invalid BLE read size")
        with self._condition:
            if not self._incoming and not self.closed:
                self._condition.wait(0.05)
            if self.closed:
                raise ConnectionError("BLE connection is closed") from self._error
            count = min(size, len(self._incoming))
            data = bytes(self._incoming[:count])
            del self._incoming[:count]
            return data

    async def _write(self, packet, timeout):
        async with asyncio.timeout(timeout):
            # BlueZ may report23 even when larger MTU was negotiated. Twenty
            # bytes remain safe there; never use the write-without-response API.
            mtu = self._client.mtu_size
            if type(mtu) is not int or mtu < 23:
                raise ConnectionError("invalid BLE MTU")
            fragment = min(mtu - 3, 244)
            for at in range(0, len(packet), fragment):
                piece = packet[at : at + fragment]
                while True:
                    if self.closed or not self._client.is_connected:
                        raise ConnectionError("BLE connection is closed")
                    try:
                        await self._client.write_gatt_char(self._rx, piece, response=True)
                        break
                    except self._gatt_error as error:
                        # The firmware guarantees atomic refusal for ATT0x11.
                        # Any ambiguous transport error is fatal: replaying a
                        # possibly accepted prefix would corrupt the stream.
                        if error.code != 0x11:
                            raise
                        await asyncio.sleep(0.01)

    def write(self, packet):
        packet = bytes(packet)
        if not packet or len(packet) > 600:
            raise ValueError("invalid BLE Flow packet length")
        with self._write_lock:
            if self.closed:
                raise ConnectionError("BLE connection is closed") from self._error
            timeout = self.write_timeout
            if not isinstance(timeout, (int, float)) or not math.isfinite(timeout) or timeout <= 0:
                raise ValueError("invalid BLE write timeout")
            future = asyncio.run_coroutine_threadsafe(self._write(packet, timeout), self._loop)
            try:
                future.result(timeout=timeout + 0.25)
            except BaseException as error:
                future.cancel()
                self.close()
                if isinstance(error, (KeyboardInterrupt, SystemExit)):
                    raise
                raise ConnectionError("BLE write failed; session retired") from error
            if self.closed:
                self.close()
                raise ConnectionError("BLE connection closed during write") from self._error
            return len(packet)

    def close(self):
        with self._condition:
            self.closed = True
            self._incoming.clear()
            self._condition.notify_all()
        loop, task = self._loop, self._task
        if loop is not None and task is not None and not loop.is_closed():
            try:
                loop.call_soon_threadsafe(task.cancel)
            except RuntimeError:
                pass  # loop completed concurrently
        if threading.current_thread() is not self._thread:
            self._thread.join(timeout=4)
