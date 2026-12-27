"""Independent physical Flow authorities must converge before sharing data.

Three actual firmware processes, real topology/load/VM/device/signal handlers.
Only hardware/time and directed CAN delivery are modeled. A publishes, B runs
an actual LED consumer, C is a surviving clock witness in B's component.
"""

import argparse
import importlib.util
import json
from pathlib import Path
import sys


def main():
    parser = argparse.ArgumentParser()
    for key in ("binary", "proto-dir", "cli-dir", "peer-dir", "program-a", "program-b", "topology"):
        parser.add_argument("--" + key, required=True)
    parser.add_argument("--mixed", action="store_true")
    args = parser.parse_args()
    sys.path[:0] = [args.proto_dir, args.cli_dir, args.peer_dir]
    import flow_cli as cli
    import flow_pb2 as proto
    import test_network_peer as peer

    spec = importlib.util.spec_from_file_location(
        "independent_data_network",
        Path(__file__).parents[1] / "firmware_update" / "test_network.py",
    )
    fw = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(fw)

    class Network(fw.Network):
        def __init__(self):
            self.phase = "isolated"
            self.clients = {}
            self.dropped = 0
            self.data_frames = 0
            self.event_frames = 0
            self.good_commits = 0
            self.last_good = None
            super().__init__(args.binary, peer.Board)

        def collect(self, b):
            if self.phase == "isolated" and b is self.boards[0]:
                self.dropped += len(b.can)
                b.can.clear()
            if b.uid == 200:
                saved = b.usb
                b.usb = bytearray()
                try:
                    super().collect(b)
                finally:
                    b.usb = saved
            else:
                super().collect(b)

        def command(self, b, command):
            if command.startswith("CAN "):
                identifier = int(command.split()[1])
                source = identifier & 127
                a = self.boards[0]
                cross = b is a or source == a.state["node"]
                subject = None if identifier & (1 << 25) else (identifier >> 8) & 8191
                witness = bool(identifier & (1 << 25)) and (identifier >> 14) & 511 == 203
                if cross and (
                    self.phase == "isolated"
                    or (self.phase == "different" and (subject == 7168 or witness))
                ):
                    self.dropped += 1
                    return
                if self.phase == "different" and b.uid == 200 and source == a.state["node"]:
                    if subject == 1042:
                        self.data_frames += 1
                    if subject == 1043:
                        self.event_frames += 1
            super().command(b, command)

        def tick(self):
            for client in tuple(self.clients.values()):
                client.keepalive()
            super().tick()
            if self.phase == "joined":
                target = self.boards[1]
                if (
                    target.state["temperature_quality"] == 0
                    and target.state["temperature_at"] != self.last_good
                ):
                    clocks = self.clocks()
                    assert clocks[100][0] and clocks[200][0] and clocks[200][2], clocks
                    assert abs(clocks[100][1] - clocks[200][1]) <= 100000, clocks
                    self.last_good = target.state["temperature_at"]
                    self.good_commits += 1

        def clocks(self):
            result = {}
            for b in self.boards:
                self.command(b, "CLOCK")
                result[b.uid] = b.common_clock
            return result

    topology = cli.normalize_topology(json.loads(Path(args.topology).read_text()))
    remap = {topology["boards"][0]["unique_id"]: 100, topology["boards"][1]["unique_id"]: 200}
    for board in topology["boards"]:
        board["unique_id"] = remap[board["unique_id"]]
    for device in topology["devices"]:
        device["board"] = remap[device["board"]]
    for shared in topology["shared"]:
        shared["owner_board"] = remap[shared["owner_board"]]
        shared["subscribers"] = [remap[uid] for uid in shared["subscribers"]]
    if args.mixed:
        topology["shared"].append(
            dict(network=0x203, owner_board=100, subscribers=[200], can_channel=43)
        )
    n = Network()
    try:

        def client(board):
            class Serial:
                def write(self, packet):
                    n.command(board, "USB " + packet.hex())
                    return len(packet)

                def read(self, count):
                    if not board.usb:
                        n.tick()
                    result = bytes(board.usb[:count])
                    del board.usb[:count]
                    return result

            n.command(board, "USB_LINK 1")
            c = cli.Client(Serial(), proto, clock=n.clock, notify=lambda _: None)
            assert c.hello(gateway_only=True).unique_id == board.uid
            n.clients[board.uid] = c
            return c

        a = client(n.a)
        b = client(n.boards[1])
        n.run_for(7000000)
        before = n.clocks()
        assert all(v[0] and v[2] for v in before.values()), before
        assert abs(before[100][1] - before[200][1]) > 100000, before
        a.apply_topology(topology)
        b.apply_topology(topology)
        a.load(args.program_a)
        a.request("start", timeout=12)
        b.load(args.program_b)
        b.request("start", timeout=12)
        target = n.boards[1]

        def topic(network):
            n.command(target, f"READ {network}")
            return target.topics[network]

        n.command(n.a, "TEMP 8192")
        n.run_for(600000)
        assert (
            peer.real(n.a.state["temperature"]) == 32.0 and n.a.state["temperature_quality"] == 0
        ), n.a.state
        assert target.state["temperature_quality"] != 0 and not peer.led_on(target), target.state
        # Permit real discovery/topology/data/domain snapshots, but suppress
        # only cross-component clock reconciliation. Plausible low16 timestamps
        # must not turn a mismatching full source-domain snapshot into GOOD.
        n.phase = "different"
        end = n.now + 4000000
        next_observation = n.now
        while n.now < end:
            n.tick()
            if args.mixed and n.now >= next_observation:
                assert topic(0x203)[1] != 0 and topic(0x204)[1] != 0, target.topics
                next_observation = n.now + 100000
            assert target.state["temperature_quality"] != 0 and not peer.led_on(
                target
            ), target.state
        different = n.clocks()
        assert abs(different[100][1] - different[200][1]) > 100000, different
        assert n.data_frames > 0, "no production Value was actually delivered across domains"
        if args.mixed:
            assert n.event_frames > 0, "no production Event delivered across domains"
        retained = max(v[1] for v in different.values())
        at = n.now
        n.phase = "joined"
        n.run_until(
            lambda: target.state["temperature_quality"] == 0
            and peer.real(target.state["temperature"]) == 32.0
            and peer.led_on(target),
            8000000,
        )
        # The third witness may still be in holdover at B's first usable
        # scalar. Require bounded eventual fresh TimeSync on all three too.
        n.run_for(1500000)
        after = n.clocks()
        expected = retained + n.now - at
        assert all(v[0] and v[2] and abs(v[1] - expected) < 10000 for v in after.values()), (
            after,
            expected,
        )
        if args.mixed:
            n.run_until(lambda: topic(0x204)[1] == 0 and peer.real(topic(0x204)[0]) == 32.0, 700000)
        assert target.state["gates"] == 0 and not n.reboots, (target.state, n.reboots)
        # A fresh physical sensor change proves live delivery after convergence,
        # rather than relabeling the old cached scalar as valid.
        n.command(n.a, "TEMP 7168")
        n.run_until(
            lambda: target.state["temperature_quality"] == 0
            and peer.real(target.state["temperature"]) == 28.0
            and not peer.led_on(target),
            700000,
        )
        if args.mixed:
            n.run_until(lambda: topic(0x204)[1] == 0 and peer.real(topic(0x204)[0]) == 28.0, 700000)
        print(
            json.dumps(
                {
                    "independent_usb_authorities": True,
                    "before": before,
                    "different": different,
                    "after": after,
                    "cross_domain_value_frames_rejected": n.data_frames,
                    "cross_domain_event_frames_rejected": n.event_frames,
                    "live_value_recovery": True,
                    "good_commits_with_matching_clocks": n.good_commits,
                    "physical_timing_validated": False,
                },
                sort_keys=True,
            )
        )
    except BaseException:
        print(
            "Independent data failure:",
            n.phase,
            n.now,
            [(b.uid, b.state, b.logs[-8:]) for b in n.boards],
            file=sys.stderr,
        )
        raise
    finally:
        n.close()


if __name__ == "__main__":
    main()
