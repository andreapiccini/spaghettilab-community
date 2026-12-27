"""CAN-05: two independent firmware processes, real USB loader and CAN bytes.

Virtual clocks and conservative 400-us CAN frame slots make the software path
reproducible. This does not measure TMP102 conversion/thermal or MCU timing.
"""

import argparse
import heapq
import importlib
import json
import os
import pathlib
import select
import struct
import subprocess
import sys
import time


class Board:
    def __init__(self, binary, role, uid, firmware=False):
        self.role, self.uid, self.online = role, uid, True
        self.radio_port = 0
        self.common_clock = None
        self.topics = {}
        self.ble = []
        self.ble_status = (0, False, 0)
        self.firmware = firmware
        self.boot = None
        self.health = (0, 0)
        self.proc = subprocess.Popen(
            [binary, role, str(uid)],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
        self.buffer = bytearray()
        self.usb = bytearray()
        self.can = []
        self.logs = []
        self.state = {}
        self.devices = {}
        try:
            self.read_response()
        except BaseException:
            self.close()
            raise

    def read_response(self):
        deadline = time.monotonic() + 15
        while True:
            while b"\n" not in self.buffer:
                remaining = deadline - time.monotonic()
                if (
                    remaining <= 0
                    or not select.select([self.proc.stdout], [], [], max(0, remaining))[0]
                ):
                    raise TimeoutError(f"board {self.role} stalled: {self.state}; {self.logs[-8:]}")
                chunk = os.read(self.proc.stdout.fileno(), 65536)
                if not chunk:
                    raise RuntimeError(
                        f"board {self.role} exited: {self.proc.poll()} {self.proc.stderr.read().decode()}"
                    )
                self.buffer.extend(chunk)
            line, _, rest = self.buffer.partition(b"\n")
            self.buffer[:] = rest
            line = line.decode(errors="replace").strip()
            if line == "@END":
                return
            if line.startswith("@CAN "):
                _, identifier, payload = line.split()
                self.can.append((int(identifier), bytes.fromhex(payload)))
            elif line.startswith("@BLE "):
                self.ble.append(bytes.fromhex(line[5:]))
            elif line.startswith("@BLESTATUS "):
                error, connected, generation = map(int, line.split()[1:])
                self.ble_status = (error, bool(connected), generation)
            elif line.startswith("@TOPIC "):
                network, bits, quality, at = map(int, line.split()[1:])
                self.topics[network] = (bits, quality, at)
            elif line.startswith("@CLOCK "):
                self.common_clock = tuple(map(int, line.split()[1:]))
            elif line.startswith("@RADIO "):
                self.radio_port = int(line.split()[1])
            elif line.startswith("@USB "):
                self.usb.extend(bytes.fromhex(line[5:]))
            elif line.startswith("@STATE "):
                keys = (
                    "now",
                    "node",
                    "mode",
                    "level",
                    "gates",
                    "temperature",
                    "temperature_quality",
                    "led",
                    "led_quality",
                    "source_quality",
                    "source_quality_quality",
                    "temperature_at",
                    "led_at",
                    "used",
                    "peak",
                )
                values = list(map(int, line.split()[1:]))
                assert len(values) == len(keys)
                self.state = dict(zip(keys, values))
                assert self.state["peak"] <= 2 * 1024 * 1024, self.state
            elif line.startswith("@DEV "):
                _, device, state, error, local = line.split()
                self.devices[int(device)] = (int(state), int(error), int(local))
            elif line.startswith("@BOOT "):
                self.boot = tuple(map(int, line.split()[1:]))
            elif line.startswith("@HEALTH "):
                self.health = tuple(map(int, line.split()[1:]))
                if not self.firmware:
                    assert line == "@HEALTH 0 0", (self.role, line, self.state, self.logs[-8:])
            elif line:
                self.logs.append(line)
                self.logs[:] = self.logs[-200:]

    def command(self, value):
        self.proc.stdin.write(value.encode() + b"\n")
        self.proc.stdin.flush()
        self.read_response()

    def close(self):
        if self.proc.poll() is None:
            try:
                self.proc.stdin.write(b"QUIT\n")
                self.proc.stdin.flush()
                self.proc.communicate(timeout=2)
            except (OSError, subprocess.TimeoutExpired):
                self.proc.kill()
                self.proc.communicate()
        for stream in (self.proc.stdin, self.proc.stdout, self.proc.stderr):
            if stream and not stream.closed:
                stream.close()


class Network:
    def __init__(self, binary, uid_a, uid_b):
        self.boards = []
        try:
            self.a = Board(binary, "A", uid_a)
            self.boards.append(self.a)
            self.b = Board(binary, "B", uid_b)
            self.boards.append(self.b)
            self.now = max(board.state["now"] for board in self.boards)
            self.pending = []
            self.sequence = 0
            self.inflight = None
            self.bus_due = self.now
            for board in self.boards:
                while board.state["now"] < self.now:
                    board.command(f'STEP {min(10000, self.now-board.state["now"])}')
                self.collect(board)
        except BaseException:
            self.close()
            raise

    def collect(self, board):
        if board is self.b:
            assert not board.usb, "CAN endpoint leaked a response to its unplugged USB"
        for identifier, payload in board.can:
            if board.online:
                self.sequence += 1
                heapq.heappush(self.pending, (identifier, self.sequence, board, payload))
        board.can.clear()
        assert len(self.pending) < 2048, "simulated CAN bus failed to drain"

    def command(self, board, command):
        board.command(command)
        self.collect(board)

    def tick(self):
        self.now += 100
        for board in self.boards:
            if board.online:
                self.command(board, "STEP 100")
                assert board.state["now"] == self.now, (board.role, board.state["now"], self.now)
        if self.inflight and self.now >= self.bus_due:
            identifier, source, payload = self.inflight
            self.inflight = None
            target = self.b if source is self.a else self.a
            if source.online and target.online:
                self.command(target, f"CAN {identifier} {payload.hex()}")
        if self.inflight is None and self.pending:
            identifier, _, source, payload = heapq.heappop(self.pending)
            self.inflight = identifier, source, payload
            self.bus_due = self.now + 400

    def clock(self):
        return self.now / 1e6

    def run_until(self, predicate, timeout_us, client=None):
        deadline = self.now + timeout_us
        while not predicate():
            if self.now >= deadline:
                raise AssertionError(
                    f"network deadline: A={self.a.state}, B={self.b.state}, "
                    f"devices={self.a.devices}/{self.b.devices}, "
                    f"logs={self.a.logs[-5:]}/{self.b.logs[-5:]}"
                )
            if client:
                client.keepalive()
            self.tick()

    def run_for(self, duration_us, client=None):
        end = self.now + duration_us
        self.run_until(lambda: self.now >= end, duration_us + 100, client)

    def power_off_a(self):
        self.a.online = False
        self.pending = [item for item in self.pending if item[2] is not self.a]
        heapq.heapify(self.pending)
        if self.inflight and self.inflight[1] is self.a:
            self.inflight = None

    def close(self):
        for board in self.boards:
            board.close()


class Serial:
    def __init__(self, network):
        self.network = network

    def write(self, packet):
        assert self.network.a.online
        self.network.command(self.network.a, "USB " + packet.hex())
        return len(packet)

    def read(self, count):
        if not self.network.a.usb:
            self.network.tick()
        value = bytes(self.network.a.usb[:count])
        del self.network.a.usb[:count]
        return value


def real(bits):
    return struct.unpack("<f", struct.pack("<I", bits))[0]


def led_on(board):
    return board.state["mode"] == 1 and board.state["level"] == 1


def main():
    parser = argparse.ArgumentParser()
    for key in ("binary", "program-a", "program-b", "topology", "proto-dir", "cli-dir"):
        parser.add_argument("--" + key, required=True)
    args = parser.parse_args()
    sys.path[:0] = [args.proto_dir, args.cli_dir]
    proto = importlib.import_module("flow_pb2")
    cli = importlib.import_module("flow_cli")
    topology = cli.normalize_topology(json.loads(pathlib.Path(args.topology).read_text()))
    uid_a = next(item["board"] for item in topology["devices"] if item["device_id"] == 7)
    uid_b = next(item["board"] for item in topology["devices"] if item["device_id"] == 13)
    network = Network(args.binary, uid_a, uid_b)
    notifications = []
    try:

        def open_client(board=0):
            selected = cli.Client(
                Serial(network),
                proto,
                notify=notifications.append,
                clock=network.clock,
                board=board,
            )
            assert selected.hello().unique_id == (board or uid_a)
            return selected

        client = open_client()
        # All management discovery exchanges are generated by the actual boards.
        network.run_for(3100000, client)
        local_commit = client.apply_topology(topology)
        # A newly opened serial client can inspect the live transaction without
        # a Hello; a Hello would deliberately replace that logical session.
        inspector = cli.Client(
            Serial(network), proto, notify=notifications.append, clock=network.clock
        )
        assert (
            inspector.topology_status(local_commit["transaction"]).state
            == proto.TopologyTransfer.COMMITTED
        )
        client = open_client(uid_b)
        client.apply_topology(topology)
        # Match separate PC invocations: every invocation has a fresh Hello.
        # Upload and activation deliberately share one session (load --start).
        client = open_client()
        client.load(args.program_a)
        client.request("start", timeout=12)
        client = open_client(uid_b)
        client.load(args.program_b)
        client.request("start", timeout=12)
        network.run_until(
            lambda: network.b.state["temperature_quality"] == 0
            and real(network.b.state["temperature"]) == 23.5
            and network.b.state["mode"] == 1,
            3000000,
            client,
        )
        assert not led_on(network.b), network.b.state
        latencies = []
        register_delays = []
        for temperature, expected, phase_us in (
            (32.0, True, 0),
            (28.0, False, 5000),
            (31.0, True, 10000),
            (-5.0, False, 15000),
            (29.0, True, 25500),
        ):
            # Vary the change within the polling cycle, not only just before a read.
            network.run_for(phase_us, client)
            changed_at = network.now
            network.command(network.a, f"TEMP {int(temperature*256)&65535}")
            network.run_until(
                lambda: network.a.state["temperature_quality"] == 0
                and real(network.a.state["temperature"]) == temperature,
                600000,
                client,
            )
            published_at = network.a.state["temperature_at"]
            network.run_until(
                lambda: real(network.b.state["temperature"]) == temperature
                and network.b.state["temperature_quality"] == 0
                and network.b.state["mode"] == 1
                and led_on(network.b) == expected
                and network.b.state["led"] == int(expected)
                and network.b.state["led_quality"] == 0,
                50000,
                client,
            )
            assert network.b.state["gates"] == 0, "LED GPIO must not energize VPORT gates"
            latency = network.now - published_at
            assert 0 <= latency <= 50000, (temperature, latency)
            register_delay = network.now - changed_at
            assert register_delay <= 50000, (temperature, register_delay)
            latencies.append(latency)
            register_delays.append(register_delay)
        network.power_off_a()
        network.run_for(3100000)
        assert network.b.state["temperature_quality"] == 2, network.b.state
        assert network.b.state["source_quality"] == 2, network.b.state
        assert not led_on(network.b), network.b.state
        assert network.b.state["mode"] == 1 and network.b.state["gates"] == 0, network.b.state
        assert network.b.state["led"] == 0 and network.b.state["led_quality"] == 0, network.b.state
        assert network.b.state["source_quality_quality"] == 0, network.b.state
        assert network.b.devices[13] == (1, 0, 1), network.b.devices
        print(
            json.dumps(
                dict(
                    two_real_firmware_instances=True,
                    usb_gateway_uid=uid_a,
                    tunnel_endpoint_uid=uid_b,
                    published_value_to_led_us=latencies,
                    simulated_register_change_to_led_us=register_delays,
                    source_unreachable_after_loss=True,
                    led_off_after_loss=True,
                    physical_sensor_and_mcu_timing_validated=False,
                ),
                sort_keys=True,
            )
        )
    finally:
        network.close()


if __name__ == "__main__":
    main()
