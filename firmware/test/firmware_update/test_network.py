"""FW-03/04: three actual firmware processes, USB gateway, raw Cyphal CAN.

Each reboot retains real simulated NVS/flash, resets its local clock, and starts
all five contexts again. World time is separate; unequal boot clocks stay unequal.
No firmware handler, management route, stop barrier or confirmation is injected.
A fake 10 KiB image validates software transfer/slot lifecycle, not ESP execution.
"""

import argparse
import heapq
import importlib
import pathlib
import sys
import tempfile


class Network:
    def __init__(self, binary, Board, fault=None):
        self.boards = []
        self.now = 0
        self.pending = []
        self.sequence = 0
        self.inflight = None
        self.bus_due = 0
        self.offset = {}
        self.reboots = []
        self.trace = []
        self.assemblers = {}
        self.fault = fault
        self.reads = 0
        self.cut_until = 0
        self.injected = False
        try:
            for i, uid in enumerate((100, 200, 300)):
                # Separate power-on times; do not make board-local clocks equal.
                if i:
                    self.run_for(150000)
                b = Board(binary, "A" if i == 0 else "B", uid, firmware=True)
                self.boards.append(b)
                self.offset[b] = self.now - b.state["now"]
                self.collect(b)
            self.a = self.boards[0]
        except BaseException:
            self.close()
            raise

    def collect(self, b):
        if b is not self.boards[0]:
            assert not b.usb, "unplugged USB received bytes"
        for identifier, payload in b.can:
            if (
                ((identifier >> 25) & 1)
                and ((identifier >> 24) & 1)
                and ((identifier >> 14) & 511) == 408
                and b.uid == 200
                and payload[-1] & 128
            ):
                self.reads += 1
                if not self.injected and self.fault == "cut" and self.reads == 5:
                    self.injected = True
                    self.cut_until = self.now + 2200000
                if not self.injected and self.fault == "disconnect":
                    self.injected = True
                    self.disconnect_gateway()
                if not self.injected and self.fault == "corrupt":
                    self.injected = True
                    self.command(self.boards[0], "CORRUPT_FW 1 17")
            if (
                ((identifier >> 25) & 1)
                and not ((identifier >> 24) & 1)
                and ((identifier >> 14) & 511) == 435
            ):
                key = (b.uid, payload[-1] & 31)
                if payload[-1] & 128:
                    self.assemblers[key] = bytearray()
                if key in self.assemblers:
                    self.assemblers[key].extend(payload[:-1])
                    if payload[-1] & 64:
                        data = bytes(self.assemblers.pop(key))
                        if not payload[-1] & 128:
                            data = data[:-2]
                        self.trace.append((b.uid, self.now, payload[-1] & 31, data.hex()))
                        self.trace[:] = self.trace[-12:]
            if b.online:
                self.sequence += 1
                heapq.heappush(self.pending, (identifier, self.sequence, b, payload))
        b.can.clear()
        assert len(self.pending) < 2048, "CAN queue did not drain"
        assert b.health[1] == 0, ("watchdog", b.uid, b.logs[-8:])

    def disconnect_gateway(self):
        self.command(self.boards[0], "USB_LINK 0")

    def command(self, b, command):
        b.command(command)
        self.collect(b)

    def tick(self):
        self.now += 100
        for b in self.boards:
            if b.online:
                self.command(b, "STEP 100")
                assert b.state["now"] + self.offset[b] == self.now, (
                    b.uid,
                    b.state,
                    self.offset[b],
                    self.now,
                )
                if b.health[0]:
                    self.reboots.append((b.uid, self.now, b.boot))
                    hang = self.fault == "hang" and b.uid == 200 and not self.injected
                    if hang:
                        self.injected = True
                    self.command(b, "REBOOT_HANG" if hang else "REBOOT")
                    self.offset[b] = self.now - b.state["now"]
        if self.inflight and self.now >= self.bus_due:
            identifier, source, payload = self.inflight
            self.inflight = None
            if source.online and not (source.uid == 200 and self.now < self.cut_until):
                for b in self.boards:
                    if (
                        b is not source
                        and b.online
                        and not (b.uid == 200 and self.now < self.cut_until)
                    ):
                        self.command(b, f"CAN {identifier} {payload.hex()}")
        if self.inflight is None and self.pending:
            identifier, _, source, payload = heapq.heappop(self.pending)
            self.inflight = (identifier, source, payload)
            self.bus_due = self.now + 400

    def clock(self):
        return self.now / 1e6

    def run_until(self, predicate, timeout_us, client=None):
        end = self.now + timeout_us
        while not predicate():
            if self.now >= end:
                raise AssertionError(
                    (
                        "deadline",
                        [(b.uid, b.boot, b.state, b.logs[-8:]) for b in self.boards],
                        self.reboots,
                    )
                )
            if client:
                client.keepalive()
            self.tick()

    def run_for(self, us, client=None):
        end = self.now + us
        self.run_until(lambda: self.now >= end, us + 100, client)

    def close(self):
        for b in self.boards:
            b.close()


def main():
    parser = argparse.ArgumentParser()
    for key in ("binary", "proto-dir", "cli-dir", "peer-dir"):
        parser.add_argument("--" + key, required=True)
    parser.add_argument("--radio-dir")
    parser.add_argument("--radio-transport", choices=("tcp", "ble"), default="tcp")
    parser.add_argument("--fault", choices=("cut", "corrupt", "hang", "disconnect"))
    args = parser.parse_args()
    sys.path[:0] = [args.proto_dir, args.cli_dir, args.peer_dir]
    peer = importlib.import_module("test_network_peer")
    cli = importlib.import_module("flow_cli")
    proto = importlib.import_module("flow_pb2")
    if args.radio_dir:
        sys.path.insert(0, args.radio_dir)
        radio = importlib.import_module("radio_network")
        network = radio.create_network(
            Network, args.binary, peer.Board, args.fault, transport=args.radio_transport
        )
    else:
        network = Network(args.binary, peer.Board, args.fault)
    try:

        class Serial(peer.Serial):
            def read(self, count):
                if args.fault == "disconnect" and network.injected:
                    raise OSError("simulated USB unplug")
                return super().read(count)

        client = (
            network.open_radio(cli, proto)
            if args.radio_dir
            else cli.Client(Serial(network), proto, clock=network.clock, notify=lambda _: None)
        )
        assert client.hello(gateway_only=True).unique_id == 100
        network.run_for(5000000, client)
        assert len({b.state["node"] for b in network.boards}) == 3
        with tempfile.TemporaryDirectory() as directory:
            image = pathlib.Path(directory) / "image.bin"
            image.write_bytes(bytes((i * 17 + 31) & 255 for i in range(10240)))
            # Intentionally list the master in the middle: it must boot last.
            if args.fault:
                try:
                    client.firmware(image, "backbone", "network-test", boards=[200, 100, 300])
                except OSError as err:
                    assert args.fault == "disconnect", err
                    network.run_until(lambda: network.boards[1].boot == (1, 0, 0), 10000000)
                    network.run_for(3000000)
                    assert [x[0] for x in network.reboots] == [200], network.reboots
                    assert network.boards[0].boot == (0, 0, 0) and network.boards[2].boot == (
                        0,
                        0,
                        0,
                    )
                    print(
                        ("Radio disconnect" if args.radio_dir else "USB unplug")
                        + ": current target completed; later board and master untouched."
                    )
                    return
                except RuntimeError as err:
                    expected = (
                        "0x0e03"
                        if args.fault == "cut"
                        else "0x0e01" if args.fault == "corrupt" else "0x0e02"
                    )
                    assert expected in str(err), (args.fault, err)
                else:
                    raise AssertionError(("failed update reported success", args.fault))
                assert network.injected
                assert all(item[0] == 200 for item in network.reboots), network.reboots
                assert network.boards[0].boot == (0, 0, 0) and network.boards[2].boot == (0, 0, 0)
                expected_boot = (0, 0, 1) if args.fault == "hang" else (0, 0, 0)
                assert network.boards[1].boot == expected_boot, network.boards[1].boot
                assert len(network.reboots) == (2 if args.fault == "hang" else 0), network.reboots
                print("Failed update stopped plan and preserved master/next board:", args.fault)
                return
            result = client.firmware(image, "backbone", "network-test", boards=[200, 100, 300])
        assert result == {"remote_confirmed": 2, "gateway_trial_selected": True}, result
        assert [x[0] for x in network.reboots] == [200, 300], network.reboots
        assert all(b.boot == (1, 0, 0) for b in network.boards[1:]), [
            (b.uid, b.boot) for b in network.boards
        ]
        network.run_until(lambda: len(network.reboots) == 3, 500000)
        network.run_for(200000)
        assert [x[0] for x in network.reboots] == [200, 300, 100], network.reboots
        assert all(b.boot == (1, 0, 0) for b in network.boards), [
            (b.uid, b.boot) for b in network.boards
        ]
        assert (
            len({b.state["now"] for b in network.boards}) == 3
        ), "test incorrectly synchronized reboot clocks"
        print(
            "Three boards: remote SHA proof after healthy reboot, gateway last; 2 MiB limit, unequal clocks."
        )
    except BaseException:
        print(
            "Network failure:",
            network.now,
            network.reboots,
            network.trace,
            [(b.uid, b.boot, b.state, b.logs[-15:]) for b in network.boards],
            file=sys.stderr,
        )
        raise
    finally:
        network.close()


if __name__ == "__main__":
    main()
